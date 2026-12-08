#ifndef RUBIKS_CUBE_H
#define RUBIKS_CUBE_H

#include <iostream>
#include <vector>
#include <string>

class RubiksCube {
public:
    // Enum for the 6 faces of the cube
    enum FACE { UP, LEFT, FRONT, RIGHT, BACK, DOWN };

    // Enum for colors
    enum COLOR { WHITE, GREEN, RED, BLUE, ORANGE, YELLOW };

    char cube[6][3][3];

    RubiksCube(); // Constructor to initialize a solved cube

    // Helper functions
    void printCube() const;
    bool isSolved() const;
    std::string getStateString() const;
    char getColorChar(COLOR color) const;

    // Basic Face Turns (Clockwise)
    RubiksCube& u();
    RubiksCube& d();
    RubiksCube& r();
    RubiksCube& l();
    RubiksCube& f();
    RubiksCube& b();

    // Counter-Clockwise Turns
    RubiksCube& uPrime();
    RubiksCube& dPrime();
    RubiksCube& rPrime();
    RubiksCube& lPrime();
    RubiksCube& fPrime();
    RubiksCube& bPrime();

    // Double Turns
    RubiksCube& u2();
    RubiksCube& d2();
    RubiksCube& r2();
    RubiksCube& l2();
    RubiksCube& f2();
    RubiksCube& b2();
};

#endif