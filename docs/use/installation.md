---
icon: material/wrench
---

# Installation

*clingo-lpx* consists of the `clingo-lpx` command, a C library, and a Python
package, which also provides the command `pyclingo-lpx`.

!!! note "Development version"
    This documentation describes the development version of *clingo-lpx*,
    which requires *clingo* 6. Packages of this version are published to
    separate channels for development builds, as described below. The
    packages in the regular channels contain the latest release, which works
    with *clingo* 5 and is not covered by this documentation.

## Development Packages

The development version is available from the `dev-20` label of the potassco
channel on [Anaconda](https://anaconda.org/potassco/clingo-lpx):

```console
conda install -c potassco/label/dev-20 -c conda-forge clingo-lpx
```

The package contains the `clingo-lpx` command. It depends on the packages
`libclingo-lpx` with the C library and `python-clingo-lpx` with the Python
module, which can also be installed separately.

The Python package is available on
[TestPyPI](https://test.pypi.org/project/clingo-lpx/):

```console
pip install --extra-index-url https://test.pypi.org/simple/ clingo-lpx
```

Ubuntu packages are available from the `wip-20` personal package archive:

```console
sudo add-apt-repository ppa:potassco/wip-20
sudo apt update
sudo apt install clingo-lpx
```

A successful installation makes the `clingo-lpx` command available:

```console
clingo-lpx --version
```

## Released Packages

Releases are available from the following channels:

- <https://anaconda.org/potassco/clingo-lpx>
- <https://anaconda.org/conda-forge/clingo-lpx>
- <https://pypi.org/project/clingo-lpx/>
- <https://launchpad.net/~potassco/+archive/ubuntu/stable>

Note that packages from the [conda-forge](https://conda-forge.org/) channel
offer better performance than the ones from the potassco channel.

## Installing from Source

*clingo-lpx* is written in C++20 and built with [CMake](https://cmake.org). It
needs *clingo* and uses [FLINT](https://flintlib.org) for arithmetic if it is
available. All requirements can be installed with conda:

```console
conda create -n clingo-lpx -c potassco/label/dev-20 -c conda-forge cmake libflint clingo cxx-compiler
conda activate clingo-lpx
```

Then clone the [repository](https://github.com/potassco/clingo-lpx) and build
the development branch:

```console
git clone --recursive --branch master-20 https://github.com/potassco/clingo-lpx.git
cd clingo-lpx
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The binary is then available as `build/bin/clingo-lpx`. The Python package
can be built and installed from the repository's root directory with `pip
install .`. See the [development guide](../community/development.md) for
setting up a development environment and running the tests.
