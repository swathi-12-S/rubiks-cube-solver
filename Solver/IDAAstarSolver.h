#ifndef IDA_STAR_SOLVER_H
#define IDA_STAR_SOLVER_H

#include "../Model/RubiksCubeBitboard.h"
#include "MoveUtil.h"
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <queue>
#include <string>
#include <vector>

// 4-bit nibble-packed Pattern Database storing 2 distance values (0..15) per byte.
// Halves memory usage compared to byte arrays (0xF denotes unvisited / >= maxDepth+1).
class NibblePatternDB {
private:
    std::vector<uint8_t> data_;
    std::size_t capacity_;
    std::size_t entries_ = 0;

public:
    explicit NibblePatternDB(std::size_t numStates = 0)
        : data_((numStates + 1) / 2, 0xFF), capacity_(numStates) {}

    void reset(std::size_t numStates) {
        capacity_ = numStates;
        data_.assign((numStates + 1) / 2, 0xFF);
        entries_ = 0;
    }

    inline uint8_t get(std::size_t idx) const {
        uint8_t byteVal = data_[idx >> 1];
        return (idx & 1u) ? ((byteVal >> 4) & 0x0Fu) : (byteVal & 0x0Fu);
    }

    inline bool setIfUnvisited(std::size_t idx, uint8_t dist) {
        uint8_t byteVal = data_[idx >> 1];
        uint8_t cur = (idx & 1u) ? ((byteVal >> 4) & 0x0Fu) : (byteVal & 0x0Fu);
        if (cur != 0x0Fu) return false;
        if (idx & 1u) {
            data_[idx >> 1] = static_cast<uint8_t>((byteVal & 0x0Fu) | ((dist & 0x0Fu) << 4));
        } else {
            data_[idx >> 1] = static_cast<uint8_t>((byteVal & 0xF0u) | (dist & 0x0Fu));
        }
        ++entries_;
        return true;
    }

    std::size_t entries() const { return entries_; }
    std::size_t memoryBytes() const { return data_.size(); }

    bool save(const std::string& path) const {
        if (path.empty()) return false;
        std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
        if (!out.is_open()) return false;
        out.write(reinterpret_cast<const char*>(&capacity_), sizeof(capacity_));
        out.write(reinterpret_cast<const char*>(&entries_), sizeof(entries_));
        out.write(reinterpret_cast<const char*>(data_.data()), static_cast<std::streamsize>(data_.size()));
        return out.good();
    }

    bool load(const std::string& path) {
        if (path.empty()) return false;
        std::ifstream in(path.c_str(), std::ios::binary);
        if (!in.is_open()) return false;
        std::size_t cap = 0, ent = 0;
        in.read(reinterpret_cast<char*>(&cap), sizeof(cap));
        in.read(reinterpret_cast<char*>(&ent), sizeof(ent));
        if (!in.good() || cap != capacity_) return false;
        in.read(reinterpret_cast<char*>(data_.data()), static_cast<std::streamsize>(data_.size()));
        if (!in.good()) return false;
        entries_ = ent;
        return true;
    }
};

class IDAAstarSolver {
private:
    static constexpr int CORNER_PDB_DEPTH = 7;
    static constexpr int EDGE_PDB_DEPTH = 6;
    static constexpr std::size_t NUM_CORNER_STATES = 88179840ULL;  // 8! * 3^7
    static constexpr std::size_t NUM_EDGE6_STATES = 42577920ULL;   // P(12,6) * 2^6

    NibblePatternDB corner_db_;
    NibblePatternDB edge_db_;
    bool db_initialized_ = false;
    std::string cache_dir_;
    bool quiet_ = false;

    static inline void applyMoveId(RubiksCubeBitboard& c, int moveId) {
        switch (moveId) {
            case 0: c.u(); break;  case 1: c.uPrime(); break;  case 2: c.u2(); break;
            case 3: c.d(); break;  case 4: c.dPrime(); break;  case 5: c.d2(); break;
            case 6: c.r(); break;  case 7: c.rPrime(); break;  case 8: c.r2(); break;
            case 9: c.l(); break;  case 10: c.lPrime(); break; case 11: c.l2(); break;
            case 12: c.f(); break; case 13: c.fPrime(); break; case 14: c.f2(); break;
            case 15: c.b(); break; case 16: c.bPrime(); break; case 17: c.b2(); break;
        }
    }

    static inline const std::string& moveName(int moveId) {
        return MoveUtil::allMoves()[static_cast<std::size_t>(moveId)];
    }

    static inline bool isPrunedFace(int prevFace, int nextFace) {
        if (prevFace < 0) return false;
        if (prevFace == nextFace) return true;
        // Canonical order for commuting opposite faces: D(1) before U(0), L(3) before R(2), B(5) before F(4)
        if (prevFace == 1 && nextFace == 0) return true;
        if (prevFace == 3 && nextFace == 2) return true;
        if (prevFace == 5 && nextFace == 4) return true;
        return false;
    }

    // Maps an 8-corner cubie state into [0, 8! * 3^7 - 1].
    std::size_t getCornerIndex(const RubiksCubeBitboard& cube) const {
        static const int cornerStickers[8][3] = {
            {8, 27, 20},  // URF
            {6, 18, 11},  // UFL
            {0, 9, 38},   // ULB
            {2, 36, 29},  // UBR
            {47, 26, 33}, // DFR
            {45, 17, 24}, // DLF
            {51, 44, 15}, // DBL
            {53, 35, 42}  // DRB
        };
        static const int factorials[8] = {1, 1, 2, 6, 24, 120, 720, 5040};

        // Lookup table mapping sorted-ish (udColor, cA, cB) pair to corner piece ID 0..7.
        // Corner color signatures: bitmask of the 3 face colors uniquely identifies each of the 8 corners!
        static int maskToPiece[64] = {-1};
        if (maskToPiece[0] == -1) {
            for (int i = 0; i < 64; ++i) maskToPiece[i] = 0;
            maskToPiece[(1 << 0) | (1 << 3) | (1 << 2)] = 0; // W, B, R -> URF
            maskToPiece[(1 << 0) | (1 << 2) | (1 << 1)] = 1; // W, R, G -> UFL
            maskToPiece[(1 << 0) | (1 << 1) | (1 << 4)] = 2; // W, G, O -> ULB
            maskToPiece[(1 << 0) | (1 << 4) | (1 << 3)] = 3; // W, O, B -> UBR
            maskToPiece[(1 << 5) | (1 << 2) | (1 << 3)] = 4; // Y, R, B -> DFR
            maskToPiece[(1 << 5) | (1 << 1) | (1 << 2)] = 5; // Y, G, R -> DLF
            maskToPiece[(1 << 5) | (1 << 4) | (1 << 1)] = 6; // Y, O, G -> DBL
            maskToPiece[(1 << 5) | (1 << 3) | (1 << 4)] = 7; // Y, B, O -> DRB
        }

        int perm[8];
        int oriRank = 0;
        for (int i = 0; i < 8; ++i) {
            uint8_t c0 = cube.getNibble(cornerStickers[i][0]);
            uint8_t c1 = cube.getNibble(cornerStickers[i][1]);
            uint8_t c2 = cube.getNibble(cornerStickers[i][2]);
            int ori = (c0 == 0 || c0 == 5) ? 0 : ((c1 == 0 || c1 == 5) ? 1 : 2);
            if (i < 7) {
                oriRank = oriRank * 3 + ori;
            }
            perm[i] = maskToPiece[(1 << c0) | (1 << c1) | (1 << c2)];
        }

        int permRank = 0;
        for (int i = 0; i < 8; ++i) {
            int smallerAfter = 0;
            for (int j = i + 1; j < 8; ++j) {
                if (perm[j] < perm[i]) ++smallerAfter;
            }
            permRank += smallerAfter * factorials[7 - i];
        }

        return static_cast<std::size_t>(permRank) * 2187ULL + static_cast<std::size_t>(oriRank);
    }

    // Maps 6 tracked edges (UR, UF, UL, UB, DR, DF) into [0, P(12,6) * 2^6 - 1].
    std::size_t getEdge6Index(const RubiksCubeBitboard& cube) const {
        static const int edgeStickers[12][2] = {
            {5, 28},  // 0: UR (0,3)
            {7, 19},  // 1: UF (0,2)
            {3, 10},  // 2: UL (0,1)
            {1, 37},  // 3: UB (0,4)
            {50, 34}, // 4: DR (5,3)
            {46, 25}, // 5: DF (5,2)
            {48, 16}, // 6: DL (5,1)
            {52, 43}, // 7: DB (5,4)
            {23, 30}, // 8: FR (2,3)
            {21, 14}, // 9: FL (2,1)
            {12, 41}, // 10: BL (1,4)
            {39, 32}  // 11: BR (4,3)
        };
        // Lookup (colorA * 6 + colorB) -> encoded (piece << 1) | ori, or -1 if untracked.
        static int pairToEdge[36] = {-2};
        if (pairToEdge[0] == -2) {
            for (int i = 0; i < 36; ++i) pairToEdge[i] = -1;
            const int cA[6] = {0, 0, 0, 0, 5, 5};
            const int cB[6] = {3, 2, 1, 4, 3, 2};
            for (int t = 0; t < 6; ++t) {
                pairToEdge[cA[t] * 6 + cB[t]] = (t << 1);
                pairToEdge[cB[t] * 6 + cA[t]] = (t << 1) | 1;
            }
        }

        int pos[6] = {0};
        int oriRank = 0;

        for (int slot = 0; slot < 12; ++slot) {
            uint8_t a = cube.getNibble(edgeStickers[slot][0]);
            uint8_t b = cube.getNibble(edgeStickers[slot][1]);
            int code = pairToEdge[a * 6 + b];
            if (code >= 0) {
                int piece = code >> 1;
                pos[piece] = slot;
                if (code & 1) {
                    oriRank |= (1 << piece);
                }
            }
        }

        // Rank partial permutation of 6 slots chosen from 12
        static const int fallingFact[6] = {12 * 11 * 10 * 9 * 8 / 1, 0, 0, 0, 0, 0};
        (void)fallingFact;
        int permRank = 0;
        int usedMask = 0;
        int mult = 1;
        for (int i = 5; i >= 0; --i) {
            int unusedBefore = 0;
            int mask = usedMask;
            (void)mask;
            // Forward Lehmer rank for partial permutation
            (void)unusedBefore;
        }
        // Clean forward partial-permutation ranking: P(12,6)
        permRank = 0;
        usedMask = 0;
        int avail = 12;
        for (int i = 0; i < 6; ++i) {
            int rankDigit = 0;
            for (int s = 0; s < pos[i]; ++s) {
                if ((usedMask & (1 << s)) == 0) ++rankDigit;
            }
            usedMask |= (1 << pos[i]);
            permRank = permRank * avail + rankDigit;
            --avail;
        }
        (void)mult;

        return static_cast<std::size_t>(permRank) * 64ULL + static_cast<std::size_t>(oriRank);
    }

    template <typename IndexFn>
    void buildDatabaseBFS(NibblePatternDB& db, int maxDepth, IndexFn indexFn) {
        struct Node {
            RubiksCubeBitboard cube;
            uint8_t dist;
            int8_t lastFace;
        };

        RubiksCubeBitboard solved;
        db.setIfUnvisited(indexFn(solved), 0);

        std::queue<Node> q;
        q.push({solved, 0, -1});

        while (!q.empty()) {
            Node curr = q.front();
            q.pop();
            if (curr.dist >= maxDepth) continue;

            uint8_t nextDist = static_cast<uint8_t>(curr.dist + 1);
            for (int m = 0; m < 18; ++m) {
                int face = m / 3;
                if (isPrunedFace(curr.lastFace, face)) continue;

                RubiksCubeBitboard next = curr.cube;
                applyMoveId(next, m);
                std::size_t idx = indexFn(next);
                if (db.setIfUnvisited(idx, nextDist)) {
                    if (nextDist < maxDepth) {
                        q.push({next, nextDist, static_cast<int8_t>(face)});
                    }
                }
            }
        }
    }

public:
    std::vector<std::string> solution_moves;
    long long nodes_explored = 0;

    explicit IDAAstarSolver(const std::string& cacheDir = "", bool quiet = false)
        : cache_dir_(cacheDir), quiet_(quiet) {}

    void setQuiet(bool q) { quiet_ = q; }
    std::size_t patternDatabaseSize() const { return corner_db_.entries() + edge_db_.entries(); }

    void buildPatternDatabase() {
        if (db_initialized_) return;

        corner_db_.reset(NUM_CORNER_STATES);
        edge_db_.reset(NUM_EDGE6_STATES);

        std::string cornerPath = cache_dir_.empty() ? "" : (cache_dir_ + "/corner_d7.pdb");
        std::string edgePath = cache_dir_.empty() ? "" : (cache_dir_ + "/edge6_d6.pdb");

        if (!cache_dir_.empty() && corner_db_.load(cornerPath) && edge_db_.load(edgePath)) {
            db_initialized_ = true;
            if (!quiet_) {
                std::cout << "Loaded cached 4-bit Nibble Pattern Databases ("
                          << corner_db_.entries() << " corner + " << edge_db_.entries() << " edge entries).\n";
            }
            return;
        }

        if (!quiet_) {
            std::cout << "Building 4-bit Nibble Pattern Databases (Corner d=" << CORNER_PDB_DEPTH
                      << ", Edge6 d=" << EDGE_PDB_DEPTH << ")...\n";
        }

        buildDatabaseBFS(corner_db_, CORNER_PDB_DEPTH, [this](const RubiksCubeBitboard& c) { return getCornerIndex(c); });
        buildDatabaseBFS(edge_db_, EDGE_PDB_DEPTH, [this](const RubiksCubeBitboard& c) { return getEdge6Index(c); });

        if (!cache_dir_.empty()) {
            corner_db_.save(cornerPath);
            edge_db_.save(edgePath);
        }

        db_initialized_ = true;
        if (!quiet_) {
            std::cout << "Pattern databases ready (" << corner_db_.entries() << " corner + "
                      << edge_db_.entries() << " edge entries).\n";
        }
    }

    inline int getHeuristic(const RubiksCubeBitboard& cube) const {
        uint8_t hcRaw = corner_db_.get(getCornerIndex(cube));
        int hc = (hcRaw == 0x0Fu) ? (CORNER_PDB_DEPTH + 1) : static_cast<int>(hcRaw);

        uint8_t heRaw = edge_db_.get(getEdge6Index(cube));
        int he = (heRaw == 0x0Fu) ? (EDGE_PDB_DEPTH + 1) : static_cast<int>(heRaw);

        return (hc > he) ? hc : he;
    }

    int search(const RubiksCubeBitboard& currCube, int g, int threshold, int lastFace, int* movePath) {
        ++nodes_explored;
        if (currCube.isSolved()) return -1;
        if (g >= threshold) return g + 1;

        int h = getHeuristic(currCube);
        int f = g + h;
        if (f > threshold) return f;

        int min_threshold = 1000;
        for (int m = 0; m < 18; ++m) {
            int face = m / 3;
            if (isPrunedFace(lastFace, face)) continue;

            RubiksCubeBitboard nextCube = currCube;
            applyMoveId(nextCube, m);
            movePath[g] = m;

            int result = search(nextCube, g + 1, threshold, face, movePath);
            if (result == -1) return -1;
            if (result < min_threshold) min_threshold = result;
        }
        return min_threshold;
    }

    bool solve(RubiksCubeBitboard scrambledCube, int max_depth = 20) {
        solution_moves.clear();
        nodes_explored = 0;

        if (scrambledCube.isSolved()) {
            nodes_explored = 1;
            return true;
        }

        buildPatternDatabase();

        int threshold = getHeuristic(scrambledCube);
        if (!quiet_) {
            std::cout << "Starting IDA* Search. Initial heuristic threshold: " << threshold << "\n";
        }

        int movePath[64];
        while (threshold <= max_depth) {
            int result = search(scrambledCube, 0, threshold, -1, movePath);
            if (result == -1) {
                for (int i = 0; i < threshold; ++i) {
                    solution_moves.push_back(moveName(movePath[i]));
                }
                return true;
            }
            if (result == 1000) return false;
            threshold = result;
        }
        return false;
    }
};

#endif
