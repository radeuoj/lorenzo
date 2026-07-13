#include <iostream>
#include "state.h"

int main() {
    State state;
    state.read();
    
    Move move = state.get_moves()[0];
    move.print();
    //lugt
}