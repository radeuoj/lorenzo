#include "state.h"
#include "minimax.h"
#include "zobrist.h"

#include <iostream>
#include <climits>
#include <chrono>
#include <algorithm>

static const int PST[49] = {
    30, 15, 12, 10, 12, 15, 30,
    15,  2,  5,  5,  5,  2, 15,
    12,  2,  5,  5,  5,  2, 12,
    10,  2,  5,  4,  5,  2, 10,
    12,  2,  5,  5,  5,  2, 12,
    15,  2,  5,  5,  5,  2, 15,
    30, 15, 12, 10, 12, 15, 30,
};

Minimax::Minimax(int time_limit_ms) {
    this->time_limit_ms = time_limit_ms;
    start = std::chrono::high_resolution_clock::now();
    cached_move = NULL_MOVE;
    tt.clear();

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

    float score = (red - blue) * 25;

    {
        uint64_t r = state.board[0];
        uint64_t b = state.board[1];
        float pst_r = 0, pst_b = 0;
        while (r) { int sq = __builtin_ctzll(r); pst_r += PST[sq]; r &= r - 1; }
        while (b) { int sq = __builtin_ctzll(b); pst_b += PST[sq]; b &= b - 1; }
        score += (pst_r - pst_b);
    }

    {
        float red_mob = std::popcount(state.get_clones_bitboard(0));
        float blue_mob = std::popcount(state.get_clones_bitboard(1));
        score += (red_mob - blue_mob) * 0.5;
    }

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

    if (depth >= 4 && !time_out && (alpha + 1 < beta)) {
        int pieces = 49 - std::popcount(state.empty);
        if (pieces < 39) {
            State s = state;
            s.turn = !s.turn;
            s.hash ^= ZOBRIST_SIDE;
            int null_score = -minimax(s, depth - 1 - 2, -beta, -beta + 1).first;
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

    // Ensure TT move is at index 0
    if (tt_move != NULL_MOVE) {
        for (int i = 0; i < size; i++) {
            if (moves[i] == tt_move) {
                std::swap(moves[0], moves[i]);
                break;
            }
        }
    }

    // Partition remaining for killers and cached
    if (size > 1) {
        std::stable_partition(moves + 1, moves + size, [&](const Move& m) {
            return m == cached_move || m == killers[depth][0] || m == killers[depth][1];
        });
    }

    for (int i = 0; i < size; i++) {
        if (time_out) break;

        Move move = moves[i];
        State new_state = state;
        new_state.make_move(move);
        tt.prefetch(new_state.hash);

        // Futility pruning: at shallow depths, skip losing moves
        if (depth <= 2 && i > 0 && alpha > -INF + 1000) {
            int futil_score = -eval(new_state) + depth * 50;
            if (futil_score < alpha) continue;
        }

        int score;
        if (i == 0) {
            score = -minimax(new_state, depth - 1, -beta, -alpha).first;
        } else {
            score = -minimax(new_state, depth - 1, -alpha - 1, -alpha).first;
            if (score > alpha && score < beta) {
                score = -minimax(new_state, depth - 1, -beta, -alpha).first;
            }
        }

        if (score >= beta) {
            tt.store(state.hash, score, move, depth, TP_LOWER_BOUND);
            store_killer(move, depth);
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
