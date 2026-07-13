#pragma once

#include "state.h"

void set_time_limit(int ms);
std::pair<int, Move> start_minimax(State state, int depth, int alpha, int beta);