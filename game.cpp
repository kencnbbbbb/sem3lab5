#include "game.h"

#include <algorithm>
#include <stdexcept>

namespace {
const sf::Color background(235, 235, 235);
const sf::Color surface(215, 215, 215);
const sf::Color muted(90, 90, 90);
const sf::Color accent(45, 100, 160);
const sf::Color green(25, 115, 50);
const sf::Color red(180, 35, 35);
const char* names[] = {"Лёгкий", "Средний", "Сложный"};
}

Game::Game(const std::filesystem::path& assets)
    : window(sf::VideoMode({520, 508}), sf::String(U"Сапёр"),
             sf::Style::Titlebar | sf::Style::Close) {
    if (!font.openFromFile(assets / "NotoSans.ttf"))
        throw std::runtime_error("Cannot load assets/NotoSans.ttf");
    if (!tiles.loadFromFile(assets / "tiles.png") || tiles.getSize() != sf::Vector2u(480, 32))
        throw std::runtime_error("Cannot load 480x32 assets/tiles.png");
    layout();
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
}

void Game::layout() {
    const auto& s = board.get_settings();
    const unsigned width = std::max(520, s.width * 32 + 32);
    const unsigned height = s.height * 32 + 220;
    window.setSize({width, height});
    window.setView(sf::View(sf::FloatRect({0, 0}, {static_cast<float>(width), static_cast<float>(height)})));
    const float button_width = (width - 56.f) / 3.f;
    for (int i = 0; i < 3; ++i)
        difficulties[i] = {{16.f + i * (button_width + 12.f), 16}, {button_width, 34}};
    restart = {{width - 174.f, 62}, {158, 34}};
}
float Game::cell_size() const { return 32.f; }
sf::FloatRect Game::field_rect() const {
    const auto& s = board.get_settings();
    const float w = s.width * cell_size(), h = s.height * cell_size();
    return {{(window.getView().getSize().x - w) / 2.f, 170}, {w, h}};
}
bool Game::start_game() {
    const Settings preset = Settings::difficulty(level);
    try {
        if (mine_input.empty()) throw std::invalid_argument("Empty mine count");
        const int mines = std::stoi(mine_input);
        Settings next{preset.width, preset.height, mines};
        next.validate();
        board.reset(next);
        layout();
        mine_input = std::to_string(mines);
        message.clear();
        editing = false;
        return true;
    } catch (const std::exception&) {
        message = "Введите число мин от 1 до " + std::to_string(preset.width * preset.height - 1);
        return false;
    }
}
void Game::click(sf::Vector2i position, sf::Mouse::Button mouse_button) {
    const sf::Vector2f p = window.mapPixelToCoords(position);
    if (mouse_button == sf::Mouse::Button::Left) {
        editing = input.contains(p);
        if (editing) return;
        for (int i = 0; i < 3; ++i) {
            if (difficulties[i].contains(p)) {
                level = i;
                mine_input = std::to_string(Settings::difficulty(i).mines);
                start_game();
                return;
            }
        }
        if (restart.contains(p)) { start_game(); return; }
        if (random_button.contains(p)) {
            const auto s = Settings::difficulty(level);
            std::uniform_int_distribution<int> count(s.width * s.height / 10, s.width * s.height / 4);
            mine_input = std::to_string(count(random));
            message.clear();
            return;
        }
    }
    const auto field = field_rect();
    if (!field.contains(p)) return;
    const int x = static_cast<int>((p.x - field.position.x) / cell_size());
    const int y = static_cast<int>((p.y - field.position.y) / cell_size());
    const bool control = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl) ||
                         sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RControl);
    if (mouse_button == sf::Mouse::Button::Right ||
        (mouse_button == sf::Mouse::Button::Left && control)) board.toggle_flag(x, y);
    else if (mouse_button == sf::Mouse::Button::Left) board.open(x, y);
}
void Game::handle(const sf::Event& event) {
    if (event.is<sf::Event::Closed>()) window.close();
    if (const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>()) click(mouse->position, mouse->button);
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape) {
            if (editing) editing = false;
            else window.close();
        }
        if (key->code == sf::Keyboard::Key::F2 ||
            (!editing && key->scancode == sf::Keyboard::Scancode::R)) start_game();
        if (editing && key->code == sf::Keyboard::Key::Enter) start_game();
        if (editing && key->code == sf::Keyboard::Key::Backspace && !mine_input.empty()) mine_input.pop_back();
    }
    if (const auto* entered = event.getIf<sf::Event::TextEntered>()) {
        if (editing && entered->unicode >= U'0' && entered->unicode <= U'9' && mine_input.size() < 4)
            mine_input += static_cast<char>(entered->unicode);
    }
}
void Game::text(sf::RenderTarget& target, const std::string& value, float x, float y, unsigned size, sf::Color color) {
    sf::Text label(font, sf::String::fromUtf8(value.begin(), value.end()), size);
    label.setPosition({x, y});
    label.setFillColor(color);
    target.draw(label);
}
void Game::panel(sf::RenderTarget& target, sf::FloatRect rect, sf::Color color) {
    sf::RectangleShape shape(rect.size);
    shape.setPosition(rect.position);
    shape.setFillColor(color);
    target.draw(shape);
}
void Game::button(sf::RenderTarget& target, sf::FloatRect rect, const std::string& label, bool selected) {
    const bool hover = rect.contains(window.mapPixelToCoords(sf::Mouse::getPosition(window)));
    const sf::Color fill = selected ? accent : hover ? sf::Color(200, 200, 200) : surface;
    panel(target, rect, fill);
    text(target, label, rect.position.x + 12, rect.position.y + 5, 16, selected ? sf::Color::White : sf::Color(30, 30, 30));
}
void Game::draw(sf::RenderTarget& target) {
    target.clear(background);
    for (int i = 0; i < 3; ++i) button(target, difficulties[i], names[i], level == i);
    text(target, "Мины:", 16, 68, 16);
    panel(target, input, sf::Color::White);
    text(target, mine_input + (editing ? "|" : ""), 82, 66, 18, editing ? accent : sf::Color(30, 30, 30));
    button(target, random_button, "Случайно"); button(target, restart, "Новая игра", true);

    const auto stats = board.statistics();
    const auto s = board.get_settings();
    text(target, "Флаги: " + std::to_string(stats.flags) + " / " + std::to_string(stats.total), 16, 108, 16);
    text(target, "Открыто: " + std::to_string(stats.opened) + " / " +
         std::to_string(s.width * s.height - s.mines), 270, 108, 16);

    if (!message.empty()) text(target, message, 16, 136, 16, red);
    else if (board.finished()) {
        const bool won = board.get_state() == GameState::Won;
        text(target, std::string(won ? "Победа!" : "Поражение.") + " Найдено мин: " +
             std::to_string(stats.found) + " из " + std::to_string(stats.total), 16, 136, 16, won ? green : red);
    } else if (mine_input != std::to_string(s.mines)) {
        text(target, "Нажмите «Новая игра», чтобы применить число мин.", 16, 136, 16, accent);
    } else {
        text(target, board.get_state() == GameState::Ready ? "Первый ход безопасен." :
             "ЛКМ — открыть, ПКМ — поставить флаг.", 16, 136, 16, muted);
    }

    const auto field = field_rect();
    panel(target, {field.position - sf::Vector2f(3, 3), field.size + sf::Vector2f(6, 6)}, sf::Color(160, 160, 160));
    for (int y = 0; y < s.height; ++y) {
        for (int x = 0; x < s.width; ++x) {
            const int tile = static_cast<int>(board.at(x, y).texture(board.finished()));
            sf::Sprite sprite(tiles, {{tile * 32, 0}, {32, 32}});
            sprite.setScale({cell_size() / 32.f, cell_size() / 32.f});
            sprite.setPosition(field.position + sf::Vector2f(x * cell_size(), y * cell_size()));
            target.draw(sprite);
        }
    }
    text(target, "ЛКМ — открыть   ПКМ / Ctrl+ЛКМ — флаг   R — заново", 16, window.getView().getSize().y - 30, 14, muted);
}
void Game::draw() {
    draw(window);
    window.display();
}
void Game::run() {
    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) handle(*event);
        if (window.isOpen()) draw();
    }
}
