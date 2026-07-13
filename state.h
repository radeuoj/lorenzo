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
    void print();
};

struct State {
    bool turn = 0;
    uint64_t board[2] = { 0, 0 };
    uint64_t empty = 0;

    void read();
    void print(std::ostream& out);
    void get_clones(std::vector<Move>& moves);
    void get_jumps(std::vector<Move>& moves);
    std::vector<Move> get_moves();

    void colonize_zone(int pos);
    void make_move(Move move);
};