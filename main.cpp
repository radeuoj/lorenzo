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

    int time_red, time_blue;
    std::cin >> time_red >> time_blue;
    int time = state.turn ? time_blue : time_red;
    // std::cerr << time << '\n';

    int empty_squares = std::popcount(state.empty);
    int time_limit;

    if (10 <= empty_squares && empty_squares <= 30) {
        time_limit = 1300;
    } else if (time >= 5000) {
        time_limit = 750;
    } else {
        time_limit = 100;
    }

    auto minimax = Minimax(time_limit);

    std::pair<int,Move> best;
    for (int depth = 1;; depth++) {
        auto move = minimax.search(state, depth, INT_MIN, INT_MAX);
        
        if (minimax.time_out) break;

        best = move;
        std::cerr << "completed depth " << depth << '\n';
    }

    best.ss.print(std::cout);
    std::cerr << "nodes " << minimax.node_count << '\n';
    std::cerr << "nps " << minimax.get_nps() << '\n';
    std::cerr << "time spent " << minimax.get_time_spent() << '\n';
}