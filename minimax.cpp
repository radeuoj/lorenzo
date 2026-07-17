#include "state.h"
#include "minimax.h"
#include "zobrist.h"

#include <iostream>
#include <climits>
#include <chrono>
#include <algorithm>
#include <bit>
#include <cstring>

static const uint64_t CORNERS = 1ll
    | (1ll << (BOARD_SIZE - 1))
    | (1ll << (BOARD_SIZE * BOARD_SIZE - 1))
    | (1ll << (BOARD_SIZE * BOARD_SIZE - BOARD_SIZE));

static const int PST[49] = {
    30, 15, 12, 10, 12, 15, 30,
    15,  5,  3,  3,  3,  5, 15,
    12,  3, -2, -2, -2,  3, 12,
    10,  3, -2, -5, -2,  3, 10,
    12,  3, -2, -2, -2,  3, 12,
    15,  5,  3,  3,  3,  5, 15,
    30, 15, 12, 10, 12, 15, 30
};

static const float PST_WEIGHT = 0.074f;

static const uint64_t EDGES =
      0b0000000'0000000'0000000'0000000'0000000'0000000'1111111ll
    | 0b1111111'0000000'0000000'0000000'0000000'0000000'0000000ll
    | 0b0000001'0000001'0000001'0000001'0000001'0000001'0000001ll
    | 0b1000000'1000000'1000000'1000000'1000000'1000000'1000000ll;

Minimax::Minimax(int time_limit_ms) {
    this->time_limit_ms = time_limit_ms;
    start = std::chrono::high_resolution_clock::now();
    cached_move = NULL_MOVE;
    tt.clear();
    std::memset(history, 0, sizeof(history));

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

    if (red == 0 || (empty == 0 && blue > red)) { int s = -INF + red - blue; return state.turn ? -s : s; }
    if (blue == 0 || (empty == 0 && red > blue)) { int s = INF - blue + red; return state.turn ? -s : s; }

    const float MAX_PROGRESS = 45;

    float progress = MAX_PROGRESS - empty;
    float material_weight = 3.4 + 3.8 * progress / MAX_PROGRESS;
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
    score += (red_mobility - blue_mobility) * 0.67f;

    float red_pst = 0, blue_pst = 0;
    uint64_t bb = state.board[0];
    while (bb) {
        int sq = std::countr_zero(bb);
        bb &= bb - 1;
        red_pst += PST[sq];
    }
    bb = state.board[1];
    while (bb) {
        int sq = std::countr_zero(bb);
        bb &= bb - 1;
        blue_pst += PST[sq];
    }
    score += (red_pst - blue_pst) * PST_WEIGHT;

    // score += state.turn ? -8 : 8;

    return state.turn ? -(int)score : (int)score;
}

std::pair<int, Move> Minimax::minimax(const State& state, int depth, int alpha, int beta) {
    node_count++;

    if (node_count % 10000 == 0 && get_time_spent() > time_limit_ms) {
        time_out = true;
    }

    if (depth <= 0) {
        return { eval(state), NULL_MOVE };
    }

    const TPRecord* rec = tt.get(state.hash);
    Move tt_move = NULL_MOVE;
    if (rec) {
        tt_move = rec->best;
        if (rec->is_cutoff(depth, alpha, beta)) {
            return { rec->score, rec->best };
        }
    }

    if (depth >= 3 && !time_out && alpha + 1 < beta) {
        int pieces = 49 - std::popcount(state.empty);
        if (pieces < 40) {
            State null_state = state;
            null_state.turn = !null_state.turn;
            null_state.hash ^= ZOBRIST_SIDE;
            int null_score = -minimax(null_state, depth - 1 - 2, -beta, -beta + 1).first;
            if (null_score >= beta) {
                return { null_score, NULL_MOVE };
            }
        }
    }

    int best_score = -INT_MAX;
    Move best_move = NULL_MOVE;
    uint8_t type = TP_UPPER_BOUND;

    Move moves[MAX_MOVES];
    int size = state.gen_moves(moves);

    std::stable_partition(moves, moves + size, [&](const Move& m) {
        return m == tt_move || m == cached_move || m == killers[depth][0] || m == killers[depth][1];
    });

    for (int i = 0; i < size; i++) {
        if (time_out) break;

        Move move = moves[i];
        State new_state = state;
        new_state.make_move(move);
        tt.prefetch(new_state.hash);

        if (depth <= 2 && i > 0 && best_score > -INT_MAX/2) {
            int futility_eval = eval(new_state);
            if (futility_eval + 150 * depth < alpha) continue;
        }

        int score;
        if (depth >= 3 && i > 0) {
            score = -minimax(new_state, depth - 1, -alpha - 1, -alpha).first;
            if (score > alpha && score < beta) {
                score = -minimax(new_state, depth - 1, -beta, -alpha).first;
            }
        } else {
            score = -minimax(new_state, depth - 1, -beta, -alpha).first;
        }

        if (score >= beta) {
            tt.store(state.hash, score, move, depth, TP_LOWER_BOUND);
            store_killer(move, depth);
            int hi = state.turn;
            history[hi][move.from + 1][move.to] += depth * depth;
            if (history[hi][move.from + 1][move.to] > 100000) {
                for (int s = 0; s < 2; s++)
                    for (int f = 0; f < 50; f++)
                        for (int t = 0; t < 49; t++)
                            history[s][f][t] /= 2;
            }
            return { score, move };
        }

        if (score > alpha) {
            type = TP_EXACT;
            alpha = score;
        }

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    if (size == 0) {
        State s = state;
        s.turn = !s.turn;
        s.hash ^= ZOBRIST_SIDE;
        best_score = -minimax(s, depth - 1, -beta, -alpha).first;
    }

    if (!time_out && size > 0) {
        tt.store(state.hash, best_score, best_move, depth, type);
    }

    return { best_score, best_move };
}
