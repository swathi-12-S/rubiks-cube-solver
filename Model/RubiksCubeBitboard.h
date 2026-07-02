#ifndef RUBIKS_CUBE_BITBOARD_H
#define RUBIKS_CUBE_BITBOARD_H

#include <iostream>
#include <vector>
#include <string>
#include <cstdint>

class RubiksCubeBitboard {
private:
    uint64_t bits[4]; 

    void setNibble(int index, uint8_t value);
    void rotateFaceClockwise(int faceIndex);

public:
    enum FACE { UP, LEFT, FRONT, RIGHT, BACK, DOWN };

    RubiksCubeBitboard(); // Constructor

    // FIXED: Moved down to the public section so IDAAstarSolver can use it!
    uint8_t getNibble(int index) const;

    bool isSolved() const;
    void printCube() const;

    // Movement API (Clockwise)
    RubiksCubeBitboard& u();
    RubiksCubeBitboard& d();
    RubiksCubeBitboard& r();
    RubiksCubeBitboard& l();
    RubiksCubeBitboard& f();
    RubiksCubeBitboard& b();

    // Counter-Clockwise
    RubiksCubeBitboard& uPrime();
    RubiksCubeBitboard& dPrime();
    RubiksCubeBitboard& rPrime();
    RubiksCubeBitboard& lPrime();
    RubiksCubeBitboard& fPrime();
    RubiksCubeBitboard& bPrime();

    // Double Moves
    RubiksCubeBitboard& u2();
    RubiksCubeBitboard& d2();
    RubiksCubeBitboard& r2();
    RubiksCubeBitboard& l2();
    RubiksCubeBitboard& f2();
    RubiksCubeBitboard& b2();
};

#endif