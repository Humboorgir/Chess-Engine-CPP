#include "Engine.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>

#include "Board.h"

int Engine::evaluate(const Board::Position& position) {
    int score = 0;
    // position => white's winning
    // negative => black's winning
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            char piece = position[rank][file];
            if (piece == '\0')
                continue;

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
            const bool isPieceWhite = std::isupper(static_cast<unsigned char>(piece));
            const char pieceType =
                static_cast<char>(std::toupper(static_cast<unsigned char>(piece)));
            int bonus = 0;
            if (pieceType == 'N' || pieceType == 'B') {
                // The four central squares get the largest bonus; corners get none.
                const int distanceFromCenter = std::abs(2 * file - 7) + std::abs(2 * rank - 7);
                bonus += (14 - distanceFromCenter) * 2;
            }

            if (pieceType == 'P') {
                const int advancement = isPieceWhite ? 6 - rank : rank - 1;
                bonus += advancement * 4;
            }

            score += isPieceWhite ? bonus : -bonus;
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

    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();

    for (const Move& move : moves) {
        Board nextPosition = position;
        nextPosition.makeMove(move);

        int score = minimax(nextPosition, depth - 1, !enginePlaysWhite, alpha, beta);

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

int Engine::minimax(Board position, int depth, bool maximizingPlayer, int alpha, int beta) const {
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
            // std::cout << "Testing move from (" << move.from.rank << "," << move.from.file
            //           << ") to (" << move.to.rank << "," << move.to.file << ")";
            int score = minimax(nextPosition, depth - 1, false, alpha, beta);
            bestScore = std::max(bestScore, score);

            alpha = std::max(alpha, bestScore);
            if (alpha >= beta)
                break;
        }

        return bestScore;
    }

    int bestScore = std::numeric_limits<int>::max();

    for (const Move& move : moves) {
        Board nextPosition = position;
        nextPosition.makeMove(move);
        // std::cout << "Testing move from (" << move.from.rank << "," << move.from.file << ") to ("
        //           << move.to.rank << "," << move.to.file << ")";
        int score = minimax(nextPosition, depth - 1, true, alpha, beta);
        bestScore = std::min(bestScore, score);
        beta = std::min(beta, bestScore);

        if (alpha >= beta)
            break;
    }

    return bestScore;
}