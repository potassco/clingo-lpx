# clingo-lpx

[![CI](https://github.com/potassco/clingo-lpx/actions/workflows/test.yml/badge.svg?branch=master-20)](https://github.com/potassco/clingo-lpx/actions/workflows/test.yml)

*clingo-lpx* extends the answer set solver [clingo] with linear constraints over
the rationals and the integers. Constraints are written as theory atoms and
solved exactly with a simplex algorithm integrated into the search of *clingo*.
For example, the following program ships at least 10 units as cheaply as
possible, where an optional express delivery restricts the vehicles:

```
{ express }.
&sum { truck; van } >= 10.
&dom { 0..6 } = truck.
&dom { 0..8 } = van.
&sum { truck } >= 6 :- express.
&sum { van } <= 4 :- express.
&minimize { 3*truck; 2*van }.
```

Try it in the [demo] without installing anything.

## Documentation

The documentation is available at <https://docs.potassco.org/clingo-lpx/>:

- [Installation](https://docs.potassco.org/clingo-lpx/use/installation/)
- [Quick start](https://docs.potassco.org/clingo-lpx/use/quick-start/)
- [Reference](https://docs.potassco.org/clingo-lpx/reference/)
- [Examples](https://docs.potassco.org/clingo-lpx/examples/)
- [Development](https://docs.potassco.org/clingo-lpx/community/development/)
- [Changes](https://docs.potassco.org/clingo-lpx/community/changes/)

It covers the development version based on *clingo* 6.

## Installation

Packages of the latest release are available from the following channels:

- <https://anaconda.org/conda-forge/clingo-lpx>
- <https://anaconda.org/potassco/clingo-lpx>
- <https://pypi.org/project/clingo-lpx/>
- <https://launchpad.net/~potassco/+archive/ubuntu/stable>

See the [installation page][installation] for packages of the development
version and for building from source.

## License

*clingo-lpx* is distributed under the [MIT license][license].

[clingo]: https://potassco.org/clingo/
[demo]: https://docs.potassco.org/clingo-lpx/demo/
[installation]: https://docs.potassco.org/clingo-lpx/use/installation/
[license]: https://github.com/potassco/clingo-lpx/blob/master-20/LICENSE.md
