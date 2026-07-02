# Rubik's Cube Solver using Korf's IDA* Algorithm

An optimized, high-performance Rubik's Cube simulator and solver engine written in C++. The project demonstrates advanced object-oriented programming (OOP), customized space-efficient bitboard state-packing representations, standard graph searches, and an advanced heuristic search engine leveraging a precomputed pattern database.

---

## 🚀 Key Features & Architectural Milestones

* **Memory Optimization via Nibble Arrays (Bitboards):** Reduced the standard memory requirement of a Rubik's Cube object by half. Instead of bulky 3D arrays or structs, individual piece configurations are tightly packed into custom 4-bit nibbles inside 64-bit unsigned integers (`uint64_t`), yielding ultra-fast bitwise manipulation and cache-friendly operations.
* **Korf's IDA* Search Algorithm:** Integrated an Iterative Deepening A* (IDA*) solver utilizing an admissible and consistent corner-pattern database heuristic function to successfully locate optimal solution sequences.
* **Heuristic Pattern Database:** Accelerates state evaluation by precomputing exact shortest-path move counts from target corner permutations using a reverse Breadth-First Search (BFS).
* **Multi-Algorithm Portfolio:** Implemented basic simulation variants including foundational **BFS**, **DFS**, and **IDDFS** search algorithms alongside the flagship IDA* implementation to compare search space exploration behavior.

---

## 📈 Performance Statistics

* **Standard Graph Approaches (BFS, DFS, IDDFS):** Achieved rapid execution times, resolving cubes jumbled up to 8 moves deep in **under 4 seconds**.
* **Flagship Solver (IDA* with Pattern DB):** Successfully prunes vast sub-trees of the cube's $4.3 \times 10^{19}$ state-space, finding optimal solution metrics for cubes scrambled 13+ times in **under 10 seconds**.

---

## 📁 Repository Structure

```text
RubiksCubeSolver/
├── Model/
│   ├── RubiksCube.h            # Base class defining core abstract cube state/moves
│   ├── RubiksCube.cpp          # Basic mechanical behaviors & base structural components
│   ├── RubiksCube3dArray.cpp   # Naive state representation using a standard 3D array
│   └── RubiksCubeBitboard.cpp  # Advanced memory-optimized bitboard implementation
├── Solver/
│   ├── DFSSolver.h             # Depth-First Search Solver
│   ├── BFSSolver.h             # Breadth-First Search Solver
│   ├── IDDFSSolver.h           # Iterative Deepening DFS Solver
│   └── IDAAstarSolver.h        # Flagship IDA* Solver with precomputed Pattern DB
├── main.cpp                    # Primary execution controller and test bench harness
└── README.md                   # Project milestones and performance documentation
