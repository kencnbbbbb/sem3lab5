#include "cells.h"

#include <stdexcept>

Cells::Cells(bool mine, int neighbours) : mine(mine), neighbours(neighbours) {}
bool Cells::is_mine() const { return mine; }
int Cells::adjacent_mines() const { return neighbours; }
bool Cells::expands() const { return false; }

ClosedCells::ClosedCells(bool mine, int neighbours) : Cells(mine, neighbours) {}
bool ClosedCells::is_open() const { return false; }
bool ClosedCells::is_flagged() const { return flagged; }
bool ClosedCells::toggle_flag() {
    flagged = !flagged;
    return true;
}
Tile ClosedCells::texture(bool reveal) const {
    if (!reveal) return flagged ? Tile::Flag : Tile::Hidden;
    if (flagged) return is_mine() ? Tile::CorrectFlag : Tile::WrongFlag;
    return is_mine() ? Tile::Mine : static_cast<Tile>(adjacent_mines());
}

ClosedEmpty::ClosedEmpty() : ClosedCells(false, 0) {}
std::unique_ptr<Cells> ClosedEmpty::open() const {
    return is_flagged() ? nullptr : std::make_unique<OpenEmpty>();
}
ClosedNumber::ClosedNumber(int neighbours) : ClosedCells(false, neighbours) {
    if (neighbours < 1 || neighbours > 8) throw std::invalid_argument("Neighbour count must be 1..8");
}
std::unique_ptr<Cells> ClosedNumber::open() const {
    return is_flagged() ? nullptr : std::make_unique<OpenNumber>(adjacent_mines());
}
ClosedMine::ClosedMine() : ClosedCells(true, 0) {}
std::unique_ptr<Cells> ClosedMine::open() const {
    return is_flagged() ? nullptr : std::make_unique<OpenMine>();
}

OpenCells::OpenCells(bool mine, int neighbours) : Cells(mine, neighbours) {}
bool OpenCells::is_open() const { return true; }
bool OpenCells::is_flagged() const { return false; }
bool OpenCells::toggle_flag() { return false; }
std::unique_ptr<Cells> OpenCells::open() const { return nullptr; }
Tile OpenCells::texture(bool) const { return static_cast<Tile>(adjacent_mines()); }
OpenEmpty::OpenEmpty() : OpenCells(false, 0) {}
bool OpenEmpty::expands() const { return true; }
OpenNumber::OpenNumber(int neighbours) : OpenCells(false, neighbours) {
    if (neighbours < 1 || neighbours > 8) throw std::invalid_argument("Neighbour count must be 1..8");
}
OpenMine::OpenMine() : OpenCells(true, 0) {}
Tile OpenMine::texture(bool) const { return Tile::Exploded; }

std::unique_ptr<Cells> CellFactory::create(bool mine, int neighbours) {
    if (mine) return std::make_unique<ClosedMine>();
    if (neighbours == 0) return std::make_unique<ClosedEmpty>();
    return std::make_unique<ClosedNumber>(neighbours);
}
