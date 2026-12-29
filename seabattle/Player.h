#pragma once
#include "Board.h"
#include <string>
#include <utility>

class Player 
{
    public:
        explicit Player(const std::string& name)
            : name_(name), exitRequested_(false) {
        }
        virtual ~Player() = default;

        const std::string& name() const { return name_; }
        Board& board() { return board_; }
        const Board& board() const { return board_; }

        bool exitRequested() const { return exitRequested_; }
        void resetExitFlag() { exitRequested_ = false; }

        virtual std::pair<int, int> makeMove(const Board& enemyBoard) = 0;
        virtual void placeShips() = 0;

    protected:
        std::string name_;
        Board board_;
        bool exitRequested_;
};