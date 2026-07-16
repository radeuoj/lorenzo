#include "state.h"
#include "minimax.h"
#include "zobrist.h"

#include <iostream>
#include <climits>
#include <chrono>
#include <algorithm>

static const uint64_t LEFT_COL = 0b0000001'0000001'0000001'0000001'0000001'0000001'0000001ll;
static const uint64_t RIGHT_COL = 0b1000000'1000000'1000000'1000000'1000000'1000000'1000000ll;
static const uint64_t TOP_ROW = 0b1111111'0000000'0000000'0000000'0000000'0000000'0000000ll;
static const uint64_t BOTTOM_ROW = 0b0000000'0000000'0000000'0000000'0000000'0000000'1111111ll;

static inline uint64_t get_neighbors(uint64_t bb) {
    uint64_t cardinal = 0;
    cardinal |= (bb & ~LEFT_COL) >> 1;
    cardinal |= (bb & ~RIGHT_COL) << 1;
    cardinal |= (bb & ~TOP_ROW) >> BOARD_SIZE;
    cardinal |= (bb & ~BOTTOM_ROW) << BOARD_SIZE;
    uint64_t diagonal = 0;
    diagonal |= (bb & ~LEFT_COL & ~TOP_ROW) >> (BOARD_SIZE + 1);
    diagonal |= (bb & ~RIGHT_COL & ~TOP_ROW) >> (BOARD_SIZE - 1);
    diagonal |= (bb & ~LEFT_COL & ~BOTTOM_ROW) << (BOARD_SIZE - 1);
    diagonal |= (bb & ~RIGHT_COL & ~BOTTOM_ROW) << (BOARD_SIZE + 1);
    return cardinal | diagonal;
}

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

    int score = (red - blue) * 25 + state.pst_diff;

    return state.turn ? -score : score;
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

    // null move pruning
    if (depth >= 4 && std::popcount(state.empty) >= 10 && beta < INF - MAX_DEPTH
        && std::popcount(state.board[state.turn]) >= 3) {
        State s = state;
        s.turn = !s.turn;
        s.hash ^= ZOBRIST_SIDE;
        int score = -minimax(s, depth - 1 - 3, -beta, -beta + 1).first;
        if (score >= beta) {
            return { score, NULL_MOVE };
        }
    }

    int best_score = -INT_MAX;
    Move best_move = NULL_MOVE;
    uint8_t type = TP_UPPER_BOUND;

    Move moves[MAX_MOVES];
    int size = state.gen_moves(moves);

    // insertion sort
    int p = 0;
    for (int i = 0; i < size; i++) {
        if (moves[i] == tt_move || moves[i] == cached_move ||
            moves[i] == killers[depth][0] || moves[i] == killers[depth][1]) {
            std::swap(moves[p], moves[i]);
            p++;
        }
    }

    for (int i = p + 1; i < size; i++) {
        Move key = moves[i];
        int key_cap = std::popcount(get_neighbors(1ll << key.to) & state.board[!state.turn]);
        int j = i - 1;
        while (j >= p) {
            int j_cap = std::popcount(get_neighbors(1ll << moves[j].to) & state.board[!state.turn]);
            if (j_cap >= key_cap) break;
            moves[j + 1] = moves[j];
            j--;
        }
        moves[j + 1] = key;
    }

    for (int i = 0; i < size; i++) {
        if (time_out) break;

        Move move = moves[i];
        State new_state = state;
        new_state.make_move(move);
        tt.prefetch(new_state.hash);

        // lmr
        int new_depth = depth - 1;

        int score;
        if (i == 0) {
            score = -minimax(new_state, new_depth, -beta, -alpha).first;
        } else {
            int reduction = 0;
            if (depth >= 3) {
                int cap = std::popcount(get_neighbors(1ll << move.to) & state.board[!state.turn]);
                if (cap == 0) reduction = 1;
            }
            reduction = std::min(reduction, new_depth);

            score = -minimax(new_state, new_depth - reduction, -alpha - 1, -alpha).first;

            if (score > alpha && score < beta) {
                score = -minimax(new_state, new_depth, -beta, -alpha).first;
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
