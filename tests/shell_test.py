"""End-to-end tests for pipelines, redirection, built-ins, and background jobs."""

import pathlib
import re
import subprocess
import tempfile

SHELL = pathlib.Path(__file__).resolve().parents[1] / "n-shell"


def run_shell(script, cwd):
    result = subprocess.run(
        [str(SHELL)],
        input=script,
        text=True,
        capture_output=True,
        cwd=cwd,
        timeout=8,
        check=False,
    )
    return result.returncode, result.stdout, result.stderr


with tempfile.TemporaryDirectory() as directory:
    code, output, errors = run_shell(
        'echo hello|tr a-z A-Z|cat\n'
        'echo "|" | cat\n'
        'pwd | cat\n'
        'exit 5 | cat\n'
        'yes x|head -n 1\n'
        'echo hi | cat > result.txt\n'
        'cat < result.txt | tr a-z A-Z\n'
        'echo overridden > override.txt | wc -c\n'
        'exit 7\n',
        directory,
    )
    assert code == 7, (code, output, errors)
    assert "HELLO\n" in output, output
    assert "n-shell> |\n" in output, output
    assert f"{directory}\n" in output, output
    assert "n-shell> x\n" in output, output
    assert "HI\n" in output, output
    assert re.search(r"n-shell> 0\n", output), output
    assert (pathlib.Path(directory) / "result.txt").read_text() == "hi\n"
    assert (pathlib.Path(directory) / "override.txt").read_text() == "overridden\n"
    assert not errors, errors

    code, output, errors = run_shell(
        'true|sleep 0.5&\n'
        'sleep 0.05\n'
        'jobs\n'
        'sleep 0.6\n'
        'jobs\n'
        'echo after\n'
        'exit\n',
        directory,
    )
    assert code == 0, (code, output, errors)
    assert re.search(r"\[1\] \d+", output), output
    assert re.search(r"\[1\]\s+\d+\s+true \| sleep 0.5", output), output
    assert output.count("[1] Done") == 1, output
    assert output.index("true | sleep 0.5") < output.index("[1] Done"), output
    assert "after\n" in output, output
    assert not errors, errors

    code, output, errors = run_shell(
        'cd / | cat\n'
        'pwd\n'
        'echo a | &\n'
        'echo b || cat\n'
        '| cat\n'
        'echo alive\n'
        'exit\n',
        directory,
    )
    assert code == 0, (code, output, errors)
    assert f"{directory}\n" in output, output  # piped cd did not change shell cwd
    assert "alive\n" in output, output
    assert errors.count("syntax error") == 3, errors

    code, output, errors = run_shell('cat & echo next\njobs\nexit\n', directory)
    assert code == 0, (code, output, errors)
    assert "next\n" in output, output
    assert not errors, errors

    code, output, errors = run_shell(
        'true&&echo yes&&echo "&&"\n'
        'false && echo skipped && echo also-skipped\n'
        'false | true && echo pipeline-success\n'
        'true | false && echo pipeline-skipped\n'
        'true | cd /not-a-real-directory && echo piped-cd-skipped\n'
        'cd /not-a-real-directory && echo cd-skipped\n'
        'cd / && pwd\n'
        'no-such-shell-command && echo exec-skipped\n'
        'false && echo unexpected > skipped.txt\n'
        'false && exit 9\n'
        'echo bad &&\n'
        'echo alive\n'
        'exit\n',
        directory,
    )
    assert code == 0, (code, output, errors)
    assert "yes\n" in output and "&&\n" in output, output
    assert "pipeline-success\n" in output, output
    assert "n-shell> /\n" in output, output
    assert "alive\n" in output, output
    for skipped in ("skipped\n", "also-skipped\n", "pipeline-skipped\n",
                    "piped-cd-skipped\n", "cd-skipped\n", "exec-skipped\n",
                    "bad\n"):
        assert skipped not in output, output
    assert not (pathlib.Path(directory) / "skipped.txt").exists()
    assert "syntax error" in errors, errors
