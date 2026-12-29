#include "NetworkPlayer.h"
#include "Network.h"
#include "Colors.h"
#include "Utils.h"
#include <iostream>
#include <string>

void NetworkPlayer::placeShips() 
{
    Utils::clearScreen();
    std::cout << "\n" << name_ << ": расстановка...\n";
    std::cout << "1. Вручную\n";
    std::cout << "2. Автоматически\n";
    std::cout << "\nВыбор: ";
    int choice = 2;
    if (!Utils::readInt(choice)) choice = 2;

    if (choice != 1) 
    {
        Utils::placeShipsAuto(board_);
        Utils::clearScreen();
        board_.print(false);
        return;
    }

    const int sizes[] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
    for (int s : sizes) 
    {
        bool placed = false;
        bool needClear = true;
        while (!placed) 
        {
            if (needClear) 
            {
                Utils::clearScreen();
                std::cout << "======= Расстановка: " << name_ << " =======\n";
                std::cout << "Формат: <буква> <столбец> <ориентация>\n";
                std::cout << "Ориентация: 0 - горизонтальная, 1 - вертикальная\n";
                board_.print(false);
            }
            std::cout << "Корабль " << s << ": ";

            std::string line;
            if (!std::getline(std::cin, line)) 
            {
                std::cin.clear();
                continue;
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

            placed = board_.placeShip(x, y, s, horizontal);
            if (!placed) 
            {
                std::cout << Colors::BrightRed
                    << "Нельзя так разместить: клетка занята или касается другого корабля.\n"
                    << Colors::Reset;
                needClear = false;
            }
            else 
            {
                needClear = true;
            }
        }
    }
    Utils::clearScreen();
    board_.print(false);
}

void NetworkPlayer::exchangeBoards(SocketType sock) 
{
    if (isHost_) 
    {
        Network::sendLine(sock, board_.serialize());
        std::string other;
        Network::recvLine(sock, other);
    }
    else 
    {
        std::string other;
        Network::recvLine(sock, other);
        Network::sendLine(sock, board_.serialize());
    }
}

std::pair<int, int> NetworkPlayer::makeMove(const Board& enemyBoard) 
{
    while (true) 
    {
        if (isHost_) 
        {
            std::cout << "\n" << name_ << ", ваш ход. Введите <буква> <столбец>: ";
        }
        else 
        {
            std::cout << "\n" << name_ << ", ваш ход. Введите <буква> <столбец>: ";
        }

        std::string line;
        if (!std::getline(std::cin, line)) 
        {
            std::cin.clear();
            continue;
        }

        if (line == "0") 
        {
            if (isHost_) return { -1, -1 };
            std::cout << Colors::BrightRed
                << "Команда меню доступна только хосту.\n"
                << Colors::Reset;
            continue;
        }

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