#pragma once

#include "state.h"

std::pair<int, Move> start_minimax(State state, int depth, int alpha, int beta);