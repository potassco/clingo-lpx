---
icon: material/code-braces
---

# Development

## Building and Testing

*clingo-lpx* is written in C++20 and built with [CMake]. The requirements can
be installed with conda, taking *clingo* 6 from the `dev-20` label of the
potassco channel:

```console
conda create -n clingo-lpx -c potassco/label/dev-20 -c conda-forge cmake ninja libflint clingo cxx-compiler pytest
conda activate clingo-lpx
```

To build the project with its tests and run them:

```console
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCLINGOLPX_BUILD_TESTS=On
cmake --build build
ctest --test-dir build --output-on-failure
```

The tests comprise unit tests of the solver written with Catch2, including
fuzz tests comparing integer solving against a brute-force reference, as well
as tests of the C API, the Python API, and the application.

The following CMake options are useful during development:

`CLINGOLPX_CROSSCHECK`
:   Enable additional, expensive consistency checks of the solver state.

`CLINGOLPX_MATH_LIBRARY`
:   Select the arithmetic library, see [below](#math-libraries).

`CLINGOLPX_PROFILE`
:   Link against gperftools for profiling, see [below](#profiling).

## Code Style

The repository uses [pre-commit] to check formatting with clang-format,
clang-tidy, black, and isort:

```console
pre-commit run --all-files
```

## Math Libraries

The project uses [FLINT] for arithmetic if it is available. Alternatively,
the slower but more lightweight [IMath] library can be used by configuring
with `-DCLINGOLPX_MATH_LIBRARY=imath`. Note that [IMath] uses the MIT and
[FLINT] the LGPL license.

## Profiling

To compile and profile the package, [gperftools] has to be installed in
addition. It is available from [conda-forge]:

```console
conda install -c conda-forge gperftools
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCLINGOLPX_PROFILE=ON
cmake --build build
```

The resulting binary can then be profiled using the following calls:

```console
CPUPROFILE_FREQUENCY=1000 ./build/bin/clingo-lpx examples/open-shop/encoding-lp.lp examples/open-shop/tai4_4_1.lp --stats -c n=132 -q 0
google-pprof --gv ./build/bin/clingo-lpx clingo-lpx-solve.prof
```

## Documentation

The documentation is built with [Zensical]. To preview it locally, install
the requirements and start the development server from the repository's root
directory:

```console
pip install -r docs/requirements.txt
zensical serve
```

[CMake]: https://cmake.org
[conda-forge]: https://conda-forge.org/
[FLINT]: https://flintlib.org
[gperftools]: https://gperftools.github.io/gperftools/cpuprofile.html
[IMath]: https://github.com/creachadair/imath
[pre-commit]: https://pre-commit.com
[Zensical]: https://zensical.org
