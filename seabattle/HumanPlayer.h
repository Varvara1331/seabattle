#pragma once
#include "Player.h"

class HumanPlayer : public Player 
{
    public:
        explicit HumanPlayer(const std::string& name) : Player(name) {}

        void placeShips() override;
        std::pair<int, int> makeMove(const Board& enemyBoard) override;

    private:
        bool offerAutoPlacement();
};