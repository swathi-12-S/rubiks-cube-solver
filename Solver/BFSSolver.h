#ifndef BFS_SOLVER_H
#define BFS_SOLVER_H

#include "../Model/RubiksCube.h"
#include "MoveUtil.h"
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

class BFSSolver {
public:
    std::vector<std::string> solution_moves;
    long long nodes_explored = 0;

    std::string getCubeStateString(const RubiksCube& cubeObj) const {
        return cubeObj.getStateString();
    }

    RubiksCube applyMove(RubiksCube cubeObj, const std::string& move) const {
        return MoveUtil::applyMove(cubeObj, move);
    }

    bool solve(RubiksCube scrambledCube, int max_depth = 8) {
        solution_moves.clear();
        nodes_explored = 0;

        if (scrambledCube.isSolved()) {
            nodes_explored = 1;
            return true;
        }

        const std::vector<std::string>& moves = MoveUtil::allMoves();

        struct QueueNode {
            RubiksCube cube;
            int depth;
            std::string lastMove;
        };

        std::queue<QueueNode> q;
        std::unordered_map<std::string, std::string> move_done;
        std::unordered_map<std::string, std::string> parent_state;

        std::string startState = getCubeStateString(scrambledCube);
        q.push({scrambledCube, 0, ""});
        move_done[startState] = "";
        parent_state[startState] = "";

        bool found = false;
        std::string solvedStateStr;

        while (!q.empty()) {
            QueueNode front = q.front();
            q.pop();
            ++nodes_explored;

            std::string currStateStr = getCubeStateString(front.cube);
            if (front.cube.isSolved()) {
                found = true;
                solvedStateStr = currStateStr;
                break;
            }
            if (front.depth >= max_depth) {
                continue;
            }

            for (const std::string& move : moves) {
                if (MoveUtil::isPrunedMove(front.lastMove, move)) continue;

                RubiksCube nextCube = applyMove(front.cube, move);
                std::string nextStateStr = getCubeStateString(nextCube);

                if (move_done.find(nextStateStr) == move_done.end()) {
                    move_done[nextStateStr] = move;
                    parent_state[nextStateStr] = currStateStr;
                    if (nextCube.isSolved()) {
                        found = true;
                        solvedStateStr = nextStateStr;
                        break;
                    }
                    q.push({nextCube, front.depth + 1, move});
                }
            }
            if (found) break;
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
