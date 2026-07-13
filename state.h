#pragma once

#include <cstdint>
#include <vector>
#include <iostream>

const int BOARD_SIZE = 7;
const int RED = 0;
const int BLUE = 1;

void print_square(int pos);

struct Move {
    int from, to;

    bool is_clone();
    void print(std::ostream& out);
};

struct State {
    bool turn = 0;
    uint64_t board[2] = { 0, 0 };
    uint64_t empty = 0;

    void read();
    void print(std::ostream& out);
    void get_clones();
    void get_jumps();
    void sort_moves(int start, int end);
    int get_moves();

    uint64_t get_colonization_zone(int pos);
    void colonize_zone(int pos);
    void make_move(Move move);
};

extern std::vector<Move> MOVES_BUF;