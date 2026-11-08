#include "Engine.h"

#include "Board.h"

int Engine::evaluate(const Board::Position& position) {
    int score = 0;
    // position => white's winning
    // negative => black's winning
    for (const auto& rank : position) {
        for (char piece : rank) {
            switch (piece) {
                case 'P':
                    score += 100;
                    break;
                case 'N':
                case 'B':
                    score += 300;
                    break;
                case 'R':
                    score += 500;
                    break;
                case 'Q':
                    score += 900;
                    break;
                case 'p':
                    score -= 100;
                    break;
                case 'n':
                case 'b':
                    score -= 300;
                    break;
                case 'r':
                    score -= 500;
                    break;
                case 'q':
                    score -= 900;
                    break;
            }
        }
    }
    return score;
}

Move Engine::minimax(Board::Position position, int depth, bool maximizingPlayer) {
    if (depth == 0)
        return Move{Square{0, 1}, Square{2, 3}};
}