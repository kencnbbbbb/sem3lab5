#include "game.h"

#include <iostream>
#include <stdexcept>

class GameTest {
private:
    static void check(bool condition, const char* message) {
        if (!condition) throw std::runtime_error(message);
    }
    static void click(Game& game, sf::Vector2i p, sf::Mouse::Button button = sf::Mouse::Button::Left) {
        game.handle(sf::Event::MouseButtonPressed{button, p});
    }
    static void key(Game& game, sf::Keyboard::Key code, sf::Keyboard::Scancode scan = sf::Keyboard::Scancode::Unknown) {
        game.handle(sf::Event::KeyPressed{code, scan, false, false, false, false});
    }
    static sf::Vector2i center(sf::FloatRect rect) {
        return {static_cast<int>(rect.position.x + rect.size.x / 2),
                static_cast<int>(rect.position.y + rect.size.y / 2)};
    }
    static void save_view(Game& game, const std::string& name) {
        sf::RenderTexture image(game.window.getSize());
        game.draw(image);
        image.display();
        check(image.getTexture().copyToImage().saveToFile("build/" + name + ".png"), "Cannot save interface render");
    }
    static void input(Game& game, const std::string& value) {
        click(game, center(game.input));
        for (int i = 0; i < 4; ++i) key(game, sf::Keyboard::Key::Backspace);
        for (char c : value) game.handle(sf::Event::TextEntered{static_cast<char32_t>(c)});
        key(game, sf::Keyboard::Key::Enter);
    }
    static sf::Vector2i cell(const Game& game, int x, int y) {
        const auto p = game.field_rect().position;
        return {static_cast<int>(p.x + (x + .5f) * game.cell_size()),
                static_cast<int>(p.y + (y + .5f) * game.cell_size())};
    }

public:
    static void run() {
        Game game("assets");
        game.draw();
        save_view(game, "interface-easy");
        click(game, {-1, 200}); click(game, {100, 130});
        click(game, {519, 507}, sf::Mouse::Button::Right);
        check(game.board.get_state() == GameState::Ready, "Outside clicks started game");
        click(game, cell(game, 0, 0), sf::Mouse::Button::Right);
        click(game, cell(game, 0, 0));
        check(game.board.get_state() == GameState::Ready && game.board.at(0, 0).is_flagged(), "Flagged first click");
        click(game, cell(game, 0, 0), sf::Mouse::Button::Right);
        click(game, cell(game, 0, 0));
        check(game.board.at(0, 0).is_open() && !game.board.at(0, 0).is_mine(), "Left-click opening");
        game.draw();

        input(game, "9999");
        check(!game.message.empty() && game.board.get_settings().mines == 10, "Invalid mine count");
        game.draw();
        input(game, "0"); check(!game.message.empty(), "Zero mine count");
        input(game, "80");
        check(game.board.get_state() == GameState::Ready && game.board.get_settings().mines == 80, "Custom count input");
        click(game, cell(game, 4, 4));
        check(game.board.get_state() == GameState::Won, "Dense board GUI victory");
        game.draw();
        click(game, center(game.restart));
        check(game.board.get_state() == GameState::Ready, "Button restart after victory");

        for (int level = 0; level < 3; ++level) {
            click(game, center(game.difficulties[level]));
            const auto expected = Settings::difficulty(level);
            check(game.board.get_settings().width == expected.width && game.board.get_settings().mines == expected.mines,
                  "Difficulty selection");
            const auto field = game.field_rect();
            const auto size = game.window.getView().getSize();
            check(field.position.x >= 0 && field.position.x + field.size.x <= size.x &&
                  field.position.y + field.size.y <= size.y - 40, "Field clipped by window");
            check(game.restart.position.x >= game.random_button.position.x + game.random_button.size.x,
                  "Controls overlap after resize");
            game.draw();
            save_view(game, "interface-level-" + std::to_string(level));
        }
        click(game, center(game.random_button));
        const int random_count = std::stoi(game.mine_input);
        check(random_count >= 48 && random_count <= 120, "Random count range");
        check(game.board.get_settings().mines == 99, "Pending setting changed active game");
        click(game, center(game.restart));
        check(game.board.get_settings().mines == random_count, "Random count application");

        game.board = Board({10, 10, 30}, 5);
        click(game, cell(game, 0, 0));
        int mx = -1, my = -1;
        for (int y = 0; y < 10; ++y)
            for (int x = 0; x < 10; ++x) if (game.board.at(x, y).is_mine()) { mx = x; my = y; }
        check(mx >= 0, "Loss fixture missing");
        click(game, cell(game, mx, my));
        check(game.board.get_state() == GameState::Lost, "GUI loss");
        game.draw();
        key(game, sf::Keyboard::Key::R, sf::Keyboard::Scancode::R);
        check(game.board.get_state() == GameState::Ready, "Keyboard restart after loss");

        game.board = Board({10, 10, 30}, 5);
        click(game, cell(game, 0, 0));
        for (int y = 0; y < 10; ++y)
            for (int x = 0; x < 10; ++x)
                if (game.board.at(x, y).is_mine()) click(game, cell(game, x, y), sf::Mouse::Button::Right);
        check(game.board.get_state() == GameState::Won && game.board.statistics().found == 30, "GUI flag victory");
        game.draw();
        key(game, sf::Keyboard::Key::F2);
        check(game.board.get_state() == GameState::Ready, "F2 restart");
        game.handle(sf::Event::Closed{});
        check(!game.window.isOpen(), "Window close event");
        std::cout << "PASS window rendering and SFML event handlers: left/right click, flags, boundaries, mine input, "
                     "difficulties, window resizing, random count, both victories, loss, button/R/F2 restart, close\n";
    }
};

int main() {
    try { GameTest::run(); }
    catch (const std::exception& e) { std::cerr << "FAIL game: " << e.what() << '\n'; return 1; }
}
