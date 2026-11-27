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
    sf::FloatRect input{{566, 100}, {86, 38}};
    sf::FloatRect minus{{660, 100}, {36, 38}};
    sf::FloatRect plus{{702, 100}, {36, 38}};
    sf::FloatRect random_button{{748, 100}, {122, 38}};
    sf::FloatRect restart{{882, 100}, {130, 38}};

    float cell_size() const;
    sf::FloatRect field_rect() const;
    bool start_game();
    void click(sf::Vector2i position, sf::Mouse::Button button);
    void handle(const sf::Event& event);
    void text(const std::string& value, float x, float y, unsigned size,
              sf::Color color = sf::Color(232, 238, 247));
    void panel(sf::FloatRect rect, sf::Color color);
    void button(sf::FloatRect rect, const std::string& label, bool selected = false);
    void draw();

public:
    explicit Game(const std::filesystem::path& assets);
    void run();
};
