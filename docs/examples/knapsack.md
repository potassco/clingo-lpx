--8<-- "examples/knapsack/README.md"

[:material-play-circle: Run in the demo](../demo.md?example=knapsack)

## The Encoding

The choice rule decides which items to pack, and conflicting items exclude
each other:

```clingo
{ pack(I) } :- item(I,_,_).
:- conflict(I,J), pack(I), pack(J).
```

The number of copies of each item is an integer variable. Its bounds depend on
whether the item is packed. If it is, at least one and at most the available
number of copies are packed; otherwise, none:

```clingo
&int { copies(I) : item(I,_,_) }.
&sum { copies(I) } >= 1 :- pack(I).
&sum { copies(I) } <= S :- pack(I), item(I,_,S).
&sum { copies(I) } = 0 :- item(I,_,_), not pack(I).
```

A mixed integer programming model would need an additional binary variable
per item and a constraint like `copies(I) <= S * pack(I)` to link the
decision to the number of copies. Here, the link is expressed by rules, and
the conflicts are plain integrity constraints.

Finally, the resources limit the copies, and the total value is maximized:

```clingo
&sum { A*copies(I) : requires(I,R,A) } <= C :- capacity(R,C).
&maximize { V*copies(I) : item(I,V,_) }.
```

Since the objective only takes integer values, the calls above use
`--objective=global,1`. Options worth trying on the large instance are
`--cut-period` to add Gomory cuts and `--store=partial` to keep assignments
when backtracking.

## `encoding.lp`

```clingo
--8<-- "examples/knapsack/encoding.lp"
```

## `small.lp`

```clingo
--8<-- "examples/knapsack/small.lp"
```

## `large.lp`

```clingo
--8<-- "examples/knapsack/large.lp"
```
