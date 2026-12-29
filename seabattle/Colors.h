#pragma once
#include <string>

namespace Colors 
{
    inline const char* Reset = "\033[0m";

    inline const char* DarkGray = "\033[90m";
    inline const char* White = "\033[97m";
    inline const char* BrightRed = "\033[91m";
    inline const char* Red = "\033[31m";

    inline const char* Cyan = "\033[96m";
    inline const char* Yellow = "\033[93m";
    inline const char* Green = "\033[92m";
    inline const char* BrightBoldCyan = "\033[1;96m";

    inline std::string colorChar(char c, bool hideShips) 
    {
        switch (c) 
        {
            case 'S':
                if (hideShips) return std::string(DarkGray) + "." + Reset;
                return std::string(White) + "S" + Reset;
            case 'X':
                return std::string(BrightRed) + "X" + Reset;
            case '#':
                return std::string(Red) + "#" + Reset;
            case 'o':
                return std::string(DarkGray) + "o" + Reset;
            case '.':
            default:
                return std::string(DarkGray) + c + Reset;
        }
    }
}