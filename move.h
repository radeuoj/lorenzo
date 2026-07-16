#pragma once

#include <cstdint>
#include <iostream>

void print_square(int pos);

struct Move {
    int8_t from, to;

    bool operator==(const Move& other) const;

    bool is_null();
    bool is_clone();
    void print(std::ostream& out);
};

const Move NULL_MOVE = { -1, -1 };