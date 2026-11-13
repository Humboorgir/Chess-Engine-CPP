#pragma once

#include "Board.h"

class Engine {
   public:
    static int evaluate(const Board::Position& position);
    Move findBestMove(const Board& position, int depth);
    int minimax(Board position, int depth, bool maximizingPlayer, int alpha, int beta) const;
};