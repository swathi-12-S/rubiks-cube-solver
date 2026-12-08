const assert = require("assert");
const http = require("http");
const { app, worker } = require("../server");

function request(port, method, urlPath, body) {
  return new Promise((resolve, reject) => {
    const payload = body ? JSON.stringify(body) : null;
    const req = http.request(
      {
        hostname: "127.0.0.1",
        port,
        path: urlPath,
        method,
        headers: payload
          ? { "Content-Type": "application/json", "Content-Length": Buffer.byteLength(payload) }
          : {},
      },
      (res) => {
        let data = "";
        res.on("data", (chunk) => (data += chunk));
        res.on("end", () => {
          resolve({ status: res.statusCode, json: JSON.parse(data) });
        });
      }
    );
    req.on("error", reject);
    if (payload) req.write(payload);
    req.end();
  });
}

async function runTests() {
  const server = app.listen(0);
  const { port } = server.address();

  try {
    const health = await request(port, "GET", "/api/health");
    assert.strictEqual(health.status, 200);
    assert.strictEqual(health.json.ok, true);

    const scram = await request(port, "POST", "/api/scramble", { depth: 8 });
    assert.strictEqual(scram.status, 200);
    assert.strictEqual(scram.json.scramble_moves.length, 8);

    // Solve 8-move scramble via real C++ worker (IDA*)
    const solve8 = await request(port, "POST", "/api/solve", {
      algorithm: "idastar",
      scramble: ["R", "U", "F", "R'", "D2", "B'", "L", "U2"],
    });
    assert.strictEqual(solve8.status, 200);
    assert.strictEqual(solve8.json.solved, true);
    assert.ok(solve8.json.move_count <= 8);
    assert.strictEqual(solve8.json.bitboard_bytes, 32);
    assert.strictEqual(solve8.json.array_bytes, 54);

    // Solve 13-move scramble via real C++ worker (IDA*)
    const solve13 = await request(port, "POST", "/api/solve", {
      algorithm: "idastar",
      scramble: ["R", "U", "F'", "D", "L2", "B", "U'", "R2", "F", "D'", "L", "B2", "U"],
    });
    assert.strictEqual(solve13.status, 200);
    assert.strictEqual(solve13.json.solved, true);
    assert.ok(solve13.json.move_count <= 13);

    // Solve 5-move scramble via BFS & IDDFS
    const solveBfs = await request(port, "POST", "/api/solve", {
      algorithm: "bfs",
      scramble: ["R", "U", "F'", "D", "L'"],
    });
    assert.strictEqual(solveBfs.status, 200);
    assert.strictEqual(solveBfs.json.solved, true);

    // Reject invalid move notation
    const badMove = await request(port, "POST", "/api/solve", {
      algorithm: "idastar",
      scramble: ["R", "INVALID_MOVE"],
    });
    assert.strictEqual(badMove.status, 400);

    console.log(
      `[PASS] Rubik's Cube API + C++ worker tests passed (8-move=${solve8.json.elapsed_ms.toFixed(2)}ms, 13-move=${solve13.json.elapsed_ms.toFixed(2)}ms).`
    );
  } finally {
    worker.shutdown();
    server.close();
  }
}

runTests().catch((err) => {
  console.error(err);
  worker.shutdown();
  process.exit(1);
});
