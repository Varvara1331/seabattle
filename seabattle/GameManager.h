#pragma once
#include "SaveLoad.h"
#include "Network.h"

class GameManager 
{
    public:
        void run();

    private:
        void showMainMenu();
        void newGameHumanVsHuman();
        void newGameHumanVsBot();
        void newGameNetwork(bool asHost);
        void loadGame();

        bool playLoop(GameState& state);
        bool playNetworkLoop(GameState& state, SocketType sock, bool isHost);

        int inGameMenu(GameState& state);
        int inGameMenuNetwork();

        std::string chooseSaveFile();
        int saveFileActions(const std::string& filename);
};