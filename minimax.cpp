#include "state.h"
#include "minimax.h"

#include <iostream>
#include <climits>
#include <chrono>
#include <stack>
#include <cmath>
#include <algorithm>
#define ff first
#define MP std::make_pair

int time_limit_ms = 500;
std::chrono::high_resolution_clock::time_point start;
bool time_out = false;
int node_count = 0;

const uint64_t CORNERS = 1ll 
        | (1ll << (BOARD_SIZE - 1)) 
        | (1ll << (BOARD_SIZE * BOARD_SIZE - 1)) 
        | (1ll << (BOARD_SIZE * BOARD_SIZE - BOARD_SIZE));

// Move cached_move = { -1, -1 };

// const int MAX_DEPTH = 64;
// Move killers[MAX_DEPTH][2];

// bool is_killer(Move m, int depth) {
//     if (depth >= MAX_DEPTH) return false;
//     return (killers[depth][0].from == m.from && killers[depth][0].to == m.to) ||
//            (killers[depth][1].from == m.from && killers[depth][1].to == m.to);
// }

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

int dx[]= { 0,1,0,-1 };
int dy[]= { 1,0,-1,0 };

const float COEF_EDGE=2.0;
const float COEF_CORNER=2.67;
const float COEF_CC=1.25;

int evalcc(uint64_t m)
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
            if(x==0 || x==BOARD_SIZE-1 ||y==0 || y==BOARD_SIZE-1) count += COEF_EDGE;
            if(CORNERS >> pos & 1) count += COEF_CORNER;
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

int eval(State state) {
    int red = std::popcount(state.board[0]);
    int blue = std::popcount(state.board[1]);
    int empty = std::popcount(state.empty);

    if (red == 0 || (empty == 0 && blue > red)) return INT_MIN + 1000;
    if (blue == 0 || (empty == 0 && red > blue)) return INT_MAX - 1000;

    int material_weight = (empty < BOARD_SIZE * BOARD_SIZE / 3) ? 5 : 1;
    int score = (red - blue) * material_weight;


    int red_corners = std::popcount(state.board[0] & CORNERS);
    int blue_corners = std::popcount(state.board[1] & CORNERS);
    score += (red_corners - blue_corners) * 5;
    score += (evalcc(state.board[0]) - evalcc(state.board[1])) * COEF_CC;
    // score += (dominated_empty(state.board[0]) - dominated_empty(state.board[1]));
    // int red_mobility = __builtin_popcountll(state.get_clones_bitboard(0));
    // int blue_mobility = __builtin_popcountll(state.get_clones_bitboard(1));
    // score += (red_mobility - blue_mobility) * 2;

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

    // std::sort(MOVES_BUF.begin() + start, MOVES_BUF.begin() + end, [depth](Move a, Move b) {
    //     if (is_killer(a, depth)) return true;
    //     if (is_killer(b, depth)) return false;
    //     return true;
    // });

    for (int i = start; i < end; i++) {
        if (node_count % 100000 == 0) {
            auto now = std::chrono::high_resolution_clock::now();
            if (std::chrono::duration_cast<std::chrono::milliseconds>(now - ::start).count() > time_limit_ms) {
                time_out = true;
            }
        }

        if (is_time_out()) {
            break;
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

        if (alpha > beta) {
            // if (depth < MAX_DEPTH) {
            //     if (!(killers[depth][0].from == mv.from && killers[depth][0].to == mv.to)) {
            //         killers[depth][1] = killers[depth][0];
            //         killers[depth][0] = mv;
            //     }
            // }

            break;
        }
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

    // if (cached_move.to != -1) {
    //     MOVES_BUF.push_back(cached_move);
    // }

    // std::sort(MOVES_BUF.begin() + start, MOVES_BUF.begin() + end, [depth](Move a, Move b) {
    //     if (a.from == cached_move.from && a.to == cached_move.to) return true;
    //     else return false;
    // });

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

    // cached_move = best.second;
    return best;
}