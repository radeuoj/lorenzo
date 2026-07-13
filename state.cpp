#include "state.h"

#include <iostream>
#include <algorithm>

void print_square(int pos, std::ostream& out) {
    char col = pos % BOARD_SIZE + 'a';
    int line = pos / BOARD_SIZE + 1;
    out << col << line;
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

void State::read() {
    std::cin >> turn;

    for (int i = 0; i < BOARD_SIZE * BOARD_SIZE; i++) {
        char c;
        std::cin >> c;

        if (c == '.') empty |= (1ll << i);
        else if (c == 'x') board[0] |= (1ll << i);
        else if (c == 'o') board[1] |= (1ll << i);
        else std::cerr << "KYS!\n";
    }
}

void State::print(std::ostream& out) {
    for (int i = 0; i < BOARD_SIZE * BOARD_SIZE; i++) {
        if (board[0] & (1ll << i)) out << 'x';
        else if (board[1] & (1ll << i)) out << 'o';
        else out << '.';

        if (i % 7 == 6) out << '\n';
    }
}

std::vector<Move> MOVES_BUF;

const uint64_t LEFT_COL =   0b0000001'0000001'0000001'0000001'0000001'0000001'0000001ll;
const uint64_t RIGHT_COL =  0b1000000'1000000'1000000'1000000'1000000'1000000'1000000ll;
const uint64_t TOP_ROW =    0b0000000'0000000'0000000'0000000'0000000'0000000'1111111ll;
const uint64_t BOTTOM_ROW = 0b1111111'0000000'0000000'0000000'0000000'0000000'0000000ll;

const uint64_t JUMPS[BOARD_SIZE * BOARD_SIZE] = {
    0b0000000000000000000000000000000011100001000000100,
    0b0000000000000000000000000000000111100010000001000,
    0b0000000000000000000000000000001111100100010010001,
    0b0000000000000000000000000000011111001000100100010,
    0b0000000000000000000000000000111110010001001000100,
    0b0000000000000000000000000000111100000010000001000,
    0b0000000000000000000000000000111000000100000010000,
    0b0000000000000000000000000111000010000001000000100,
    0b0000000000000000000000001111000100000010000001000,
    0b0000000000000000000000011111001000100100010010001,
    0b0000000000000000000000111110010001001000100100010,
    0b0000000000000000000001111100100010010001001000100,
    0b0000000000000000000001111000000100000010000001000,
    0b0000000000000000000001110000001000000100000010000,
    0b0000000000000000001110000100000010000001000000111,
    0b0000000000000000011110001000000100000010000001111,
    0b0000000000000000111110010001001000100100010011111,
    0b0000000000000001111100100010010001001000100111110,
    0b0000000000000011111001000100100010010001001111100,
    0b0000000000000011110000001000000100000010001111000,
    0b0000000000000011100000010000001000000100001110000,
    0b0000000000011100001000000100000010000001110000000,
    0b0000000000111100010000001000000100000011110000000,
    0b0000000001111100100010010001001000100111110000000,
    0b0000000011111001000100100010010001001111100000000,
    0b0000000111110010001001000100100010011111000000000,
    0b0000000111100000010000001000000100011110000000000,
    0b0000000111000000100000010000001000011100000000000,
    0b0000111000010000001000000100000011100000000000000,
    0b0001111000100000010000001000000111100000000000000,
    0b0011111001000100100010010001001111100000000000000,
    0b0111110010001001000100100010011111000000000000000,
    0b1111100100010010001001000100111110000000000000000,
    0b1111000000100000010000001000111100000000000000000,
    0b1110000001000000100000010000111000000000000000000,
    0b0000100000010000001000000111000000000000000000000,
    0b0001000000100000010000001111000000000000000000000,
    0b0010001001000100100010011111000000000000000000000,
    0b0100010010001001000100111110000000000000000000000,
    0b1000100100010010001001111100000000000000000000000,
    0b0001000000100000010001111000000000000000000000000,
    0b0010000001000000100001110000000000000000000000000,
    0b0000100000010000001110000000000000000000000000000,
    0b0001000000100000011110000000000000000000000000000,
    0b0010001001000100111110000000000000000000000000000,
    0b0100010010001001111100000000000000000000000000000,
    0b1000100100010011111000000000000000000000000000000,
    0b0001000000100011110000000000000000000000000000000,
    0b0010000001000011100000000000000000000000000000000,
};

void State::get_clones() {
    uint64_t m = board[turn];
    m |= (m & ~LEFT_COL) >> 1;
    m |= (m & ~RIGHT_COL) << 1;
    m |= (m & ~TOP_ROW) >> BOARD_SIZE;
    m |= (m & ~BOTTOM_ROW) << BOARD_SIZE;
    m &= empty; 

    while (m) {
        int bit = __builtin_ctzll(m);
        m ^= 1ll << bit;

        MOVES_BUF.push_back({ -1, bit });
    }
}

void State::get_jumps() {
    for (int i = 0; i < BOARD_SIZE * BOARD_SIZE; i++) {
        if (board[turn] & (1ll << i)) {
            uint64_t m = JUMPS[i] & empty;

            while (m) {
                int bit = __builtin_ctzll(m);
                m ^= 1ll << bit;

                MOVES_BUF.push_back({ i, bit });
            }
        }
    }
}

void State::sort_moves(int start, int end) {
    std::sort(MOVES_BUF.begin() + start, MOVES_BUF.begin() + end, [this](Move a, Move b) {
        if (a.is_clone() && !b.is_clone()) return true;
        if (!a.is_clone() && b.is_clone()) return false;
        return get_colonization_zone(a.to) > get_colonization_zone(b.to);
    });
}

int State::get_moves() {
    int start = MOVES_BUF.size();
    get_clones();
    get_jumps();
    sort_moves(start, MOVES_BUF.size());

    return MOVES_BUF.size();
}

uint64_t State::get_colonization_zone(int pos) {
    uint64_t m = (1ll << pos);
    m |= (m & ~LEFT_COL) >> 1;
    m |= (m & ~RIGHT_COL) << 1;
    m |= (m & ~TOP_ROW) >> BOARD_SIZE;
    m |= (m & ~BOTTOM_ROW) << BOARD_SIZE;
    m &= board[!turn];

    return m;
}

void State::colonize_zone(int pos) {
    uint64_t m = get_colonization_zone(pos);

    board[0] ^= m;
    board[1] ^= m;
}

void State::make_move(Move move) {
    board[turn] ^= (1ll << move.to);
    empty ^= (1ll << move.to);

    if (!move.is_clone()) {
        board[turn] ^= (1ll << move.from);
        empty ^= (1ll << move.from);
    }

    colonize_zone(move.to);
    turn = !turn;
}