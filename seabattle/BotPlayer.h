#pragma once
#include "Player.h"
#include <vector>
#include <random>

class BotPlayer : public Player 
{
    public:
        BotPlayer() : Player("Bot"), rng_(std::random_device{}()) {}

        void placeShips() override;
        std::pair<int, int> makeMove(const Board& enemyBoard) override;

    private:
        std::vector<std::pair<int, int>> huntStack_;
        std::mt19937 rng_;

        std::pair<int, int> randomMove(const Board& b);
        std::pair<int, int> huntMove(const Board& b);
};