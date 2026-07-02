#ifndef IDA_STAR_SOLVER_H
#define IDA_STAR_SOLVER_H

#include "../Model/RubiksCubeBitboard.h"
#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <queue>

class IDAAstarSolver {
private:
    std::unordered_map<uint64_t, int> pattern_db;
    bool db_initialized = false;

    uint64_t getCornerId(const RubiksCubeBitboard& cube) {
        uint64_t hash = 0;
        int corner_indices[] = {0, 2, 6, 8, 45, 47, 51, 53}; 
        
        for (int i = 0; i < 8; i++) {
            // Works flawlessly now because getNibble is a const-qualified public method
            uint64_t corner_val = cube.getNibble(corner_indices[i]);
            hash |= (corner_val << (i * 4)); 
        }
        return hash;
    }

    RubiksCubeBitboard applyMove(RubiksCubeBitboard cubeObj, const std::string& move) {
        if (move == "U") return cubeObj.u();   if (move == "U'") return cubeObj.uPrime();  if (move == "U2") return cubeObj.u2();
        if (move == "D") return cubeObj.d();   if (move == "D'") return cubeObj.dPrime();  if (move == "D2") return cubeObj.d2();
        if (move == "R") return cubeObj.r();   if (move == "R'") return cubeObj.rPrime();  if (move == "R2") return cubeObj.r2();
        if (move == "L") return cubeObj.l();   if (move == "L'") return cubeObj.lPrime();  if (move == "L2") return cubeObj.l2();
        if (move == "F") return cubeObj.f();   if (move == "F'") return cubeObj.fPrime();  if (move == "F2") return cubeObj.f2();
        if (move == "B") return cubeObj.b();   if (move == "B'") return cubeObj.bPrime();  if (move == "B2") return cubeObj.b2();
        return cubeObj;
    }

public:
    std::vector<std::string> solution_moves;

    void buildPatternDatabase() {
        if (db_initialized) return;
        std::cout << "Initializing Pattern Database (Precomputing Heuristics)..." << std::endl;

        RubiksCubeBitboard solvedCube;
        std::queue<std::pair<RubiksCubeBitboard, int>> q;
        
        q.push({solvedCube, 0});
        pattern_db[getCornerId(solvedCube)] = 0;

        std::vector<std::string> moves = {"U", "D", "R", "L", "F", "B", "U'", "D'", "R'", "L'", "F'", "B'"};

        while (!q.empty()) {
            // C++11 backward-compatible pair unpacking loop to satisfy older compiler configurations
            std::pair<RubiksCubeBitboard, int> frontElement = q.front();
            RubiksCubeBitboard currCube = frontElement.first;
            int dist = frontElement.second;
            q.pop();

            if (dist >= 4) continue; 

            for (const std::string& m : moves) {
                RubiksCubeBitboard nextCube = applyMove(currCube, m);
                uint64_t id = getCornerId(nextCube);

                if (pattern_db.find(id) == pattern_db.end()) {
                    pattern_db[id] = dist + 1;
                    q.push({nextCube, dist + 1});
                }
            }
        }
        db_initialized = true;
        std::cout << "Pattern database ready with " << pattern_db.size() << " entries!\n";
    }

    int getHeuristic(const RubiksCubeBitboard& cube) {
        uint64_t id = getCornerId(cube);
        if (pattern_db.find(id) != pattern_db.end()) {
            return pattern_db[id];
        }
        return 4; 
    }

    int search(RubiksCubeBitboard currCube, int g, int threshold, std::string lastMove) {
        int h = getHeuristic(currCube);
        int f = g + h; 

        if (f > threshold) return f;
        if (currCube.isSolved()) return -1; 

        int min_threshold = 1000;
        std::vector<std::string> moves = {"U", "U'", "U2", "D", "D'", "D2", "R", "R'", "R2", "L", "L'", "L2", "F", "F'", "F2", "B", "B'", "B2"};

        for (const std::string& move : moves) {
            if (!lastMove.empty() && move[0] == lastMove[0] && move.size() != lastMove.size()) continue;

            RubiksCubeBitboard nextCube = applyMove(currCube, move);
            solution_moves.push_back(move);

            int result = search(nextCube, g + 1, threshold, move);
            if (result == -1) return -1; 

            if (result < min_threshold) min_threshold = result;
            solution_moves.pop_back(); 
        }
        return min_threshold;
    }

    bool solve(RubiksCubeBitboard scrambledCube, int max_depth = 20) {
        solution_moves.clear();
        buildPatternDatabase();

        int threshold = getHeuristic(scrambledCube);
        std::cout << "Starting IDA* Search. Initial heuristic estimate threshold: " << threshold << "\n";

        while (threshold <= max_depth) {
            int result = search(scrambledCube, 0, threshold, "");
            if (result == -1) return true; 
            if (result == 1000) return false; 
            threshold = result; 
        }
        return false;
    }
};

#endif