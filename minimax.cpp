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

void set_start_time() {
    start = std::chrono::high_resolution_clock::now();
}

void set_time_limit(int ms) {
    time_limit_ms = ms;
}

float BONUS=0.5;
float BONUS_CORNER=0.67;

int dx[]= { 0,1,0,-1 };
int dy[]= { 1,0,-1,0 };

bool is_time_out() {
    return time_out;
}

int evalm(uint64_t m)
{
    int score = 0;

    for (int i = 0; i < BOARD_SIZE * BOARD_SIZE; i++) {
        if (!(m & (1ll << i))) continue;

        int count = 0;
        std::stack<int> s;
        s.push(i);
        m ^= (1ll << i);

        while (!s.empty()) {
            int pos = s.top();
            s.pop();
            count++;

            int x = pos / BOARD_SIZE;
            int y = pos % BOARD_SIZE;
            for (int d = 0; d < 4; d++) {
                int nx = x + dx[d];
                int ny = y + dy[d];

                if (nx < 0 || ny < 0 || nx >= BOARD_SIZE || ny >= BOARD_SIZE)
                    continue;

                int npos = nx * BOARD_SIZE + ny;

                if (!(m & (1ll << npos))) continue;

                s.push(npos);
                m ^= (1ll << npos);
            }
        }

        score += std::pow(count, 1.5);
    }

    return score;
}

int eval(State m)
{
    return evalm(m.board[0])-evalm(m.board[1]);
}

int minimax(State state, int depth, int alpha, int beta) {
    if (depth == 0) {
        return eval(state);
    }

    int best = state.turn ? INT_MAX : INT_MIN;

    int start = MOVES_BUF.size();
    int end = state.get_moves();

    for (int i = start; i < end; i++) {
        auto now = std::chrono::high_resolution_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - ::start).count() > time_limit_ms) {
            time_out = true;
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

    if (start == end) best = 0;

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