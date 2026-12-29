#include "HumanPlayer.h"
#include "Colors.h"
#include "Utils.h"
#include <iostream>
#include <string>

bool HumanPlayer::offerAutoPlacement() 
{
    Utils::clearScreen();
    std::cout << "\n" << name_ << ", как расставить корабли?\n";
    std::cout << "1. Вручную\n";
    std::cout << "2. Автоматически (случайно)\n";
    std::cout << "\nВыбор: ";
    int choice = 0;
    if (!Utils::readInt(choice)) return false;
    return choice == 2;
}

void HumanPlayer::placeShips() 
{
    exitRequested_ = false;

    if (board_.ships().empty()) 
    {
        if (offerAutoPlacement()) 
        {
            Utils::placeShipsAuto(board_);
            Utils::clearScreen();
            std::cout << "======= " << name_ << " =======\n";
            std::cout << "Корабли расставлены автоматически.\n\n";
            board_.print(false);
            return;
        }
    }

    bool needClear = true;

    while (true) 
    {
        std::vector<int> remaining = Utils::computeRemaining(board_);
        if (remaining.empty()) break;

        if (needClear) 
        {
            Utils::clearScreen();
            std::cout << "======= Расстановка: " << name_ << " =======\n";
            std::cout << "Формат: <буква> <столбец> <ориентация>  (0 - меню)\n";
            std::cout << "Ориентация: h - горизонтальная, v - вертикальная\n\n";

            Utils::printPlacementScreen(board_, remaining);
            std::cout << "\n";
        }

        int s = remaining.front();
        std::cout << "Корабль размером " << s
            << ". Введите <буква> <столбец> <ориентация>: ";

        std::string line;
        if (!std::getline(std::cin, line)) 
        {
            std::cin.clear();
            continue;
        }
        if (line == "0") 
        {
            exitRequested_ = true;
            return;
        }

        int x = -1, y = -1;
        bool horizontal = true;
        if (!Utils::parsePlacement(line, x, y, horizontal)) 
        {
            std::cout << Colors::BrightRed
                << "Некорректный формат. Пример: A 0 h, A0v, 0Ah\n"
                << Colors::Reset;
            needClear = false;
            continue;
        }
        if (x < 0 || x >= Board::SIZE) 
        {
            std::cout << Colors::BrightRed
                << "Столбец 0..9.\n" << Colors::Reset;
            needClear = false;
            continue;
        }

        if (board_.placeShip(x, y, s, horizontal)) 
        {
            needClear = true;
        }
        else 
        {
            std::cout << Colors::BrightRed
                << "Нельзя так разместить: клетка занята или касается другого корабля.\n"
                << Colors::Reset;
            needClear = false;
        }
    }

    Utils::clearScreen();
    std::cout << "======= Расстановка завершена: " << name_ << " =======\n\n";
    board_.print(false);
    std::cout << "\n";
}

std::pair<int, int> HumanPlayer::makeMove(const Board& enemyBoard) 
{
    while (true) 
    {
        std::cout << "\n" << name_ << ", ваш ход. Введите <буква> <столбец>: ";
        std::string line;
        if (!std::getline(std::cin, line)) 
        {
            std::cin.clear();
            continue;
        }
        if (line == "0") return { -1, -1 };

        int x = -1, y = -1;
        if (!Utils::parseCoord(line, x, y)) 
        {
            std::cout << Colors::BrightRed
                << "Некорректный формат. Пример: D 4 или 4D\n"
                << Colors::Reset;
            continue;
        }
        if (x < 0 || x >= Board::SIZE) 
        {
            std::cout << Colors::BrightRed
                << "Столбец 0..9.\n" << Colors::Reset;
            continue;
        }
        if (enemyBoard.alreadyShot(x, y)) 
        {
            std::cout << Colors::BrightRed
                << "Сюда уже стреляли.\n" << Colors::Reset;
            continue;
        }
        return { x, y };
    }
}