#pragma once

#include "Board.h"

class Engine {
   public:
    static int evaluate(const Board::Position& position);
    Move minimax(std::array<std::array<Board::Piece, 8>, 8> position,
                 int depth,
                 bool maximizingPlayer);
};