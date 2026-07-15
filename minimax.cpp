#include "state.h"
#include "minimax.h"

#include <iostream>
#include <climits>
#include <chrono>
#include <stack>
#include <cmath>
#include <algorithm>

Minimax::Minimax(int time_limit_ms) {
    this->time_limit_ms = time_limit_ms;
    start = std::chrono::high_resolution_clock::now();
    cached_move = NULL_MOVE;

    for (int i = 0; i < MAX_DEPTH; i++) {
        killers[i][0] = NULL_MOVE;
        killers[i][1] = NULL_MOVE;
    }
}

void Minimax::store_killer(const Move& m, int depth) {
    if (depth < 0 || depth >= MAX_DEPTH) return;
    if (!(killers[depth][0] == m)) {
        killers[depth][1] = killers[depth][0];
        killers[depth][0] = m;
    }
}

int Minimax::get_time_spent() {
    auto now = std::chrono::high_resolution_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
}

int Minimax::get_nps() {
    int ms = get_time_spent();
    if (ms == 0) return 0;
    return (long long)node_count * 1000 / ms;
}

int Minimax::eval(State state) {
    int red = std::popcount(state.board[0]);
    int blue = std::popcount(state.board[1]);
    int empty = std::popcount(state.empty);

    if (red == 0 || (empty == 0 && blue > red)) return INT_MIN + 1000 + red - blue;
    if (blue == 0 || (empty == 0 && red > blue)) return INT_MAX - 1000 - blue + red;

    // return red - blue;

    int material_weight = (empty < BOARD_SIZE * BOARD_SIZE / 3) ? 5 : 1;
    int score = (red - blue) * material_weight;

    const uint64_t CORNERS = 1ll 
        | (1ll << (BOARD_SIZE - 1)) 
        | (1ll << (BOARD_SIZE * BOARD_SIZE - 1)) 
        | (1ll << (BOARD_SIZE * BOARD_SIZE - BOARD_SIZE));

    int red_corners = std::popcount(state.board[0] & CORNERS);
    int blue_corners = std::popcount(state.board[1] & CORNERS);
    score += (red_corners - blue_corners) * 5;

    // int red_mobility = std::popcount(state.get_clones_bitboard(0));
    // int blue_mobility = std::popcount(state.get_clones_bitboard(1));
    // score += (red_mobility - blue_mobility) * 5;

    return score;
}

int Minimax::minimax(State state, int depth, int alpha, int beta) {
    node_count++;

    if (node_count % 100000 == 0 && get_time_spent() > time_limit_ms) {
        time_out = true;
    }

    if (depth == 0) {
        return eval(state);
    }

    std::pair<int, Move> best = { state.turn ? INT_MAX : INT_MIN, {} };

    Move moves[MAX_MOVES];
    int size = state.gen_moves(moves);

    std::stable_partition(moves, moves + size, [&](const Move& m) {
        return m == killers[depth][0] || m == killers[depth][1];
    });

    for (int i = 0; i < size; i++) {
        if (time_out) break;

        Move move = moves[i];
        State new_state = state;
        new_state.make_move(move);
        int score = minimax(std::move(new_state), depth - 1, alpha, beta);

        if (state.turn == 0) {
            if (score > best.first) best = { score, move };
            alpha = std::max(alpha, score);
        } else {
            if (score < best.first) best = { score, move };
            beta = std::min(beta, score);
        }

        if (alpha >= beta) {
            store_killer(move, depth);
            break;
        }
    }

    if (size == 0) {
        State s = state;
        s.turn = !s.turn;
        best.first = minimax(s, depth - 1, alpha, beta);
    }

    return best.first;
}

std::pair<int, Move> Minimax::search(State state, int depth, int alpha=INT_MIN, int beta=INT_MAX) {
    if (depth < 1) {
        exit(-1);
    }

    std::pair<int, Move> best = { state.turn ? INT_MAX : INT_MIN, {} };

    Move moves[MAX_MOVES];
    int size = state.gen_moves(moves);

    std::stable_partition(moves, moves + size, [&](const Move& m) {
        return m == cached_move || m == killers[depth][0] || m == killers[depth][1];
    });

    for (int i = 0; i < size; i++) {
        if (time_out) break;

        Move move = moves[i];
        State new_state = state;
        new_state.make_move(move);
        int score = minimax(std::move(new_state), depth - 1, alpha, beta);

        if (state.turn == 0) {
            if (score > best.first) best = { score, move };
            alpha = std::max(alpha, score);
        } else {
            if (score < best.first) best = { score, move };
            beta = std::min(beta, score);
        }

        if (alpha >= beta) {
            store_killer(move, depth);
            break;
        }
    }

    if (size == 0) {
        State s = state;
        s.turn = !s.turn;
        best = { minimax(s, depth - 1, alpha, beta), {} };
    }

    return best;
}