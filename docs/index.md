---
hide:
  - navigation
  - toc
---

# clingo-lpx

*clingo-lpx* extends [clingo](https://potassco.org/clingo/) with linear
constraints over the rationals and the integers. Constraints are written as
theory atoms like `&sum { 3*truck; 2*van } <= 30` and solved exactly with a
simplex algorithm integrated into the search of *clingo*. Boolean structure,
like which constraints apply, stays in the hands of answer set programming,
while the simplex algorithm takes care of the arithmetic. Strict constraints,
integer variables, and linear objective functions are supported as well.

```clingo
{ express }.
&sum { truck; van } >= 10.
&sum { truck } >= 6 :- express.
&sum { van } <= 4 :- express.
&minimize { 3*truck; 2*van }.
```

<div class="grid cards" markdown>

-   :material-play-circle: **[Demo](demo.md)**

    Try *clingo-lpx* in your browser without installing anything.

-   :material-wrench: **[Installation](use/installation.md)**

    Install *clingo-lpx* and its Python package.

-   :material-rocket-launch: **[Quick Start](use/quick-start.md)**

    Solve your first program with linear constraints.

-   :material-book-open-variant: **[Reference](reference/index.md)**

    The input language, integer variables, optimization, and how the solver
    works.

-   :material-lightbulb-on: **[Examples](examples/index.md)**

    Shipping, knapsack, facility location, and scheduling problems.

</div>

!!! note "Development version"
    This documentation describes the development version of *clingo-lpx*
    based on *clingo* 6, which is developed on the
    [`master-20`](https://github.com/potassco/clingo-lpx/tree/master-20)
    branch.

!!! info
    *clingo-lpx* is part of the [Potassco](https://potassco.org) suite.
