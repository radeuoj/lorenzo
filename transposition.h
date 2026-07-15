#include "move.h"

#include <unordered_map>
#include <vector>

const uint8_t TP_EXACT = 1;
const uint8_t TP_LOWER_BOUND = 2;
const uint8_t TP_UPPER_BOUND = 3;
const uint64_t TP_SIZE = 1e7;

struct TPRecord {
    int score;
    Move best;
    uint8_t depth;
    uint8_t type = 0;
    uint64_t hash = 0;

    bool is_cutoff(int depth, int alpha, int beta);
};

struct TPTable {
    TPRecord* table;

    TPTable();
    ~TPTable();
    TPRecord get(uint64_t hash);
    void add(uint64_t hash, int score, Move best, uint8_t depth, uint8_t type);
    
    void dump(std::ostream& out);
    void read(std::istream& in);
};