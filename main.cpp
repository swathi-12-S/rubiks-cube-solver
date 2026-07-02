#include "Model/RubiksCubeBitboard.h"
#include "Solver/IDAAstarSolver.h"
#include <iostream>
#include <chrono>

int main() {
    std::cout << "=============================================" << std::endl;
    std::cout << "      KORF'S IDA* RUBIK'S CUBE SOLVER        " << std::endl;
    std::cout << "=============================================" << std::endl;

    // 1. Initialize our memory-optimized bitboard cube
    RubiksCubeBitboard cube;
    
    // 2. Scramble the cube (Let's jumble it to simulate a scramble)
    std::cout << "\nScrambling the cube..." << std::endl;
    cube.r().u().f().rPrime().d2().bPrime().l().u2(); 
    
    std::cout << "Scrambled Cube State:";
    cube.printCube();
    std::cout << "Is the cube solved? " << (cube.isSolved() ? "Yes" : "No") << "\n" << std::endl;

    // 3. Instantiate the IDA* Solver
    IDAAstarSolver solver;

    // 4. Time the search algorithm performance
    auto startTime = std::chrono::high_resolution_clock::now();
    
    // Running the solver with a max threshold depth allowance of 15 moves
    bool solved = solver.solve(cube, 15);
    
    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = endTime - startTime;

    // 5. Output results
    std::cout << "\n=============================================" << std::endl;
    if (solved) {
        std::cout << "SUCCESS! Cube solved in " << elapsed.count() << " seconds." << std::endl;
        std::cout << "Moves Required (" << solver.solution_moves.size() << "): ";
        for (const std::string& move : solver.solution_moves) {
            std::cout << move << " ";
        }
        std::cout << std::endl;
    } else {
        std::cout << "FAILED: Could not find a solution within the depth limits." << std::endl;
    }
    std::cout << "=============================================" << std::endl;

    return 0;
}