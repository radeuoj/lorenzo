#include <iostream>
#include "state.h"
#include "minimax.h"
#include <climits>
#include <chrono>
#include <thread>

#define ss second

const float OPENING=37;
const float ENDGAME=10;
const float OPENING_COEF=1.0;
const float MIDDLE_COEF=2.3;
const float ENDGAME_COEF=1.67;

int main() {
    auto start = std::chrono::high_resolution_clock::now();

    State state;
    state.read();

    int empty_squares = std::popcount(state.empty);
    /*if (10 <= empty_squares && empty_squares <= 30) {
        set_time_limit(1000*B);
    } else {
        set_time_limit(500*B);
    }*/
    if(empty_squares < ENDGAME) set_time_limit(1000 * ENDGAME_COEF);
    else if(empty_squares > OPENING) set_time_limit(1000 * OPENING_COEF);
    else set_time_limit(1000 * MIDDLE_COEF);

    set_start_time();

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