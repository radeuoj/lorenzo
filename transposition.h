#pragma once

#include "move.h"

#include <cstdint>

const uint8_t TP_EXACT = 1;
const uint8_t TP_LOWER_BOUND = 2;
const uint8_t TP_UPPER_BOUND = 3;

const int TP_BITS = 20;
const int TP_SIZE = 1 << TP_BITS;
const int TP_BUCKET = 3;

struct TPRecord {
    uint16_t fingerprint;
    int16_t score;
    Move best;
    uint8_t depth;
    uint8_t type;

    bool is_cutoff(int depth, int alpha, int beta) const;
};

struct TPTable {
    TPRecord (*table)[TP_BUCKET];

    TPTable();
    ~TPTable();
    void clear();
    void prefetch(uint64_t hash) const;
    const TPRecord* probe(uint64_t hash) const;
    void store(uint64_t hash, int16_t score, Move best, uint8_t depth, uint8_t type);
};
