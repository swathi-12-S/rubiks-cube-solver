const express = require("express");
const { spawn } = require("child_process");
const fs = require("fs");
const path = require("path");
const readline = require("readline");

const app = express();
const PORT = Number(process.env.PORT) || 3003;
const ROOT_DIR = path.resolve(__dirname, "..");
const PUBLIC_DIR = path.join(ROOT_DIR, "public");
const PDB_CACHE_DIR = path.join(ROOT_DIR, ".pdb_cache");

const DEFAULT_BIN =
  process.platform === "win32"
    ? path.join(ROOT_DIR, "rubiks_solver.exe")
    : path.join(ROOT_DIR, "rubiks_solver");
const SOLVER_BIN = process.env.SOLVER_BIN ? path.resolve(process.env.SOLVER_BIN) : DEFAULT_BIN;

const VALID_MOVES = new Set([
  "U", "U'", "U2",
  "D", "D'", "D2",
  "R", "R'", "R2",
  "L", "L'", "L2",
  "F", "F'", "F2",
  "B", "B'", "B2",
]);

const ALGO_DEPTH_LIMITS = {
  idastar: 13,
  iddfs: 7,
  bfs: 6,
  dfs: 6,
};

fs.mkdirSync(PDB_CACHE_DIR, { recursive: true });
app.use(express.json({ limit: "64kb" }));
app.use(express.static(PUBLIC_DIR));

// Persistent C++ worker keeps the 4-bit Nibble Pattern Databases warmed in memory.
class SolverWorker {
  constructor(binPath) {
    this.binPath = binPath;
    this.proc = null;
    this.readyPromise = null;
    this.queue = Promise.resolve();
    this.pendingResolve = null;
    this.pendingReject = null;
  }

  ensureStarted() {
    if (this.proc && !this.proc.killed && this.readyPromise) {
      return this.readyPromise;
    }
    if (!fs.existsSync(this.binPath)) {
      return Promise.reject(new Error(`Compiled C++ solver binary not found at ${this.binPath}`));
    }

    this.readyPromise = new Promise((resolve, reject) => {
      const proc = spawn(this.binPath, ["--worker", "--pdb-dir", PDB_CACHE_DIR], {
        cwd: ROOT_DIR,
        stdio: ["pipe", "pipe", "pipe"],
      });
      this.proc = proc;

      let initialized = false;
      const rl = readline.createInterface({ input: proc.stdout });

      rl.on("line", (line) => {
        const trimmed = line.trim();
        if (!trimmed) return;
        let parsed;
        try {
          parsed = JSON.parse(trimmed);
        } catch {
          return;
        }
        if (!initialized && parsed.ready) {
          initialized = true;
          resolve(parsed);
          return;
        }
        if (this.pendingResolve) {
          const done = this.pendingResolve;
          this.pendingResolve = null;
          this.pendingReject = null;
          done(parsed);
        }
      });

      proc.on("error", (err) => {
        if (!initialized) reject(err);
        if (this.pendingReject) {
          const fail = this.pendingReject;
          this.pendingResolve = null;
          this.pendingReject = null;
          fail(err);
        }
        this.proc = null;
        this.readyPromise = null;
      });

      proc.on("exit", (code) => {
        if (!initialized) reject(new Error(`C++ worker exited early with code ${code}`));
        if (this.pendingReject) {
          const fail = this.pendingReject;
          this.pendingResolve = null;
          this.pendingReject = null;
          fail(new Error(`C++ worker exited during solve (code ${code})`));
        }
        this.proc = null;
        this.readyPromise = null;
      });
    });

    return this.readyPromise;
  }

  solve(algo, maxDepth, scrambleMoves) {
    const run = async () => {
      await this.ensureStarted();
      return new Promise((resolve, reject) => {
        const timer = setTimeout(() => {
          if (this.proc) this.proc.kill();
          reject(new Error("Solver execution timed out."));
        }, 25000);

        this.pendingResolve = (res) => {
          clearTimeout(timer);
          resolve(res);
        };
        this.pendingReject = (err) => {
          clearTimeout(timer);
          reject(err);
        };

        const payload = `${algo} ${maxDepth} ${scrambleMoves.join(" ")}\n`;
        this.proc.stdin.write(payload);
      });
    };

    const next = this.queue.then(run, run);
    this.queue = next.catch(() => {});
    return next;
  }

  shutdown() {
    if (this.proc && !this.proc.killed) {
      this.proc.kill();
    }
    this.proc = null;
    this.readyPromise = null;
  }
}

const worker = new SolverWorker(SOLVER_BIN);

function generateRandomScramble(depth) {
  const faces = ["U", "D", "R", "L", "F", "B"];
  const suffixes = ["", "'", "2"];
  const seq = [];
  let lastFace = -1;

  for (let i = 0; i < depth; i += 1) {
    let f = Math.floor(Math.random() * 6);
    while (f === lastFace) {
      f = Math.floor(Math.random() * 6);
    }
    lastFace = f;
    const suf = suffixes[Math.floor(Math.random() * 3)];
    seq.push(`${faces[f]}${suf}`);
  }
  return seq;
}

app.get("/api/health", (req, res) => {
  res.json({
    ok: fs.existsSync(SOLVER_BIN),
    binary: path.basename(SOLVER_BIN),
    workerReady: Boolean(worker.proc),
  });
});

app.post("/api/scramble", (req, res) => {
  const depth = Math.max(1, Math.min(13, Number(req.body?.depth) || 8));
  res.json({ depth, scramble_moves: generateRandomScramble(depth) });
});

app.post("/api/solve", async (req, res) => {
  const algo = (req.body?.algorithm || "idastar").toString().trim().toLowerCase();
  if (!(algo in ALGO_DEPTH_LIMITS)) {
    return res.status(400).json({ error: `Unsupported algorithm '${algo}'.` });
  }

  let rawMoves = req.body?.scramble;
  if (typeof rawMoves === "string") {
    rawMoves = rawMoves.trim().split(/\s+/).filter(Boolean);
  }
  if (!Array.isArray(rawMoves)) {
    return res.status(400).json({ error: "Provide 'scramble' as a move array or space-separated string." });
  }

  const cleanMoves = rawMoves.filter((m) => VALID_MOVES.has(m));
  if (cleanMoves.length !== rawMoves.length) {
    return res.status(400).json({ error: "Scramble contains invalid Rubik's Cube move notation." });
  }

  const maxAllowed = ALGO_DEPTH_LIMITS[algo];
  if (cleanMoves.length > maxAllowed) {
    return res.status(400).json({
      error: `${algo.toUpperCase()} supports up to ${maxAllowed} moves in the web demo (received ${cleanMoves.length}). Use IDA* for up to 13 moves.`,
    });
  }

  try {
    const maxDepth = Math.max(cleanMoves.length, algo === "idastar" ? 15 : maxAllowed);
    const result = await worker.solve(algo, maxDepth, cleanMoves);
    return res.json(result);
  } catch (err) {
    return res.status(500).json({ error: err.message });
  }
});

if (require.main === module) {
  // Warm up the C++ pattern database right at server startup
  worker.ensureStarted().catch((err) => {
    console.warn("Worker warmup deferred:", err.message);
  });
  app.listen(PORT, () => {
    console.log(`Rubik's Cube C++ Solver web server running on http://localhost:${PORT}`);
  });
}

module.exports = { app, worker };
