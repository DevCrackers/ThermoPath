// ThermoPath web server: serves the frontend and runs the compiler.
// No external packages needed. Start with: node server/server.js

const http = require("http");
const fs = require("fs");
const path = require("path");
const { spawn } = require("child_process");

const PORT = process.env.PORT || 3000;
const ROOT = path.join(__dirname, "..");
const FRONTEND = path.join(ROOT, "frontend");
const COMPILER = path.join(ROOT, "compiler", "build", "thermopath");
const MAX_BODY = 100 * 1024; // 100 KB is plenty for a program

const TYPES = {
  ".html": "text/html",
  ".css": "text/css",
  ".js": "text/javascript",
};

function sendJson(res, status, data) {
  res.writeHead(status, { "Content-Type": "application/json" });
  res.end(JSON.stringify(data));
}

// POST /compile  body = program text  ->  { exitCode, stdout, stderr }
function compile(req, res) {
  let body = "";

  req.on("data", (chunk) => {
    body += chunk;
    if (body.length > MAX_BODY) {
      sendJson(res, 413, { error: "Program too large" });
      req.destroy();
    }
  });

  req.on("end", () => {
    if (!fs.existsSync(COMPILER)) {
      sendJson(res, 500, { error: "Compiler not built. Run: make -C compiler" });
      return;
    }

    const child = spawn(COMPILER, ["-"]);
    let stdout = "";
    let stderr = "";

    // Kill the compiler if it runs too long
    const timer = setTimeout(() => child.kill(), 5000);

    child.stdout.on("data", (d) => (stdout += d));
    child.stderr.on("data", (d) => (stderr += d));
    child.on("close", (code) => {
      clearTimeout(timer);
      sendJson(res, 200, { exitCode: code, stdout, stderr });
    });

    child.stdin.end(body);
  });
}

// GET /, /css/style.css, /js/app.js
function serveStatic(req, res) {
  const urlPath = req.url === "/" ? "/index.html" : req.url.split("?")[0];
  const file = path.join(FRONTEND, path.normalize(urlPath));

  // Do not allow reading files outside the frontend folder
  if (!file.startsWith(FRONTEND)) {
    res.writeHead(403);
    res.end("Forbidden");
    return;
  }

  fs.readFile(file, (err, data) => {
    if (err) {
      res.writeHead(404);
      res.end("Not found");
      return;
    }
    res.writeHead(200, { "Content-Type": TYPES[path.extname(file)] || "text/plain" });
    res.end(data);
  });
}

// GET /example  ->  contents of examples/basic.thp
function serveExample(res) {
  fs.readFile(path.join(ROOT, "examples", "basic.thp"), "utf8", (err, data) => {
    res.writeHead(err ? 404 : 200, { "Content-Type": "text/plain" });
    res.end(err ? "" : data);
  });
}

http
  .createServer((req, res) => {
    if (req.method === "POST" && req.url === "/compile") {
      compile(req, res);
    } else if (req.method === "GET" && req.url === "/example") {
      serveExample(res);
    } else if (req.method === "GET") {
      serveStatic(req, res);
    } else {
      res.writeHead(405);
      res.end("Method not allowed");
    }
  })
  .listen(PORT, () => {
    console.log(`ThermoPath running at http://localhost:${PORT}`);
  });
