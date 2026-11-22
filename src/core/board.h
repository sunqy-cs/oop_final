#pragma once
#include <algorithm>
#include <vector>
#include "stone.h"

class Board {
    int n;
    std::vector<Stone> cells;

public:
    explicit Board(int size = 0) : n(size), cells(size * size, EMPTY) {}

    int size() const { return n; }
    bool inBounds(int r, int c) const { return r >= 0 && r < n && c >= 0 && c < n; }
    Stone get(int r, int c) const { return cells[r * n + c]; }
    void set(int r, int c, Stone s) { cells[r * n + c] = s; }
    void clear() { std::fill(cells.begin(), cells.end(), EMPTY); }

    bool operator==(const Board& o) const { return n == o.n && cells == o.cells; }

    int count(Stone s) const {
        int k = 0;
        for (Stone x : cells) k += (x == s);
        return k;
    }

    bool isFull() const { return count(EMPTY) == 0; }

    std::vector<int> toVec() const { return std::vector<int>(cells.begin(), cells.end()); }

    void fromVec(const std::vector<int>& v) {
        for (size_t i = 0; i < cells.size() && i < v.size(); i++) cells[i] = static_cast<Stone>(v[i]);
    }
};
