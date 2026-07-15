#include "transposition.h"

#include <cstring>

bool TPRecord::is_cutoff(int depth, int alpha, int beta) const {
    return false;
}

static inline uint16_t get_fingerprint(uint64_t hash) {
    return (hash >> TP_BITS) & 0xFFFF;
}

static inline int get_index(uint64_t hash) {
    return hash & (TP_SIZE - 1);
}

TPTable::TPTable() {
    table = new TPRecord[TP_SIZE][TP_BUCKET];
}

TPTable::~TPTable() {
    delete[] table;
}

void TPTable::clear() {
    std::memset(table, 0, (size_t)TP_SIZE * TP_BUCKET * sizeof(TPRecord));
}

void TPTable::prefetch(uint64_t hash) const {
    int index = get_index(hash);
    __builtin_prefetch(&table[index]);
}

const TPRecord* TPTable::probe(uint64_t hash) const {
    int index = get_index(hash);
    uint16_t fp = get_fingerprint(hash);

    for (int i = 0; i < TP_BUCKET; i++) {
        const TPRecord& rec = table[index][i];
        if (rec.fingerprint == fp && rec.type != 0) {
            return &rec;
        }
    }
    return nullptr;
}

void TPTable::store(uint64_t hash, int16_t score, Move best, uint8_t depth, uint8_t type) {
    int index = get_index(hash);
    uint16_t fp = get_fingerprint(hash);

    for (int i = 0; i < TP_BUCKET; i++) {
        TPRecord& rec = table[index][i];
        if (rec.type == 0) {
            rec = { fp, score, best, depth, type };
            return;
        }
        if (rec.fingerprint == fp) {
            if (depth >= rec.depth || type == TP_EXACT) {
                rec = { fp, score, best, depth, type };
            }
            return;
        }
    }

    int shallowest = 0;
    for (int i = 1; i < TP_BUCKET; i++) {
        if (table[index][i].depth < table[index][shallowest].depth) {
            shallowest = i;
        }
    }
    if (depth >= table[index][shallowest].depth) {
        table[index][shallowest] = { fp, score, best, depth, type };
    }
}
