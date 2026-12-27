---
icon: material/rocket-launch
---

# Quick Start

A *clingo-lpx* program is an answer set program with additional linear
constraints. The answer set program decides which constraints apply, and the
simplex algorithm checks whether the applying constraints have a solution. To
follow along without installing anything, use the [demo](../demo.md).

## A First Example

At least 10 units have to be shipped. There are 6 trucks and 8 vans, using a
truck costs 3, and using a van costs 2. An optional express delivery requires
all 6 trucks but allows for at most 4 vans. How should the goods be shipped?

Whether to use the express delivery is a Boolean decision, which is expressed
by a choice rule:

```clingo
{ express }.
```

The numbers of trucks and vans are variables `truck` and `van`. Linear
constraints are written as theory atoms starting with `&sum`. Their elements
are separated by semicolons and summed up:

```clingo
&sum { truck; van } >= 10.
&sum { truck } >= 0.
&sum { van } >= 0.
&sum { truck } <= 6.
&sum { van } <= 8.
```

Like any other atom in the head of a rule, a constraint can be made
conditional. The following constraints only have to hold if `express` is
true:

```clingo
&sum { truck } >= 6 :- express.
&sum { van } <= 4 :- express.
```

Finally, the cost of the shipment is minimized:

```clingo
&minimize { 3*truck; 2*van }.
```

The complete program is available as
[`examples/ship/ship.lp`](../examples/ship.md). Passing `0` asks for all
stable models:

```console
$ clingo-lpx examples/ship/ship.lp 0
clingo-lpx version 1.4.0
Reading from examples/ship/ship.lp
Solving...
Answer: 1

Assignment:
truck=2 van=8
Objective: -22 [bounded]
Answer: 2
express
Assignment:
truck=6 van=4
Objective: -26 [bounded]
SATISFIABLE
```

Each stable model is printed together with an assignment to the variables
that satisfies all constraints that apply. By default, the objective is
optimized for each stable model separately. Hence, the first model without
express delivery ships 2 trucks and 8 vans at a cost of 22, and the second
model with express delivery ships 6 trucks and 4 vans at a cost of 26. The
objective is always maximized internally, which is why `&minimize` reports
negated values.

## Finding the Best Model

To find the stable model with the best objective value, optimization has to
range over all stable models. With option `--objective=global`, each new
model has to be at least as good as the previous one:

```console
$ clingo-lpx --objective=global examples/ship/ship.lp 0
Answer: 1

Assignment:
truck=2 van=8
Objective: -22 [bounded]
SATISFIABLE
```

The express delivery cannot improve on 22 and is no longer reported.

## Integer Variables

The solution above happens to be integral, but nothing forces it to be.
Variables declared in an `&int` directive only take integer values:

```clingo
&int { truck; van }.
```

The [integer variables](../reference/integers.md) page explains how they are
handled, and the [examples](../examples/index.md) show larger problems that
combine Boolean, integer, and continuous variables.

## Next Steps

- The [input language](../reference/language.md) describes all constraints
  and directives.
- The [command line](../reference/cli.md) page lists the options of
  `clingo-lpx`.
- The [Python API](../reference/api.md) page shows how to use the solver from
  Python.
