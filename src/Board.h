#pragma once

#include <SFML/Graphics.hpp>
#include <array>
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

    void handleMousePressed(const sf::Vector2i& mousePosition, int squareSize);
    void handleMouseReleased(const sf::Vector2i& mousePosition, int squareSize);
    void handleMouseMoved(const sf::Vector2i& mousePosition);
    void draw(sf::RenderWindow& window, int squareSize, Board& board);

    const std::optional<Square>& selectedSquare() const;
    using Piece = char;
    using Position = std::array<std::array<Piece, 8>, 8>;
    Position pieces_{};
    std::vector<Move> getAllLegalMoves() const;
    void makeMove(const Move& move);
    bool isWhiteTurn() const;
    bool isCheckMate(bool isWhiteTurn) const;

   private:
    std::optional<Square> selected_;
    std::optional<Square> dragged_;
    std::vector<Square> legalMoveHighlights_;
    sf::Vector2f dragPosition_;
    bool dragging_ = false;
    bool whiteTurn_ = true;

    Piece pieceAt(const Square& square) const;
    bool isWhitePiece(Piece piece) const;
    bool isInside(const Square& square) const;
    bool isPathClear(const Square& from, const Square& to) const;
    bool isLegalMove(const Move& move) const;
    bool isSquareHighlighted(const Square& square) const;
    bool isSquareAttacked(const Square& square, bool byWhite) const;
    bool isKingInCheck(bool white) const;
    void updateLegalMoveHighlights(const Square& from);
    void resetLegalMoveHighlights();
    void resetToStartingPosition();
};
