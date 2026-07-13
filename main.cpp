#include <iostream>
#include "state.h"
#include "minimax.h"

#define ss second

const int DEPTH=6;

int main() {
    State state;
    state.read();

    std::pair<int,Move> best=start_minimax(state,DEPTH);
    best.ss.print(std::cout);

    // for (Move m : state.get_moves()) {
    //     int colo = __builtin_popcountll(state.get_colonization_zone(m.to));
    //     m.print(std::cerr);
    //     std::cerr << '\t' << colo << '\n';
    // }
}