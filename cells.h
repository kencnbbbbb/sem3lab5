#pragma once

#include <memory>

enum class Tile {
    Empty = 0, One, Two, Three, Four, Five, Six, Seven, Eight,
    Hidden, Flag, Mine, Exploded, WrongFlag, CorrectFlag, Count
};

class Cells {
private:
    bool mine;
    int neighbours;

protected:
    Cells(bool mine, int neighbours);

public:
    virtual ~Cells() = default;
    bool is_mine() const;
    int adjacent_mines() const;
    virtual bool is_open() const = 0;
    virtual bool is_flagged() const = 0;
    virtual bool toggle_flag() = 0;
    virtual bool expands() const;
    virtual Tile texture(bool reveal) const = 0;
    virtual std::unique_ptr<Cells> open() const = 0;
};

class ClosedCells : public Cells {
private:
    bool flagged = false;

protected:
    ClosedCells(bool mine, int neighbours);

public:
    bool is_open() const override;
    bool is_flagged() const override;
    bool toggle_flag() override;
    Tile texture(bool reveal) const override;
};

class ClosedEmpty final : public ClosedCells {
public:
    ClosedEmpty();
    std::unique_ptr<Cells> open() const override;
};

class ClosedNumber final : public ClosedCells {
public:
    explicit ClosedNumber(int neighbours);
    std::unique_ptr<Cells> open() const override;
};

class ClosedMine final : public ClosedCells {
public:
    ClosedMine();
    std::unique_ptr<Cells> open() const override;
};

class OpenCells : public Cells {
protected:
    OpenCells(bool mine, int neighbours);

public:
    bool is_open() const override;
    bool is_flagged() const override;
    bool toggle_flag() override;
    Tile texture(bool reveal) const override;
    std::unique_ptr<Cells> open() const override;
};

class OpenEmpty final : public OpenCells {
public:
    OpenEmpty();
    bool expands() const override;
};

class OpenNumber final : public OpenCells {
public:
    explicit OpenNumber(int neighbours);
};

class OpenMine final : public OpenCells {
public:
    OpenMine();
    Tile texture(bool reveal) const override;
};

class CellFactory {
public:
    static std::unique_ptr<Cells> create(bool mine, int neighbours);
};
