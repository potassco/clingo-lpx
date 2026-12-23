"""
Test that an installed clingo-lpx package works with the running Python version.

The script is run by conda-build, by test.sh, and by the CI.
"""

import os
import subprocess
import sys
from importlib.metadata import version
from tempfile import TemporaryDirectory

VERSION = ".".join(map(str, sys.version_info[:2]))

PROGRAM = """
#script (python)
import os, sys
import clingolpx
from clingo.symbol import Number, String

# the application must not use the python of another environment
assert os.path.samefile(sys.prefix, os.environ["CLINGO_TEST_PREFIX"])

def version(lib):
    return String(lib, ".".join(map(str, sys.version_info[:2])))

def bound(lib):
    return Number(lib, 5)

def main(lib, ctl):
    ctl.ground()
    ctl.solve()
#end.

version(@version()).
&sum { 2*x } <= N :- N = @bound().
&maximize { x }.
"""


def run(code: int, *args: str) -> str:
    """
    Run a command, check its exit code, and return its output.
    """
    env = {**os.environ, "CLINGO_TEST_PREFIX": sys.prefix}
    res = subprocess.run(
        args, capture_output=True, text=True, check=False, timeout=60, env=env
    )
    print(res.stdout, res.stderr, sep="\n")
    # NOTE: this also detects crashes while finalizing Python
    assert res.returncode == code
    return res.stdout


def main() -> None:
    """
    Run the application and the module with a script.
    """
    assert version("clingo-lpx")
    with TemporaryDirectory() as tmp:
        name = os.path.join(tmp, "test.lp")
        with open(name, "w", encoding="utf-8") as file:
            file.write(PROGRAM)
        module = "import clingolpx; clingolpx._pyclingolpx()"
        for cmd in (["clingo-lpx"], [sys.executable, "-c", module]):
            out = run(30, *cmd, name, "0")
            assert f'version("{VERSION}")' in out
            assert "x=5/2" in out
            assert f"python version {VERSION}." in run(0, *cmd, "--version")


if __name__ == "__main__":
    main()
