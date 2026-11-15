#include "Engine.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <limits>
#include <utility>

namespace {

constexpr int kMateScore = 30000;
constexpr int kMaximumQuiescenceDepth = 8;

int pieceValue(char piece) {
    switch (static_cast<char>(std::toupper(static_cast<unsigned char>(piece)))) {
        case 'P':
            return 100;
        case 'N':
        case 'B':
            return 300;
        case 'R':
            return 500;
        case 'Q':
            return 900;
        default:
            return 0;
    }
}

bool isPromotion(const Board& position, const Move& move) {
    const char piece = position.pieces_[move.from.rank][move.from.file];
    return (piece == 'P' && move.to.rank == 0) || (piece == 'p' && move.to.rank == 7);
}

int scoreToTable(int score, int ply) {
    if (score > kMateScore - 1000)
        return score + ply;
    if (score < -kMateScore + 1000)
        return score - ply;
    return score;
}

int scoreFromTable(int score, int ply) {
    if (score > kMateScore - 1000)
        return score - ply;
    if (score < -kMateScore + 1000)
        return score + ply;
    return score;
}

int distanceToEdge(const Square& square) {
    return std::min({square.file, 7 - square.file, square.rank, 7 - square.rank});
}

bool isPassedPawn(const Board::Position& position, int file, int rank, bool white) {
    const char enemyPawn = white ? 'p' : 'P';
    for (int enemyRank = 0; enemyRank < 8; ++enemyRank) {
        for (int enemyFile = std::max(0, file - 1); enemyFile <= std::min(7, file + 1);
             ++enemyFile) {
            if (position[enemyRank][enemyFile] == enemyPawn &&
                (white ? enemyRank < rank : enemyRank > rank)) {
                return false;
            }
        }
    }
    return true;
}

bool isPassedPawnPush(const Board& position, const Move& move) {
    const char piece = position.pieces_[move.from.rank][move.from.file];
    if (move.from.file != move.to.file)
        return false;

    if (piece == 'P')
        return 6 - move.from.rank >= 3 &&
               isPassedPawn(position.pieces_, move.from.file, move.from.rank, true);
    if (piece == 'p')
        return move.from.rank - 1 >= 3 &&
               isPassedPawn(position.pieces_, move.from.file, move.from.rank, false);
    return false;
}

int moveOrderingScore(const Board& position, const Move& move, const Move& preferredMove) {
    int score = move.from == preferredMove.from && move.to == preferredMove.to ? 2000000 : 0;
    const char movingPiece = position.pieces_[move.from.rank][move.from.file];
    const char targetPiece = position.pieces_[move.to.rank][move.to.file];
    if (targetPiece != '\0')
        score += 1000000 + pieceValue(targetPiece) * 16 - pieceValue(movingPiece);
    if (isPromotion(position, move))
        score += 1500000;
    return score;
}

void orderMoves(std::vector<Move>& moves, const Board& position, const Move& preferredMove = {}) {
    std::stable_sort(moves.begin(), moves.end(), [&position, &preferredMove](const Move& left,
                                                                            const Move& right) {
        return moveOrderingScore(position, left, preferredMove) >
               moveOrderingScore(position, right, preferredMove);
    });
}

}  // namespace

int Engine::evaluate(const Board::Position& position) {
    int score = 0;
    int whiteBishops = 0;
    int blackBishops = 0;
    int whiteKnights = 0;
    int blackKnights = 0;
    int whiteNonKingPieces = 0;
    int blackNonKingPieces = 0;
    bool whiteHasRookOrQueen = false;
    bool blackHasRookOrQueen = false;
    Square whiteKing{};
    Square blackKing{};
    bool foundWhiteKing = false;
    bool foundBlackKing = false;

    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            const char piece = position[rank][file];
            if (piece == '\0')
                continue;

            const bool isWhite = std::isupper(static_cast<unsigned char>(piece));
            const char type = static_cast<char>(std::toupper(static_cast<unsigned char>(piece)));
            int bonus = 0;

            if (type == 'K') {
                if (isWhite) {
                    whiteKing = Square{file, rank};
                    foundWhiteKing = true;
                } else {
                    blackKing = Square{file, rank};
                    foundBlackKing = true;
                }
            } else {
                score += isWhite ? pieceValue(piece) : -pieceValue(piece);
                if (isWhite)
                    ++whiteNonKingPieces;
                else
                    ++blackNonKingPieces;
                if (type == 'B') {
                    if (isWhite)
                        ++whiteBishops;
                    else
                        ++blackBishops;
                } else if (type == 'N') {
                    if (isWhite)
                        ++whiteKnights;
                    else
                        ++blackKnights;
                } else if (type == 'R' || type == 'Q') {
                    if (isWhite)
                        whiteHasRookOrQueen = true;
                    else
                        blackHasRookOrQueen = true;
                }
            }

            if (type == 'N' || type == 'B') {
                const int distanceFromCenter = std::abs(2 * file - 7) + std::abs(2 * rank - 7);
                bonus += (14 - distanceFromCenter) * 2;
            }

            if (type == 'P') {
                const int advancement = isWhite ? 6 - rank : rank - 1;
                bonus += advancement * 4;
                if (isPassedPawn(position, file, rank, isWhite))
                    bonus += advancement * advancement * 8;
            }

            score += isWhite ? bonus : -bonus;
        }
    }

    const bool whiteHasMatingMaterial = whiteHasRookOrQueen || whiteBishops >= 2 ||
                                        (whiteBishops >= 1 && whiteKnights >= 1);
    const bool blackHasMatingMaterial = blackHasRookOrQueen || blackBishops >= 2 ||
                                        (blackBishops >= 1 && blackKnights >= 1);

    if (foundWhiteKing && foundBlackKing) {
        const int kingDistance = std::abs(whiteKing.file - blackKing.file) +
                                 std::abs(whiteKing.rank - blackKing.rank);
        const int kingProximityBonus = (14 - kingDistance) * 8;

        if (whiteHasMatingMaterial && blackNonKingPieces == 0) {
            score += (3 - distanceToEdge(blackKing)) * 30 + kingProximityBonus;
        } else if (blackHasMatingMaterial && whiteNonKingPieces == 0) {
            score -= (3 - distanceToEdge(whiteKing)) * 30 + kingProximityBonus;
        }

        if (blackNonKingPieces == 0 || whiteNonKingPieces == 0) {
            for (int rank = 0; rank < 8; ++rank) {
                for (int file = 0; file < 8; ++file) {
                    const char piece = position[rank][file];
                    if (piece != 'P' && piece != 'p')
                        continue;

                    const bool isWhite = piece == 'P';
                    if ((isWhite && blackNonKingPieces != 0) ||
                        (!isWhite && whiteNonKingPieces != 0) ||
                        !isPassedPawn(position, file, rank, isWhite)) {
                        continue;
                    }

                    const Square king = isWhite ? whiteKing : blackKing;
                    const int distance =
                        std::abs(king.file - file) + std::abs(king.rank - rank);
                    const int supportBonus = std::max(0, 8 - distance) * 5;
                    score += isWhite ? supportBonus : -supportBonus;
                }
            }
        }
    }

    return score;
}

Move Engine::findBestMove(const Board& position, int depth) {
    std::vector<Move> moves = position.getAllLegalMoves();
    if (moves.empty())
        return Move{};

    const bool enginePlaysWhite = position.isWhiteTurn();
    const int infinity = std::numeric_limits<int>::max();
    int bestScore = enginePlaysWhite ? -infinity : infinity;
    Move bestMove = moves.front();
    int alpha = -infinity;
    int beta = infinity;

    const std::uint64_t key = positionKey(position, enginePlaysWhite);
    const std::size_t tableIndex = key & (transpositionTableSize_ - 1);
    Move tableMove{};
    const TranspositionEntry& rootEntry = transpositionTable_[tableIndex];
    if (rootEntry.bound != Bound::None && rootEntry.key == key)
        tableMove = rootEntry.bestMove;

    orderMoves(moves, position, tableMove);

    for (const Move& move : moves) {
        Board nextPosition = position;
        nextPosition.applyMove(move);
        const int score = search(nextPosition, depth - 1, !enginePlaysWhite, alpha, beta, 1);

        if ((enginePlaysWhite && score > bestScore) || (!enginePlaysWhite && score < bestScore)) {
            bestScore = score;
            bestMove = move;
        }

        if (enginePlaysWhite)
            alpha = std::max(alpha, bestScore);
        else
            beta = std::min(beta, bestScore);
    }

    transpositionTable_[tableIndex] =
        TranspositionEntry{key, depth, scoreToTable(bestScore, 0), Bound::Exact, bestMove};
    return bestMove;
}

int Engine::minimax(Board position,
                    int depth,
                    bool maximizingPlayer,
                    int alpha,
                    int beta) const {
    return search(std::move(position), depth, maximizingPlayer, alpha, beta, 0);
}

int Engine::search(Board position,
                   int depth,
                   bool maximizingPlayer,
                   int alpha,
                   int beta,
                   int ply) const {
    if (depth <= 0)
        return quiescence(std::move(position), maximizingPlayer, alpha, beta, ply, 0);

    const int originalAlpha = alpha;
    const int originalBeta = beta;
    const std::uint64_t key = positionKey(position, maximizingPlayer);
    const std::size_t tableIndex = key & (transpositionTableSize_ - 1);
    TranspositionEntry& entry = transpositionTable_[tableIndex];
    Move tableMove{};

    if (entry.bound != Bound::None && entry.key == key) {
        tableMove = entry.bestMove;
        if (entry.depth >= depth) {
            const int score = scoreFromTable(entry.score, ply);
            if (entry.bound == Bound::Exact)
                return score;
            if (entry.bound == Bound::Lower)
                alpha = std::max(alpha, score);
            else if (entry.bound == Bound::Upper)
                beta = std::min(beta, score);
            if (alpha >= beta)
                return score;
        }
    }

    std::vector<Move> moves = position.getAllLegalMoves();
    if (moves.empty()) {
        if (!position.isKingInCheck(position.isWhiteTurn()))
            return 0;
        return position.isWhiteTurn() ? -kMateScore + ply : kMateScore - ply;
    }

    orderMoves(moves, position, tableMove);

    int bestScore = maximizingPlayer ? std::numeric_limits<int>::min()
                                     : std::numeric_limits<int>::max();
    Move bestMove = moves.front();
    for (const Move& move : moves) {
        Board nextPosition = position;
        nextPosition.applyMove(move);
        const int score =
            search(nextPosition, depth - 1, !maximizingPlayer, alpha, beta, ply + 1);

        if ((maximizingPlayer && score > bestScore) || (!maximizingPlayer && score < bestScore)) {
            bestScore = score;
            bestMove = move;
        }

        if (maximizingPlayer)
            alpha = std::max(alpha, bestScore);
        else
            beta = std::min(beta, bestScore);
        if (alpha >= beta)
            break;
    }

    Bound bound = Bound::Exact;
    if (bestScore <= originalAlpha)
        bound = Bound::Upper;
    else if (bestScore >= originalBeta)
        bound = Bound::Lower;

    if (entry.bound == Bound::None || entry.key != key || depth >= entry.depth) {
        entry = TranspositionEntry{key, depth, scoreToTable(bestScore, ply), bound, bestMove};
    }

    return bestScore;
}

int Engine::quiescence(Board position,
                       bool maximizingPlayer,
                       int alpha,
                       int beta,
                       int ply,
                       int quiescenceDepth) const {
    const bool whiteToMove = position.isWhiteTurn();
    const bool inCheck = position.isKingInCheck(whiteToMove);
    std::vector<Move> moves = position.getAllLegalMoves();

    if (moves.empty()) {
        if (!inCheck)
            return 0;
        return whiteToMove ? -kMateScore + ply : kMateScore - ply;
    }

    const int standPat = evaluate(position.pieces_);
    if (!inCheck) {
        if (maximizingPlayer) {
            if (standPat >= beta)
                return standPat;
            alpha = std::max(alpha, standPat);
        } else {
            if (standPat <= alpha)
                return standPat;
            beta = std::min(beta, standPat);
        }
        if (quiescenceDepth >= kMaximumQuiescenceDepth)
            return standPat;

        moves.erase(std::remove_if(moves.begin(),
                                   moves.end(),
                                   [&position](const Move& move) {
                                       return position.pieces_[move.to.rank][move.to.file] == '\0' &&
                                              !isPromotion(position, move) &&
                                              !isPassedPawnPush(position, move);
                                   }),
                    moves.end());
        if (moves.empty())
            return standPat;
    } else if (quiescenceDepth >= kMaximumQuiescenceDepth) {
        return standPat;
    }

    orderMoves(moves, position);

    int bestScore = standPat;
    if (inCheck) {
        bestScore =
            maximizingPlayer ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    }

    for (const Move& move : moves) {
        Board nextPosition = position;
        nextPosition.applyMove(move);
        const int score = quiescence(
            nextPosition, !maximizingPlayer, alpha, beta, ply + 1, quiescenceDepth + 1);

        if (maximizingPlayer) {
            bestScore = std::max(bestScore, score);
            alpha = std::max(alpha, bestScore);
        } else {
            bestScore = std::min(bestScore, score);
            beta = std::min(beta, bestScore);
        }
        if (alpha >= beta)
            break;
    }

    return bestScore;
}

std::uint64_t Engine::positionKey(const Board& position, bool maximizingPlayer) const {
    std::uint64_t key = 14695981039346656037ULL;
    const auto add = [&key](std::uint64_t value) {
        key ^= value;
        key *= 1099511628211ULL;
    };

    for (const auto& rank : position.pieces_) {
        for (char piece : rank)
            add(static_cast<unsigned char>(piece));
    }
    add(position.isWhiteTurn() ? 1 : 0);
    add(maximizingPlayer ? 1 : 0);

    unsigned char castlingRights = 0;
    castlingRights |= position.whiteKingSideCastle_ ? 1 : 0;
    castlingRights |= position.whiteQueenSideCastle_ ? 2 : 0;
    castlingRights |= position.blackKingSideCastle_ ? 4 : 0;
    castlingRights |= position.blackQueenSideCastle_ ? 8 : 0;
    add(castlingRights);
    return key;
}
