#ifndef DFS_SOLVER_H
#define DFS_SOLVER_H

#include "../Model/RubiksCube.h"
#include <vector>
#include <string>

class DFSSolver {
public:
    std::vector<std::string> solution_moves;
    int max_depth;

    DFSSolver(int depth_limit = 4) {
        max_depth = depth_limit;
    }

    RubiksCube applyMove(RubiksCube cubeObj, const std::string& move) {
        if (move == "U") return cubeObj.u();
        if (move == "U'") return cubeObj.uPrime();
        if (move == "U2") return cubeObj.u2();
        if (move == "D") return cubeObj.d();
        if (move == "D'") return cubeObj.dPrime();
        if (move == "D2") return cubeObj.d2();
        if (move == "R") return cubeObj.r();
        if (move == "R'") return cubeObj.rPrime();
        if (move == "R2") return cubeObj.r2();
        if (move == "L") return cubeObj.l();
        if (move == "L'") return cubeObj.lPrime();
        if (move == "L2") return cubeObj.l2();
        if (move == "F") return cubeObj.f();
        if (move == "F'") return cubeObj.fPrime();
        if (move == "F2") return cubeObj.f2();
        if (move == "B") return cubeObj.b();
        if (move == "B'") return cubeObj.bPrime();
        if (move == "B2") return cubeObj.b2();
        return cubeObj;
    }

    bool dfs(RubiksCube currCube, int current_depth) {
        if (currCube.isSolved()) return true;
        if (current_depth >= max_depth) return false;

        std::vector<std::string> moves = {
            "U", "U'", "U2", "D", "D'", "D2", 
            "R", "R'", "R2", "L", "L'", "L2", 
            "F", "F'", "F2", "B", "B'", "B2"
        };

        for (const std::string& move : moves) {
            RubiksCube nextCube = applyMove(currCube, move);
            solution_moves.push_back(move);

            if (dfs(nextCube, current_depth + 1)) return true;

            solution_moves.pop_back();
        }
        return false;
    }

    bool solve(RubiksCube scrambledCube) {
        solution_moves.clear();
        return dfs(scrambledCube, 0);
    }
};

#endif