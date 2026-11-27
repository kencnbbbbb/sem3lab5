#include "game.h"

#include <algorithm>
#include <stdexcept>

namespace {
const sf::Color background(17, 24, 39);
const sf::Color surface(30, 41, 59);
const sf::Color muted(157, 174, 198);
const sf::Color accent(56, 189, 248);
const sf::Color green(110, 231, 183);
const sf::Color red(253, 164, 175);
const char* names[] = {"Лёгкий", "Средний", "Сложный"};
}

Game::Game(const std::filesystem::path& assets)
    : window(sf::VideoMode({1040, 820}), sf::String(U"Сапёр | Лабораторная №5"),
             sf::Style::Titlebar | sf::Style::Close) {
    if (!font.openFromFile(assets / "NotoSans.ttf"))
        throw std::runtime_error("Cannot load assets/NotoSans.ttf");
    if (!tiles.loadFromFile(assets / "tiles.png") || tiles.getSize() != sf::Vector2u(480, 32))
        throw std::runtime_error("Cannot load 480x32 assets/tiles.png");
    for (int i = 0; i < 3; ++i)
        difficulties[i] = {{28.f + i * 148.f, 100.f}, {140.f, 38.f}};
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
}

float Game::cell_size() const {
    const auto& s = board.get_settings();
    return std::min({40.f, 960.f / s.width, 464.f / s.height});
}
sf::FloatRect Game::field_rect() const {
    const auto& s = board.get_settings();
    const float w = s.width * cell_size(), h = s.height * cell_size();
    return {{(1040.f - w) / 2.f, 284.f + (464.f - h) / 2.f}, {w, h}};
}
bool Game::start_game() {
    const Settings preset = Settings::difficulty(level);
    try {
        if (mine_input.empty()) throw std::invalid_argument("Empty mine count");
        const int mines = std::stoi(mine_input);
        Settings next{preset.width, preset.height, mines};
        next.validate();
        board.reset(next);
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
        if (minus.contains(p) || plus.contains(p)) {
            const int current = mine_input.empty() ? 1 : std::stoi(mine_input);
            const auto s = Settings::difficulty(level);
            mine_input = std::to_string(std::clamp(current + (plus.contains(p) ? 1 : -1),
                                                  1, s.width * s.height - 1));
            message.clear();
            return;
        }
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
void Game::text(const std::string& value, float x, float y, unsigned size, sf::Color color) {
    sf::Text label(font, sf::String::fromUtf8(value.begin(), value.end()), size);
    label.setPosition({x, y});
    label.setFillColor(color);
    window.draw(label);
}
void Game::panel(sf::FloatRect rect, sf::Color color) {
    sf::RectangleShape shape(rect.size);
    shape.setPosition(rect.position);
    shape.setFillColor(color);
    window.draw(shape);
}
void Game::button(sf::FloatRect rect, const std::string& label, bool selected) {
    const bool hover = rect.contains(window.mapPixelToCoords(sf::Mouse::getPosition(window)));
    panel(rect, selected ? sf::Color(14, 116, 144) : hover ? sf::Color(51, 65, 85) : surface);
    text(label, rect.position.x + 12, rect.position.y + 7, 16);
}
void Game::draw() {
    window.clear(background);
    text("САПЁР", 28, 17, 34);
    text("Лабораторная №5  /  Наследование и полиморфизм", 191, 35, 16, muted);
    text("Откройте все безопасные клетки или точно отметьте все мины.", 28, 66, 16, muted);
    for (int i = 0; i < 3; ++i) button(difficulties[i], names[i], level == i);
    text("Мины", 500, 108, 16, muted);
    panel(input, editing ? sf::Color(55, 65, 81) : surface);
    text(mine_input + (editing ? "|" : ""), 578, 107, 18, editing ? accent : sf::Color::White);
    button(minus, "−"); button(plus, "+");
    button(random_button, "Случайно"); button(restart, "Новая игра", true);

    const auto stats = board.statistics();
    const auto s = board.get_settings();
    panel({{28, 159}, {294, 69}}, surface);
    panel({{334, 159}, {294, 69}}, surface);
    panel({{640, 159}, {372, 69}}, surface);
    text("ФЛАГИ / МИНЫ", 43, 168, 12, muted);
    text(std::to_string(stats.flags) + " / " + std::to_string(stats.total), 43, 185, 24, accent);
    text("ОТКРЫТО БЕЗОПАСНЫХ", 349, 168, 12, muted);
    text(std::to_string(stats.opened) + " / " + std::to_string(s.width * s.height - s.mines), 349, 185, 24);
    text("ПОЛЕ / СОСЕДСТВО", 655, 168, 12, muted);
    text(std::to_string(s.width) + " × " + std::to_string(s.height) + "  /  8 соседей", 655, 189, 20);

    if (!message.empty()) text(message, 28, 241, 18, red);
    else if (board.finished()) {
        const bool won = board.get_state() == GameState::Won;
        text(won ? "Победа!" : "Вы открыли мину.", 28, 241, 19, won ? green : red);
        text("Найдено мин флагами: " + std::to_string(stats.found) + " из " + std::to_string(stats.total) +
             ". Новая игра — кнопка или R.", 275, 244, 17, muted);
    } else if (mine_input != std::to_string(s.mines)) {
        text("Новое число мин применится по кнопке «Новая игра».", 28, 241, 18, accent);
    } else {
        text(board.get_state() == GameState::Ready ? "Первое открытие всегда безопасно. Выберите клетку." :
             "Число в клетке показывает количество мин среди восьми соседей.", 28, 241, 18, muted);
    }

    const auto field = field_rect();
    panel({field.position - sf::Vector2f(6, 6), field.size + sf::Vector2f(12, 12)}, surface);
    for (int y = 0; y < s.height; ++y) {
        for (int x = 0; x < s.width; ++x) {
            const int tile = static_cast<int>(board.at(x, y).texture(board.finished()));
            sf::Sprite sprite(tiles, {{tile * 32, 0}, {32, 32}});
            sprite.setScale({cell_size() / 32.f, cell_size() / 32.f});
            sprite.setPosition(field.position + sf::Vector2f(x * cell_size(), y * cell_size()));
            window.draw(sprite);
        }
    }
    text("ЛКМ — открыть     ПКМ / Ctrl+ЛКМ — флаг     R / F2 — новая игра     Esc — выход", 28, 780, 15, muted);
    window.display();
}
void Game::run() {
    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) handle(*event);
        if (window.isOpen()) draw();
    }
}
