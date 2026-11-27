#pragma once

#include "cells.h"

#include <cstdint>
#include <random>
#include <vector>

struct Settings {
    int width = 9;
    int height = 9;
    int mines = 10;
    void validate() const;
    static Settings difficulty(int level);
};

enum class GameState { Ready, Playing, Won, Lost };

struct Statistics {
    int found;
    int total;
    int flags;
    int opened;
};

class Board {
private:
    Settings settings;
    std::mt19937 random;
    std::vector<std::unique_ptr<Cells>> cells;
    GameState state = GameState::Ready;
    int opened = 0;

    int index(int x, int y) const;
    std::vector<int> neighbours(int cell) const;
    void generate(int safe_cell);
    void check_victory();

public:
    explicit Board(Settings settings = {}, std::uint32_t seed = std::random_device{}());
    void reset(Settings new_settings);
    bool contains(int x, int y) const;
    bool open(int x, int y);
    bool toggle_flag(int x, int y);
    bool finished() const;
    GameState get_state() const;
    const Settings& get_settings() const;
    const Cells& at(int x, int y) const;
    Statistics statistics() const;
};
