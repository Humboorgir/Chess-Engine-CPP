#pragma once

#include "Board.h"

class Engine {
   public:
    Move minimax(std::array<std::array<Board::Piece, 8>, 8> position,
                 int depth,
                 bool maximizingPlayer) {
        if (depth == 0)
            return Move{Square{0, 1}, Square{2, 3}};
    };
};