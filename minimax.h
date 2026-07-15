#pragma once

#include "state.h"

#include <chrono>
#include <climits>

const int MAX_DEPTH = 64;

struct Minimax {
    int time_limit_ms = 500;
    std::chrono::high_resolution_clock::time_point start;
    bool time_out = false;
    int node_count = 0;

    Move killers[MAX_DEPTH][2];
    Move cached_move;

    Minimax(int time_limit_ms);

    int get_time_spent();
    int get_nps();
    void store_killer(const Move& m, int depth);

    int eval(State state);
    int minimax(State state, int depth, int alpha, int beta);
    std::pair<int, Move> search(State state, int depth, int alpha, int beta);
};