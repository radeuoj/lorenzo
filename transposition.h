#include "move.h"

#include <unordered_map>

const uint8_t TP_EXACT = 0;
const uint8_t TP_LOWER_BOUND = 1;
const uint8_t TP_UPPER_BOUND = 2;
const int TP_SIZE = 1e6;

struct TPRecord {
    int score;
    Move best = { -1, -1 };
    uint8_t depth;
    uint8_t type;

    bool is_cutoff(int depth, int alpha, int beta);
};

struct TPTable {
    TPRecord table[TP_SIZE];

    TPRecord get(uint64_t hash);
    void add(uint64_t hash, int score, Move best, uint8_t depth, uint8_t type);
};