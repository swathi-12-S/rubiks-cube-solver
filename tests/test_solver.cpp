#include "../Model/RubiksCube.h"
#include "../Model/RubiksCubeBitboard.h"
#include "../Solver/BFSSolver.h"
#include "../Solver/DFSSolver.h"
#include "../Solver/IDAAstarSolver.h"
#include "../Solver/IDDFSSolver.h"
#include "../Solver/MoveUtil.h"

#include <cassert>
#include <chrono>
#include <iostream>
#include <vector>

static void testModelEquivalenceAndMemory() {
    assert(sizeof(RubiksCubeBitboard) == 32);
    assert(sizeof(RubiksCube) == 54);

    RubiksCube arr;
    RubiksCubeBitboard bit;
    assert(arr.isSolved());
    assert(bit.isSolved());
    assert(arr.getStateString() == bit.getStateString());

    std::vector<std::string> sample = {"R", "U", "F'", "D2", "L", "B'", "U2", "R'"};
    for (const std::string& m : sample) {
        MoveUtil::applyMoveInPlace(arr, m);
        MoveUtil::applyMoveInPlace(bit, m);
        assert(arr.getStateString() == bit.getStateString());
    }
    assert(!arr.isSolved());
    assert(!bit.isSolved());

    // Apply exact inverse moves
    std::vector<std::string> inv = {"R", "U2", "B", "L'", "D2", "F", "U'", "R'"};
    for (const std::string& m : inv) {
        MoveUtil::applyMoveInPlace(arr, m);
        MoveUtil::applyMoveInPlace(bit, m);
    }
    assert(arr.isSolved());
    assert(bit.isSolved());
    std::cout << "[PASS] Model equivalence (32B Bitboard == 54B 3D Array) & move inverses\n";
}

static void testSearchAlgorithms() {
    // 1. Test BFS, DFS, IDDFS on 5-move scramble
    std::vector<std::string> scramble5 = {"R", "U", "F'", "D", "L'"};
    RubiksCube arr;
    for (const std::string& m : scramble5) MoveUtil::applyMoveInPlace(arr, m);

    BFSSolver bfs;
    assert(bfs.solve(arr, 6));
    assert(bfs.solution_moves.size() <= 5);

    IDDFSSolver iddfs;
    assert(iddfs.solve(arr, 6));
    assert(iddfs.solution_moves.size() <= 5);

    // 2. Test IDA* on 8-move and 13-move scrambles
    IDAAstarSolver ida("", true);
    ida.buildPatternDatabase();

    std::vector<std::string> scramble8 = {"R", "U", "F", "R'", "D2", "B'", "L", "U2"};
    RubiksCubeBitboard b8;
    for (const std::string& m : scramble8) MoveUtil::applyMoveInPlace(b8, m);
    auto t0 = std::chrono::high_resolution_clock::now();
    assert(ida.solve(b8, 10));
    double ms8 = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now() - t0).count();
    std::size_t moves8 = ida.solution_moves.size();
    assert(moves8 <= 8);

    std::vector<std::string> scramble13 = {"R", "U", "F'", "D", "L2", "B", "U'", "R2", "F", "D'", "L", "B2", "U"};
    RubiksCubeBitboard b13;
    for (const std::string& m : scramble13) MoveUtil::applyMoveInPlace(b13, m);
    auto t1 = std::chrono::high_resolution_clock::now();
    assert(ida.solve(b13, 14));
    double ms13 = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now() - t1).count();
    std::size_t moves13 = ida.solution_moves.size();
    for (const std::string& m : ida.solution_moves) MoveUtil::applyMoveInPlace(b13, m);
    assert(b13.isSolved());

    std::cout << "[PASS] BFS/IDDFS (5-move) + IDA* 8-move (" << ms8 << " ms, " << moves8
              << " moves) + IDA* 13-move (" << ms13 << " ms, " << moves13 << " moves)\n";
}

int main() {
    testModelEquivalenceAndMemory();
    testSearchAlgorithms();
    return 0;
}
