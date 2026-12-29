"""
Test the clingo-lpx application.
"""

import json
import subprocess
import sys

import pytest


def run_app(*args: str, program: str = "") -> subprocess.CompletedProcess[str]:
    """
    Run the application in a separate process.

    The application cannot run in the test process because it reads the
    command line from sys.argv, exits the process, and might exit on the C
    level.
    """
    return subprocess.run(
        [sys.executable, "-c", "import clingolpx; clingolpx._pyclingolpx()", *args],
        input=program,
        capture_output=True,
        text=True,
        timeout=60,
        check=False,
    )


def test_version():
    """
    Test printing the version.
    """
    res = run_app("--version")
    assert res.returncode == 0
    assert res.stdout.startswith("clingo-lpx version ")


def test_sat():
    """
    Test solving a satisfiable program.
    """
    res = run_app("--outf=2", "0", program="&sum { x } >= 2. &sum { x } <= 2. {p}.")
    assert res.returncode == 30
    out = json.loads(res.stdout)
    assert out["Result"] == "SATISFIABLE"
    models = sorted(sorted(wit["Value"]) for wit in out["Call"][0]["Witnesses"])
    assert models == [['__lpx(x,"2")'], ['__lpx(x,"2")', "p"]]


def test_unsat():
    """
    Test solving an unsatisfiable program.
    """
    res = run_app("--outf=2", program="&sum { x } >= 3. &sum { x } <= 2.")
    assert res.returncode == 20
    assert json.loads(res.stdout)["Result"] == "UNSATISFIABLE"


INCMODE = """\
#include <incmode>.
&sum { x(0) } = 0.
#program step(t).
&sum { x(t); -x(t-1) } <= 2.
#program check(t).
&sum { x(t) } = 5 :- query(t).
"""


def test_incmode():
    """
    Test incremental solving.
    """
    res = run_app("--outf=2", program=INCMODE)
    assert res.returncode == 10, res.stderr
    calls = json.loads(res.stdout)["Call"]
    assert len(calls) == 4
    assert '__lpx(x(3),"5")' in calls[-1]["Witnesses"][-1]["Value"]


MAIN = """\
#script (python)
def main(lib, ctl):
    ctl.ground()
    ctl.solve()
    ctl.ground([("step", [])])
    ctl.solve()
#end.
{ a }.
&sum { x } <= 12 :- a.
&sum { x } <= 8 :- not a.
&maximize { x }.
#program step.
&sum { x } <= 9.
"""


def test_main():
    """
    Test optimization with a main function solving multiple times.
    """
    res = run_app("--outf=2", "0", "--objective=global", program=MAIN)
    assert res.returncode == 30, res.stderr
    calls = json.loads(res.stdout)["Call"]
    values = [call["Witnesses"][-1]["Value"] for call in calls]
    assert '__lpx_objective("12","bounded")' in values[0]
    assert '__lpx_objective("9","bounded")' in values[1]


def test_error():
    """
    Test passing an unknown option.
    """
    res = run_app("--unknown-option")
    assert res.returncode == 65
    assert "unknown option" in res.stderr


MIP = """\
&int { x; y }.
&sum { -x; y } <= 1.
&sum { 3*x; 2*y } <= 12.
&sum { 2*x; 3*y } <= 12.
&sum { x } >= 0.
&sum { y } >= 0.
&maximize { y }.
"""


def test_integer():
    """
    Test global optimization with integer variables using different options.

    The relaxation has the optimum y=14/5 but the integer optimum is y=2.
    """
    options = [
        [],
        ["--cut-period=1", "--cut-limit=1"],
        ["--no-order-branches", "--no-gcd-test"],
        ["--branch-polarity=farthest", "--fix-reduced-costs"],
        ["-t", "3"],
    ]
    for opts in options:
        res = run_app("--outf=2", "0", "--objective=global,1", *opts, program=MIP)
        assert res.returncode == 30, (opts, res.stderr)
        witnesses = json.loads(res.stdout)["Call"][0]["Witnesses"]
        last = sorted(witnesses[-1]["Value"])
        assert '__lpx(y,"2")' in last, opts
        assert '__lpx_objective("2","bounded")' in last, opts
        for wit in witnesses:
            assert all("/" not in val for val in wit["Value"]), opts


@pytest.mark.parametrize("step,models", [("global", 2), ("global,e", 1)])
def test_objective_ties(step: str, models: int):
    """
    Test that only a positive step discards equally good models.
    """
    prg = "{ a }. &sum { x } < 1. &maximize { x }."
    res = run_app("--outf=2", "0", "--strict", f"--objective={step}", program=prg)
    assert res.returncode == 30, res.stderr
    call = json.loads(res.stdout)["Call"][0]
    assert len(call["Witnesses"]) == models
