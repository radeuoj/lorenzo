#include "state.h"
#include <iostream>
#include <climits>
#define ff first
#define MP std::make_pair

const int INF=INT_MAX/67;

int eval(State m)
{
    return __builtin_popcountll(m.board[0])-__builtin_popcountll(m.board[1]);
}

int miniMAX(State m, int dep);

int MINImax(State m, int dep)
{
    if(dep==0) return eval(m);
    int best=INF;
    for(auto mv:m.get_moves())
    {
        State newm = m;
        newm.make_move(mv);
        best=std::min(best,miniMAX(newm,dep-1));
    }
    return best;
}

int miniMAX(State m, int dep)
{
    if(dep==0) return eval(m);
    int best=-INF;
    for(auto mv:m.get_moves())
    {
        State newm = m;
        newm.make_move(mv);
        best=std::max(best,MINImax(newm,dep-1));
    }
    return best;
}

std::pair<int,Move> MINImax0(State m, int dep)
{
    std::pair<int,Move> best={INF,{}};
    for(auto mv:m.get_moves())
    {
        State newm = m;
        newm.make_move(mv);
        int score=miniMAX(newm,dep-1);
        if(score<best.ff) best=MP(miniMAX(newm,dep-1),mv);
    }
    return best;
}

std::pair<int,Move> miniMAX0(State m, int dep)
{
    std::pair<int,Move> best={-INF,{}};
    for(auto mv:m.get_moves())
    {
        State newm = m;
        newm.make_move(mv);
        int score=MINImax(newm,dep-1);
        if(score>best.ff) best=MP(MINImax(newm,dep-1),mv);
    }
    return best;
}

std::pair<int,Move> start_minimax(State m, int dep)
{
    if(dep==0) return MP(eval(m),Move{-1,-1});
    if(m.turn) return MINImax0(m,dep);
    else return miniMAX0(m,dep);
}
