#pragma once
#include <string>
#include <vector>

class Board;

namespace Utils 
{

    void clearScreen();

    int visibleWidth(const std::string& s);

    bool readInt(int& out);

    bool parseCoord(const std::string& s, int& x, int& y);

    bool parsePlacement(const std::string& line,
        int& x, int& y, bool& horizontal);

    std::vector<int> computeRemaining(const Board& board);

    void printPlacementScreen(const Board& board,
        const std::vector<int>& remaining);

    void placeShipsAuto(Board& board);
}