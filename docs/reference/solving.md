---
icon: material/cog
---

# Solving

This page sketches how *clingo-lpx* integrates the simplex algorithm into the
search of *clingo* and which options influence it. The approach follows
*Integrating Simplex with DPLL(T)* by Bruno Dutertre and Leonardo de Moura.

## Bounds and the Tableau

Before solving, every linear constraint `a1*x1 + ... + an*xn rel k` is split
into an equation and a bound. The equation `s = a1*x1 + ... + an*xn` defines a
*slack variable* `s`, and the bound `s rel k` is associated with the literal
of the theory atom. Constraints over a single variable directly bound the
variable and need no slack variable. Constraints without variables are
decided before solving.

The equations form the *tableau*, which never changes its solutions during
search; only the bounds do. When *clingo* assigns a literal, the associated
bound becomes active. If the literal is false, nothing is required, unless
option `--rewrite-constraints` is used for atoms in rule bodies, in which case
the negated bound becomes active.

All computations use exact rational arithmetic. Hence, there are no rounding
errors, and the answers are exact. The solver uses
[FLINT](https://flintlib.org) for arithmetic, with fast paths for numbers
fitting into machine words, or alternatively the lighter but slower
[IMath](https://github.com/creachadair/imath) library.

## Checking Bounds

Whenever *clingo* reaches a fixpoint during propagation, the simplex algorithm
looks for an assignment of the variables that satisfies the equations and the
active bounds. It repeatedly picks a basic variable violating one of its
bounds and pivots it with a non-basic variable that can move it back. If no
such non-basic variable exists, the row of the basic variable proves that the
active bounds are inconsistent. The literals of the bounds involved form a
conflict clause, which *clingo* analyzes and learns like any other conflict.

Several options select the pivots:

`--pivot-basic={bland,violation}`
:   Fix the conflicting basic variable with the smallest index (`bland`,
    default) or the one with the largest bound violation first.

`--pivot-non-basic={bland,sparse}`
:   Pivot with the non-basic variable with the smallest index or the one whose
    column has the fewest non-zero elements (`sparse`, default).

`--pivot-entering={bland,dantzig}`
:   When optimizing, select the entering variable with the smallest index or
    the one with the largest coefficient (`dantzig`, default).

`--bland-threshold=<n>`
:   The rules other than Bland's rule can cycle. Hence, after `max(n, rows)`
    pivots without progress, the solver switches to Bland's rule, which
    guarantees termination (default 128).

When backtracking, the bounds of the undone literals become inactive again.
The assignment of the variables does not have to be restored because any
assignment satisfying the equations can be the starting point of the next
check. Option `--store={no,partial,total}` keeps satisfying assignments found
while backtracking, which can reduce the number of pivots, for example, when
enumerating models.

## Propagation

Besides checking consistency, the solver can derive the literals of bounds
implied by the active bounds. For example, given the bounds `x <= 2` and
`y <= 3`, the constraint `x + y <= 5` holds and its literal can be
propagated.

`--propagate-bounds={none,changed,full}`
:   Propagate the literals of constraints whose variables have changed bounds
    (`changed`, default), of all constraints, or none. Propagation often
    pays off by cutting the search space, in particular for problems with
    integer variables.

`--[no-]propagate-conflicts`
:   Before solving, add binary clauses for conflicting bounds on the same
    variable, such as `x >= 3` and `x <= 2`.

## Heuristics

`--select={none,match,conflict}`
:   When *clingo* decides a literal of a constraint, keep its sign (`none`,
    default), prefer the sign satisfied by the current assignment (`match`),
    or the one violated by it (`conflict`).

The options `--branch-polarity` and `--branch-phase` select the sign of
branching literals for integer variables, see
[integer variables](integers.md#branching).

## Integer Variables and Optimization

Integrality and objectives are only checked once *clingo* has found a total
assignment, that is, a candidate stable model:

1. If there is an objective function, the assignment is improved by pivoting
   until it is optimal or the objective is found to be unbounded.
2. If an integer variable has a fractional value, the solver adds a branching
   literal or a Gomory cut, which sends *clingo* back into the search.

See [integer variables](integers.md) and [optimization](optimization.md) for
details.

## Multi-threading

With option `--parallel-mode`, each solver thread maintains its own tableau,
assignment, branching literals, and cuts. Only the problem is shared.

## Statistics

With option `--stats`, the solver prints the statistics of the simplex
algorithm in section `Simplex`:

```console
Simplex
  Pivots     : 20836
  Bounds propagated: 45432
  Branches   : 15
  Cuts       : 177
  GCD conflicts: 0
  Fixed bounds: 0
```

`Pivots`
:   The number of pivots of the simplex algorithm.

`Bounds propagated`
:   The number of constraint literals derived by bound propagation.

`Branches`
:   The number of branching literals introduced for integer variables.

`Cuts`
:   The number of Gomory cuts added.

`GCD conflicts`
:   The number of conflicts found by the GCD test.

`Fixed bounds`
:   The number of bounds derived by reduced cost fixing.

## Literature

- *Integrating Simplex with DPLL(T)* by Bruno Dutertre and Leonardo de Moura.
- *SPASS-SATT: A CDCL(LA) Solver* by Martin Bromberger, Mathias Fleury, Simon
  Schwarz, and Christoph Weidenbach.
