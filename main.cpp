#include "Model/RubiksCube.h"
#include "Model/RubiksCubeBitboard.h"
#include "Solver/BFSSolver.h"
#include "Solver/DFSSolver.h"
#include "Solver/IDAAstarSolver.h"
#include "Solver/IDDFSSolver.h"
#include "Solver/MoveUtil.h"

#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

static std::vector<std::string> parseMoves(const std::string& sequence) {
    std::vector<std::string> moves;
    std::istringstream iss(sequence);
    std::string token;
    while (iss >> token) {
        for (const std::string& valid : MoveUtil::allMoves()) {
            if (token == valid) {
                moves.push_back(token);
                break;
            }
        }
    }
    return moves;
}

static std::string jsonEscape(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '"' || c == '\\') out.push_back('\\');
        out.push_back(c);
    }
    return out;
}

static std::string buildJsonResponse(
    bool verifiedSolved,
    const std::string& algo,
    const std::vector<std::string>& scrambleMoves,
    const std::vector<std::string>& solutionMoves,
    long long nodesExplored,
    double elapsedMs,
    const RubiksCubeBitboard& bitCube,
    const RubiksCubeBitboard& verifyCube
) {
    std::ostringstream oss;
    oss << "{"
        << "\"solved\":" << (verifiedSolved ? "true" : "false") << ","
        << "\"algorithm\":\"" << jsonEscape(algo) << "\","
        << "\"scramble_moves\":[";
    for (std::size_t i = 0; i < scrambleMoves.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "\"" << jsonEscape(scrambleMoves[i]) << "\"";
    }
    oss << "],"
        << "\"solution_moves\":[";
    for (std::size_t i = 0; i < solutionMoves.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "\"" << jsonEscape(solutionMoves[i]) << "\"";
    }
    oss << "],"
        << "\"move_count\":" << solutionMoves.size() << ","
        << "\"nodes_explored\":" << nodesExplored << ","
        << "\"elapsed_ms\":" << elapsedMs << ","
        << "\"bitboard_bytes\":" << sizeof(RubiksCubeBitboard) << ","
        << "\"array_bytes\":" << sizeof(RubiksCube) << ","
        << "\"scrambled_state\":\"" << bitCube.getStateString() << "\","
        << "\"solved_state\":\"" << verifyCube.getStateString() << "\""
        << "}";
    return oss.str();
}

static std::string runSingleSolve(
    IDAAstarSolver& idaSolver,
    const std::string& algo,
    const std::string& scrambleStr,
    int maxDepth,
    bool& outSolved
) {
    std::vector<std::string> scrambleMoves = parseMoves(scrambleStr);
    RubiksCubeBitboard bitCube;
    RubiksCube arrayCube;
    for (const std::string& m : scrambleMoves) {
        MoveUtil::applyMoveInPlace(bitCube, m);
        MoveUtil::applyMoveInPlace(arrayCube, m);
    }

    bool solved = false;
    std::vector<std::string> solutionMoves;
    long long nodesExplored = 0;

    auto startTime = std::chrono::high_resolution_clock::now();

    if (algo == "bfs") {
        BFSSolver solver;
        solved = solver.solve(arrayCube, maxDepth);
        solutionMoves = solver.solution_moves;
        nodesExplored = solver.nodes_explored;
    } else if (algo == "dfs") {
        DFSSolver solver(maxDepth);
        solved = solver.solve(arrayCube);
        solutionMoves = solver.solution_moves;
        nodesExplored = solver.nodes_explored;
    } else if (algo == "iddfs") {
        IDDFSSolver solver;
        solved = solver.solve(arrayCube, maxDepth);
        solutionMoves = solver.solution_moves;
        nodesExplored = solver.nodes_explored;
    } else {
        solved = idaSolver.solve(bitCube, maxDepth);
        solutionMoves = idaSolver.solution_moves;
        nodesExplored = idaSolver.nodes_explored;
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    double elapsedMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();

    RubiksCubeBitboard verifyCube = bitCube;
    for (const std::string& m : solutionMoves) {
        MoveUtil::applyMoveInPlace(verifyCube, m);
    }
    outSolved = solved && verifyCube.isSolved();

    return buildJsonResponse(
        outSolved, algo, scrambleMoves, solutionMoves, nodesExplored, elapsedMs, bitCube, verifyCube
    );
}

int main(int argc, char* argv[]) {
    std::string algo = "idastar";
    std::string scrambleStr = "R U F R' D2 B' L U2";
    std::string pdbDir = "";
    int maxDepth = 15;
    bool jsonMode = false;
    bool workerMode = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--algo" && i + 1 < argc) {
            algo = argv[++i];
        } else if (arg == "--scramble" && i + 1 < argc) {
            scrambleStr = argv[++i];
        } else if (arg == "--max-depth" && i + 1 < argc) {
            maxDepth = std::stoi(argv[++i]);
        } else if (arg == "--pdb-dir" && i + 1 < argc) {
            pdbDir = argv[++i];
        } else if (arg == "--json") {
            jsonMode = true;
        } else if (arg == "--worker") {
            workerMode = true;
        }
    }

    if (workerMode) {
        IDAAstarSolver idaSolver(pdbDir, true);
        idaSolver.buildPatternDatabase();
        std::cout << "{\"ready\":true,\"pdb_entries\":" << idaSolver.patternDatabaseSize() << "}" << std::endl;

        std::string line;
        while (std::getline(std::cin, line)) {
            if (line.empty()) continue;
            std::istringstream iss(line);
            std::string reqAlgo;
            int reqMaxDepth = 15;
            if (!(iss >> reqAlgo >> reqMaxDepth)) {
                std::cout << "{\"solved\":false,\"error\":\"Invalid worker request\"}" << std::endl;
                continue;
            }
            std::string reqScramble;
            std::getline(iss, reqScramble);
            bool ok = false;
            std::cout << runSingleSolve(idaSolver, reqAlgo, reqScramble, reqMaxDepth, ok) << std::endl;
        }
        return 0;
    }

    if (jsonMode) {
        IDAAstarSolver idaSolver(pdbDir, true);
        bool ok = false;
        std::cout << runSingleSolve(idaSolver, algo, scrambleStr, maxDepth, ok) << std::endl;
        return ok ? 0 : 1;
    }

    std::vector<std::string> scrambleMoves = parseMoves(scrambleStr);
    RubiksCubeBitboard bitCube;
    for (const std::string& m : scrambleMoves) {
        MoveUtil::applyMoveInPlace(bitCube, m);
    }

    std::cout << "=============================================\n";
    std::cout << "      KORF'S IDA* RUBIK'S CUBE SOLVER        \n";
    std::cout << "=============================================\n";
    std::cout << "\nAlgorithm: " << algo << " | Scramble (" << scrambleMoves.size() << "): " << scrambleStr << "\n";
    bitCube.printCube();

    IDAAstarSolver idaSolver(pdbDir, false);
    bool verifiedSolved = false;
    std::string rawJson = runSingleSolve(idaSolver, algo, scrambleStr, maxDepth, verifiedSolved);
    (void)rawJson;

    if (verifiedSolved) {
        std::cout << "\nSUCCESS! Solved in " << idaSolver.solution_moves.size()
                  << " moves (" << idaSolver.nodes_explored << " nodes explored).\n";
        std::cout << "Memory Footprint: Bitboard=" << sizeof(RubiksCubeBitboard)
                  << " bytes vs 3D Array=" << sizeof(RubiksCube) << " bytes\n";
        std::cout << "Moves: ";
        for (const std::string& m : idaSolver.solution_moves) std::cout << m << " ";
        std::cout << "\n";
    } else {
        std::cout << "\nFAILED: Could not find a solution within depth limit " << maxDepth << ".\n";
    }
    return verifiedSolved ? 0 : 1;
}
