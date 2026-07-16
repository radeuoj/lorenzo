#include "state.h"
#include "minimax.h"

#include <iostream>
#include <climits>
int compute_time_limit(int remaining, int empty) {
    if (empty < BOARD_SIZE * BOARD_SIZE / 4) {
        return remaining / 10;
    } else {
        return remaining / 35;
    }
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
        int alpha = -INT_MAX;
        int beta = INT_MAX;

        if (depth >= 5) {
            int window = depth >= 10 ? 100 : 50;
            alpha = best.first - window;
            beta = best.first + window;
        }

        for (;;) {
            auto move = minimax.minimax(state, depth, alpha, beta);
            if (minimax.time_out) break;
            
            if (move.first <= alpha) {
                alpha = std::max(alpha - 200, -INT_MAX);
                continue;
            }

            if (move.first >= beta) {
                beta = std::min(beta + 200, INT_MAX);
                continue;
            }

            best = move;
            minimax.cached_move = move.second;
            last_depth = depth;
            break;
        }

        if (minimax.time_out) break;

        if (best.first >= INF - 2000) detected = state.turn ? -1 : 1;
        if (best.first <= -INF + 2000) detected = state.turn ? 1 : -1;

        if (detected) break;
    }
    
    best.second.print(std::cout);
    std::cerr << "kibitz completed depth " << last_depth << '\n';
    std::cerr << "kibitz score " << best.first << '\n';
    std::cerr << "kibitz nps " << minimax.get_nps() << '\n';
    std::cerr << "kibitz time spent " << minimax.get_time_spent() << '\n';

    if (detected) {
        if (detected == 1) std::cerr << "detected RED win\n";
        if (detected == -1) std::cerr << "detected BLUE win\n";
    }

    exit(0);
}