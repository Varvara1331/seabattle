#include "BotPlayer.h"
#include "Utils.h"
#include <algorithm>

void BotPlayer::placeShips() 
{
    Utils::placeShipsAuto(board_);
}

void BotPlayer::resetTarget() 
{
    hasTarget_ = false;
    directionKnown_ = false;
    lastHitX_ = lastHitY_ = -1;
    firstHitX_ = firstHitY_ = -1;
    dirDx_ = dirDy_ = 0;
}

std::pair<int, int> BotPlayer::randomMove(const Board& b) 
{
    std::vector<std::pair<int, int>> candidates;
    for (int x = 0; x < Board::SIZE; ++x)
    {
        for (int y = 0; y < Board::SIZE; ++y)
        {
            if (!b.alreadyShot(x, y))
                candidates.push_back({ x, y });
        }
    }
    if (candidates.empty()) return { 0, 0 };
    std::uniform_int_distribution<int> d(0, (int)candidates.size() - 1);
    return candidates[d(rng_)];
}

static bool inBounds(int x, int y) 
{
    return x >= 0 && x < Board::SIZE && y >= 0 && y < Board::SIZE;
}

std::pair<int, int> BotPlayer::targetMove(const Board& b) 
{
    if (directionKnown_) 
    {
        int nx = lastHitX_ + dirDx_;
        int ny = lastHitY_ + dirDy_;
        if (inBounds(nx, ny) && !b.alreadyShot(nx, ny))
            return { nx, ny };

        int rx = firstHitX_ - dirDx_;
        int ry = firstHitY_ - dirDy_;
        if (inBounds(rx, ry) && !b.alreadyShot(rx, ry))
            return { rx, ry };

        resetTarget();
        return randomMove(b);
    }

    const int dx[] = { 1, -1, 0, 0 };
    const int dy[] = { 0, 0, 1, -1 };
    for (int i = 0; i < 4; ++i) 
    {
        int nx = lastHitX_ + dx[i];
        int ny = lastHitY_ + dy[i];
        if (inBounds(nx, ny) && !b.alreadyShot(nx, ny))
            return { nx, ny };
    }

    resetTarget();
    return randomMove(b);
}

void BotPlayer::onHit(int x, int y) 
{
    if (!hasTarget_) 
    {
        hasTarget_ = true;
        directionKnown_ = false;
        firstHitX_ = firstHitY_ = x;
        lastHitX_ = lastHitY_ = y;
        dirDx_ = dirDy_ = 0;
        return;
    }

    if (!directionKnown_) 
    {
        dirDx_ = x - lastHitX_;
        dirDy_ = y - lastHitY_;
        if (dirDx_ < 0) dirDx_ = -1;
        else if (dirDx_ > 0) dirDx_ = 1;
        if (dirDy_ < 0) dirDy_ = -1;
        else if (dirDy_ > 0) dirDy_ = 1;
        directionKnown_ = true;
    }

    lastHitX_ = x;
    lastHitY_ = y;
}

void BotPlayer::onMiss(int x, int y) 
{
    (void)x;
    (void)y;
    if (hasTarget_ && !directionKnown_) 
    {
        lastHitX_ = firstHitX_;
        lastHitY_ = firstHitY_;
    }
}

std::pair<int, int> BotPlayer::makeMove(const Board& enemyBoard) 
{
    std::pair<int, int> move = hasTarget_
        ? targetMove(enemyBoard)
        : randomMove(enemyBoard);

    char c = enemyBoard.at(move.first, move.second);
    if (c == 'S') 
    {
        onHit(move.first, move.second);
    }
    else 
    {
        onMiss(move.first, move.second);
    }
    return move;
}