#ifndef BFS_SOLVER_H
#define BFS_SOLVER_H

#include "../Model/RubiksCube.h"
#include <vector>
#include <string>
#include <queue>
#include <unordered_map>

class BFSSolver {
public:
    std::vector<std::string> solution_moves;

    std::string getCubeStateString(const RubiksCube& cubeObj) {
        std::string state = "";
        for (int i = 0; i < 6; i++) {
            for (int r = 0; r < 3; r++) {
                for (int c = 0; c < 3; c++) {
                    state += cubeObj.cube[i][r][c];
                }
            }
        }
        return state;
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

    bool solve(RubiksCube scrambledCube) {
        if (scrambledCube.isSolved()) return true;

        std::vector<std::string> moves = {
            "U", "U'", "U2", "D", "D'", "D2", 
            "R", "R'", "R2", "L", "L'", "L2", 
            "F", "F'", "F2", "B", "B'", "B2"
        };

        std::queue<RubiksCube> q;
        std::unordered_map<std::string, std::string> move_done;
        std::unordered_map<std::string, std::string> parent_state;

        std::string startState = getCubeStateString(scrambledCube);
        q.push(scrambledCube);
        move_done[startState] = "";
        parent_state[startState] = "";

        bool found = false;
        std::string solvedStateStr = "";

        while (!q.empty()) {
            RubiksCube currCube = q.front();
            q.pop();

            std::string currStateStr = getCubeStateString(currCube);

            if (currCube.isSolved()) {
                found = true;
                solvedStateStr = currStateStr;
                break;
            }

            for (const std::string& move : moves) {
                RubiksCube nextCube = applyMove(currCube, move);
                std::string nextStateStr = getCubeStateString(nextCube);

                if (move_done.find(nextStateStr) == move_done.end()) {
                    move_done[nextStateStr] = move;
                    parent_state[nextStateStr] = currStateStr;
                    q.push(nextCube);
                }
            }
        }

        if (found) {
            std::string curr = solvedStateStr;
            while (curr != startState) {
                solution_moves.insert(solution_moves.begin(), move_done[curr]);
                curr = parent_state[curr];
            }
            return true;
        }
        return false;
    }
};

#endif