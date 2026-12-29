#pragma once
#include "Ship.h"
#include <vector>
#include <string>

class Board 
{
    public:
        static const int SIZE = 10;

        Board();

        void reset();

        bool canPlaceShip(int x, int y, int size, bool horizontal) const;
        bool placeShip(int x, int y, int size, bool horizontal);
        bool autoPlaceShips();

        int shoot(int x, int y);
        bool alreadyShot(int x, int y) const;
        bool allShipsSunk() const;
        bool allShipsPlaced() const;

        char at(int x, int y) const;
        void setCell(int x, int y, char c);

        void print(bool hideShips) const;
        std::vector<std::string> getPrintedLines(bool hideShips) const;

        const std::vector<Ship>& ships() const { return ships_; }
        std::vector<Ship>& shipsMutable() { return ships_; }

        std::string serialize() const;
        bool deserialize(const std::string& data);

        static char rowToLetter(int y) { return (char)('A' + y); }
        static int letterToRow(char c) 
        {
            if (c >= 'a' && c <= 'j') c = (char)(c - 'a' + 'A');
            if (c < 'A' || c > 'J') return -1;
            return c - 'A';
        }

    private:
        char grid_[SIZE][SIZE];
        std::vector<Ship> ships_;

        bool isValidPosition(int x, int y) const;
        Ship* findShipAt(int x, int y);
        void markSurroundingAsMiss(const Ship& ship);
};