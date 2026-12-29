#pragma once
#include <vector>

struct Cell 
{
    int x, y;
};

class Ship 
{
    public:
        explicit Ship(int size) : size_(size), hits_(0) {}

        int size() const { return size_; }
        int hits() const { return hits_; }
        bool isSunk() const { return hits_ >= size_; }
        void hit() { ++hits_; }

        void addCell(int x, int y) { cells_.push_back({ x, y }); }
        const std::vector<Cell>& cells() const { return cells_; }

    private:
        int size_;
        int hits_;
        std::vector<Cell> cells_;
};