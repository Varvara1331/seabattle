#pragma once
#include "Player.h"
#include <vector>
#include <random>

class BotPlayer : public Player 
{
    public:
        BotPlayer()
            : Player("Bot"),
            rng_(std::random_device{}()),
            hasTarget_(false),
            directionKnown_(false),
            lastHitX_(-1), lastHitY_(-1),
            firstHitX_(-1), firstHitY_(-1),
            dirDx_(0), dirDy_(0) {
        }

        void placeShips() override;
        std::pair<int, int> makeMove(const Board& enemyBoard) override;

    private:
        std::mt19937 rng_;

        bool hasTarget_;
        bool directionKnown_;
        int lastHitX_, lastHitY_;
        int firstHitX_, firstHitY_;
        int dirDx_, dirDy_;

        std::pair<int, int> randomMove(const Board& b);
        std::pair<int, int> targetMove(const Board& b);
        void resetTarget();
        void onHit(int x, int y);
        void onMiss(int x, int y);
};