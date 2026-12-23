---
icon: material/language-python
---

# Python API

The Python package `clingo-lpx` provides the module `clingolpx` and the
command `pyclingo-lpx`.

## The `pyclingo-lpx` Command

The command works like `clingo-lpx` but runs in the Python interpreter it has
been installed for. Hence, it always supports
[Python scripts](language.md#python-scripts).

## Using the Theory from Python

To use the solver from Python, create a theory object from
`clingolpx.create_theory()` and register it with a control object:

```python
from clingo.control import Control
from clingo.core import Library
from clingo.theory import Theory
from clingolpx import create_theory

lib = Library()
theory = Theory(lib, create_theory())
ctl = Control(lib, ["0"])
theory.register(ctl)
ctl.config.lpx.objective = "global"  # same as --objective=global
theory.rewrite_files(lib, ctl, ["examples/ship/ship.lp"])
ctl.ground()
theory.prepare(ctl)


def on_model(model):
    theory.on_model(model)
    values = {str(sym): val.string for sym, val in theory.assignment(model.thread_id)}
    print(model, values)


ctl.solve(on_model=on_model)
```

The program prints the optimal model:

```console
__lpx(truck,"2"), __lpx(van,"8"), __lpx_objective("-22","bounded") {'truck': '2', 'van': '8'}
```

The steps are:

1. Register the theory with the control object.
2. Add the program. The theory has to rewrite the theory atoms, which
   `theory.rewrite_files(lib, ctl, files)` and
   `theory.rewrite_string(lib, ctl, program)` take care of.
3. Ground the program.
4. Prepare the theory with `theory.prepare(ctl)`, which collects the
   constraints from the ground program.
5. Solve.

Steps 3 to 5 can be replaced by `ctl.main(theory)`, which also supports `main`
functions in scripts and `#include <incmode>`. In this case, the theory is
prepared and receives models and statistics automatically. Since `ctl.main` does
not accept callbacks, only a `main` function in a script or an application can
inspect the models.

The `on_model` callback has to call `theory.on_model(model)` before the
assignment can be queried with `theory.assignment(thread_id)`. Values are
strings like `"3/2"` or `"1+e"`.

`theory.on_model` also extends the model with atoms `__lpx(Var,"Value")` for
the assignment and `__lpx_objective("Value","bounded")` (or `"unbounded"`) for
the objective value, which can be inspected like any other atom of the model.

## Configuration

The [options](cli.md) of *clingo-lpx* are available in the `lpx` group of the
configuration with dashes replaced by underscores. Flags take values `"yes"`
and `"no"`:

```python
ctl.config.lpx.strict = "yes"
ctl.config.lpx.propagate_bounds = "full"
ctl.config.lpx.cut_period = "4"
```

## Multi-shot Solving

The theory supports multi-shot solving. After grounding new program parts,
call `theory.prepare(ctl)` again before solving. Constraints and `&int`
directives of later steps are added to the ones of earlier steps.

## C API

The Python package is a thin wrapper around the C API declared in
[`clingo-lpx.h`](https://github.com/potassco/clingo-lpx/blob/master-20/lib/c-api/include/clingo-lpx.h),
which can be used to integrate the theory into other applications based on
*clingo*.
