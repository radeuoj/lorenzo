#include <iostream>
#include "state.h"
#include "minimax.h"
#include <climits>
#include <chrono>
#include <thread>

#define ss second

int main() {
    State state;
    state.read();

    int empty_squares = __builtin_popcount(state.empty);
    if (10 <= empty_squares && empty_squares <= 30) {
        set_time_limit(1000);
    } else {
        set_time_limit(500);
    }

    auto start = std::chrono::high_resolution_clock::now();

    std::pair<int,Move> best;
    for (int depth = 1;; depth++) {
        auto move = start_minimax(state, depth, INT_MIN, INT_MAX);
        
        if (move.first != 0x4747) {
            best = move;
            std::cerr << "completed depth " << depth << '\n';
        } else {
            break;
        }
    }

    best.ss.print(std::cout);

    // for (Move m : state.get_moves()) {
    //     int colo = __builtin_popcountll(state.get_colonization_zone(m.to));
    //     m.print(std::cerr);
    //     std::cerr << '\t' << colo << '\n';
    // }
}