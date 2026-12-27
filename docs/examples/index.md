---
icon: material/lightbulb-on
---

# Examples

The [examples folder](https://github.com/potassco/clingo-lpx/tree/master-20/examples)
of the repository contains the following problems:

| Example                                 | Problem                                  | Features                                     |
| :-------------------------------------- | :--------------------------------------- | :------------------------------------------- |
| [Shipping](ship.md)                     | Ship goods with trucks and vans          | Linear constraints, conditions, optimization |
| [Integer Program](integer.md)           | A tiny integer program                   | `&int`, local vs. global optimization        |
| [Knapsack](knapsack.md)                 | Pack copies of items into a knapsack     | Integer variables combined with choice rules |
| [Facility Location](facility.md)        | Open factories and send trucks to shops  | Boolean, integer, and continuous variables   |
| [Open Shop Scheduling](open-shop.md)    | Schedule operations on machines          | Several encodings including difference logic |

The calls on the example pages assume that `clingo-lpx` is in the path and are
run from within the respective folder. All of the problems can also be solved in
the [demo](../demo.md). For example:

```console
cd examples/knapsack
clingo-lpx --objective=global,1 encoding.lp small.lp 0
```
