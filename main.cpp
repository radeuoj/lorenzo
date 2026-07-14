#include <iostream>
#include "state.h"
#include "minimax.h"
#include <climits>
#include <chrono>
#include <thread>

#define ss second

int main() {
    auto start = std::chrono::high_resolution_clock::now();
    set_start_time();

    State state;
    state.read();

    int time_red, time_blue;
    std::cin >> time_red >> time_blue;
    int time = state.turn ? time_blue : time_red;
    // std::cerr << time << '\n';

    int empty_squares = std::popcount(state.empty);
    if (10 <= empty_squares && empty_squares <= 35) {
        set_time_limit(1300);
    } else if (time >= 3000) {
        set_time_limit(1000);
    } else {
        set_time_limit(100);
    }

    std::pair<int,Move> best;
    for (int depth = 1;; depth++) {
        auto move = start_minimax(state, depth, INT_MIN, INT_MAX);
        
        if (is_time_out()) break;

        best = move;
        std::cerr << "completed depth " << depth << '\n';
    }

    best.ss.print(std::cout);

    auto now = std::chrono::high_resolution_clock::now();
    float duration = (float)std::chrono::duration_cast<std::chrono::nanoseconds>(now - start).count() / 1'000'000'000;
    std::cerr << "NODE COUNT: " << get_node_count() << '\n';
    std::cerr << "NPS: " << (int)((float)get_node_count() / duration) << '\n';
    std::cerr << "DURATION: " << duration << "s\n";

    // for (Move m : state.get_moves()) {
    //     int colo = __builtin_popcountll(state.get_colonization_zone(m.to));
    //     m.print(std::cerr);
    //     std::cerr << '\t' << colo << '\n';
    // }
}