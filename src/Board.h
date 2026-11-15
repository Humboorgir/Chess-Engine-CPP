#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct Square {
    int file = 0;
    int rank = 0;

    bool operator==(const Square& other) const;
};

struct Move {
    Square from;
    Square to;
};

class Board {
   public:
    Board();

    void handleKeyPressed(sf::Keyboard::Key key);
    void handleMousePressed(const sf::Vector2i& mousePosition, int squareSize);
    void handleMouseReleased(const sf::Vector2i& mousePosition, int squareSize);
    void handleMouseMoved(const sf::Vector2i& mousePosition);
    void draw(sf::RenderWindow& window, int squareSize, Board& board);

    const std::optional<Square>& selectedSquare() const;
    const std::optional<Move>& lastMove() const;
    using Piece = char;
    using Position = std::array<std::array<Piece, 8>, 8>;
    Position pieces_{};
    std::vector<Move> getAllLegalMoves() const;
    void makeMove(const Move& move);
    bool isWhiteTurn() const;
    bool isCheckMate(bool isWhiteTurn) const;

   private:
    struct PositionSnapshot {
        Position pieces;
        bool whiteTurn;
        bool whiteKingSideCastle;
        bool whiteQueenSideCastle;
        bool blackKingSideCastle;
        bool blackQueenSideCastle;
        std::optional<Move> lastMove;
    };

    std::optional<Square> selected_;
    std::optional<Square> dragged_;
    std::optional<Move> lastMove_;
    std::vector<Square> legalMoveHighlights_;
    sf::Vector2f dragPosition_;
    bool dragging_ = false;
    bool whiteTurn_ = true;
    bool whiteKingSideCastle_ = true;
    bool whiteQueenSideCastle_ = true;
    bool blackKingSideCastle_ = true;
    bool blackQueenSideCastle_ = true;
    std::shared_ptr<std::vector<PositionSnapshot>> moveHistory_;
    std::size_t historyIndex_ = 0;

    Piece pieceAt(const Square& square) const;
    bool isWhitePiece(Piece piece) const;
    bool isInside(const Square& square) const;
    bool isPathClear(const Square& from, const Square& to) const;
    bool canCastle(bool white, bool kingSide) const;
    bool isAtLatestMove() const;
    bool isLastMoveSquare(const Square& square) const;
    bool isLegalMove(const Move& move) const;
    bool isSquareHighlighted(const Square& square) const;
    bool isSquareAttacked(const Square& square, bool byWhite) const;
    bool isKingInCheck(bool white) const;
    PositionSnapshot capturePosition() const;
    void restorePosition(const PositionSnapshot& snapshot);
    void applyMove(const Move& move);
    void updateLegalMoveHighlights(const Square& from);
    void resetLegalMoveHighlights();
    void resetToStartingPosition();

    friend class Engine;
};
