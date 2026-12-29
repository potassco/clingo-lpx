---
icon: material/chart-line
---

# Optimization

An objective function is given by a `&maximize` or `&minimize` directive,
whose elements have the same syntax as the elements of `&sum` constraints:

```clingo
&maximize { 2*x; -2*y }.
&minimize { V*copies(I) : item(I,V,_) }.
```

There can be several directives, whose elements are summed up. This includes
identical directives and the instances of a directive in a program part
grounded with different parameters. Like the `&int` directive, objective
directives are unconditional, but their elements may have conditions. Constants
are allowed, too, and simply shift the objective value.

Internally, the objective is always maximized, and `&minimize` simply negates
the coefficients. Hence, the reported objective value of a `&minimize`
directive is negated. The value is followed by `[bounded]` or `[unbounded]`,
the latter indicating that the objective can be increased arbitrarily:

```clingo
{ a }.
&sum { x } >= 0.
&sum { x } <= 10 :- a.
&maximize { x }.
```

```console
$ clingo-lpx unbounded.lp 0
Answer: 1

Assignment:
x=0
Objective: 0 [unbounded]
Answer: 2
a
Assignment:
x=10
Objective: 10 [bounded]
SATISFIABLE
```

## Local Optimization

By default (`--objective=local`), the objective is optimized for each stable
model separately. Once the search has found a stable model and the simplex
algorithm has found an assignment satisfying its constraints, the assignment
is improved by pivoting until it is optimal. This does not influence which
stable models are found. Local optimization answers questions like *what is
the cheapest way to ship the goods with and without express delivery?*

With integer variables, local optimization is weaker. The simplex algorithm
optimizes the relaxation, and the reported assignment is optimal among the
assignments respecting the bounds introduced by branching. A different branch
might lead to a better assignment for the same stable model. Hence, local
optimization is mainly useful for linear programs without integer variables.

## Global Optimization

With `--objective=global`, the objective is optimized across all stable
models. When a model is found, its objective value becomes a lower bound for
all models found later, that is, each new model has to be at least as good as
the previous one. When enumerating all models with `0`, the last model printed
is globally optimal.

```console
$ clingo-lpx --objective=global examples/ship/ship.lp 0
Answer: 1

Assignment:
truck=2 van=8
Objective: -22 [bounded]
SATISFIABLE
```

Since the bound is part of the problem that the simplex algorithm solves,
models that cannot reach it are pruned early. An unbounded model ends the
search because no model can be better.

### Steps

A step value requires each new model to improve by at least the step, as in
`--objective=global,1`. This is useful in two cases:

- If the objective only takes integer values, a step of `1` avoids
  enumerating models with the same objective value. With integer variables,
  this is the typical setting.
- If the objective can take arbitrary rational values, a step trades
  optimality for speed: the last model is within the step of the optimum.

In strict mode, the step `e` requires models to be strictly better without
restricting by how much (`--strict --objective=global,e`). This is used in the
[facility location example](../examples/facility.md), whose objective takes
fractional values.

## Optimization in Python

The objective value of a model is available in the Python API as atom
`__lpx_objective("Value","bounded")` of the model, see the
[Python API](api.md).
