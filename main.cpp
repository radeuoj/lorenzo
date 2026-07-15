#include "state.h"
#include "minimax.h"

#include <iostream>
#include <climits>

int compute_time_limit(int remaining, int empty) {
    int time_limit;

    if (10 <= empty && empty <= 35) {
        time_limit = 1300;
    } else if (remaining >= 3000) {
        time_limit = 1000;
    } else {
        time_limit = 100;
    }

    return time_limit;
}

int main() {
    State state;
    state.read();

    int time_red, time_blue;
    std::cin >> time_red >> time_blue;
    int remaining = state.turn ? time_blue : time_red;

    int time_limit = compute_time_limit(remaining, std::popcount(state.empty));

    Minimax minimax(time_limit);

    std::pair<int, Move> best;
    int detected = 0;
    int last_depth = 0;

    for (int depth = 1; depth <= 50; depth++) {
        auto move = minimax.minimax(state, depth, INT_MIN, INT_MAX);
        
        if (minimax.time_out) break;

        best = move;
        minimax.cached_move = move.second;
        last_depth = depth;
        
        if (best.first >= INT_MAX - 2000) detected = 1;
        if (best.first <= INT_MIN + 2000) detected = -1;
        
        if (detected) break;
    }
    
    best.second.print(std::cout);
    std::cerr << "completed depth " << last_depth << '\n';
    std::cerr << "score " << best.first << '\n';
    std::cerr << "nps " << minimax.get_nps() << '\n';
    std::cerr << "time spent " << minimax.get_time_spent() << '\n';

    if (detected) {
        if (detected == 1) std::cerr << "detected RED win\n";
        if (detected == -1) std::cerr << "detected BLUE win\n";
    }

    exit(0);
}