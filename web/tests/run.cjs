// Test the web version of clingo-lpx by solving some of the examples.
//
// usage: node run.cjs <path to clingo-lpx.js> <path to examples>

const assert = require("node:assert");
const fs = require("node:fs");
const path = require("node:path");

const [script, examples] = process.argv.slice(2);
const createModule = require(path.resolve(script));

// Run clingo-lpx with the given files and arguments and return its output.
const run = async (files, args) => {
  const output = [];
  const solver = await createModule({
    print: (text) => output.push(text),
    printErr: (text) => output.push(text),
  });
  const vec = new solver.StringVec();
  for (const [name, content] of Object.entries(files)) {
    solver.FS.writeFile(name, content);
    vec.push_back(name);
  }
  args.forEach((arg) => vec.push_back(arg));
  const code = solver.run_default(vec);
  vec.delete();
  return { code, output: output.join("\n") };
};

const example = (name) => fs.readFileSync(path.join(examples, name), "utf8");

const main = async () => {
  // optimize each stable model separately
  let res = await run({ "ship.lp": example("ship/ship.lp") }, ["0"]);
  assert.strictEqual(res.code, 30, res.output);
  assert.match(res.output, /truck=2 van=8\nObjective: -22 \[bounded\]/);
  assert.match(res.output, /truck=6 van=4\nObjective: -26 \[bounded\]/);

  // integer variables with exact rational arithmetic
  res = await run(
    { "encoding.lp": example("facility/encoding.lp"), "instance.lp": example("facility/instance.lp") },
    ["--strict", "--objective=global,e", "0"],
  );
  assert.strictEqual(res.code, 30, res.output);
  assert.match(res.output, /make\(east\)=88\/5/);
  assert.strictEqual(res.output.match(/Objective: .*/g).at(-1), "Objective: -439 [bounded]");

  // numbers that do not fit into machine integers
  res = await run({ "big.lp": "&sum { x } = 2147483647*2147483647*2147483647." }, ["0"]);
  assert.strictEqual(res.code, 30, res.output);
  assert.match(res.output, /x=9903520300447984150353281023/);

  // nested terms need a large enough stack
  const nested = `${"(".repeat(400)}x${"+1)".repeat(400)}`;
  res = await run({ "nested.lp": `&sum { ${nested} } = 402.` }, ["0"]);
  assert.strictEqual(res.code, 30, res.output);
  assert.match(res.output, /x=2\n/);

  // errors are reported
  res = await run({ "error.lp": "&sum { x*y } <= 1." }, []);
  assert.strictEqual(res.code, 65, res.output);
  assert.match(res.output, /ERROR: \(clingo-lpx\): Invalid Syntax/);
};

main().catch((error) => {
  console.error(error);
  process.exit(1);
});
