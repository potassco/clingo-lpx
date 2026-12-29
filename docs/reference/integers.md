---
icon: material/numeric
---

# Integer Variables

The `&int` directive declares variables that may only take integer values:

```clingo
&int { x; y }.
&sum { -x; y } <= 1.
&sum { 3*x; 2*y } <= 12.
&sum { 2*x; 3*y } <= 12.
&sum { x } >= 0.
&sum { y } >= 0.
&maximize { y }.
```

Without the directive, the optimum is `x=9/5` and `y=14/5`. With it, the
optimum is `y=2`:

```console
$ clingo-lpx --objective=global,1 examples/integer/integer.lp 0
Answer: 1

Assignment:
x=3 y=1
Objective: 1 [bounded]
Answer: 2

Assignment:
x=2 y=2
Objective: 2 [bounded]
SATISFIABLE
```

The directive is unconditional; it may not have a body. Its elements have the
same syntax as the elements of `&sum` constraints, but only their variables
matter. In particular, elements with conditions like `x : p` declare `x` to be
integer whether or not `p` holds:

```clingo
&int { copies(I) : item(I,_,_) }.
```

With option `--integer-variables`, all variables of the program are integer
without listing them in `&int` directives, as in
[*clingcon*](https://github.com/potassco/clingcon).

!!! warning "Bounded variables"
    Integer variables should be bounded. Otherwise, branching might not
    terminate.

## Rounding and Scaling

Constraints whose variables are all integer are normalized before solving.
Their coefficients are scaled to coprime integers, and their bounds are
rounded. Some consequences:

- `&sum { 2*x; 2*y } = 3` is false without search because `x + y = 3/2` has
  no integer solution.
- `&sum { x/2 } >= "0.7"` becomes `x >= 2`.
- Such constraints may use the relations `<` and `>` without option
  `--strict`. For example, `&sum { x } > 1` becomes `x >= 2`.

## Branching

The simplex algorithm solves the *relaxation* of the problem, that is, it
ignores that integer variables must have integer values. When it finds an
assignment where an integer variable `x` has a fractional value `v`, the
solver branches. It introduces a new literal `l` with

- `l → x <= floor(v)` and
- `¬l → x >= floor(v)+1`

and lets the search of *clingo* decide `l`. Since the literal is a regular
solver literal, conflicts involving branches are analyzed and learned like
any other conflict. In the example above, the relaxation has `x=9/5`, so the
solver branches on `x <= 1` versus `x >= 2`.

Several options influence branching:

`--branch-polarity={nearest,farthest,up,down}`
:   The side of a new branch that is tried first. By default, the side closer
    to `v` is tried first, that is, `x <= floor(v)` if the fractional part of
    `v` is at most one half.

`--branch-phase={saved,value}`
:   When the search decides a branch literal again later, for example, after
    a restart, the value of the variable might already satisfy one side. By
    default (`value`), this side is selected; otherwise, the side nearer to
    the value. With `saved`, the sign chosen by the solver is kept.

`--[no-]order-branches`
:   Like in an order encoding, the literals of branches on the same variable
    are connected by clauses such as `x <= 1 → x <= 2`. This also includes the
    literals of bounds in the program, such as `p` in
    `&sum { x } <= 1 :- p.` Enabled by default.

## GCD Test

Before branching, the solver checks whether the rows of the tableau over
integer variables admit integer solutions given the variables that are fixed
by their bounds. For example, consider the following program:

```clingo
&int { x; y; z }.
&sum { x; 2*y; 2*z } = 6.
&sum { y } >= 0. &sum { y } <= 9.
&sum { z } >= 0. &sum { z } <= 9.
{ odd }.
&sum { x } = 1 :- odd.
&sum { x } = 2 :- not odd.
```

If `odd` is true, `2*y + 2*z = 5` has no integer solution because `2` does not
divide `5`. The test detects this immediately and produces a conflict, which
is counted as `GCD conflicts` in the statistics. With `--no-gcd-test`, the
solver has to branch six times to find out.

## Gomory Cuts

With option `--cut-period=n`, every `n`-th time the solver finds a fractional
value, it tries to derive a *Gomory mixed integer cut* instead of branching.
A cut is a linear constraint that every integer solution satisfies but the
current assignment violates.

Cuts are derived from the simplex tableau. Let us look at the example from the
beginning. At the optimum of the relaxation, the constraints
`-x + y <= 1` and `2*x + 3*y <= 12` are tight. Writing `s = -x + y` and
`t = 2*x + 3*y` for their slack variables, the tableau row of `y` is

```
y = 2/5*s + 1/5*t
```

where `s` and `t` are at their upper bounds `1` and `12`, giving
`y = 14/5`. The slacks are integer because the constraints only involve
integer variables with integer coefficients. Measuring the distance to the
bounds with `s' = 1 - s` and `t' = 12 - t`, the row becomes

```
y + 2/5*s' + 1/5*t' = 14/5
```

The fractional part of the right-hand side is `f = 4/5`. For an integer
variable with coefficient `a`, the Gomory cut takes the fractional part `g` of
`a` and uses the coefficient `g/f` if `g <= f` and `(1-g)/(1-f)` otherwise.
This gives the cut

```
1/2*s' + 1/4*t' >= 1
```

The current assignment with `s' = t' = 0` violates it. Substituting back
the definitions of `s'` and `t'`, the cut simplifies to `y <= 2`, exactly the
bound needed to find the integer optimum. Indeed, with cuts enabled, the
optimum is found without branching at all:

```console
$ clingo-lpx --objective=global,1 --cut-period=1 --stats examples/integer/integer.lp 0
...
Answer: 1

Assignment:
x=2 y=2
Objective: 2 [bounded]
...
Simplex
  Pivots     : 5
  ...
  Branches   : 0
  Cuts       : 2
```

Without cuts, the solver needs four branches and first reports the suboptimal
model with `y=1`.

### Keeping Cuts Small

With exact arithmetic, the coefficients of cuts can grow quickly. Hence, cuts
are weakened before they are added:

- Coefficients with large denominators are rounded up, which keeps the cut
  valid because all variables involved are measured from their bounds.
- Terms of variables that are bounded on both sides are dropped and accounted
  for by their maximum contribution, as long as the right-hand side stays
  large enough to cut off the current assignment.
- Cuts whose coefficients do not fit into machine words are discarded.

### Managing Cuts

A cut is only valid with respect to the bounds it was derived from. Sometimes
these bounds already conflict with the cut or imply a new bound on a single
integer variable. Then, the solver just adds a clause that is conflicting or
unit-resulting. Otherwise, the cut is added as a new row of the tableau
together with a literal that is equivalent to the conjunction of these
bounds. When the search backtracks over the bounds, the cut becomes
inactive. At most `--cut-limit` cuts (64 by default) are kept per solver
thread; newer cuts replace inactive ones. Cuts are not shared between
threads.

## Reduced Cost Fixing

With `--objective=global`, option `--fix-reduced-costs` tightens the bounds
of integer variables using reduced costs and the best objective value found so
far. At the optimum of the relaxation, each non-basic variable `x` is at one
of its bounds and has a reduced cost `c`, the coefficient of `x` in the
tableau row of the objective. Moving `x` away from its bound by `d` costs
`|c|*d` objective units. If the relaxation optimum exceeds the value required
for the next model by `gap`, then `x` can move by at most `gap/|c|`, which
gives a new bound for `x` that is rounded for integer variables. The option is
disabled by default.

## Enumerating Integer Solutions

Branching only ensures that integer variables have integer values. Different
integer assignments for the same stable model are not enumerated. The
following program has one stable model, for which only one of the three
solutions is printed:

```clingo
&sum { x; y } = 10.
&dom { 4..6 } = x.
&dom { 4..6 } = y.
&int { x; y }.
```

With option `--enumerate-integers`, the solver keeps branching on integer
variables until their bounds fix their values. Each branch first tries the
side containing the current value, which keeps the solution found so far.
Since the branch literals are then determined by the values, each integer
solution is printed exactly once:

```console
$ clingo-lpx --enumerate-integers sum.lp 0
Answer: 1

Assignment:
x=6 y=4
Answer: 2

Assignment:
x=5 y=5
Answer: 3

Assignment:
x=4 y=6
SATISFIABLE
```

Rational variables are not enumerated. With `--objective=global`, all optimal
integer solutions are enumerated once the optimum has been found. Option
`--project` collapses the solutions again to the stable models.

## Remarks

- With `--objective=local`, the reported assignment is integral and optimal
  for the branch the solver ended up in, that is, among the assignments
  respecting the bounds introduced by branching, but not necessarily for the
  stable model. In the example above, local optimization reports `x=3` and
  `y=1`. Hence, local optimization is mainly useful for linear programs
  without integer variables. Use `--objective=global` (with a step of `1` for
  integer objectives) to obtain the optimum. See
  [optimization](optimization.md) for details.
- The literals introduced for branching and cuts are not part of the output.
  Hence, the same stable model and assignment can be printed multiple times
  when enumerating models. Option `--project` avoids this, and so does option
  `--enumerate-integers` if all variables are integer.
- The statistics printed with `--stats` contain the number of branches, cuts,
  GCD conflicts, and fixed bounds in section `Simplex`.
