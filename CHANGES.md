# Changes

## clingo-lpx 1.4.0

- switch to clingo 6.0 API
- fix various bugs
- add `&int` directive for integer variables
- add branching and Gomory cuts for integer variables
- reorganize examples and add knapsack and facility location examples
- speed up bound propagation and enable it by default
- select the side of a branch containing the current value when deciding branch literals
- count each element of a theory atom and each of its ground instances (multiset semantics)
- support several intervals and single values in `&dom` constraints
- support constants in objective functions
- add options `--integer-variables` and `--enumerate-integers`
- add support for Python scripts to the `clingo-lpx` application
- add support for incremental solving and `main` functions in scripts
- add support for compiling to WebAssembly to run clingo-lpx in the browser (`CLINGOLPX_BUILD_WEB`)

## clingo-lpx 1.3.0

- switch from gmpxx to libflint
- optimize tableau representation
- add objective function
- add option to propagate bounds

## clingo-lpx 1.2.1

- add option to enable python script tags

## clingo-lpx 1.2.0

- add support for ASPIF parsing
- add phase selection heuristic
- add bound propagation

## clingo-lpx 1.1.0

- add API (C and Python)

## clingo-lpx 1.0.0

- initial release
