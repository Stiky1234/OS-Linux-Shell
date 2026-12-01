"""Exercise Ctrl-C through a controlling terminal, not a pipe."""

import fcntl
import os
import pathlib
import pty
import re
import select
import signal
import subprocess
import termios
import time

SHELL = pathlib.Path(__file__).resolve().parents[1] / "n-shell"
PROMPT = b"n-shell> "


def read_until(fd, marker, timeout=3):
    deadline = time.monotonic() + timeout
    output = bytearray()
    while marker not in output:
        remaining = deadline - time.monotonic()
        assert remaining > 0, f"timed out waiting for {marker!r}: {output!r}"
        ready, _, _ = select.select([fd], [], [], remaining)
        assert ready, f"timed out waiting for {marker!r}: {output!r}"
        chunk = os.read(fd, 4096)
        assert chunk, f"shell closed terminal: {output!r}"
        output.extend(chunk)
    return bytes(output)


master, slave = pty.openpty()


def acquire_terminal():
    os.setsid()
    fcntl.ioctl(slave, termios.TIOCSCTTY, 0)


process = subprocess.Popen(
    [str(SHELL)],
    stdin=slave,
    stdout=slave,
    stderr=slave,
    preexec_fn=acquire_terminal,
)
os.close(slave)
background_pgid = None

try:
    read_until(master, PROMPT)

    # Ctrl-C at an empty prompt should redraw it without exiting.
    os.write(master, b"\x03")
    read_until(master, PROMPT)
    assert process.poll() is None
    os.write(master, b"echo discarded")
    read_until(master, b"echo discarded")
    os.write(master, b"\x03")
    read_until(master, PROMPT)

    # A foreground pipeline should receive the interrupt and stop promptly.
    os.write(master, b"sleep 5 | cat && echo should-not-run\n")
    read_until(master, b"sleep 5 | cat && echo should-not-run\r\n")
    time.sleep(0.15)
    os.write(master, b"\x03")
    output = read_until(master, PROMPT, timeout=2)
    assert b"should-not-run\r\n" not in output, output

    # An interrupt sent directly to the shell is forwarded to its foreground job.
    os.write(master, b"sleep 5 && echo should-not-run\n")
    read_until(master, b"sleep 5 && echo should-not-run\r\n")
    time.sleep(0.15)
    os.kill(process.pid, signal.SIGINT)
    output = read_until(master, PROMPT, timeout=2)
    assert b"should-not-run\r\n" not in output, output

    # Background jobs stay out of the terminal's foreground process group.
    os.write(master, b"sleep 3 &\n")
    output = read_until(master, PROMPT)
    match = re.search(rb"\[\d+\] (\d+)", output)
    assert match, output
    background_pgid = int(match.group(1))
    os.write(master, b"\x03")
    read_until(master, PROMPT)
    os.write(master, b"jobs\n")
    output = read_until(master, PROMPT)
    assert b"sleep 3" in output, output

    os.write(master, b"echo recovered\n")
    output = read_until(master, PROMPT)
    assert output.count(b"recovered\r\n") >= 2, output
    os.write(master, b"exit\n")
    assert process.wait(timeout=2) == 0
finally:
    if background_pgid is not None:
        try:
            os.killpg(background_pgid, signal.SIGTERM)
        except ProcessLookupError:
            pass
    if process.poll() is None:
        process.kill()
        process.wait(timeout=2)
    os.close(master)
