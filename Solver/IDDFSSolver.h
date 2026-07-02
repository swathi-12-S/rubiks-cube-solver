#ifndef IDDFS_SOLVER_H
#define IDDFS_SOLVER_H

#include "../Model/RubiksCube.h"
#include "DFSSolver.h"
#include <iostream>
#include <vector>
#include <string>

class IDDFSSolver {
public:
    std::vector<std::string> solution_moves;

    bool solve(RubiksCube scrambledCube, int max_search_depth = 5) {
        solution_moves.clear();

        for (int i = 1; i <= max_search_depth; i++) {
            DFSSolver dfsSolver(i);
            if (dfsSolver.solve(scrambledCube)) {
                solution_moves = dfsSolver.solution_moves;
                return true;
            }
        }
        return false;
    }
};

#endif