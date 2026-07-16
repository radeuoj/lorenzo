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
    // tt.clear();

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

    if (red == 0 || (empty == 0 && blue > red)) return -30000 + red - blue;
    if (blue == 0 || (empty == 0 && red > blue)) return 30000 - blue + red;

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

    // const TPRecord* rec = tt.probe(state.hash);
    // Move tt_move = NULL_MOVE;
    // if (rec) {
    //     tt_move = rec->best;
    //     if (rec->is_cutoff(depth, alpha, beta)) {
    //         return { rec->score, rec->best };
    //     }
    // }

    if (depth >= 3 && std::popcount(state.board[state.turn]) > 5) {
        State s = state;
        s.turn = !s.turn;
        auto [score, _] = minimax(s, depth - 3, alpha, beta);

        if (state.turn == 0 && score >= beta) return { score, NULL_MOVE };
        else if (state.turn == 1 && score <= alpha) return { score, NULL_MOVE };
    }

    std::pair<int, Move> best = { state.turn ? INT_MAX : INT_MIN, NULL_MOVE };
    uint8_t type = (state.turn == 0) ? TP_UPPER_BOUND : TP_LOWER_BOUND;

    Move moves[MAX_MOVES];
    int size = state.gen_moves(moves);

    std::stable_partition(moves, moves + size, [&](const Move& m) {
        return m == cached_move || m == killers[depth][0] || m == killers[depth][1];
    });

    // // Swap TT move to front (highest priority)
    // int next = 0;
    // if (tt_move.from != -1) {
    //     for (int i = 0; i < size; i++) {
    //         if (moves[i] == tt_move) {
    //             std::swap(moves[next], moves[i]);
    //             next++;
    //             break;
    //         }
    //     }
    // }
    // if (cached_move.from != -1) {
    //     for (int i = next; i < size; i++) {
    //         if (moves[i] == cached_move) {
    //             std::swap(moves[next], moves[i]);
    //             next++;
    //             break;
    //         }
    //     }
    // }

    // // Swap killers to positions after TT move
    // for (int k = 0; k < 2; k++) {
    //     if (killers[depth][k].from != -1) {
    //         for (int i = next; i < size; i++) {
    //             if (moves[i] == killers[depth][k]) {
    //                 std::swap(moves[next], moves[i]);
    //                 next++;
    //                 break;
    //             }
    //         }
    //     }
    // }

    for (int i = 0; i < size; i++) {
        if (time_out) break;

        Move move = moves[i];
        State new_state = state;
        new_state.make_move(move);
        // tt.prefetch(new_state.hash);

        int score = minimax(new_state, depth - 1, alpha, beta).first;

        if (state.turn == 0) {
            if (score >= beta) {
                // tt.store(state.hash, score, move, depth, TP_LOWER_BOUND);
                store_killer(move, depth);
                return { score, move };
            }
            if (score > alpha) {
                type = TP_EXACT;
                alpha = score;
            }
            if (score > best.first) best = { score, move };
        } else {
            if (score <= alpha) {
                // tt.store(state.hash, score, move, depth, TP_UPPER_BOUND);
                store_killer(move, depth);
                return { score, move };
            }
            if (score < beta) {
                type = TP_EXACT;
                beta = score;
            }
            if (score < best.first) best = { score, move };
        }
    }

    if (size == 0) {
        State s = state;
        s.turn = !s.turn;
        auto [score, _] = minimax(s, depth - 1, alpha, beta);
        best.first = score;
    }

    // if (!time_out && size > 0) {
    //     tt.store(state.hash, best.first, best.second, depth, type);
    // }

    return best;
}
