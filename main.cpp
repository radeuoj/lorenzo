#include "state.h"
#include "minimax.h"

#include <iostream>
#include <climits>
#include <fstream>

const char* TP_TABLE_FILE_NAME = "lorenzo.tp";

int main() {
    State state;
    state.read();

    int time_red, time_blue;
    std::cin >> time_red >> time_blue;
    int time = state.turn ? time_blue : time_red;
    // std::cerr << time << '\n';

    int empty_squares = std::popcount(state.empty);
    int time_limit = 5000;

    if (10 <= empty_squares && empty_squares <= 35) {
        time_limit = 1300;
    } else if (time >= 3000) {
        time_limit = 1000;
    } else {
        time_limit = 100;
    }

    Minimax minimax(time_limit);

    std::pair<int,Move> best;
    int detected = 0;

    for (int depth = 1; depth <= 50; depth++) {
        auto move = minimax.search(state, depth, INT_MIN, INT_MAX);
        
        if (minimax.time_out) break;

        best = move;
        std::cerr << "completed depth " << depth << '\n';

        if (best.first >= INT_MAX - 2000) detected = 1;
        if (best.first <= INT_MIN + 2000) detected = -1;

        if (detected) break;
    }

    best.second.print(std::cout);
    std::cerr << "nodes " << minimax.node_count << '\n';
    std::cerr << "nps " << minimax.get_nps() << '\n';
    std::cerr << "time spent " << minimax.get_time_spent() << '\n';
    std::cerr << "tp cutoffs " << minimax.tp_cutoffs << '\n';

    if (detected) {
        if (detected == 1) std::cerr << "detected RED win\n";
        if (detected == -1) std::cerr << "detected BLUE win\n";
    }

    exit(0);
}