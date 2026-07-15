#include "transposition.h"

bool TPRecord::is_cutoff(int depth, int alpha, int beta) {
    return this->depth >= depth &&
        (type == TP_EXACT ||
        (type == TP_LOWER_BOUND && score >= beta) ||
        (type == TP_UPPER_BOUND && score <= alpha));
}

TPTable::TPTable() {
    table = new TPRecord[TP_SIZE];
}

TPTable::~TPTable() {
    delete[] table;
}

TPRecord TPTable::get(uint64_t hash) {
    return table[hash % TP_SIZE];
}

void TPTable::add(uint64_t hash, int score, Move best, uint8_t depth, uint8_t type) {
    TPRecord old = table[hash % TP_SIZE];
    if (old.type == 0 || old.hash != hash || depth >= old.depth || type == TP_EXACT) {
        table[hash % TP_SIZE] = { score, best, depth, type, hash };
    }
}

void TPTable::dump(std::ostream& out) {
    for (int i = 0; i < TP_SIZE; i++) {
        TPRecord& rec = table[i];
        out << rec.score << ' ' << rec.best.from << ' ' << rec.best.to << ' ' << rec.depth << ' ' << rec.type << ' ' << rec.hash << '\n'; 
    }
}

void TPTable::read(std::istream& in) {
    for (int i = 0; i < TP_SIZE; i++) {
        TPRecord& rec = table[i];
        in >> rec.score >> rec.best.from >> rec.best.to >> rec.depth >> rec.type >> rec.hash; 
    }
}
