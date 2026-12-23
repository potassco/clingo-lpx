---
icon: material/code-braces
---

# Input Language

*clingo-lpx* accepts all *clingo* programs and adds theory atoms for linear
constraints, integer variables, and objective functions. This page describes
the constraints; [integer variables](integers.md) and
[objective functions](optimization.md) have pages of their own.

## Linear Constraints

Linear constraints have the form

```clingo
&sum { e1; ...; en } rel rhs :- body.
```

where `rel` is one of `<=`, `>=`, or `=`. Each element `ei` is a linear term
optionally followed by a condition, and the right-hand side `rhs` is a linear
term, too. The rule means that the constraint has to hold whenever the body
holds. If the body does not hold, nothing is required, in particular, not the
negation of the constraint.

```clingo
p(1..3).
{ q(X) : p(X) }.
&sum { X*v(X) : p(X), q(X) } = 6.
&sum { v(X) } >= 0 :- p(X).
&sum { v(X) } <= 1 :- p(X).
```

Here, the choice rule selects a subset of `q(1)`, `q(2)`, and `q(3)`, and the
first constraint sums up `X*v(X)` for the selected elements only. The
remaining rules bound each variable `v(X)` by `0` and `1`. A stable model
exists for each subset whose sum `1*v(1) + 2*v(2) + 3*v(3)` can reach `6`,
which only holds if all three atoms are chosen.

!!! note "Theory atoms in rule bodies"
    By default, theory atoms may only occur in rule heads. With option
    `--rewrite-constraints`, they may also occur in rule bodies (see
    [below](#constraints-in-rule-bodies)).

### Variables

Variables are ground terms like `x`, `truck`, or `start(task(1))`. They live
in a namespace of their own, so a variable `x` and an atom `x` are unrelated.
Variables have no bounds by default; they can take any rational value unless
constraints restrict them.

### Terms

Coefficients are integers or quoted decimals like `"0.75"` or `"-1.5"`.
Terms can be built with `+`, `-`, `*`, and `/`, but multiplication and
division need a constant on one side, as in `3*x`, `x*"0.5"`, or `x/2`.
Terms of the same variable are combined, so `&sum { x; 2*x; -y } <= 1` is the
same as `&sum { 3*x; -y } <= 1`. Variables on the right-hand side are moved to
the left-hand side:

```clingo
&sum { x } <= y + 3.
```

stands for `x - y <= 3`.

### Conditions

An element `t : c1, ..., cm` only contributes the term `t` if the condition
holds. Conditions follow the usual rules of conditional literals in
*clingo*; they are typically used to range over the elements of a domain:

```clingo
&sum { A*copies(I) : requires(I,R,A) } <= C :- capacity(R,C).
```

Unlike elements of aggregates, which form a set, each element of a theory
atom and each of its ground instances contributes to the sum, even if the
terms coincide. For example, given facts `p(1)` and `p(2)`, the constraint
`&sum { x : p(X) } = 2` stands for `x + x = 2`, and so does `&sum { x; x } = 2`.
Pools in conditions are shorthands for several elements, each of which
counts. For example, `&sum { x : p(1;1) } = 2` stands for `x + x = 2`, too.
The same holds for the elements of objective functions. Furthermore,
identical `&minimize` and `&maximize` directives are summed up, and so are the
instances of a directive in a program part grounded with different
parameters.

## Shortcuts

The `&dom` constraint restricts a variable to an interval:

```clingo
&dom { 1..2 } = x.
```

stands for `x >= 1` and `x <= 2`. The domain may also consist of several
intervals and single values. For example,

```clingo
&dom { 2..3; 5; 7..9 } = x.
```

restricts `x` to the values between `2` and `3`, the value `5`, and the values
between `7` and `9`. Overlapping intervals are merged. If gaps remain, as in
this example, option `--rewrite-constraints` is needed (see
[below](#constraints-in-rule-bodies)). The `&diff` constraint

```clingo
&diff { a - b } <= 5.
```

stands for `&sum { a - b } <= 5` and exists for compatibility with
[*clingo-dl*](https://github.com/potassco/clingo-dl). Programs written for
*clingo-dl* can often be solved by *clingo-lpx* without changes, as in the
[open shop example](../examples/open-shop.md).

## Strict Constraints

With option `--strict`, the relations `<` and `>` are available. Values may
then contain a symbolic epsilon `e`, which stands for an arbitrarily small
positive number:

```clingo
&sum { x } > 1.
&sum { x } < 2.
```

```console
$ clingo-lpx --strict strict.lp
Answer: 1

Assignment:
x=1+e
SATISFIABLE
```

Without option `--strict`, the program is rejected:

```console
$ clingo-lpx strict.lp
*** ERROR: (clingo-lpx): strict inequalities not enabled (try option --strict)
```

Internally, values are pairs of rationals `c + k*e`, which makes the
arithmetic more expensive. Hence, *clingo-lpx* warns if option `--strict` is
given but not needed for the program:

```console
warning: option --strict is not needed for the current program
```

Constraints over integer variables only do not need option `--strict`
because strict bounds can be rounded (see [integer
variables](integers.md#rounding-and-scaling)).

## Constraints in Rule Bodies

With option `--rewrite-constraints`, `&sum` and `&diff` constraints may also
occur in rule bodies and use the relation `!=`, and `&dom` constraints may have
gaps. These are rewritten into the constraints supported by the solver:

- A constraint in a rule body holds if and only if its atom is true. For
  `a :- &sum { x } >= 1.`, the solver adds `x >= 1` if the atom is true and
  `x < 1` if it is false.
- A disequality `&sum { x } != 1` is split into `x < 1` and `x > 1` using two
  new literals, of which exactly one is true if the atom is true. The
  negation of an equality in a body is a disequality.
- A domain with gaps like `&dom { 2..3; 7..9 } = x` adds `x >= 2` and
  `x <= 9`. Each gap is excluded using two new literals, of which exactly one
  is true if the atom is true. Here, they stand for `x <= 3` and `x >= 7`.
  Like in an order encoding, the literals of neighboring gaps are connected
  by implications.

Atoms in rule heads and bodies are distinct. For example,

```clingo
&sum { x } >= 5 :- &sum { x } >= 5.
```

has two stable models, one where the constraint holds and one where it does
not.

The rewriting introduces the strict relations `<` and `>`. Over rational
variables, they need option `--strict`. Constraints over integer variables
only are rounded and work without option `--strict`. For example,
`&sum { x/2; y/3 } != 1` becomes `3*x + 2*y <= 5` or `3*x + 2*y >= 7` if `x`
and `y` are integer.

The literals introduced by the rewriting are not part of the output. Hence,
the same stable model can be printed multiple times:

```clingo
&int { x }.
&sum { x } >= 0.
&sum { x } <= 2.
a :- &sum { x } != 1.
```

```console
$ clingo-lpx --rewrite-constraints neq.lp 0
Answer: 1

Assignment:
x=1
Answer: 2
a
Assignment:
x=2
Answer: 3
a
Assignment:
x=0
SATISFIABLE
```

The stable model containing `a` is printed twice, once for `x < 1` and once
for `x > 1`. Option `--project` prints each stable model only once.

## Python Scripts

Functions defined in Python scripts can be called during grounding. Because
theory atoms cannot contain external functions, the call has to be in the body
of the rule:

```clingo
#script (python)
from clingo.symbol import Number


def capacity(lib, n):
    return Number(lib, 2 * n.number)
#end.

&sum { x } <= N :- N = @capacity(5).
&maximize { x }.
```

```console
$ clingo-lpx script.lp
Answer: 1

Assignment:
x=10
Objective: 10 [bounded]
SATISFIABLE
```

Scripts require a *clingo* library with Python support. Whether it is
available can be checked with `clingo-lpx --version`, which then also shows a
Python version.

Scripts can define a `main` function to control grounding and solving, for
example, to solve multiple times:

```clingo
#script (python)
def main(lib, ctl):
    ctl.ground()
    ctl.solve()
    ctl.ground([("step", [])])
    ctl.solve()
#end.

&sum { x } <= 10.
&maximize { x }.

#program step.
&sum { x } <= 5.
```

The assignment is available in the models passed to an `on_model` callback in
form of atoms `__lpx(Var,"Value")` and `__lpx_objective("Value","bounded")`.

!!! warning
    Do not add linear constraints in a script, for example, using
    `ctl.parse_string`. Such constraints are not rewritten and can silently
    have a different meaning because equal elements are counted only once. Use
    program parts as in the example above instead.

## Incremental Solving

The incremental mode of *clingo* is supported, too. The following program
determines the number of steps needed to reach the value `5`:

```clingo
#include <incmode>.

#program base.
&sum { x(0) } = 0.

#program step(t).
&sum { x(t); -x(t-1) } <= 2.

#program check(t).
&sum { x(t) } = 5 :- query(t).
```
