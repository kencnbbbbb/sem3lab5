#include "board.h"

#include <functional>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace {
int checks = 0;
void check(bool condition, const std::string& message) {
    ++checks;
    if (!condition) throw std::runtime_error(message);
}
template<class Exception, class Action>
void throws(Action action) {
    bool caught = false;
    try { action(); } catch (const Exception&) { caught = true; }
    check(caught, "Expected exception");
}
void each(const Board& board, const std::function<void(int, int)>& action) {
    const auto s = board.get_settings();
    for (int y = 0; y < s.height; ++y)
        for (int x = 0; x < s.width; ++x) action(x, y);
}
void verify_generation(const Settings& s, unsigned seed, int first_x, int first_y) {
    Board board(s, seed);
    check(board.open(first_x, first_y), "First opening failed");
    check(!board.at(first_x, first_y).is_mine(), "Unsafe first move");
    check(board.get_state() != GameState::Lost, "Lost on first move");
    int mines = 0;
    each(board, [&](int x, int y) {
        const auto& c = board.at(x, y);
        if (c.is_mine()) { ++mines; return; }
        int adjacent = 0;
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx)
                if ((dx || dy) && board.contains(x + dx, y + dy) && board.at(x + dx, y + dy).is_mine()) ++adjacent;
        check(c.adjacent_mines() == adjacent, "Incorrect adjacent mine count");
        check(!c.is_open() || !c.is_mine(), "Flood opened a mine");
    });
    check(mines == s.mines, "Wrong number of unique mines");
}
void verify_flood(const Board& board, int first_x, int first_y, int flag_x = -1, int flag_y = -1) {
    const auto s = board.get_settings();
    std::vector<bool> expected(s.width * s.height, false);
    std::queue<std::pair<int, int>> pending;
    pending.push({first_x, first_y});
    while (!pending.empty()) {
        const auto [x, y] = pending.front(); pending.pop();
        if (!board.contains(x, y) || (x == flag_x && y == flag_y)) continue;
        const auto& c = board.at(x, y);
        if (expected[y * s.width + x] || c.is_mine()) continue;
        expected[y * s.width + x] = true;
        if (c.adjacent_mines() == 0)
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) if (dx || dy) pending.push({x + dx, y + dy});
    }
    int count = 0;
    each(board, [&](int x, int y) {
        check(board.at(x, y).is_open() == expected[y * s.width + x], "Flood region mismatch");
        count += expected[y * s.width + x];
    });
    check(count == board.statistics().opened, "Wrong open cell count");
}
void cells_test() {
    static_assert(std::is_abstract_v<Cells> && std::has_virtual_destructor_v<Cells>);
    for (int number = 0; number <= 8; ++number) {
        auto closed = CellFactory::create(false, number);
        check(!closed->is_open() && closed->texture(false) == Tile::Hidden, "Hidden cell");
        check(closed->toggle_flag() && closed->is_flagged(), "Set flag");
        check(closed->texture(false) == Tile::Flag && !closed->open(), "Flag must block opening");
        check(closed->texture(true) == Tile::WrongFlag, "Wrong flag texture");
        closed->toggle_flag();
        auto open = closed->open();
        check(open && open->is_open(), "Polymorphic transition");
        check(open->expands() == (number == 0), "Polymorphic expansion");
        check(open->texture(false) == static_cast<Tile>(number), "Number texture");
        check(!open->open() && !open->toggle_flag(), "Open cell must be immutable");
        check(open->adjacent_mines() == number, "Preserved number");
        if (number == 0) check(dynamic_cast<OpenEmpty*>(open.get()), "OpenEmpty type");
        else check(dynamic_cast<OpenNumber*>(open.get()), "OpenNumber type");
    }
    auto mine = CellFactory::create(true, 0);
    check(dynamic_cast<ClosedMine*>(mine.get()), "ClosedMine type");
    check(mine->texture(true) == Tile::Mine, "Revealed mine");
    mine->toggle_flag();
    check(mine->texture(true) == Tile::CorrectFlag, "Correct flag");
    mine->toggle_flag();
    auto open = mine->open();
    check(dynamic_cast<OpenMine*>(open.get()) && open->is_mine(), "OpenMine type");
    check(open->texture(false) == Tile::Exploded, "Explosion texture");
    throws<std::invalid_argument>([] { ClosedNumber c(0); });
    throws<std::invalid_argument>([] { OpenNumber c(9); });
}
void settings_test() {
    for (auto s : {Settings{1, 9, 1}, Settings{41, 9, 1}, Settings{9, 1, 1},
                   Settings{9, 31, 1}, Settings{9, 9, 0}, Settings{9, 9, 81}})
        throws<std::invalid_argument>([&] { Board board(s); });
    throws<std::invalid_argument>([] { Settings::difficulty(3); });
    throws<std::invalid_argument>([] { Settings::difficulty(-1); });
    check(Settings::difficulty(0).width == 9 && Settings::difficulty(0).mines == 10, "Easy settings");
    check(Settings::difficulty(1).height == 16 && Settings::difficulty(1).mines == 40, "Medium settings");
    check(Settings::difficulty(2).width == 30 && Settings::difficulty(2).mines == 99, "Hard settings");
}
void deferred_test() {
    Board b({}, 44);
    b.toggle_flag(8, 8);
    check(!b.open(8, 8), "Opening flagged cell before generation");
    check(b.get_state() == GameState::Ready && b.statistics().found == 0, "Premature generation");
    each(b, [&](int x, int y) { check(!b.at(x, y).is_mine(), "Mine before first move"); });
    b.open(0, 0);
    check(b.at(8, 8).is_flagged(), "Pre-generation flag lost");
    check(b.statistics().flags == 1, "Flag counter lost");
    Board identical({}, 44); identical.open(0, 0);
    each(b, [&](int x, int y) { check(b.at(x, y).is_mine() == identical.at(x, y).is_mine(), "Flags change generation"); });
    Board other({}, 45); other.open(0, 0);
    int differences = 0;
    each(b, [&](int x, int y) { differences += b.at(x, y).is_mine() != other.at(x, y).is_mine(); });
    check(differences > 0, "Different seeds must produce different fields");
}
void boundaries_test() {
    Board b({}, 1);
    for (const auto& position : {std::pair{-1, 0}, {0, -1}, {9, 0}, {0, 9}, {1000, 1000}}) {
        const int x = position.first, y = position.second;
        check(!b.open(x, y) && !b.toggle_flag(x, y), "Out of range input accepted");
        throws<std::out_of_range>([&] { b.at(x, y); });
    }
    check(b.get_state() == GameState::Ready, "Invalid click starts game");
}
void generation_test() {
    for (unsigned seed = 0; seed < 120; ++seed) {
        for (int level = 0; level < 3; ++level) {
            const auto s = Settings::difficulty(level);
            verify_generation(s, seed, seed % s.width, (seed * 3) % s.height);
        }
        verify_generation({2, 2, 3}, seed, seed % 2, (seed / 2) % 2);
        verify_generation({40, 30, 1}, seed, seed % 40, seed % 30);
    }
}
void flood_test() {
    for (unsigned seed = 0; seed < 60; ++seed) {
        Board b({15, 12, 10}, seed); b.open(0, 0); verify_flood(b, 0, 0);
    }
    Board probe({15, 12, 10}, 6); probe.open(0, 0);
    int fx = -1, fy = -1;
    each(probe, [&](int x, int y) {
        if ((x || y) && probe.at(x, y).is_open()) { fx = x; fy = y; }
    });
    check(fx >= 0, "Flood fixture missing");
    Board b({15, 12, 10}, 6); b.toggle_flag(fx, fy); b.open(0, 0);
    verify_flood(b, 0, 0, fx, fy);
    check(b.at(fx, fy).is_flagged() && !b.at(fx, fy).is_open(), "Flood ignores flags");
    b.toggle_flag(fx, fy); b.open(fx, fy);
    check(b.at(fx, fy).is_open(), "Unflagged cell does not open");
}
void flag_test() {
    Board b({10, 10, 30}, 5); b.open(0, 0);
    check(b.get_state() == GameState::Playing, "Flag fixture already finished");
    int x = -1, y = -1;
    each(b, [&](int cx, int cy) { if (!b.at(cx, cy).is_open()) { x = cx; y = cy; } });
    check(x >= 0 && b.toggle_flag(x, y), "Flag placement");
    check(b.statistics().flags == 1, "Flag count");
    check(!b.open(x, y) && !b.at(x, y).is_open(), "Flagged opening");
    check(b.toggle_flag(x, y) && !b.at(x, y).is_flagged(), "Flag removal");
    check(b.statistics().flags == 0, "Flag removal count");
    check(!b.toggle_flag(0, 0) && !b.open(0, 0), "Open cell input");
}
void safe_victory_test() {
    Board b({10, 10, 30}, 5); b.open(0, 0);
    each(b, [&](int x, int y) { if (!b.at(x, y).is_mine()) b.open(x, y); });
    check(b.get_state() == GameState::Won && b.statistics().opened == 70, "Safe-cell victory");
    check(b.statistics().found == 0 && b.statistics().total == 30, "Win statistics without flags");
    check(!b.open(9, 9) && !b.toggle_flag(9, 9), "Moves after victory");
}
void flag_victory_test() {
    Board b({10, 10, 30}, 5); b.open(0, 0);
    int sx = -1, sy = -1;
    each(b, [&](int x, int y) { if (!b.at(x, y).is_mine() && !b.at(x, y).is_open()) { sx = x; sy = y; } });
    check(sx >= 0, "Incorrect flag fixture missing");
    b.toggle_flag(sx, sy);
    each(b, [&](int x, int y) { if (b.at(x, y).is_mine()) b.toggle_flag(x, y); });
    check(b.statistics().found == 30 && b.statistics().flags == 31, "Flag statistics");
    check(b.get_state() == GameState::Playing, "Extra incorrect flag permits victory");
    b.toggle_flag(sx, sy);
    check(b.get_state() == GameState::Won, "Correct-flag victory");
    check(b.statistics().opened < 70, "Flag victory requires opening all safe cells");
    check(b.statistics().found == 30 && b.statistics().flags == 30, "Final found mines");
}
void loss_test() {
    Board b({10, 10, 30}, 5); b.open(0, 0);
    std::vector<std::pair<int, int>> mines;
    int sx = -1, sy = -1;
    each(b, [&](int x, int y) {
        if (b.at(x, y).is_mine()) mines.push_back({x, y});
        else if (!b.at(x, y).is_open()) { sx = x; sy = y; }
    });
    check(sx >= 0, "Loss fixture missing");
    const auto [fx, fy] = mines[0]; const auto [mx, my] = mines[1];
    b.toggle_flag(fx, fy); b.toggle_flag(sx, sy); b.open(mx, my);
    check(b.get_state() == GameState::Lost, "Mine opening must lose");
    check(b.statistics().found == 1 && b.statistics().flags == 2 && b.statistics().total == 30, "Final loss statistics");
    check(b.at(mx, my).texture(true) == Tile::Exploded, "Explosion rendering");
    check(b.at(fx, fy).texture(true) == Tile::CorrectFlag, "Correct flag rendering");
    check(b.at(sx, sy).texture(true) == Tile::WrongFlag, "Wrong flag rendering");
    check(!b.open(sx, sy) && !b.toggle_flag(sx, sy), "Moves after loss");
    b.reset(Settings::difficulty(2));
    check(b.get_state() == GameState::Ready && b.statistics().opened == 0 && b.statistics().flags == 0, "Reset after loss");
    b.open(0, 0); check(!b.at(0, 0).is_mine(), "Safe restart");
}
void restart_test() {
    Board b({2, 2, 3}, 7); b.open(1, 1);
    check(b.get_state() == GameState::Won, "Dense board victory");
    b.reset(Settings::difficulty(1));
    check(b.get_state() == GameState::Ready && b.statistics().total == 40 && b.statistics().opened == 0, "Reset after victory");
    each(b, [&](int x, int y) { check(!b.at(x, y).is_open() && !b.at(x, y).is_flagged() && !b.at(x, y).is_mine(), "Stale reset cell"); });
    throws<std::invalid_argument>([&] { b.reset({1, 1, 1}); });
    check(b.get_settings().mines == 40 && b.get_state() == GameState::Ready, "Invalid reset changed state");
}
void stress_test() {
    std::mt19937 rng(2026);
    for (int round = 0; round < 180; ++round) {
        Board b(Settings::difficulty(round % 3), rng());
        for (int move = 0; move < 500; ++move) {
            const auto s = b.get_settings();
            const int x = static_cast<int>(rng() % (s.width + 2)) - 1;
            const int y = static_cast<int>(rng() % (s.height + 2)) - 1;
            if (rng() % 2) b.open(x, y); else b.toggle_flag(x, y);
            const auto stats = b.statistics();
            check(stats.found <= stats.flags && stats.found <= stats.total, "Stress statistics");
            check(stats.opened >= 0 && stats.opened <= s.width * s.height - s.mines, "Stress opened count");
        }
    }
}
}
int main() {
    const std::pair<const char*, std::function<void()>> tests[] = {
        {"Cell inheritance and polymorphism", cells_test}, {"Settings and difficulties", settings_test},
        {"Deferred generation, flags, randomness", deferred_test}, {"Out-of-field input", boundaries_test},
        {"Generation, unique mines, safe first move, neighbours: 600 fields", generation_test},
        {"Flood fill and flagged boundaries", flood_test}, {"Flags and repeated input", flag_test},
        {"Victory by opening safe cells", safe_victory_test}, {"Victory by exact flags", flag_victory_test},
        {"Loss, statistics, reveal and restart", loss_test}, {"Restart after victory", restart_test},
        {"Stress: 90000 actions", stress_test}
    };
    int failed = 0;
    for (const auto& [name, test] : tests) {
        try { test(); std::cout << "PASS " << name << '\n'; }
        catch (const std::exception& e) { ++failed; std::cerr << "FAIL " << name << ": " << e.what() << '\n'; }
    }
    std::cout << checks << " checks; " << failed << " failed groups\n";
    return failed ? 1 : 0;
}
