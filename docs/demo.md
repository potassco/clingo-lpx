---
icon: material/play-circle
hide:
  - navigation
  - toc
---

# Demo

Run *clingo-lpx* directly in your browser. Select an example or write your own
program. Everything is computed on your machine; programs are not sent to a
server.

<div id="clingo-lpx-demo" markdown="0">
<div class="demo-bar">
<label>Example <select data-demo="example"></select></label>
<label class="demo-grow">Options <input type="text" data-demo="args" spellcheck="false" autocomplete="off" autocapitalize="off"></label>
</div>
<textarea data-demo="program" aria-label="Program" spellcheck="false" autocomplete="off" autocapitalize="off"></textarea>
<div class="demo-bar">
<button type="button" class="md-button md-button--primary" data-demo="run" title="Ctrl+Enter">Run</button>
<button type="button" class="md-button" data-demo="stop" disabled>Stop</button>
<button type="button" class="md-button" data-demo="share">Share</button>
<span data-demo="status" role="status"></span>
</div>
<pre class="demo-output" data-demo="output" aria-label="Output" tabindex="0"></pre>
<script type="text/plain" data-example="ship" data-title="Shipping" data-args="--objective=global 0">
--8<-- "examples/ship/ship.lp"
</script>
<script type="text/plain" data-example="integer" data-title="Integer Program" data-args="--objective=global,1 0">
--8<-- "examples/integer/integer.lp"
</script>
<script type="text/plain" data-example="knapsack" data-title="Knapsack" data-args="--objective=global,1 --quiet=1 0">
--8<-- "examples/knapsack/encoding.lp"

--8<-- "examples/knapsack/small.lp"
</script>
<script type="text/plain" data-example="facility" data-title="Facility Location" data-args="--strict --objective=global,e --quiet=1 0">
--8<-- "examples/facility/encoding.lp"

--8<-- "examples/facility/instance.lp"
</script>
<script type="text/plain" data-example="open-shop" data-title="Open Shop Scheduling" data-args="--parts=base,objective --objective=global,1 --quiet=1 0">
--8<-- "examples/open-shop/tai4_4_1.lp"

--8<-- "examples/open-shop/encoding-lp.lp"
</script>
</div>

The options are the ones of the [command line](reference/cli.md). For
example, use `0` to compute all solutions or `--stats` to print statistics.
Press ++ctrl+enter++ to run the program. Button *Share* creates a link that
contains the program and the options. The [examples](examples/index.md)
section explains the encodings.

!!! note
    The demo uses a WebAssembly version of *clingo-lpx*, which is slower than the
    regular one and supports neither threads nor Python scripts. For larger
    problems, [install](use/installation.md) *clingo-lpx*.
