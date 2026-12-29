#include "BotPlayer.h"
#include "Utils.h"
#include <algorithm>

void BotPlayer::placeShips() 
{
    Utils::placeShipsAuto(board_);
}

std::pair<int, int> BotPlayer::randomMove(const Board& b) 
{
    std::vector<std::pair<int, int>> candidates;
    for (int x = 0; x < Board::SIZE; ++x)
    {
        for (int y = 0; y < Board::SIZE; ++y)
        {
            if (!b.alreadyShot(x, y)) candidates.push_back({ x, y });
        }
    }
    if (candidates.empty()) return { 0, 0 };
    std::uniform_int_distribution<int> d(0, (int)candidates.size() - 1);
    return candidates[d(rng_)];
}

std::pair<int, int> BotPlayer::huntMove(const Board& b) 
{
    while (!huntStack_.empty()) 
    {
        auto p = huntStack_.back();
        huntStack_.pop_back();
        if (!b.alreadyShot(p.first, p.second)) return p;
    }
    return randomMove(b);
}

std::pair<int, int> BotPlayer::makeMove(const Board& enemyBoard) 
{
    huntStack_.erase(
        std::remove_if(huntStack_.begin(), huntStack_.end(),
            [&](const std::pair<int, int>& p) 
            {
                return enemyBoard.alreadyShot(p.first, p.second);
            }),
        huntStack_.end());

    std::pair<int, int> move = huntMove(enemyBoard);

    char c = enemyBoard.at(move.first, move.second);
    if (c == 'S') 
    {
        const int dx[] = { 1, -1, 0, 0 };
        const int dy[] = { 0, 0, 1, -1 };
        for (int i = 0; i < 4; ++i) 
        {
            int nx = move.first + dx[i], ny = move.second + dy[i];
            if (nx >= 0 && nx < Board::SIZE && ny >= 0 && ny < Board::SIZE
                && !enemyBoard.alreadyShot(nx, ny))
                huntStack_.push_back({ nx, ny });
        }
    }
    return move;
}