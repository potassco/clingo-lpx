#script (python)
from clingo.symbol import Number


def square(lib, x):
    return Number(lib, x.number * x.number)
#end.

&sum { 2*x } = N :- N = @square(3).
