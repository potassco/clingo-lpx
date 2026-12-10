---
icon: material/console
---

# Command Line

The `clingo-lpx` command reads programs from the given files, or from standard
input if no files are given:

```console
clingo-lpx [number] [options] [files]
```

The optional number gives the number of models to compute, where `0` asks for
all models. *clingo-lpx* accepts all options of *clingo*. Run
`clingo-lpx --help` for the basic options and `clingo-lpx --help=3` for all of
them. The options specific to *clingo-lpx* are listed in section
`Clingo.LPX Options`.

## Language Options

| Option                    | Description                                                                 |
| :------------------------ | :-------------------------------------------------------------------------- |
| `--[no-]strict`           | Enable strict constraints using `<` and `>`, see [strict constraints][s].   |
| `--[no-]rewrite-constraints` | Enable constraints in rule bodies, the relation `!=`, and domains with gaps, see [here][r]. |

## Optimization Options

| Option                              | Description                                                                 | Default |
| :---------------------------------- | :-------------------------------------------------------------------------- | :------ |
| `--objective={local,global}[,step]` | Optimize each stable model separately or across stable models, see [optimization][o]. | `local` |

## Simplex Options

| Option                                   | Description                                                                | Default    |
| :--------------------------------------- | :------------------------------------------------------------------------- | :--------- |
| `--propagate-bounds={none,changed,full}` | Propagate bounds of constraints with changed variables, of all, or none.   | `changed`  |
| `--[no-]propagate-conflicts`             | Add binary clauses for conflicting bounds.                                 | disabled   |
| `--select={none,match,conflict}`         | Sign heuristic for bound literals.                                         | `none`     |
| `--store={no,partial,total}`             | Keep satisfying assignments when backtracking.                             | `no`       |
| `--pivot-basic={bland,violation}`        | Select the conflicting basic variable.                                     | `bland`    |
| `--pivot-non-basic={bland,sparse}`       | Select the non-basic variable.                                             | `sparse`   |
| `--pivot-entering={bland,dantzig}`       | Select the entering variable when optimizing.                              | `dantzig`  |
| `--bland-threshold=<n>`                  | Use Bland's rule after `max(n,rows)` stalled pivots.                       | `128`      |

See [solving](solving.md) for explanations.

## Integer Options

| Option                                       | Description                                                      | Default   |
| :------------------------------------------- | :--------------------------------------------------------------- | :-------- |
| `--[no-]integer-variables`                   | Treat all variables as integer variables.                        | disabled  |
| `--[no-]enumerate-integers`                  | Enumerate all values of integer variables, see [here][e].        | disabled  |
| `--branch-polarity={nearest,farthest,up,down}` | Select the side of a branch to try first.                      | `nearest` |
| `--branch-phase={saved,value}`               | Select the sign when deciding branch literals.                   | `value`   |
| `--[no-]order-branches`                      | Link branches and bounds like an order encoding.                 | enabled   |
| `--[no-]gcd-test`                            | Check integer rows for divisibility before branching.            | enabled   |
| `--cut-period=<n>`                           | Cut instead of branching every `n`-th time (`0` disables cuts).  | `0`       |
| `--cut-limit=<n>`                            | Keep at most `n` cuts per thread.                                | `64`      |
| `--[no-]fix-reduced-costs`                   | Tighten integer bounds via reduced costs.                        | disabled  |

See [integer variables][i] for explanations.

## Output

Each stable model is printed together with an assignment of the variables and,
if there is an objective function, its value:

```console
Answer: 2
express
Assignment:
truck=6 van=4
Objective: -26 [bounded]
```

Values are printed as integers, fractions like `3/2`, or, in strict mode,
expressions like `1+e` involving the symbolic epsilon `e`.

Internally, models are extended with atoms `__lpx(Var,"Value")` and
`__lpx_objective("Value","bounded")`, which are printed using *clasp*'s output
templates `--out-assign=__lpx/2` and
`--out-cost=Objective:,__lpx_objective/2:%0 [%1]`. These options can be
changed to customize the output:

```console
$ clingo-lpx --out-assign='Values:,__lpx/2:%0 = %1' examples/ship/ship.lp
Answer: 1

Values:
truck = 2 van = 8
Objective: -22 [bounded]
```

With `--outf=2`, the models are printed in JSON format and contain the atoms
`__lpx/2` and `__lpx_objective/2` directly.

[s]: language.md#strict-constraints
[r]: language.md#constraints-in-rule-bodies
[o]: optimization.md
[i]: integers.md
[e]: integers.md#enumerating-integer-solutions
