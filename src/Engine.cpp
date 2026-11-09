#include "Engine.h"

#include <algorithm>
#include <iostream>
#include <limits>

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

Move Engine::findBestMove(const Board& position, int depth) {
    std::vector<Move> moves = position.getAllLegalMoves();
    if (moves.empty())
        return Move{};  // No move is available

    bool enginePlaysWhite = position.isWhiteTurn();
    int bestScore =
        enginePlaysWhite ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

    Move bestMove = moves.front();

    for (const Move& move : moves) {
        Board nextPosition = position;
        nextPosition.makeMove(move);

        int score = minimax(nextPosition, depth - 1, !enginePlaysWhite);

        if (enginePlaysWhite && score > bestScore) {
            bestScore = score;
            bestMove = move;
        }

        if (!enginePlaysWhite && score < bestScore) {
            bestScore = score;
            bestMove = move;
        }
    }

    return bestMove;
}

int Engine::minimax(Board position, int depth, bool maximizingPlayer) const {
    bool whiteToMove = position.isWhiteTurn();
    int mateScore = 10000;

    if (position.isCheckMate(whiteToMove)) {
        return whiteToMove ? -mateScore : mateScore;
    }

    if (depth == 0)
        return evaluate(position.pieces_);

    std::vector<Move> moves = position.getAllLegalMoves();

    // handling stalemate
    if (moves.empty())
        return 0;

    if (maximizingPlayer) {
        int bestScore = std::numeric_limits<int>::min();

        for (const Move& move : moves) {
            Board nextPosition = position;
            nextPosition.makeMove(move);
            std::cout << "Testing move from (" << move.from.rank << "," << move.from.file
                      << ") to (" << move.to.rank << "," << move.to.file << ")";
            int score = minimax(nextPosition, depth - 1, false);
            bestScore = std::max(bestScore, score);
        }

        return bestScore;
    }

    int bestScore = std::numeric_limits<int>::max();

    for (const Move& move : moves) {
        Board nextPosition = position;
        nextPosition.makeMove(move);
        std::cout << "Testing move from (" << move.from.rank << "," << move.from.file << ") to ("
                  << move.to.rank << "," << move.to.file << ")";
        int score = minimax(nextPosition, depth - 1, true);
        bestScore = std::min(bestScore, score);
    }

    return bestScore;
}