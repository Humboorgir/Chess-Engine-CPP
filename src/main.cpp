#include <SFML/Graphics.hpp>

#include "Board.h"

int main() {
    constexpr int squareSize = 100;
    constexpr int boardSize = squareSize * 8;

    sf::RenderWindow window(
        sf::VideoMode(boardSize, boardSize),
        "Chess Board",
        sf::Style::Titlebar | sf::Style::Close
    );
    window.setFramerateLimit(60);

    Board board;

    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            } else if (event.type == sf::Event::MouseButtonPressed &&
                       event.mouseButton.button == sf::Mouse::Left) {
                board.handleMousePressed(
                    sf::Mouse::getPosition(window),
                    squareSize
                );
            } else if (event.type == sf::Event::MouseButtonReleased &&
                       event.mouseButton.button == sf::Mouse::Left) {
                board.handleMouseReleased(
                    sf::Mouse::getPosition(window),
                    squareSize
                );
            } else if (event.type == sf::Event::MouseMoved) {
                board.handleMouseMoved(
                    sf::Mouse::getPosition(window)
                );
            }
        }

        window.clear(sf::Color::Black);
        board.draw(window, squareSize);
        window.display();
    }

    return 0;
}
