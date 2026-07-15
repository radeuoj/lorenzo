#pragma once

#include "state.h"
#include "transposition.h"

#include <chrono>
#include <climits>

const int MAX_DEPTH = 64;

struct Minimax {
    int time_limit_ms = 500;
    std::chrono::high_resolution_clock::time_point start;
    bool time_out = false;
    int node_count = 0;
    int tp_cutoffs = 0;

    Move killer[MAX_DEPTH];
    TPTable table;

    Minimax(int time_limit_ms);

    int get_time_spent();
    int get_nps();

    int eval(State state);
    // bool try_move(State state, Move move, int& best, int depth, int& alpha, int& beta);
    int minimax(State state, int depth, int alpha, int beta);
    std::pair<int, Move> search(State state, int depth, int alpha, int beta);
};