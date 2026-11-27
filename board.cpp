#include "board.h"

#include <algorithm>
#include <stdexcept>

void Settings::validate() const {
    if (width < 2 || width > 40 || height < 2 || height > 30 || mines < 1 || mines >= width * height)
        throw std::invalid_argument("Field: 2..40 columns, 2..30 rows; mines: 1..cells-1");
}
Settings Settings::difficulty(int level) {
    switch (level) {
        case 0: return {9, 9, 10};
        case 1: return {16, 16, 40};
        case 2: return {30, 16, 99};
        default: throw std::invalid_argument("Difficulty must be 0..2");
    }
}

Board::Board(Settings settings, std::uint32_t seed) : random(seed) { reset(settings); }
void Board::reset(Settings new_settings) {
    new_settings.validate();
    settings = new_settings;
    cells.clear();
    for (int i = 0; i < settings.width * settings.height; ++i)
        cells.push_back(std::make_unique<ClosedEmpty>());
    state = GameState::Ready;
    opened = 0;
}
int Board::index(int x, int y) const { return y * settings.width + x; }
bool Board::contains(int x, int y) const {
    return x >= 0 && y >= 0 && x < settings.width && y < settings.height;
}
std::vector<int> Board::neighbours(int cell) const {
    std::vector<int> result;
    const int x = cell % settings.width, y = cell / settings.width;
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
            if ((dx || dy) && contains(x + dx, y + dy)) result.push_back(index(x + dx, y + dy));
    return result;
}
void Board::generate(int safe_cell) {
    std::vector<int> positions;
    for (int i = 0; i < static_cast<int>(cells.size()); ++i)
        if (i != safe_cell) positions.push_back(i);
    std::shuffle(positions.begin(), positions.end(), random);
    std::vector<bool> mines(cells.size(), false);
    for (int i = 0; i < settings.mines; ++i) mines[positions[i]] = true;
    for (int i = 0; i < static_cast<int>(cells.size()); ++i) {
        int count = 0;
        for (int next : neighbours(i)) if (mines[next]) ++count;
        auto cell = CellFactory::create(mines[i], count);
        if (cells[i]->is_flagged()) cell->toggle_flag();
        cells[i] = std::move(cell);
    }
    state = GameState::Playing;
}
bool Board::open(int x, int y) {
    if (!contains(x, y) || finished()) return false;
    const int first = index(x, y);
    if (cells[first]->is_open() || cells[first]->is_flagged()) return false;
    if (state == GameState::Ready) generate(first);
    std::vector<int> pending{first};
    while (!pending.empty()) {
        const int current = pending.back();
        pending.pop_back();
        auto revealed = cells[current]->open();
        if (!revealed) continue;
        cells[current] = std::move(revealed);
        if (cells[current]->is_mine()) {
            state = GameState::Lost;
            return true;
        }
        ++opened;
        if (cells[current]->expands())
            for (int next : neighbours(current)) pending.push_back(next);
    }
    check_victory();
    return true;
}
bool Board::toggle_flag(int x, int y) {
    if (!contains(x, y) || finished()) return false;
    if (!cells[index(x, y)]->toggle_flag()) return false;
    check_victory();
    return true;
}
void Board::check_victory() {
    if (state != GameState::Playing) return;
    const auto stats = statistics();
    if (opened == settings.width * settings.height - settings.mines ||
        (stats.found == settings.mines && stats.flags == settings.mines)) state = GameState::Won;
}
bool Board::finished() const { return state == GameState::Won || state == GameState::Lost; }
GameState Board::get_state() const { return state; }
const Settings& Board::get_settings() const { return settings; }
const Cells& Board::at(int x, int y) const {
    if (!contains(x, y)) throw std::out_of_range("Cell outside board");
    return *cells[index(x, y)];
}
Statistics Board::statistics() const {
    Statistics result{0, settings.mines, 0, opened};
    for (const auto& cell : cells) {
        if (cell->is_flagged()) {
            ++result.flags;
            if (state != GameState::Ready && cell->is_mine()) ++result.found;
        }
    }
    return result;
}
