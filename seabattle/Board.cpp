#include "Board.h"
#include "Colors.h"
#include <iostream>
#include <random>
#include <sstream>
#include <cstdlib>

Board::Board() { reset(); }

void Board::reset() 
{
    for (int i = 0; i < SIZE; ++i)
    {
        for (int j = 0; j < SIZE; ++j)
        {
            grid_[i][j] = '.';
        }
    }
    ships_.clear();
}

bool Board::isValidPosition(int x, int y) const 
{
    return x >= 0 && x < SIZE && y >= 0 && y < SIZE;
}

bool Board::canPlaceShip(int x, int y, int size, bool horizontal) const 
{
    int dx = horizontal ? 1 : 0;
    int dy = horizontal ? 0 : 1;
    for (int i = 0; i < size; ++i) 
    {
        int cx = x + dx * i;
        int cy = y + dy * i;
        if (!isValidPosition(cx, cy)) return false;
        if (grid_[cx][cy] != '.') return false;
        for (int ox = -1; ox <= 1; ++ox)
        {
            for (int oy = -1; oy <= 1; ++oy) 
            {
                int nx = cx + ox, ny = cy + oy;
                if (isValidPosition(nx, ny) && grid_[nx][ny] == 'S')
                    return false;
            }
        }
    }
    return true;
}

bool Board::placeShip(int x, int y, int size, bool horizontal) 
{
    if (!canPlaceShip(x, y, size, horizontal)) return false;
    Ship ship(size);
    int dx = horizontal ? 1 : 0;
    int dy = horizontal ? 0 : 1;
    for (int i = 0; i < size; ++i) 
    {
        int cx = x + dx * i, cy = y + dy * i;
        grid_[cx][cy] = 'S';
        ship.addCell(cx, cy);
    }
    ships_.push_back(ship);
    return true;
}

bool Board::autoPlaceShips() 
{
    std::mt19937 rng(std::random_device{}());
    const int sizes[] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };

    for (int attemptOuter = 0; attemptOuter < 50; ++attemptOuter) 
    {
        reset();
        bool ok = true;
        for (int s : sizes) 
        {
            bool placed = false;
            for (int attempts = 0; attempts < 2000 && !placed; ++attempts) 
            {
                std::uniform_int_distribution<int> dist(0, SIZE - 1);
                int x = dist(rng), y = dist(rng);
                bool horiz = std::uniform_int_distribution<int>(0, 1)(rng) == 1;
                placed = placeShip(x, y, s, horiz);
            }
            if (!placed) { ok = false; break; }
        }
        if (ok) return true;
    }
    return false;
}

Ship* Board::findShipAt(int x, int y) 
{
    for (auto& sh : ships_)
    {
        for (auto& c : sh.cells())
        {
            if (c.x == x && c.y == y) return &sh;
        }
    }
    return nullptr;
}

bool Board::alreadyShot(int x, int y) const 
{
    if (!isValidPosition(x, y)) return true;
    char c = grid_[x][y];
    return c == 'o' || c == 'X' || c == '#';
}

void Board::markSurroundingAsMiss(const Ship& ship) 
{
    for (auto& c : ship.cells())
    {
        for (int ox = -1; ox <= 1; ++ox)
        {
            for (int oy = -1; oy <= 1; ++oy) 
            {
                int nx = c.x + ox, ny = c.y + oy;
                if (!isValidPosition(nx, ny)) continue;
                if (grid_[nx][ny] == '.')
                    grid_[nx][ny] = 'o';
            }
        }
    }
}

int Board::shoot(int x, int y) 
{
    if (!isValidPosition(x, y)) return 0;
    if (alreadyShot(x, y)) return 0;
    if (grid_[x][y] == 'S') 
    {
        Ship* s = findShipAt(x, y);
        if (s) s->hit();
        if (s && s->isSunk()) 
        {
            for (auto& c : s->cells())
                grid_[c.x][c.y] = '#';
            markSurroundingAsMiss(*s);
            return 2;
        }
        grid_[x][y] = 'X';
        return 1;
    }
    grid_[x][y] = 'o';
    return 0;
}

bool Board::allShipsSunk() const 
{
    if (ships_.empty()) return false;
    for (auto& s : ships_)
    {
        if (!s.isSunk()) return false;
    }
    return true;
}

bool Board::allShipsPlaced() const 
{
    int total = 0;
    for (const auto& s : ships_)
    {
        total += s.size();
    }
    return total == 20;
}

char Board::at(int x, int y) const 
{
    if (!isValidPosition(x, y)) return '?';
    return grid_[x][y];
}

void Board::setCell(int x, int y, char c) 
{
    if (isValidPosition(x, y)) grid_[x][y] = c;
}

void Board::print(bool hideShips) const 
{
    for (const auto& line : getPrintedLines(hideShips))
    {
        std::cout << line << "\n";
    }
}

std::vector<std::string> Board::getPrintedLines(bool hideShips) const 
{
    std::vector<std::string> lines;

    std::string header = std::string(Colors::Cyan) + "    ";
    for (int x = 0; x < SIZE; ++x) 
    {
        header += std::to_string(x);
        header += ' ';
    }
    header += Colors::Reset;
    lines.push_back(header);

    for (int y = 0; y < SIZE; ++y) 
    {
        std::string line;
        line += Colors::Cyan;
        line += ' ';
        line += rowToLetter(y);
        line += "  ";
        line += Colors::Reset;
        for (int x = 0; x < SIZE; ++x) 
        {
            char c = grid_[x][y];
            line += Colors::colorChar(c, hideShips);
            line += ' ';
        }
        lines.push_back(line);
    }
    return lines;
}

std::string Board::serialize() const 
{
    std::ostringstream os;
    for (int y = 0; y < SIZE; ++y)
    {
        for (int x = 0; x < SIZE; ++x)
        {
            os << grid_[x][y];
        }
    }
    os << '|';
    for (auto& s : ships_) 
    {
        os << s.size() << ':' << s.hits() << ':';
        for (auto& c : s.cells())
        {
            os << c.x << ',' << c.y << ';';
        }
        os << '|';
    }
    return os.str();
}

bool Board::deserialize(const std::string& data) 
{
    reset();
    size_t pos = 0;
    for (int y = 0; y < SIZE; ++y)
    {
        for (int x = 0; x < SIZE; ++x) 
        {
            if (pos >= data.size()) return false;
            grid_[x][y] = data[pos++];
        }
    }
    if (pos >= data.size() || data[pos] != '|') return false;
    ++pos;

    while (pos < data.size()) 
    {
        size_t end = data.find('|', pos);
        if (end == std::string::npos) break;
        std::string shipStr = data.substr(pos, end - pos);
        pos = end + 1;
        if (shipStr.empty()) break;

        size_t c1 = shipStr.find(':');
        size_t c2 = shipStr.find(':', c1 + 1);
        if (c1 == std::string::npos || c2 == std::string::npos) return false;

        int size = std::stoi(shipStr.substr(0, c1));
        int hits = std::stoi(shipStr.substr(c1 + 1, c2 - c1 - 1));
        Ship ship(size);
        for (int i = 0; i < hits; ++i)
        {
            ship.hit();
        }

        size_t p = c2 + 1;
        while (p < shipStr.size()) 
        {
            size_t semi = shipStr.find(';', p);
            if (semi == std::string::npos) break;
            std::string pair = shipStr.substr(p, semi - p);
            size_t comma = pair.find(',');
            if (comma == std::string::npos) break;
            int cx = std::stoi(pair.substr(0, comma));
            int cy = std::stoi(pair.substr(comma + 1));
            ship.addCell(cx, cy);
            p = semi + 1;
        }
        ships_.push_back(ship);
    }
    return true;
}