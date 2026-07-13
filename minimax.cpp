#include "state.h"
#include "minimax.h"

#include <iostream>
#include <climits>
#define ff first
#define MP std::make_pair

const int INF=INT_MAX/67;

int eval(State m)
{
    return __builtin_popcountll(m.board[0])-__builtin_popcountll(m.board[1]);
}

int miniMAX(State m, int dep, int mn, int mx);

int MINImax(State m, int dep, int mn, int mx)
{
    if(dep==0) return eval(m);
    int best=INF;
    int start = MOVES_BUF.size();
    int end = m.get_moves();

    for(int i = start; i < end; i++)
    {
        Move mv = MOVES_BUF[i];
        State newm = m;
        newm.make_move(mv);
        int score = miniMAX(newm,dep-1,mn,mx);
        best=std::min(best,score);
        mx=std::min(mx,score);
        if(mn>mx) break;
    }

    if (start == end) best = eval(m);

    MOVES_BUF.resize(start);

    return best;
}

int miniMAX(State m, int dep, int mn, int mx)
{
    if(dep==0) return eval(m);
    int best=-INF;
    int start = MOVES_BUF.size();
    int end = m.get_moves();
    for(int i = start; i < end; i++)
    {
        Move mv = MOVES_BUF[i];
        State newm = m;
        newm.make_move(mv);
        int score = MINImax(newm,dep-1,mn,mx);
        best=std::max(best,score);
        mn = std::max(mn,score);
        if (mn > mx) break;
    }

    if (start == end) best = eval(m);
    MOVES_BUF.resize(start);
    return best;
}

std::pair<int,Move> MINImax0(State m, int dep, int mn=-INF, int mx=INF)
{
    std::pair<int,Move> best={INF,{}};
    int start = MOVES_BUF.size();
    int end = m.get_moves();
    for(int i = start; i < end; i++)
    {
        Move mv = MOVES_BUF[i];
        State newm = m;
        newm.make_move(mv);
        int score=miniMAX(newm,dep-1,mn,mx);
        if(score<best.ff) best=MP(miniMAX(newm,dep-1,mn,mx),mv);
        mx=std::min(mx,score);
        if(mn>mx) break;
    }

    MOVES_BUF.resize(start);
    return best;
}

std::pair<int,Move> miniMAX0(State m, int dep, int mn=-INF, int mx=INF)
{
    std::pair<int,Move> best={-INF,{}};
    int start = MOVES_BUF.size();
    int end = m.get_moves();
    for(int i = start; i < end; i++)
    {
        Move mv = MOVES_BUF[i];
        State newm = m;
        newm.make_move(mv);
        int score=MINImax(newm,dep-1,mn,mx);
        if(score>best.ff) best=MP(MINImax(newm,dep-1,mn,mx),mv);
        mn = std::max(mn,score);
        if (mn > mx) break;
    }

    MOVES_BUF.resize(start);
    return best;
}

std::pair<int,Move> start_minimax(State m, int dep)
{
    if(dep==0) return MP(eval(m),Move{-1,-1});
    if(m.turn) return MINImax0(m,dep);
    else return miniMAX0(m,dep);
}
