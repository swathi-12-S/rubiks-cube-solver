#ifndef DFS_SOLVER_H
#define DFS_SOLVER_H

#include "../Model/RubiksCube.h"
#include "MoveUtil.h"
#include <string>
#include <vector>

class DFSSolver {
public:
    std::vector<std::string> solution_moves;
    int max_depth;
    long long nodes_explored = 0;

    explicit DFSSolver(int depth_limit = 6) : max_depth(depth_limit) {}

    RubiksCube applyMove(RubiksCube cubeObj, const std::string& move) const {
        return MoveUtil::applyMove(cubeObj, move);
    }

    bool dfs(const RubiksCube& currCube, int current_depth, const std::string& lastMove) {
        ++nodes_explored;
        if (currCube.isSolved()) return true;
        if (current_depth >= max_depth) return false;

        const std::vector<std::string>& moves = MoveUtil::allMoves();
        for (const std::string& move : moves) {
            if (MoveUtil::isPrunedMove(lastMove, move)) continue;

            RubiksCube nextCube = applyMove(currCube, move);
            solution_moves.push_back(move);

            if (dfs(nextCube, current_depth + 1, move)) return true;

            solution_moves.pop_back();
        }
        return false;
    }

    bool solve(RubiksCube scrambledCube) {
        solution_moves.clear();
        nodes_explored = 0;
        return dfs(scrambledCube, 0, "");
    }
};

#endif
