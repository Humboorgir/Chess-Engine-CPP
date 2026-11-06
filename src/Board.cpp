#include "Board.h"

#include <cctype>
#include <cmath>
#include <string>
#include <iostream>

bool Square::operator==(const Square& other) const {
    return file == other.file && rank == other.rank;
}

Board::Board() {
    resetToStartingPosition();
}

void Board::resetToStartingPosition() {
    pieces_.fill({});
    pieces_[0] = {'r', 'n', 'b', 'q', 'k', 'b', 'n', 'r'};
    pieces_[1] = {'p', 'p', 'p', 'p', 'p', 'p', 'p', 'p'};
    pieces_[6] = {'P', 'P', 'P', 'P', 'P', 'P', 'P', 'P'};
    pieces_[7] = {'R', 'N', 'B', 'Q', 'K', 'B', 'N', 'R'};
}

char Board::pieceAt(const Square& square) const {
    return pieces_[square.rank][square.file];
}

static wchar_t pieceGlyph(char piece) {
    switch (piece) {
        case 'K': return L'\u265A';
        case 'Q': return L'\u265B';
        case 'R': return L'\u265C';
        case 'B': return L'\u265D';
        case 'N': return L'\u265E';
        case 'P': return L'\u265F';
        case 'k': return L'\u265A';
        case 'q': return L'\u265B';
        case 'r': return L'\u265C';
        case 'b': return L'\u265D';
        case 'n': return L'\u265E';
        case 'p': return L'\u265F';
        default: return L'\0';
    }
}

bool Board::isWhitePiece(char piece) const {
    return piece >= 'A' && piece <= 'Z';
}

bool Board::isInside(const Square& square) const {
    return square.file >= 0 && square.file < 8 && square.rank >= 0 && square.rank < 8;
}

bool Board::isPathClear(const Square& from, const Square& to) const {
    int fileStep = (to.file > from.file) - (to.file < from.file);
    int rankStep = (to.rank > from.rank) - (to.rank < from.rank);
    int file = from.file + fileStep;
    int rank = from.rank + rankStep;

    while (file != to.file || rank != to.rank) {
        if (pieces_[rank][file] != '\0') {
            return false;
        }
        file += fileStep;
        rank += rankStep;
    }
    return true;
}

bool Board::isLegalMove(const Move& move) const {
    if (!isInside(move.from) || !isInside(move.to) || move.from == move.to) {
        return false;
    }

    char piece = pieceAt(move.from);
    char target = pieceAt(move.to);
    if (piece == '\0') {
        return false;
    }
    if (target != '\0' && isWhitePiece(piece) == isWhitePiece(target)) {
        return false;
    }

    int fileDistance = std::abs(move.to.file - move.from.file);
    int rankDistance = std::abs(move.to.rank - move.from.rank);
    char type = static_cast<char>(std::toupper(static_cast<unsigned char>(piece)));

    switch (type) {
        case 'P': {
            int direction = isWhitePiece(piece) ? -1 : 1;
            int startRank = isWhitePiece(piece) ? 6 : 1;
            if (move.to.file == move.from.file && target == '\0') {
                if (move.to.rank == move.from.rank + direction) return true;
                if (move.from.rank == startRank &&
                    move.to.rank == move.from.rank + 2 * direction &&
                    isPathClear(move.from, move.to)) return true;
            }
            return fileDistance == 1 && move.to.rank == move.from.rank + direction && target != '\0';
        }
        case 'N':
            return (fileDistance == 1 && rankDistance == 2) ||
                   (fileDistance == 2 && rankDistance == 1);
        case 'B':
            return fileDistance == rankDistance && isPathClear(move.from, move.to);
        case 'R':
            return ((fileDistance == 0) != (rankDistance == 0)) && isPathClear(move.from, move.to);
        case 'Q':
            return (fileDistance == rankDistance || fileDistance == 0 || rankDistance == 0) &&
                   isPathClear(move.from, move.to);
        case 'K':
            return fileDistance <= 1 && rankDistance <= 1;
        default:
            return false;
    }
}

void Board::makeMove(const Move& move) {
    char piece = pieces_[move.from.rank][move.from.file];
    pieces_[move.from.rank][move.from.file] = '\0';
    pieces_[move.to.rank][move.to.file] = piece;

    if (piece == 'P' && move.to.rank == 0) pieces_[move.to.rank][move.to.file] = 'Q';
    if (piece == 'p' && move.to.rank == 7) pieces_[move.to.rank][move.to.file] = 'q';
    whiteTurn_ = !whiteTurn_;
}

void Board::handleMousePressed(const sf::Vector2i& mousePosition, int squareSize) {
    Square square{
        mousePosition.x / squareSize,
        mousePosition.y / squareSize
    };
    if (!isInside(square)) return;

    char piece = pieceAt(square);
    if (piece != '\0' && isWhitePiece(piece) == whiteTurn_) {
        selected_ = square;
        dragged_ = square;
        dragPosition_ = sf::Vector2f(
            static_cast<float>(mousePosition.x),
            static_cast<float>(mousePosition.y)
        );
        dragging_ = true;
        updateLegalMoveHighlights(square);
    }
}

void Board::handleMouseMoved(const sf::Vector2i& mousePosition) {
    if (dragging_) {
        dragPosition_ = sf::Vector2f(
            static_cast<float>(mousePosition.x),
            static_cast<float>(mousePosition.y)
        );
    }
}

void Board::updateLegalMoveHighlights(const Square& from) {
        for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            Square to{file, rank};
            Move move{from, to};
            bool isThisMoveLegal = isLegalMove(move);
            if(isThisMoveLegal) legalMoveHighlights_.push_back(to);
        }
    }
}

void Board::handleMouseReleased(const sf::Vector2i& mousePosition, int squareSize) {
    if (!dragging_) return;

    Square target{
        mousePosition.x / squareSize,
        mousePosition.y / squareSize
    };
    if (isInside(target) && dragged_) {
        Move move{*dragged_, target};
        if (isLegalMove(move)) {
            makeMove(move);
        }
    }

    dragging_ = false;
    dragged_.reset();
    selected_.reset();
}

const std::optional<Square>& Board::selectedSquare() const {
    return selected_;
}

bool Board::isSquareHighlighted(const Square& square) const {
                for(const Square& highlight : legalMoveHighlights_) {
                    if(highlight == square) return true;  
                };

                return false;
}

void Board::draw(sf::RenderWindow& window, int squareSize) {
    static sf::Font font;
    static bool fontLoaded = false;
    if (!fontLoaded) {
        const char* fontPaths[] = {
            "C:/Windows/Fonts/seguisym.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/arial.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/Library/Fonts/Arial.ttf"
        };
        for (const char* path : fontPaths) {
            if (font.loadFromFile(path)) {
                fontLoaded = true;
                break;
            }
        }
    }

    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            sf::RectangleShape square(
                sf::Vector2f(static_cast<float>(squareSize), static_cast<float>(squareSize))
            );
            square.setPosition(
                static_cast<float>(file * squareSize),
                static_cast<float>(rank * squareSize)
            );
            square.setFillColor((rank + file) % 2 == 0
                ? sf::Color(238, 238, 210)
                : sf::Color(118, 150, 86));

            if ((selected_ && selected_->file == file && selected_->rank == rank) || isSquareHighlighted(Square{file,rank})) {
                square.setFillColor(sf::Color(246, 246, 130));
            }
  

            window.draw(square);

            if (dragged_ && *dragged_ == Square{file, rank} && dragging_) continue;

            char piece = pieces_[rank][file];
            if (piece != '\0' && fontLoaded) {
                sf::Text text;
                text.setFont(font);
                text.setString(std::wstring(1, pieceGlyph(piece)));
                text.setCharacterSize(squareSize * 72 / 100);
                text.setFillColor(isWhitePiece(piece) ? sf::Color(255, 255, 255)
                                                      : sf::Color(30, 30, 30));
                if (isWhitePiece(piece)) {
                    text.setOutlineColor(sf::Color(20, 20, 20));
                    text.setOutlineThickness(3.f);
                }
                sf::FloatRect bounds = text.getLocalBounds();
                text.setOrigin(bounds.left + bounds.width / 2.f,
                               bounds.top + bounds.height / 2.f);
                text.setPosition(file * squareSize + squareSize / 2.f,
                                 rank * squareSize + squareSize / 2.f);
                window.draw(text);
            }
        }
    }

    if (dragging_ && dragged_) {
        char piece = pieceAt(*dragged_);
        if (piece != '\0' && fontLoaded) {
            sf::Text text;
            text.setFont(font);
            text.setString(std::wstring(1, pieceGlyph(piece)));
            text.setCharacterSize(squareSize * 72 / 100);
            text.setFillColor(isWhitePiece(piece) ? sf::Color(255, 255, 255)
                                                  : sf::Color(30, 30, 30));
            if (isWhitePiece(piece)) {
                text.setOutlineColor(sf::Color(20, 20, 20));
                text.setOutlineThickness(3.f);
            }
            sf::FloatRect bounds = text.getLocalBounds();
            text.setOrigin(bounds.left + bounds.width / 2.f,
                           bounds.top + bounds.height / 2.f);
            text.setPosition(dragPosition_);
            window.draw(text);
        }
    }
}
