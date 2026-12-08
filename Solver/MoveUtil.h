#ifndef MOVE_UTIL_H
#define MOVE_UTIL_H

#include <string>
#include <vector>

namespace MoveUtil {

inline const std::vector<std::string>& allMoves() {
    static const std::vector<std::string> moves = {
        "U", "U'", "U2",
        "D", "D'", "D2",
        "R", "R'", "R2",
        "L", "L'", "L2",
        "F", "F'", "F2",
        "B", "B'", "B2"
    };
    return moves;
}

// Prunes redundant consecutive same-face moves (e.g., U -> U') and
// enforces canonical ordering on commuting opposite faces (D before U, L before R, B before F).
inline bool isPrunedMove(const std::string& lastMove, const std::string& nextMove) {
    if (lastMove.empty()) return false;
    char prevFace = lastMove[0];
    char nextFace = nextMove[0];
    if (prevFace == nextFace) return true;
    if (prevFace == 'D' && nextFace == 'U') return true;
    if (prevFace == 'L' && nextFace == 'R') return true;
    if (prevFace == 'B' && nextFace == 'F') return true;
    return false;
}

template <typename CubeT>
inline CubeT applyMove(CubeT cubeObj, const std::string& move) {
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

template <typename CubeT>
inline void applyMoveInPlace(CubeT& cubeObj, const std::string& move) {
    if (move == "U") cubeObj.u();
    else if (move == "U'") cubeObj.uPrime();
    else if (move == "U2") cubeObj.u2();
    else if (move == "D") cubeObj.d();
    else if (move == "D'") cubeObj.dPrime();
    else if (move == "D2") cubeObj.d2();
    else if (move == "R") cubeObj.r();
    else if (move == "R'") cubeObj.rPrime();
    else if (move == "R2") cubeObj.r2();
    else if (move == "L") cubeObj.l();
    else if (move == "L'") cubeObj.lPrime();
    else if (move == "L2") cubeObj.l2();
    else if (move == "F") cubeObj.f();
    else if (move == "F'") cubeObj.fPrime();
    else if (move == "F2") cubeObj.f2();
    else if (move == "B") cubeObj.b();
    else if (move == "B'") cubeObj.bPrime();
    else if (move == "B2") cubeObj.b2();
}

}  // namespace MoveUtil

#endif
