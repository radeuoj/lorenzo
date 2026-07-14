#pragma once

#include <cstdint>
#include <vector>
#include <iostream>

const int BOARD_SIZE = 7;
const int RED = 0;
const int BLUE = 1;

void print_square(int pos);

struct Move {
    int8_t from, to;

    bool operator==(const Move& other) const;

    bool is_clone();
    void print(std::ostream& out);
};

struct State {
    bool turn = 0;
    uint64_t board[2] = { 0, 0 };
    uint64_t empty = 0;
    uint64_t hash = 0;

    void read();
    void print(std::ostream& out);
    uint64_t get_clones_bitboard(int side);
    void get_clones();
    void get_jumps();
    void sort_moves(int start, int end);
    int get_moves();

    uint64_t get_colonization_zone(int pos);
    void colonize_zone(int pos);
    void make_move(Move move);
};

extern std::vector<Move> MOVES_BUF;

const uint64_t LEFT_COL =   0b0000001'0000001'0000001'0000001'0000001'0000001'0000001ll;
const uint64_t RIGHT_COL =  0b1000000'1000000'1000000'1000000'1000000'1000000'1000000ll;
const uint64_t TOP_ROW =    0b0000000'0000000'0000000'0000000'0000000'0000000'1111111ll;
const uint64_t BOTTOM_ROW = 0b1111111'0000000'0000000'0000000'0000000'0000000'0000000ll;

