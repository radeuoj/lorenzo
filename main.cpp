#include "state.h"
#include "minimax.h"

#include <iostream>
#include <climits>
const int OPENING=35;
const int ENDING=10;
const float OPENING_COEF=52.67;
const float MIDDLE_COEF=15.5;
const float ENDING_COEF=5.1;
int compute_time_limit(int remaining, int empty) { // best is 20 with 35/45
    if(empty>OPENING) return remaining / OPENING_COEF;
    if(empty<ENDING) return remaining / ENDING_COEF;
    return remaining / MIDDLE_COEF;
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

        // aspiration windows
        if (depth >= 5) {
            alpha = best.first - 50;
            beta = best.first + 50;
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