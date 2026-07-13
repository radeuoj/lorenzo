#include "state.h"
#include "minimax.h"

#include <iostream>
#include <climits>
#include <chrono>
#include <queue>
#define ff first
#define MP std::make_pair
#define uint8_t int

int time_limit_ms = 500;

std::chrono::high_resolution_clock::time_point start;

void set_time_limit(int ms) {
    time_limit_ms = ms;
}

float BONUS=0.5;
float BONUS_CORNER=0.67;

int dx[]={0,1,0,-1};
int dy[]={1,0,-1,0};
int evalm(uint64_t m)
{
    /*float score=__builtin_popcountll(m);
    uint64_t all=LEFT_COL|RIGHT_COL|TOP_ROW|BOTTOM_ROW;
    score+=__builtin_popcountll(all&m)*BONUS;
    uint64_t all2=LEFT_COL^RIGHT_COL^TOP_ROW^BOTTOM_ROW;
    all2=~all2;
    all2 &= all;
    score+=__builtin_popcountll(all2&m)*BONUS_CORNER;
    return score;*/
    uint64_t vis=0;
    std::queue<uint8_t> q;
    int score=0;
    for(uint8_t i=0;i<BOARD_SIZE*BOARD_SIZE;++i)
    {
        if(vis>>i&1) continue;
        int cnt=0;
        vis|=1ll<<i;
        q.push(i);
        while(!q.empty())
        {
            ++cnt;
            uint8_t u=q.front();
            q.pop();
            for(uint8_t d=0;d<4;++d)
            {
                if(d==0&&u%BOARD_SIZE==BOARD_SIZE-1) continue;
                if(d==1&&u/BOARD_SIZE==BOARD_SIZE-1) continue;
                if(d==2&&u%BOARD_SIZE==0) continue;
                if(d==3&&u/BOARD_SIZE==0) continue;
                uint8_t v=u+dx[d]*BOARD_SIZE+dy[d];
                if(vis>>v&1) continue;
                q.push(v);
            }
        }
        score+=cnt*cnt;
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
            return 0x4747;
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

    start = std::chrono::high_resolution_clock::now();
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