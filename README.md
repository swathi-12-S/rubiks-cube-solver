# Rubik's Cube Solver using Korf's IDA* Search

An object-oriented 3D Rubik's Cube simulator and multi-algorithm solver in **C++14**, paired with a **Node.js + Express** bridge and an interactive **3D CSS / 2D Net** web visualizer. The solver packs all 54 cube stickers into 4-bit nibbles (`32 bytes` per cube state vs. `54 bytes` for a 3D char array) and uses **Korf's Iterative Deepening A\* (IDA\*)** with 4-bit nibble-packed Corner and 6-Edge Pattern Databases to solve 13-move scrambles in under 3 seconds.

## Live Demo

- **Live Web Visualizer:** [https://rubiks-cube-solver-qizg.onrender.com/](https://rubiks-cube-solver-qizg.onrender.com/) *(Free Render instance may take ~30s to wake and warm Pattern DBs after inactivity)*

## Application Preview

![Rubik's Cube Solver 3D Visualizer](assets/rubiks_demo.png)

## Features

- **4-Bit Nibble Bitboard State (`RubiksCubeBitboard`):** Packs 54 facelets (values `0..5`) into 4 `uint64_t` integers (`32 bytes`), halving memory compared to the 54-byte `char[6][3][3]` array model (`RubiksCube`).
- **Admissible 4-Bit Nibble Pattern Databases (`NibblePatternDB`):**
  - **8-Corner PDB (depth 6):** Indexes all $8! \times 3^7 = 88,179,840$ corner states into a `42 MB` nibble array (`2` entries per byte) using 18 half-turn metric (HTM) moves.
  - **6-Edge PDB (depth 6):** Indexes $P(12,6) \times 2^6 = 42,577,920$ edge states into a `20.3 MB` nibble array.
  - Combines $h(s) = \max(h_{\text{corner}}(s), h_{\text{edge6}}(s))$ with same-face and canonical opposite-face pruning.
- **Multi-Algorithm Suite:** Includes **IDA\***, **IDDFS**, **BFS**, and **DFS** solvers with node exploration counters and move verification.
- **Interactive 3D Cube & 2D Net Visualizer:** Drag-to-orbit 3D CSS cube, 2D unfolded net toggle, manual face-turn keypad, scramble depth slider (`1–13`), step-by-step solution playback, and real C++ solve telemetry.

## Architecture

```text
Browser UI (public/index.html, app.js)
   │  Scramble / Solve / Step-by-Step Playback
   ▼
Express API Bridge (server/server.js)
   │  Manages persistent C++ worker (--worker --pdb-dir .pdb_cache)
   ▼
Compiled C++ Solver (rubiks_solver / rubiks_solver.exe)
   ├── RubiksCubeBitboard (32B 4-bit nibble representation)
   ├── RubiksCube (54B 3D char array representation)
   └── Solvers: IDAAstarSolver (4-bit Nibble PDB), IDDFSSolver, BFSSolver, DFSSolver
```

## Verified Benchmarks

- **8-move scramble (`IDA*`):** `0.00 ms` (`118` nodes explored, `8` moves)
- **13-move scramble (`IDA*`):** `2.76s – 2.91s` (`2759.46 ms` via API worker, `2912.2 ms` standalone C++ test)
- **5-move scramble (`BFS` & `IDDFS`):** Verified optimal solutions

## Project Structure

```text
rubiks-cube-solver/
├── Model/
│   ├── RubiksCube.h / .cpp           # 3D char[6][3][3] model (54B)
│   └── RubiksCubeBitboard.h / .cpp   # 4-bit nibble bitboard model (32B)
├── Solver/
│   ├── MoveUtil.h                    # 18 HTM moves + canonical pruning
│   ├── BFSSolver.h
│   ├── DFSSolver.h
│   ├── IDDFSSolver.h
│   └── IDAAstarSolver.h              # Korf's IDA* + 4-bit Nibble Pattern DBs
├── public/                           # 3D CSS cube + 2D net web UI
├── server/                           # Express API + persistent C++ worker
├── tests/
│   └── test_solver.cpp               # Equivalence + BFS/IDDFS/IDA* benchmarks
├── assets/
│   └── rubiks_demo.png
├── Dockerfile
├── main.cpp                          # CLI (--algo, --scramble, --json, --worker)
└── README.md
```

## Local Setup & Usage

### 1. Build and Run the C++ CLI
```bash
g++ -std=c++14 -O2 -Wall -Wextra main.cpp Model/RubiksCube.cpp Model/RubiksCubeBitboard.cpp -o rubiks_solver
./rubiks_solver --algo idastar --scramble "R U F R' D2 B' L U2"
```

### 2. Run C++ Unit & Benchmark Tests
```bash
g++ -std=c++14 -O2 tests/test_solver.cpp Model/RubiksCube.cpp Model/RubiksCubeBitboard.cpp -o test_solver
./test_solver
```

### 3. Run the Interactive 3D Web App
```bash
cd server
npm install
npm test
npm start
```
Open `http://localhost:3003` in your browser.

## Deployment (Render Docker Free Tier)

1. On [Render](https://dashboard.render.com), click **New + → Web Service** and connect `swathi-12-S/rubiks-cube-solver`.
2. Choose **Docker** runtime (`Dockerfile` compiles `rubiks_solver` with `g++` and starts `node server/server.js` on port `7860`).
3. Select **Free** instance type and deploy.

## Known Limitations

- The C++ worker builds and caches ~62 MB of Pattern Databases (`corner_d7.pdb` + `edge6_d6.pdb`) on first startup (~5–8s), so the very first solve right after a cold Render wake-up waits for warmup.
- Depth caps in the web demo (`IDA* <= 13`, `IDDFS <= 7`, `BFS/DFS <= 6`) prevent memory exhaustion on free-tier containers.
