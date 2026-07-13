#include <iostream>
#include "state.h"
#include "minimax.h"

#define ss second

const int DEPTH=3;

int main() {
    State state;
    state.read();
    
    std::pair<int,Move> best=start_minimax(state,DEPTH);
    best.ss.print();
    
}