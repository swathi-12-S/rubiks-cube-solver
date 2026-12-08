#ifndef IDDFS_SOLVER_H
#define IDDFS_SOLVER_H

#include "../Model/RubiksCube.h"
#include "DFSSolver.h"
#include <string>
#include <vector>

class IDDFSSolver {
public:
    std::vector<std::string> solution_moves;
    long long nodes_explored = 0;

    bool solve(RubiksCube scrambledCube, int max_search_depth = 8) {
        solution_moves.clear();
        nodes_explored = 0;

        if (scrambledCube.isSolved()) {
            nodes_explored = 1;
            return true;
        }

        for (int depth = 1; depth <= max_search_depth; depth++) {
            DFSSolver dfsSolver(depth);
            bool solved = dfsSolver.solve(scrambledCube);
            nodes_explored += dfsSolver.nodes_explored;
            if (solved) {
                solution_moves = dfsSolver.solution_moves;
                return true;
            }
        }
        return false;
    }
};

#endif
