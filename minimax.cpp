#include "state.h"
#include "minimax.h"

#include <iostream>
#include <climits>
#include <chrono>
#include <stack>
#include <cmath>
#define ff first
#define MP std::make_pair
#define uint8_t int

int time_limit_ms = 500;
std::chrono::high_resolution_clock::time_point start;
bool time_out = false;
int node_count = 0;

void set_start_time() {
    start = std::chrono::high_resolution_clock::now();
}

void set_time_limit(int ms) {
    time_limit_ms = ms;
}

bool is_time_out() {
    return time_out;
}

int get_node_count() {
    return node_count;
}

int eval(State state) {
    int red = __builtin_popcountll(state.board[0]);
    int blue = __builtin_popcountll(state.board[1]);
    int empty = __builtin_popcountll(state.empty);

    if (red == 0) return INT_MIN + 1000;
    if (blue == 0) return INT_MAX - 1000;

    int material_weight = (empty < BOARD_SIZE * BOARD_SIZE / 3) ? 5 : 1;
    int score = (red - blue) * material_weight;

    const uint64_t CORNERS = 1ll 
        | (1ll << (BOARD_SIZE - 1)) 
        | (1ll << (BOARD_SIZE * BOARD_SIZE - 1)) 
        | (1ll << (BOARD_SIZE * BOARD_SIZE - BOARD_SIZE));

    int red_corners = __builtin_popcount(state.board[0] & CORNERS);
    int blue_corners = __builtin_popcount(state.board[1] & CORNERS);

    score += (red_corners - blue_corners) * 10;

    return score;
}

int minimax(State state, int depth, int alpha, int beta) {
    node_count++;

    if (depth == 0) {
        return eval(state);
    }

    int best = state.turn ? INT_MAX : INT_MIN;

    int start = MOVES_BUF.size();
    int end = state.get_moves();

    for (int i = start; i < end; i++) {
        if (node_count % 100000) {
            auto now = std::chrono::high_resolution_clock::now();
            if (std::chrono::duration_cast<std::chrono::milliseconds>(now - ::start).count() > time_limit_ms) {
                time_out = true;
            }
        }

        if (is_time_out()) {
            return 0;
        }

        Move mv = MOVES_BUF[i];

        State new_state = state;
        new_state.make_move(mv);
        int score = minimax(std::move(new_state), depth - 1, alpha, beta);

        if (state.turn == 0) {
            best = std::max(best, score);
            alpha = std::max(alpha, score);
        } else {
            best = std::min(best, score);
            beta = std::min(beta, score);
        }

        if (alpha > beta) break;
    }

    MOVES_BUF.resize(start);

    if (start == end) {
        State s = state;
        s.turn = !s.turn;
        best = minimax(s, depth - 1, alpha, beta);
    }

    return best;
}

std::pair<int, Move> start_minimax(State state, int depth, int alpha=INT_MIN, int beta=INT_MAX) {
    if (depth < 1) {
        exit(-1);
    }

    std::pair<int, Move> best = { state.turn ? INT_MAX : INT_MIN, {} };

    int start = MOVES_BUF.size();
    int end = state.get_moves();

    for (int i = start; i < end; i++) {
        if (time_out) break;

        Move mv = MOVES_BUF[i];

        State new_state = state;
        new_state.make_move(mv);
        int score = minimax(std::move(new_state), depth - 1, alpha, beta);

        if (state.turn == 0) {
            if (score > best.ff) best = { score, mv };
            alpha = std::max(alpha, score);
        } else {
            if (score < best.ff) best = { score, mv };
            beta = std::min(beta, score);
        }

        if (alpha > beta) break;
    }

    MOVES_BUF.resize(start);

    return best;
}