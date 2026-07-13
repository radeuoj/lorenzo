#include "state.h"
#include "minimax.h"

#include <iostream>
#include <climits>
#define ff first
#define MP std::make_pair

int eval(State m)
{
    return __builtin_popcountll(m.board[0])-__builtin_popcountll(m.board[1]);
}

int minimax(State state, int depth, int alpha, int beta) {
    if (depth == 0) {
        return eval(state);
    }

    int best = state.turn ? INT_MAX : INT_MIN;

    int start = MOVES_BUF.size();
    int end = state.get_moves();

    for (int i = start; i < end; i++) {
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