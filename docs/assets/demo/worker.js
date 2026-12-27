// Web worker running clingo-lpx.
//
// A worker is meant for a single run. The page and the worker exchange the
// following messages:
//
//   worker -> page  {type: "ready"}               clingo-lpx has been loaded
//   page -> worker  {program, args}               run clingo-lpx
//   worker -> page  {type: "output", text}        some lines of output
//   worker -> page  {type: "exit"}                the run finished
//   worker -> page  {type: "error", text}         the worker cannot be used

importScripts("build/clingo-lpx.js");

const INTERVAL = 50;
let lines = [];
let last = 0;

const flush = () => {
  if (lines.length > 0) {
    postMessage({ type: "output", text: `${lines.join("\n")}\n` });
    lines = [];
  }
  last = Date.now();
};

// Sending each line separately would be slow when enumerating solutions.
const print = (line) => {
  lines.push(line);
  if (Date.now() - last > INTERVAL) {
    flush();
  }
};

const fail = (error) => {
  flush();
  postMessage({ type: "error", text: String(error) });
};

Module({
  print,
  printErr: print,
  locateFile: (path) => new URL(`build/${path}`, self.location.href).href,
}).then((solver) => {
  self.onmessage = ({ data: { program, args } }) => {
    try {
      solver.FS.writeFile("program.lp", program);
      const vec = new solver.StringVec();
      ["program.lp", ...args].forEach((arg) => vec.push_back(arg));
      solver.run_default(vec);
      vec.delete();
      flush();
      postMessage({ type: "exit" });
    } catch (error) {
      fail(error);
    }
  };
  postMessage({ type: "ready" });
}, fail);
