#pragma once

#include "board.h"

#include <SFML/Graphics.hpp>
#include <array>
#include <filesystem>
#include <string>

class Game {
    friend class GameTest;
private:
    sf::RenderWindow window;
    sf::Font font;
    sf::Texture tiles;
    Board board;
    int level = 0;
    std::string mine_input = "10";
    std::string message;
    bool editing = false;
    std::mt19937 random{std::random_device{}()};
    std::array<sf::FloatRect, 3> difficulties;
    sf::FloatRect input{{74, 62}, {64, 34}};
    sf::FloatRect random_button{{150, 62}, {114, 34}};
    sf::FloatRect restart;

    void layout();
    float cell_size() const;
    sf::FloatRect field_rect() const;
    bool start_game();
    void click(sf::Vector2i position, sf::Mouse::Button button);
    void handle(const sf::Event& event);
    void text(sf::RenderTarget& target, const std::string& value, float x, float y, unsigned size,
              sf::Color color = sf::Color(30, 30, 30));
    void panel(sf::RenderTarget& target, sf::FloatRect rect, sf::Color color);
    void button(sf::RenderTarget& target, sf::FloatRect rect, const std::string& label, bool selected = false);
    void draw(sf::RenderTarget& target);
    void draw();

public:
    explicit Game(const std::filesystem::path& assets);
    void run();
};
