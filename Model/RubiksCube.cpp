#include "RubiksCube.h"

// Initialize a solved cube with standard western color scheme
RubiksCube::RubiksCube() {
    char colors[] = {'W', 'G', 'R', 'B', 'O', 'Y'}; // U, L, F, R, B, D
    for (int i = 0; i < 6; i++) {
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                cube[i][r][c] = colors[i];
            }
        }
    }
}

// Check if all faces have uniform colors
bool RubiksCube::isSolved() const {
    for (int i = 0; i < 6; i++) {
        char faceColor = cube[i][0][0];
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                if (cube[i][r][c] != faceColor) return false;
            }
        }
    }
    return true;
}

// Helper to rotate a single 3x3 face clockwise
void rotateFaceClockwise(char face[3][3]) {
    char temp[3][3];
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            temp[c][2 - r] = face[r][c];
        }
    }
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            face[r][c] = temp[r][c];
        }
    }
}

//TURN IMPLEMENTATIONS

// Up Face Clockwise
RubiksCube& RubiksCube::u() {
    rotateFaceClockwise(cube[UP]);
    char temp[3] = {cube[FRONT][0][0], cube[FRONT][0][1], cube[FRONT][0][2]};
    
    for (int i = 0; i < 3; i++) cube[FRONT][0][i] = cube[RIGHT][0][i];
    for (int i = 0; i < 3; i++) cube[RIGHT][0][i] = cube[BACK][0][i];
    for (int i = 0; i < 3; i++) cube[BACK][0][i] = cube[LEFT][0][i];
    for (int i = 0; i < 3; i++) cube[LEFT][0][i] = temp[i];

    return *this;
}

// Down Face Clockwise
RubiksCube& RubiksCube::d() {
    rotateFaceClockwise(cube[DOWN]);
    char temp[3] = {cube[FRONT][2][0], cube[FRONT][2][1], cube[FRONT][2][2]};

    for (int i = 0; i < 3; i++) cube[FRONT][2][i] = cube[LEFT][2][i];
    for (int i = 0; i < 3; i++) cube[LEFT][2][i] = cube[BACK][2][i];
    for (int i = 0; i < 3; i++) cube[BACK][2][i] = cube[RIGHT][2][i];
    for (int i = 0; i < 3; i++) cube[RIGHT][2][i] = temp[i];

    return *this;
}

// Right Face Clockwise
RubiksCube& RubiksCube::r() {
    rotateFaceClockwise(cube[RIGHT]);
    char temp[3] = {cube[UP][0][2], cube[UP][1][2], cube[UP][2][2]};

    for (int i = 0; i < 3; i++) cube[UP][i][2] = cube[FRONT][i][2];
    for (int i = 0; i < 3; i++) cube[FRONT][i][2] = cube[DOWN][i][2];
    for (int i = 0; i < 3; i++) cube[DOWN][i][2] = cube[BACK][2 - i][0];
    for (int i = 0; i < 3; i++) cube[BACK][2 - i][0] = temp[i];

    return *this;
}

// Left Face Clockwise
RubiksCube& RubiksCube::l() {
    rotateFaceClockwise(cube[LEFT]);
    char temp[3] = {cube[UP][0][0], cube[UP][1][0], cube[UP][2][0]};

    for (int i = 0; i < 3; i++) cube[UP][i][0] = cube[BACK][2 - i][2];
    for (int i = 0; i < 3; i++) cube[BACK][2 - i][2] = cube[DOWN][i][0];
    for (int i = 0; i < 3; i++) cube[DOWN][i][0] = cube[FRONT][i][0];
    for (int i = 0; i < 3; i++) cube[FRONT][i][0] = temp[i];

    return *this;
}

// Front Face Clockwise
RubiksCube& RubiksCube::f() {
    rotateFaceClockwise(cube[FRONT]);
    char temp[3] = {cube[UP][2][0], cube[UP][2][1], cube[UP][2][2]};

    for (int i = 0; i < 3; i++) cube[UP][2][i] = cube[LEFT][2 - i][2];
    for (int i = 0; i < 3; i++) cube[LEFT][2 - i][2] = cube[DOWN][0][2 - i];
    for (int i = 0; i < 3; i++) cube[DOWN][0][2 - i] = cube[RIGHT][i][0];
    for (int i = 0; i < 3; i++) cube[RIGHT][i][0] = temp[i];

    return *this;
}

// Back Face Clockwise
RubiksCube& RubiksCube::b() {
    rotateFaceClockwise(cube[BACK]);
    char temp[3] = {cube[UP][0][0], cube[UP][0][1], cube[UP][0][2]};

    for (int i = 0; i < 3; i++) cube[UP][0][i] = cube[RIGHT][i][2];
    for (int i = 0; i < 3; i++) cube[RIGHT][i][2] = cube[DOWN][2][2 - i];
    for (int i = 0; i < 3; i++) cube[DOWN][2][2 - i] = cube[LEFT][2 - i][0];
    for (int i = 0; i < 3; i++) cube[LEFT][2 - i][0] = temp[i];

    return *this;
}

//GENERATING THE REST OF THE MOVES USING LOGIC

RubiksCube& RubiksCube::uPrime() { return u().u().u(); }
RubiksCube& RubiksCube::dPrime() { return d().d().d(); }
RubiksCube& RubiksCube::rPrime() { return r().r().r(); }
RubiksCube& RubiksCube::lPrime() { return l().l().l(); }
RubiksCube& RubiksCube::fPrime() { return f().f().f(); }
RubiksCube& RubiksCube::bPrime() { return b().b().b(); }

RubiksCube& RubiksCube::u2() { return u().u(); }
RubiksCube& RubiksCube::d2() { return d().d(); }
RubiksCube& RubiksCube::r2() { return r().r(); }
RubiksCube& RubiksCube::l2() { return l().l(); }
RubiksCube& RubiksCube::f2() { return f().f(); }
RubiksCube& RubiksCube::b2() { return b().b(); }

char RubiksCube::getColorChar(COLOR color) const {
    static const char colors[] = {'W', 'G', 'R', 'B', 'O', 'Y'};
    return colors[static_cast<int>(color)];
}

std::string RubiksCube::getStateString() const {
    std::string state;
    state.reserve(54);
    for (int i = 0; i < 6; i++) {
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                state.push_back(cube[i][r][c]);
            }
        }
    }
    return state;
}

// Simple ASCII Printer for debugging
void RubiksCube::printCube() const {
    std::cout << "\n";
    for (int r = 0; r < 3; r++) {
        std::cout << "    ";
        for (int c = 0; c < 3; c++) std::cout << cube[UP][r][c];
        std::cout << "\n";
    }
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) std::cout << cube[LEFT][r][c]; std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << cube[FRONT][r][c]; std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << cube[RIGHT][r][c]; std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << cube[BACK][r][c];
        std::cout << "\n";
    }
    for (int r = 0; r < 3; r++) {
        std::cout << "    ";
        for (int c = 0; c < 3; c++) std::cout << cube[DOWN][r][c];
        std::cout << "\n";
    }
    std::cout << "\n";
}