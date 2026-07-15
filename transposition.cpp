#include "transposition.h"

bool TPRecord::is_cutoff(int depth, int alpha, int beta) {
    return this->depth >= depth &&
        (type == TP_EXACT ||
        (type == TP_LOWER_BOUND && score >= beta) ||
        (type == TP_UPPER_BOUND && score <= alpha));
}

TPRecord TPTable::get(uint64_t hash) {
    return table[hash % TP_SIZE];
}

void TPTable::add(uint64_t hash, int score, Move best, uint8_t depth, uint8_t type) {
    table[hash % TP_SIZE] = {
        score,
        best,
        depth,
        type,
    };
}
