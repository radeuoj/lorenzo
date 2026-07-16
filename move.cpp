#include "move.h"
#include "state.h"

void print_square(int pos, std::ostream& out) {
    char col = pos % BOARD_SIZE + 'a';
    int line = pos / BOARD_SIZE + 1;
    out << col << line;
}

bool Move::operator==(const Move& other) const {
    return from == other.from && to == other.to;
}

bool Move::is_null() {
    return to == -1;
}

bool Move::is_clone() {
    return from == -1;
}

void Move::print(std::ostream& out) {
    if (is_clone()) {
        print_square(to, out);
    } else {
        print_square(from, out);
        out << '-';
        print_square(to, out);
    }
}