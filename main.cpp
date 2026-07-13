#include <iostream>
#include "state.h"
#include "minimax.h"
#include <climits>

#define ss second

const int DEPTH=6;

int main() {
    State state;
    state.read();

    std::pair<int,Move> best=start_minimax(state,DEPTH, INT_MIN, INT_MAX);
    best.ss.print(std::cout);

    // for (Move m : state.get_moves()) {
    //     int colo = __builtin_popcountll(state.get_colonization_zone(m.to));
    //     m.print(std::cerr);
    //     std::cerr << '\t' << colo << '\n';
    // }
}