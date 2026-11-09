#include "Board.h"

#include <cctype>
#include <cmath>
#include <iostream>
#include <string>

#include "Engine.h"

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
        case 'K':
            return L'\u265A';
        case 'Q':
            return L'\u265B';
        case 'R':
            return L'\u265C';
        case 'B':
            return L'\u265D';
        case 'N':
            return L'\u265E';
        case 'P':
            return L'\u265F';
        case 'k':
            return L'\u265A';
        case 'q':
            return L'\u265B';
        case 'r':
            return L'\u265C';
        case 'b':
            return L'\u265D';
        case 'n':
            return L'\u265E';
        case 'p':
            return L'\u265F';
        default:
            return L'\0';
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
    // TODO: Removing the stars causes errors, investigate this (prob a CPP
    // subject I need to study ) Can't take king
    if (target == *"k" || target == *"K")
        return false;

    int fileDistance = std::abs(move.to.file - move.from.file);
    int rankDistance = std::abs(move.to.rank - move.from.rank);
    char type = static_cast<char>(std::toupper(static_cast<unsigned char>(piece)));

    // Does this specific move, follow the pieces movement rules?
    bool followsMovementRules = false;
    switch (type) {
        case 'P': {
            int direction = isWhitePiece(piece) ? -1 : 1;
            int startRank = isWhitePiece(piece) ? 6 : 1;
            if (move.to.file == move.from.file && target == '\0') {
                if (move.to.rank == move.from.rank + direction)
                    followsMovementRules = true;
                else if (move.from.rank == startRank &&
                         move.to.rank == move.from.rank + 2 * direction &&
                         isPathClear(move.from, move.to))
                    followsMovementRules = true;
            } else {
                followsMovementRules = fileDistance == 1 &&
                                       move.to.rank == move.from.rank + direction && target != '\0';
            }
            break;
        }
        case 'N':
            followsMovementRules = (fileDistance == 1 && rankDistance == 2) ||
                                   (fileDistance == 2 && rankDistance == 1);
            break;
        case 'B':
            followsMovementRules = fileDistance == rankDistance && isPathClear(move.from, move.to);
            break;
        case 'R':
            followsMovementRules =
                ((fileDistance == 0) != (rankDistance == 0)) && isPathClear(move.from, move.to);
            break;
        case 'Q':
            followsMovementRules =
                (fileDistance == rankDistance || fileDistance == 0 || rankDistance == 0) &&
                isPathClear(move.from, move.to);
            break;
        case 'K':
            followsMovementRules = fileDistance <= 1 && rankDistance <= 1;
            break;
        default:
            return false;
    }

    if (!followsMovementRules)
        return false;

    // Simulate making a move, after the move's been made, your king cannot be in check.
    // Suppose your king is in check, making a move MUST protect the king and undo the check
    // Suppose your king is NOT in check, making a move CANNOT put your king inside check.
    bool movingWhite = isWhitePiece(piece);
    Board boardAfterMove = *this;
    boardAfterMove.makeMove(move);
    return !boardAfterMove.isKingInCheck(movingWhite);
}

std::vector<Move> Board::getAllLegalMoves() const {
    std::vector<Move> allLegalMoves{};
    for (int fromRank = 0; fromRank < 8; fromRank++) {
        for (int fromFile = 0; fromFile < 8; fromFile++) {
            char piece = pieces_[fromRank][fromFile];
            if (piece == '\0' || isWhitePiece(piece) != whiteTurn_)
                continue;

            for (int toRank = 0; toRank < 8; toRank++) {
                for (int toFile = 0; toFile < 8; toFile++) {
                    Move move{Square{fromFile, fromRank}, Square{toFile, toRank}};
                    if (isLegalMove(move))
                        allLegalMoves.push_back(move);
                }
            }
        }
    }

    return allLegalMoves;
}

bool Board::isWhiteTurn() const {
    return whiteTurn_;
};

void Board::makeMove(const Move& move) {
    resetLegalMoveHighlights();
    char piece = pieces_[move.from.rank][move.from.file];
    pieces_[move.from.rank][move.from.file] = '\0';
    pieces_[move.to.rank][move.to.file] = piece;

    if (piece == 'P' && move.to.rank == 0)
        pieces_[move.to.rank][move.to.file] = 'Q';
    if (piece == 'p' && move.to.rank == 7)
        pieces_[move.to.rank][move.to.file] = 'q';
    whiteTurn_ = !whiteTurn_;
}

void Board::handleMousePressed(const sf::Vector2i& mousePosition, int squareSize) {
    Square square{mousePosition.x / squareSize, mousePosition.y / squareSize};
    if (!isInside(square))
        return;

    char piece = pieceAt(square);
    if (piece != '\0' && isWhitePiece(piece) == whiteTurn_) {
        selected_ = square;
        dragged_ = square;
        dragPosition_ =
            sf::Vector2f(static_cast<float>(mousePosition.x), static_cast<float>(mousePosition.y));
        dragging_ = true;
        updateLegalMoveHighlights(square);
    }
}

void Board::handleMouseMoved(const sf::Vector2i& mousePosition) {
    if (dragging_) {
        dragPosition_ =
            sf::Vector2f(static_cast<float>(mousePosition.x), static_cast<float>(mousePosition.y));
    }
}

void Board::updateLegalMoveHighlights(const Square& from) {
    resetLegalMoveHighlights();
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            Square to{file, rank};
            Move move{from, to};
            bool isThisMoveLegal = isLegalMove(move);
            if (isThisMoveLegal)
                legalMoveHighlights_.push_back(to);
        }
    }
}

void Board::resetLegalMoveHighlights() {
    legalMoveHighlights_.clear();
}

void Board::handleMouseReleased(const sf::Vector2i& mousePosition, int squareSize) {
    if (!dragging_)
        return;

    Square target{mousePosition.x / squareSize, mousePosition.y / squareSize};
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
    for (const Square& highlight : legalMoveHighlights_) {
        if (highlight == square)
            return true;
    };

    return false;
}

bool Board::isSquareAttacked(const Square& square, bool byWhite) const {
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            char piece = pieces_[rank][file];
            if (piece == '\0' || isWhitePiece(piece) != byWhite)
                continue;

            Square from{file, rank};
            int fileDistance = std::abs(square.file - from.file);
            int rankDistance = std::abs(square.rank - from.rank);
            char type = static_cast<char>(std::toupper(static_cast<unsigned char>(piece)));

            switch (type) {
                case 'P': {
                    int direction = byWhite ? -1 : 1;
                    if (fileDistance == 1 && square.rank == from.rank + direction)
                        return true;
                    break;
                }
                case 'N':
                    if ((fileDistance == 1 && rankDistance == 2) ||
                        (fileDistance == 2 && rankDistance == 1))
                        return true;
                    break;
                case 'B':
                    if (fileDistance == rankDistance && fileDistance > 0 &&
                        isPathClear(from, square))
                        return true;
                    break;
                case 'R':
                    if (((fileDistance == 0) != (rankDistance == 0)) && isPathClear(from, square))
                        return true;
                    break;
                case 'Q':
                    if ((fileDistance == rankDistance || fileDistance == 0 || rankDistance == 0) &&
                        (fileDistance > 0 || rankDistance > 0) && isPathClear(from, square))
                        return true;
                    break;
                case 'K':
                    if ((fileDistance > 0 || rankDistance > 0) && fileDistance <= 1 &&
                        rankDistance <= 1)
                        return true;
                    break;
            }
        }
    }

    return false;
}

bool Board::isKingInCheck(bool white) const {
    char king = white ? 'K' : 'k';
    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            if (pieces_[rank][file] == king)
                return isSquareAttacked(Square{file, rank}, !white);
        }
    }

    return false;
}

// TODO (IMPORTANT / HAS PRIORITY) optimize the code below. instead of brute-forcing use a
// better method.
bool Board::isCheckMate(bool isWhiteTurn) const {
    if (!isKingInCheck(isWhiteTurn))
        return false;

    for (int fromRank = 0; fromRank < 8; ++fromRank) {
        for (int fromFile = 0; fromFile < 8; ++fromFile) {
            char piece = pieces_[fromRank][fromFile];

            if (piece == '\0' || isWhitePiece(piece) != isWhiteTurn)
                continue;

            for (int toRank = 0; toRank < 8; ++toRank) {
                for (int toFile = 0; toFile < 8; ++toFile) {
                    Move move{Square{fromFile, fromRank}, Square{toFile, toRank}};

                    if (isLegalMove(move))
                        return false;
                }
            }
        }
    }

    return true;
}

void Board::draw(sf::RenderWindow& window, int squareSize, Board& board) {
    static sf::Font font;
    static bool fontLoaded = false;
    if (!fontLoaded) {
        const char* fontPaths[] = {"C:/Windows/Fonts/seguisym.ttf",
                                   "C:/Windows/Fonts/segoeui.ttf",
                                   "C:/Windows/Fonts/arial.ttf",
                                   "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                                   "/Library/Fonts/Arial.ttf"};
        for (const char* path : fontPaths) {
            if (font.loadFromFile(path)) {
                fontLoaded = true;
                break;
            }
        }
    }

    // Drawing evaluation bar
    int evaluation = Engine::evaluate(pieces_);
    float barHeight = static_cast<float>(squareSize * 8);
    float barX = static_cast<float>(squareSize * 8 + 5.f);
    float barY = 0.f;
    float actualBarWidth = 36.f;

    float normalized = static_cast<float>(std::clamp(evaluation, -1000, 1000)) / 1000.f;

    float whiteHeight = barHeight * (0.5f + normalized / 2.f);
    float blackHeight = barHeight - whiteHeight;

    // black part
    sf::RectangleShape blackBar(sf::Vector2f(actualBarWidth, blackHeight));
    blackBar.setPosition(barX, barY);
    blackBar.setFillColor(sf::Color(35, 35, 35));
    window.draw(blackBar);

    // white part
    sf::RectangleShape whiteBar(sf::Vector2f(actualBarWidth, whiteHeight));
    whiteBar.setPosition(barX, barY + blackHeight);
    whiteBar.setFillColor(sf::Color(235, 235, 235));
    window.draw(whiteBar);

    // center marker
    sf::RectangleShape centerLine(sf::Vector2f(actualBarWidth, 2.f));
    centerLine.setPosition(barX, barY + barHeight / 2.f - 1.f);
    centerLine.setFillColor(sf::Color(120, 120, 120));
    window.draw(centerLine);

    bool whiteKingInCheck = isKingInCheck(true);
    bool blackKingInCheck = isKingInCheck(false);

    bool checkMate = isCheckMate(whiteTurn_);

    for (int rank = 0; rank < 8; ++rank) {
        for (int file = 0; file < 8; ++file) {
            sf::RectangleShape square(
                sf::Vector2f(static_cast<float>(squareSize), static_cast<float>(squareSize)));
            square.setPosition(static_cast<float>(file * squareSize),
                               static_cast<float>(rank * squareSize));
            square.setFillColor((rank + file) % 2 == 0 ? sf::Color(238, 238, 210)
                                                       : sf::Color(118, 150, 86));
            char piece = pieces_[rank][file];
            if ((piece == 'K' && whiteKingInCheck) || (piece == 'k' && blackKingInCheck))
                square.setFillColor(sf::Color(246, 246, 130));

            if ((selected_ && selected_->file == file && selected_->rank == rank))
                square.setFillColor(sf::Color(246, 246, 130));

            window.draw(square);
            // Displaying legal moves
            if (isSquareHighlighted(Square{file, rank})) {
                sf::CircleShape dot(squareSize * 13 / 100);
                sf::FloatRect bounds = dot.getLocalBounds();
                dot.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
                dot.setPosition(file * squareSize + squareSize / 2.f,
                                rank * squareSize + squareSize / 2.f);
                //  TODO: change color
                dot.setFillColor((rank + file) % 2 == 0 ? sf::Color(140, 140, 140)
                                                        : sf::Color(90, 90, 90));
                window.draw(dot);
            }

            if (dragged_ && *dragged_ == Square{file, rank} && dragging_)
                continue;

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
                text.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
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
            text.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
            text.setPosition(dragPosition_);
            window.draw(text);
        }
    }
    if (checkMate) {
        const sf::Vector2u windowSize = window.getSize();
        const sf::Vector2f center{(windowSize.x) / 2.f, (windowSize.y) / 2.f};
        const sf::Vector2f boxSize{400.f, 200.f};

        sf::RectangleShape gameOverScreen(boxSize);
        gameOverScreen.setOrigin(boxSize.x / 2.f, boxSize.y / 2.f);
        gameOverScreen.setPosition(center);
        gameOverScreen.setFillColor(sf::Color::White);

        sf::Text checkMateMessage;
        checkMateMessage.setFont(font);
        checkMateMessage.setString("Game Over! " +
                                   std::string(whiteKingInCheck ? "Black won." : "White won."));
        checkMateMessage.setCharacterSize(36);
        checkMateMessage.setFillColor(sf::Color(34, 34, 34));

        const sf::FloatRect textBounds = checkMateMessage.getLocalBounds();
        checkMateMessage.setOrigin(textBounds.left + textBounds.width / 2.f,
                                   textBounds.top + textBounds.height / 2.f);
        checkMateMessage.setPosition(center);

        window.draw(gameOverScreen);
        window.draw(checkMateMessage);
    }
    static Engine engine;
    bool isCalculating = false;
    if (!whiteTurn_ && isCalculating == false) {
        isCalculating = true;
        Move engineMove = engine.findBestMove(board, 4);
        std::cout << "Making final move: " << engineMove.from.rank << engineMove.from.file << " to "
                  << engineMove.to.rank << engineMove.to.file;
        board.makeMove(engineMove);
        isCalculating = false;
    }
}
