--8<-- "examples/open-shop/README.md"

[:material-play-circle: Run in the demo](../demo.md?example=open-shop)

## Comparing the Encodings

The encodings share the ordering part. For each pair of operations of the
same task and for each pair of operations on the same machine, a choice rule
decides which one comes first, and atom `seq(A,B,Time)` states that operation
`A` with duration `Time` comes before `B`. The encodings differ in how they
turn this order into start times:

- The ASP encoding computes start times by rules over a discretized time
  line, which leads to a large ground program.
- The other encodings use one variable per operation. An order `seq(A,B,T)`
  becomes the constraint `A - B <= -T`, that is, `B` starts at least `T` time
  units after `A`. The ground program stays small whatever the durations are.

The difference constraints of `encoding-dl.lp` have exactly two variables with
coefficients `1` and `-1`, which is the fragment supported by
[*clingo-dl*](https://github.com/potassco/clingo-dl). *clingo-lpx* handles
them as general linear constraints. The LP encoding additionally declares a
variable `bound` for the makespan in program part `objective`, which is
minimized with a `&minimize` directive.

## `encoding-asp.lp`

```clingo
--8<-- "examples/open-shop/encoding-asp.lp"
```

## `encoding-dl.lp`

```clingo
--8<-- "examples/open-shop/encoding-dl.lp"
```

## `encoding-casp.lp`

```clingo
--8<-- "examples/open-shop/encoding-casp.lp"
```

## `encoding-lp.lp`

```clingo
--8<-- "examples/open-shop/encoding-lp.lp"
```

## `tai4_4_1.lp`

```clingo
--8<-- "examples/open-shop/tai4_4_1.lp"
```
