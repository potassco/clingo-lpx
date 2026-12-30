import gc

import pytest

from clingo import ast
from clingo.control import Control
from clingo.core import Library
from clingo.symbol import Function
from clingo.theory import Theory
from clingolpx import create_theory


def test_solve():
    """
    Test theory functionality.
    """
    lib = Library()
    thy = Theory(lib, create_theory())

    ctl = Control(lib)
    thy.register(ctl)
    prg = ast.Program(lib)
    ast.parse_string(
        lib, "a. b. c. &diff{x - y} <= -1.", lambda stm: thy.rewrite(stm, prg.add)
    )
    ctl.join(prg)
    ctl.ground()
    thy.prepare(ctl)

    models = []

    def on_model(model):
        nonlocal models
        thy.on_model(model)
        ass = thy.assignment(model.thread_id)
        models.append(
            (
                [str(sym) for sym in sorted(model.symbols(shown=True))],
                [(str(sym), str(val)) for sym, val in sorted(ass)],
            )
        )

    ctl.solve(on_model=on_model)

    assert models == [
        (
            ["a", "b", "c", '__lpx(x,"-1")', '__lpx(y,"0")'],
            [("x", '"-1"'), ("y", '"0"')],
        )
    ]

    gc.collect()


def test_integer_multishot():
    """
    Test integer variables declared in a later step with several threads.
    """
    lib = Library()
    thy = Theory(lib, create_theory())

    ctl = Control(lib, ["0", "-t", "2"])
    thy.register(ctl)
    ctl.config.lpx.objective = "global,1"
    prg = ast.Program(lib)
    ast.parse_string(
        lib,
        "&sum { -x; y } <= 1.\n"
        "&sum { 3*x; 2*y } <= 12.\n"
        "&sum { 2*x; 3*y } <= 12.\n"
        "&sum { x } >= 0.\n"
        "&sum { y } >= 0.\n"
        "&maximize { y }.\n"
        "#program int.\n"
        "&int { x; y }.\n"
        "#program more.\n"
        "&sum { 2*x } <= 3.\n",
        lambda stm: thy.rewrite(stm, prg.add),
    )
    ctl.join(prg)

    def solve(parts):
        ctl.ground(parts)
        thy.prepare(ctl)
        values = []

        def on_model(model):
            thy.on_model(model)
            values.append(
                sorted(
                    (str(sym), str(val)) for sym, val in thy.assignment(model.thread_id)
                )
            )

        ctl.solve(on_model=on_model)
        return values

    # the relaxation has the optimum x=9/5 and y=14/5
    assert [("x", '"9/5"'), ("y", '"14/5"')] in solve([("base", [])])
    # declaring the variables integer requires branching
    step = solve([("int", [])])
    assert all("/" not in val for model in step for _, val in model)
    assert [("x", '"2"'), ("y", '"2"')] in step
    # a further bound changes the optimum
    step = solve([("more", [])])
    assert all("/" not in val for model in step for _, val in model)
    assert [("x", '"1"'), ("y", '"2"')] in step

    gc.collect()


def test_integer_config():
    """
    Test the configuration of integer options via the control object.
    """
    lib = Library()
    thy = Theory(lib, create_theory())
    ctl = Control(lib)
    thy.register(ctl)
    ctl.config.lpx.branch_polarity = "up"
    assert ctl.config.lpx.branch_polarity.value == "up"
    ctl.config.lpx.gcd_test = "no"
    assert ctl.config.lpx.gcd_test.value == "no"

    gc.collect()


def test_unprepared():
    """
    Test that using the theory before preparing it gives errors.
    """
    lib = Library()
    thy = Theory(lib, create_theory())
    ctl = Control(lib)
    thy.register(ctl)
    thy.rewrite_string(lib, ctl, "&sum { x } <= 1.")
    ctl.ground()

    with pytest.raises(RuntimeError):
        ctl.solve(on_model=thy.on_model)
    with pytest.raises(RuntimeError):
        ctl.solve(on_stats=thy.on_stats)
    with pytest.raises(RuntimeError):
        thy.value(0, Function(lib, "x"))
    with pytest.raises(RuntimeError):
        list(thy.assignment(0))

    gc.collect()


def test_failed_call():
    """
    Test that there are no values after a call that failed.
    """
    lib = Library()
    thy = Theory(lib, create_theory())
    ctl = Control(lib)
    thy.register(ctl)
    prg = """\
    &sum { x } = 1.
    #program step.
    &sum { y } < 1.
    """
    thy.rewrite_string(lib, ctl, prg)
    ctl.ground()
    thy.prepare(ctl)
    ctl.solve(on_model=thy.on_model)
    assert [(str(sym), str(val)) for sym, val in thy.assignment(0)] == [("x", '"1"')]

    ctl.ground([("step", [])])
    thy.prepare(ctl)
    for _ in range(2):
        with pytest.raises(ValueError, match="strict inequalities not enabled"):
            ctl.solve(on_model=thy.on_model)
        assert not list(thy.assignment(0))
        assert thy.value(0, Function(lib, "y")) is None

    gc.collect()


def test_missing_thread():
    """
    Test that there are no values for threads that do not exist.
    """
    lib = Library()
    thy = Theory(lib, create_theory())
    ctl = Control(lib)
    thy.register(ctl)
    thy.rewrite_string(lib, ctl, "&sum { x } <= 1.")
    ctl.ground()
    thy.prepare(ctl)
    ctl.solve(on_model=thy.on_model)
    assert thy.value(0, Function(lib, "x")) is not None
    assert thy.value(1, Function(lib, "x")) is None

    gc.collect()


def test_objective_step():
    """
    Test that the step `e` is rejected without strict mode.
    """
    lib = Library()
    thy = Theory(lib, create_theory())
    ctl = Control(lib)
    thy.register(ctl)
    ctl.config.lpx.objective = "global,e"
    with pytest.raises(ValueError):
        thy.prepare(ctl)
    ctl.config.lpx.strict = "yes"
    thy.prepare(ctl)

    gc.collect()


@pytest.mark.parametrize("objective", ["local", "global", "global,1"])
def test_objective_multishot(objective: str):
    """
    Test that there is an objective if constants added in later steps cancel.
    """
    lib = Library()
    thy = Theory(lib, create_theory())
    ctl = Control(lib, ["0"])
    thy.register(ctl)
    ctl.config.lpx.objective = objective
    prg = """\
    &minimize { 1 }.
    #program step1.
    &maximize { 1 }.
    #program step2.
    &maximize { 2 }.
    """
    thy.rewrite_string(lib, ctl, prg)
    objectives = []

    def on_model(model):
        thy.on_model(model)
        objectives.extend(str(sym) for sym in model.symbols(theory=True))

    for part in ("base", "step1", "step2"):
        ctl.ground([(part, [])])
        thy.prepare(ctl)
        ctl.solve(on_model=on_model)
    assert objectives == [f'__lpx_objective("{val}","bounded")' for val in (-1, 0, 2)]

    gc.collect()


@pytest.mark.parametrize("threads", [1, 2, 4])
def test_facts_multishot(threads: int):
    """
    Test that all threads know facts found in previous calls.
    """
    prg = """\
    &dom { 6; 0 .. 1 } = x.
    &dom { -10 .. -8 } = y.
    { a; b }.
    &sum { 2 : not b; x : not b } = 2.
    """
    for seed in range(40):
        lib = Library()
        thy = Theory(lib, create_theory())
        ctl = Control(lib, ["0", "-t", str(threads), f"--seed={seed}"])
        thy.register(ctl)
        ctl.config.lpx.rewrite_constraints = "yes"
        ctl.config.lpx.integer_variables = "yes"
        ctl.config.lpx.enumerate_integers = "yes"
        thy.rewrite_string(lib, ctl, prg)
        ctl.ground()
        thy.prepare(ctl)
        for _ in range(3):
            models = []

            def on_model(model):
                thy.on_model(model)
                models.append(sorted(str(sym) for sym in model.symbols(shown=True)))

            ctl.solve(on_model=on_model)
            assert len(models) == 6
            assert all('__lpx(x,"0")' in model for model in models)

    gc.collect()
