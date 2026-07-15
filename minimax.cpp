#include "state.h"
#include "minimax.h"

#include <iostream>
#include <climits>
#include <chrono>
#include <algorithm>

static const uint64_t CORNERS = 1ll
    | (1ll << (BOARD_SIZE - 1))
    | (1ll << (BOARD_SIZE * BOARD_SIZE - 1))
    | (1ll << (BOARD_SIZE * BOARD_SIZE - BOARD_SIZE));

static const uint64_t EDGES =
      0b0000000'0000000'0000000'0000000'0000000'0000000'1111111ll
    | 0b1111111'0000000'0000000'0000000'0000000'0000000'0000000ll
    | 0b0000001'0000001'0000001'0000001'0000001'0000001'0000001ll
    | 0b1000000'1000000'1000000'1000000'1000000'1000000'1000000ll;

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

int Minimax::eval(const State& state) {
    int red = std::popcount(state.board[0]);
    int blue = std::popcount(state.board[1]);
    int empty = std::popcount(state.empty);

    if (red == 0 || (empty == 0 && blue > red)) return INT_MIN + 1000 + red - blue;
    if (blue == 0 || (empty == 0 && red > blue)) return INT_MAX - 1000 - blue + red;

    const float MAX_PROGRESS = 45;

    float progress = MAX_PROGRESS - empty;
    float material_weight = 2 + 3 * progress / MAX_PROGRESS;
    float score = (red - blue) * material_weight;

    float corner_weight = 3 + 5 * progress / MAX_PROGRESS;
    float red_corners = std::popcount(state.board[0] & CORNERS);
    float blue_corners = std::popcount(state.board[1] & CORNERS);
    score += (red_corners - blue_corners) * corner_weight;

    float red_edges = std::popcount(state.board[0] & EDGES);
    float blue_edges = std::popcount(state.board[1] & EDGES);
    score += (red_edges - blue_edges) * 2;

    float red_mobility = std::popcount(state.get_clones_bitboard(0));
    float blue_mobility = std::popcount(state.get_clones_bitboard(1));
    score += (red_mobility - blue_mobility);

    return score;
}

std::pair<int, Move> Minimax::minimax(const State& state, int depth, int alpha, int beta) {
    node_count++;

    if (node_count % 100000 == 0 && get_time_spent() > time_limit_ms) {
        time_out = true;
    }

    if (depth == 0) {
        return { eval(state), NULL_MOVE };
    }

    if (depth >= 3 && std::popcount(state.board[state.turn]) > 5) {
        State s = state;
        s.turn = !s.turn;
        auto [score, _] = minimax(s, depth - 3, alpha, beta);

        if (state.turn == 0 && score >= beta) return { score, NULL_MOVE };
        else if (state.turn == 1 && score <= alpha) return { score, NULL_MOVE };
    }

    std::pair<int, Move> best = { state.turn ? INT_MAX : INT_MIN, NULL_MOVE };

    Move moves[MAX_MOVES];
    int size = state.gen_moves(moves);

    std::stable_partition(moves, moves + size, [&](const Move& m) {
        return m == cached_move || m == killers[depth][0] || m == killers[depth][1];
    });

    // int kill_count = 0;
    // for (int i = 0; i < size; i++) {
    //     if (moves[i] == cached_move || moves[i] == killers[depth][0] || moves[i] == killers[depth][1]) {
    //         std::swap(moves[i], moves[kill_count]);
    //         kill_count++;
    //     }
    // }

    // int move_scores[MAX_MOVES];
    // for (int i = kill_count; i < size; i++) {
    //     uint64_t zone = state.get_colonization_zone(moves[i].to);
    //     move_scores[i] = std::popcount(zone);
    // }

    // std::stable_sort(moves + kill_count, moves + size, [&](const Move& a, const Move& b) {
    //     int sa = move_scores[&a - moves];
    //     int sb = move_scores[&b - moves];
    //     return sa > sb;
    // });

    for (int i = 0; i < size; i++) {
        if (time_out) break;

        Move move = moves[i];
        State new_state = state;
        new_state.make_move(move);

        int score = minimax(new_state, depth - 1, alpha, beta).first;
        // late move reduction
        // int reduction = 0;
        // if (depth >= 3 && i >= 2) {
        //     reduction = 1 + (depth > 6 ? 1 : 0) + (i > 8 ? 1 : 0);
        // }
        // int new_depth = std::max(depth - 1 - reduction, 0);

        // int score = minimax(new_state, new_depth, alpha, beta).first;

        // if (reduction > 0) {
        //     bool should_research =
        //         (state.turn == 0 && score > alpha) ||
        //         (state.turn == 1 && score < beta);

        //     if (should_research) {
        //         score = minimax(new_state, depth - 1, alpha, beta).first;
        //     }
        // }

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
        auto [score, _] = minimax(s, depth - 1, alpha, beta);
        best.first = score;
    }

    return best;
}
