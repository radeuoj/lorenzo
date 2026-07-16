#pragma once

#include "move.h"

#include <cstdint>
#include <iostream>

const int BOARD_SIZE = 7;
const int MAX_MOVES = 200;

const int PST[49] = {
     30, 15, 12, 10, 12, 15, 30,
     15,  2,  5,  5,  5,  2, 15,
     12,  2,  5,  5,  5,  2, 12,
     10,  2,  5,  4,  5,  2, 10,
     12,  2,  5,  5,  5,  2, 12,
     15,  2,  2,  2,  2,  2, 15,
     30, 15, 12, 10, 12, 15, 30,
};

struct State {
    bool turn = 0;
    uint64_t board[2] = { 0, 0 };
    uint64_t empty = 0;
    uint64_t hash = 0;
    int pst_diff = 0;
    void read();
    void print(std::ostream& out);

    uint64_t get_clones_bitboard(int side) const;
    uint64_t get_jumps_bitboard(int from) const;

    int gen_clones(Move* dest) const;
    int gen_jumps(Move* dest) const;
    int gen_moves(Move* dest) const;

    uint64_t get_colonization_zone(int pos) const;
    void colonize_zone(int pos);
    void make_move(Move move);
    bool is_move_legal(Move move) const;
};

