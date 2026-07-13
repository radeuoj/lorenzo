#include <iostream>
#include "state.h"

int main() {
    State state;
    state.read();
    state.get_moves()[0].print();
}