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

## WebAssembly

The solver can be compiled to WebAssembly to run it in the browser. This needs
the [Emscripten] SDK and a static version of *clingo* compiled with it. To build
and install the latter below directory `prefix`, run the following commands in
the root directory of *clingo*:

```console
emcmake cmake -B build/web -DCMAKE_BUILD_TYPE=Release -DCLINGO_BUILD_WEB=On -DCMAKE_INSTALL_PREFIX="$PWD/prefix"
cmake --build build/web
cmake --install build/web
```

Afterward, build *clingo-lpx* passing the absolute path to the directory above:

```console
emcmake cmake -B build/web -DCMAKE_BUILD_TYPE=Release -DCLINGOLPX_BUILD_WEB=On -Dclingo_DIR=<prefix>/lib/cmake/clingo
cmake --build build/web
```

This creates files `clingo-lpx.js` and `clingo-lpx.wasm` in folder
`build/web/bin/web`. The module provides a function `run_default`, which behaves
like the command line application. It supports neither threads nor Python
scripts and always uses [IMath] for arithmetic. The test in
`web/tests/run.cjs` shows how to use it.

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

The [demo](../demo.md) needs the [web version](#webassembly) of *clingo-lpx*, which
is not part of the repository. To use it locally, copy the compiled files:

```console
mkdir -p docs/assets/demo/build
cp build/web/bin/web/clingo-lpx.{js,wasm} docs/assets/demo/build
```

[CMake]: https://cmake.org
[conda-forge]: https://conda-forge.org/
[Emscripten]: https://emscripten.org
[FLINT]: https://flintlib.org
[gperftools]: https://gperftools.github.io/gperftools/cpuprofile.html
[IMath]: https://github.com/creachadair/imath
[pre-commit]: https://pre-commit.com
[Zensical]: https://zensical.org
