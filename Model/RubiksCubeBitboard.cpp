#include "RubiksCubeBitboard.h"

static const char COLOR_CHARS[] = {'W', 'G', 'R', 'B', 'O', 'Y'};

void RubiksCubeBitboard::setNibble(int index, uint8_t value) {
    int bucket = index / 16;          
    int shift = (index % 16) * 4;     
    bits[bucket] &= ~((uint64_t)0xF << shift);
    bits[bucket] |= ((uint64_t)(value & 0xF) << shift);
}

uint8_t RubiksCubeBitboard::getNibble(int index) const {
    int bucket = index / 16;
    int shift = (index % 16) * 4;
    return (uint8_t)((bits[bucket] >> shift) & 0xF);
}

void RubiksCubeBitboard::rotateFaceClockwise(int faceIndex) {
    int start = faceIndex * 9;
    uint8_t temp[9];
    for (int i = 0; i < 9; i++) temp[i] = getNibble(start + i);
    
    setNibble(start + 0, temp[6]);
    setNibble(start + 1, temp[3]);
    setNibble(start + 2, temp[0]);
    setNibble(start + 3, temp[7]);
    setNibble(start + 4, temp[4]);
    setNibble(start + 5, temp[1]);
    setNibble(start + 6, temp[8]);
    setNibble(start + 7, temp[5]);
    setNibble(start + 8, temp[2]);
}

RubiksCubeBitboard::RubiksCubeBitboard() {
    bits[0] = bits[1] = bits[2] = bits[3] = 0;
    for (int face = 0; face < 6; face++) {
        for (int piece = 0; piece < 9; piece++) {
            setNibble(face * 9 + piece, face);
        }
    }
}

bool RubiksCubeBitboard::isSolved() const {
    for (int face = 0; face < 6; face++) {
        uint8_t matchColor = getNibble(face * 9);
        for (int piece = 1; piece < 9; piece++) {
            if (getNibble(face * 9 + piece) != matchColor) return false;
        }
    }
    return true;
}

//CLOCKWISE ROTATIONS
RubiksCubeBitboard& RubiksCubeBitboard::u() {
    rotateFaceClockwise(UP);
    uint8_t t0 = getNibble(FRONT * 9 + 0), t1 = getNibble(FRONT * 9 + 1), t2 = getNibble(FRONT * 9 + 2);
    setNibble(FRONT * 9 + 0, getNibble(RIGHT * 9 + 0)); setNibble(FRONT * 9 + 1, getNibble(RIGHT * 9 + 1)); setNibble(FRONT * 9 + 2, getNibble(RIGHT * 9 + 2));
    setNibble(RIGHT * 9 + 0, getNibble(BACK * 9 + 0));  setNibble(RIGHT * 9 + 1, getNibble(BACK * 9 + 1));  setNibble(RIGHT * 9 + 2, getNibble(BACK * 9 + 2));
    setNibble(BACK * 9 + 0, getNibble(LEFT * 9 + 0));   setNibble(BACK * 9 + 1, getNibble(LEFT * 9 + 1));   setNibble(BACK * 9 + 2, getNibble(LEFT * 9 + 2));
    setNibble(LEFT * 9 + 0, t0); setNibble(LEFT * 9 + 1, t1); setNibble(LEFT * 9 + 2, t2);
    return *this;
}

RubiksCubeBitboard& RubiksCubeBitboard::d() {
    rotateFaceClockwise(DOWN);
    uint8_t t0 = getNibble(FRONT * 9 + 6), t1 = getNibble(FRONT * 9 + 7), t2 = getNibble(FRONT * 9 + 8);
    setNibble(FRONT * 9 + 6, getNibble(LEFT * 9 + 6));   setNibble(FRONT * 9 + 7, getNibble(LEFT * 9 + 7));   setNibble(FRONT * 9 + 8, getNibble(LEFT * 9 + 8));
    setNibble(LEFT * 9 + 6, getNibble(BACK * 9 + 6));    setNibble(LEFT * 9 + 7, getNibble(BACK * 9 + 7));    setNibble(LEFT * 9 + 8, getNibble(BACK * 9 + 8));
    setNibble(BACK * 9 + 6, getNibble(RIGHT * 9 + 6));  setNibble(BACK * 9 + 7, getNibble(RIGHT * 9 + 7));  setNibble(BACK * 9 + 8, getNibble(RIGHT * 9 + 8));
    setNibble(RIGHT * 9 + 6, t0); setNibble(RIGHT * 9 + 7, t1); setNibble(RIGHT * 9 + 8, t2);
    return *this;
}

RubiksCubeBitboard& RubiksCubeBitboard::r() {
    rotateFaceClockwise(RIGHT);
    uint8_t t0 = getNibble(UP * 9 + 2), t1 = getNibble(UP * 9 + 5), t2 = getNibble(UP * 9 + 8);
    setNibble(UP * 9 + 2, getNibble(FRONT * 9 + 2));   setNibble(UP * 9 + 5, getNibble(FRONT * 9 + 5));   setNibble(UP * 9 + 8, getNibble(FRONT * 9 + 8));
    setNibble(FRONT * 9 + 2, getNibble(DOWN * 9 + 2)); setNibble(FRONT * 9 + 5, getNibble(DOWN * 9 + 5)); setNibble(FRONT * 9 + 8, getNibble(DOWN * 9 + 8));
    setNibble(DOWN * 9 + 2, getNibble(BACK * 9 + 6));  setNibble(DOWN * 9 + 5, getNibble(BACK * 9 + 3));  setNibble(DOWN * 9 + 8, getNibble(BACK * 9 + 0));
    setNibble(BACK * 9 + 6, t0); setNibble(BACK * 9 + 3, t1); setNibble(BACK * 9 + 0, t2);
    return *this;
}

RubiksCubeBitboard& RubiksCubeBitboard::l() {
    rotateFaceClockwise(LEFT);
    uint8_t t0 = getNibble(UP * 9 + 0), t1 = getNibble(UP * 9 + 3), t2 = getNibble(UP * 9 + 6);
    setNibble(UP * 9 + 0, getNibble(BACK * 9 + 8));  setNibble(UP * 9 + 3, getNibble(BACK * 9 + 5));  setNibble(UP * 9 + 6, getNibble(BACK * 9 + 2));
    setNibble(BACK * 9 + 8, getNibble(DOWN * 9 + 0)); setNibble(BACK * 9 + 5, getNibble(DOWN * 9 + 3)); setNibble(BACK * 9 + 2, getNibble(DOWN * 9 + 6));
    setNibble(DOWN * 9 + 0, getNibble(FRONT * 9 + 0));setNibble(DOWN * 9 + 3, getNibble(FRONT * 9 + 3));setNibble(DOWN * 9 + 6, getNibble(FRONT * 9 + 6));
    setNibble(FRONT * 9 + 0, t0); setNibble(FRONT * 9 + 3, t1); setNibble(FRONT * 9 + 6, t2);
    return *this;
}

RubiksCubeBitboard& RubiksCubeBitboard::f() {
    rotateFaceClockwise(FRONT);
    uint8_t t0 = getNibble(UP * 9 + 6), t1 = getNibble(UP * 9 + 7), t2 = getNibble(UP * 9 + 8);
    setNibble(UP * 9 + 6, getNibble(LEFT * 9 + 8));   setNibble(UP * 9 + 7, getNibble(LEFT * 9 + 5));   setNibble(UP * 9 + 8, getNibble(LEFT * 9 + 2));
    setNibble(LEFT * 9 + 8, getNibble(DOWN * 9 + 2));  setNibble(LEFT * 9 + 5, getNibble(DOWN * 9 + 1));  setNibble(LEFT * 9 + 2, getNibble(DOWN * 9 + 0));
    setNibble(DOWN * 9 + 2, getNibble(RIGHT * 9 + 0)); setNibble(DOWN * 9 + 1, getNibble(RIGHT * 9 + 3)); setNibble(DOWN * 9 + 0, getNibble(RIGHT * 9 + 6));
    setNibble(RIGHT * 9 + 0, t0); setNibble(RIGHT * 9 + 3, t1); setNibble(RIGHT * 9 + 6, t2);
    return *this;
}

RubiksCubeBitboard& RubiksCubeBitboard::b() {
    rotateFaceClockwise(BACK);
    uint8_t t0 = getNibble(UP * 9 + 0), t1 = getNibble(UP * 9 + 1), t2 = getNibble(UP * 9 + 2);
    setNibble(UP * 9 + 0, getNibble(RIGHT * 9 + 2));  setNibble(UP * 9 + 1, getNibble(RIGHT * 9 + 5));  setNibble(UP * 9 + 2, getNibble(RIGHT * 9 + 8));
    setNibble(RIGHT * 9 + 2, getNibble(DOWN * 9 + 8)); setNibble(RIGHT * 9 + 5, getNibble(DOWN * 9 + 7)); setNibble(RIGHT * 9 + 8, getNibble(DOWN * 9 + 6));
    setNibble(DOWN * 9 + 8, getNibble(LEFT * 9 + 6));  setNibble(DOWN * 9 + 7, getNibble(LEFT * 9 + 3));  setNibble(DOWN * 9 + 6, getNibble(LEFT * 9 + 0));
    setNibble(LEFT * 9 + 6, t0); setNibble(LEFT * 9 + 3, t1); setNibble(LEFT * 9 + 0, t2);
    return *this;
}

//OTHER ORIENTATIONS
RubiksCubeBitboard& RubiksCubeBitboard::uPrime() { return u().u().u(); }
RubiksCubeBitboard& RubiksCubeBitboard::dPrime() { return d().d().d(); }
RubiksCubeBitboard& RubiksCubeBitboard::rPrime() { return r().r().r(); }
RubiksCubeBitboard& RubiksCubeBitboard::lPrime() { return l().l().l(); }
RubiksCubeBitboard& RubiksCubeBitboard::fPrime() { return f().f().f(); }
RubiksCubeBitboard& RubiksCubeBitboard::bPrime() { return b().b().b(); }

RubiksCubeBitboard& RubiksCubeBitboard::u2() { return u().u(); }
RubiksCubeBitboard& RubiksCubeBitboard::d2() { return d().d(); }
RubiksCubeBitboard& RubiksCubeBitboard::r2() { return r().r(); }
RubiksCubeBitboard& RubiksCubeBitboard::l2() { return l().l(); }
RubiksCubeBitboard& RubiksCubeBitboard::f2() { return f().f(); }
RubiksCubeBitboard& RubiksCubeBitboard::b2() { return b().b(); }

bool RubiksCubeBitboard::operator==(const RubiksCubeBitboard& other) const {
    return bits[0] == other.bits[0] &&
           bits[1] == other.bits[1] &&
           bits[2] == other.bits[2] &&
           bits[3] == other.bits[3];
}

std::string RubiksCubeBitboard::getStateString() const {
    std::string state;
    state.reserve(54);
    for (int i = 0; i < 54; i++) {
        state.push_back(COLOR_CHARS[getNibble(i)]);
    }
    return state;
}

void RubiksCubeBitboard::printCube() const {
    std::cout << "\n";
    for (int r = 0; r < 3; r++) {
        std::cout << "    ";
        for (int c = 0; c < 3; c++) std::cout << COLOR_CHARS[getNibble(UP * 9 + r * 3 + c)];
        std::cout << "\n";
    }
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) std::cout << COLOR_CHARS[getNibble(LEFT * 9 + r * 3 + c)]; std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << COLOR_CHARS[getNibble(FRONT * 9 + r * 3 + c)]; std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << COLOR_CHARS[getNibble(RIGHT * 9 + r * 3 + c)]; std::cout << " ";
        for (int c = 0; c < 3; c++) std::cout << COLOR_CHARS[getNibble(BACK * 9 + r * 3 + c)];
        std::cout << "\n";
    }
    for (int r = 0; r < 3; r++) {
        std::cout << "    ";
        for (int c = 0; c < 3; c++) std::cout << COLOR_CHARS[getNibble(DOWN * 9 + r * 3 + c)];
        std::cout << "\n";
    }
    std::cout << "\n";
}