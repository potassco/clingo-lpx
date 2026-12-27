--8<-- "examples/facility/README.md"

[:material-play-circle: Run in the demo](../demo.md?example=facility)

## The Encoding

Whether a factory is opened is decided by a choice rule. The production of a
factory is bounded by its capacity if it is open and is zero otherwise:

```clingo
{ open(F) } :- factory(F,_,_,_).
&sum { make(F) } >= 0 :- factory(F,_,_,_).
&sum { make(F) } <= C :- open(F), factory(F,_,C,_).
&sum { make(F) } <= 0 :- factory(F,_,_,_), not open(F).
```

In a mixed integer program, the same is typically expressed with a binary
variable `open(F)` and a constraint `make(F) <= C * open(F)`, a so-called
big-M constraint. Here, the rules select which bound applies.

Everything a factory produces is shipped, and each shop receives at least its
demand. The amounts are continuous:

```clingo
&sum { ship(F,S) } >= 0 :- route(F,S,_).
&sum { ship(F,S) : route(F,S,_); -make(F) } = 0 :- factory(F,_,_,_).
&sum { ship(F,S) : route(F,S,_) } >= D :- demand(S,D).
```

Goods are transported by trucks, whose number on each route is an integer:

```clingo
&int { trucks(F,S) : route(F,S,_) }.
&sum { trucks(F,S) } >= 0 :- route(F,S,_).
&sum { K*trucks(F,S); -ship(F,S) } >= 0 :- route(F,S,_), truck(K).
```

The objective adds the fixed costs of open factories, the production costs,
and the truck costs. The first element is a constant whose condition contains
the atom `open(F)`, so it only counts for open factories:

```clingo
&minimize { O : open(F), factory(F,O,_,_);
            P*make(F) : factory(F,_,_,P);
            T*trucks(F,S) : route(F,S,T) }.
```

## `encoding.lp`

```clingo
--8<-- "examples/facility/encoding.lp"
```

## `instance.lp`

```clingo
--8<-- "examples/facility/instance.lp"
```
