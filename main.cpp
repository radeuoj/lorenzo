#include <iostream>
#include "state.h"

int main() {
    State state;
    state.read();
    
    auto moves = state.get_moves();
    moves[0].print(std::cout);

    for (Move m : moves) {
        int colo = __builtin_popcountll(state.get_colonization_zone(m.to));
        m.print(std::cerr);
        std::cerr << '\t' << colo << '\n';
    }
}