#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "Board.h"

class Engine {
   public:
    static int evaluate(const Board::Position& position);
    Move findBestMove(const Board& position, int depth);
    int minimax(Board position, int depth, bool maximizingPlayer, int alpha, int beta) const;

   private:
    enum class Bound : unsigned char {
        None,
        Exact,
        Lower,
        Upper
    };

    struct TranspositionEntry {
        std::uint64_t key = 0;
        int depth = -1;
        int score = 0;
        Bound bound = Bound::None;
        Move bestMove{};
    };

    static constexpr std::size_t transpositionTableSize_ = 1U << 18;
    mutable std::vector<TranspositionEntry> transpositionTable_ =
        std::vector<TranspositionEntry>(transpositionTableSize_);

    int search(Board position,
               int depth,
               bool maximizingPlayer,
               int alpha,
               int beta,
               int ply) const;
    int quiescence(Board position,
                   bool maximizingPlayer,
                   int alpha,
                   int beta,
                   int ply,
                   int quiescenceDepth) const;
    std::uint64_t positionKey(const Board& position, bool maximizingPlayer) const;
};