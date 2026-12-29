#pragma once
#include <string>
#include <vector>
#include "Board.h"

struct GameState 
{
    std::string player1Name;
    std::string player2Name;
    Board p1Board;
    Board p2Board;
    bool botMode = false;
    int currentPlayer = 0;
};

struct SaveInfo 
{
    std::string filename;
    std::string player1Name;
    std::string player2Name;
    bool botMode = false;
    int currentPlayer = 0;
    std::string timestamp;
    bool checksumOk = false;
};

class SaveLoad 
{
    public:
        static bool save(const std::string& filename, const GameState& state);
        static bool load(const std::string& filename, GameState& state);
        static bool exists(const std::string& filename);

        static std::string saveWithName(const std::string& userInput,
            const GameState& state,
            bool overwrite = false);

        static bool nameExists(const std::string& userInput);

        static std::vector<SaveInfo> listSaves();
        static bool readInfo(const std::string& filename, SaveInfo& info);
        static bool removeSave(const std::string& filename);

        static std::string normalizeFilename(const std::string& userInput);

    private:
        static unsigned long long fnv1a(const std::string& data);
        static std::string toHex(unsigned long long v);

        static bool parseChecksum(const std::string& content,
            std::string& bodyOut,
            unsigned long long& expectedOut);
};