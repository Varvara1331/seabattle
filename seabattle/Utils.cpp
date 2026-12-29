#include "Utils.h"
#include "Board.h"
#include "Colors.h"

#include <iostream>
#include <cstdlib>
#include <cctype>
#include <algorithm>

#ifdef _WIN32
#define CLEAR "cls"
#else
#define CLEAR "clear"
#endif

namespace Utils 
{

    void clearScreen() 
    {
        std::system(CLEAR);
    }

    int visibleWidth(const std::string& s) 
    {
        int w = 0;
        size_t i = 0;
        while (i < s.size()) 
        {
            if (s[i] == '\033') 
            {
                while (i < s.size() && s[i] != 'm')
                {
                    ++i;
                }
                if (i < s.size()) ++i;
            }
            else 
            {
                ++w;
                ++i;
            }
        }
        return w;
    }

    bool readInt(int& out) 
    {
        if (!(std::cin >> out)) 
        {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            return false;
        }
        std::cin.ignore(10000, '\n');
        return true;
    }

    bool parseCoord(const std::string& s, int& x, int& y) 
    {
        std::string clean;
        for (char c : s) 
        {
            if (!std::isspace((unsigned char)c)) clean += c;
        }
        if (clean.size() != 2) return false;

        char a = clean[0];
        char b = clean[1];

        auto isLetter = [](char c) 
        {
            return (c >= 'A' && c <= 'J') || (c >= 'a' && c <= 'j');
        };
        auto isDigit = [](char c) 
        {
            return c >= '0' && c <= '9';
        };

        if (isLetter(a) && isDigit(b)) 
        {
            y = Board::letterToRow(a);
            x = b - '0';
            return y >= 0;
        }
        if (isDigit(a) && isLetter(b)) 
        {
            x = a - '0';
            y = Board::letterToRow(b);
            return y >= 0;
        }
        return false;
    }

    bool parsePlacement(const std::string& line,
        int& x, int& y, bool& horizontal) 
    {
        size_t a = line.find_first_not_of(" \t\r\n");
        size_t b = line.find_last_not_of(" \t\r\n");
        if (a == std::string::npos) return false;
        std::string s = line.substr(a, b - a + 1);

        size_t lastPos = s.find_last_not_of(" \t");
        if (lastPos == std::string::npos) return false;
        char orient = (char)std::tolower((unsigned char)s[lastPos]);
        if (orient != 'h' && orient != 'v') return false;
        horizontal = (orient == 'h');

        std::string rest = s.substr(0, lastPos);
        return parseCoord(rest, x, y);
    }

    std::vector<int> computeRemaining(const Board& board) 
    {
        std::vector<int> full = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
        std::vector<int> placed;
        for (const auto& s : board.ships())
        {
            placed.push_back(s.size());
        }

        std::vector<int> remaining;
        for (int sz : full) 
        {
            auto it = std::find(placed.begin(), placed.end(), sz);
            if (it != placed.end()) 
            {
                placed.erase(it);
            }
            else 
            {
                remaining.push_back(sz);
            }
        }
        return remaining;
    }

    void printPlacementScreen(const Board& board,
        const std::vector<int>& remaining)
    {
        auto boardLines = board.getPrintedLines(false);

        std::vector<std::string> panel;
        panel.push_back(std::string(Colors::Yellow) + "Осталось расставить:" + Colors::Reset);
        panel.push_back("");

        const int sizesOrder[] = { 4, 3, 2, 1 };
        for (int sz : sizesOrder) 
        {
            int count = 0;
            for (int s : remaining)
            {
                if (s == sz) ++count;
            }
            if (count == 0) continue;
            std::string shipStr(sz, 'S');
            std::string line = std::string(Colors::Yellow) + shipStr + Colors::Reset;
            line += "  x" + std::to_string(count);
            panel.push_back(line);
        }
        if (remaining.empty()) 
        {
            panel.push_back(std::string(Colors::Green) + "Готово!" + Colors::Reset);
        }

        int wBoard = 0;
        for (auto& s : boardLines)
        {
            wBoard = std::max(wBoard, visibleWidth(s));
        }

        int totalRows = std::max((int)boardLines.size(), (int)panel.size());
        for (int i = 0; i < totalRows; ++i) 
        {
            std::string a = i < (int)boardLines.size() ? boardLines[i] : "";
            std::string b = i < (int)panel.size() ? panel[i] : "";
            int wa = visibleWidth(a);
            std::cout << a << std::string(std::max(0, wBoard - wa), ' ') << "   " << b << "\n";
        }
    }

    void placeShipsAuto(Board& board) 
    {
        if (!board.autoPlaceShips()) 
        {
            while (!board.autoPlaceShips()) {}
        }
    }
}