#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX

#include "GameManager.h"
#include "HumanPlayer.h"
#include "BotPlayer.h"
#include "NetworkPlayer.h"
#include "Network.h"
#include "BattleLog.h"
#include "Colors.h"
#include "Utils.h"
#include <iostream>
#include <cstdio>
#include <string>
#include <vector>
#include <algorithm>
#include <thread>
#include <chrono>

#ifdef _WIN32
#include <conio.h>
#endif

static void waitEnter() 
{
    std::cout << Colors::Yellow << "\nНажмите Enter..." << Colors::Reset;
    std::cin.get();
}

static void passTurnToNext(const std::string& nextPlayerName) 
{
    std::cout << Colors::Yellow << "\nНажмите Enter, чтобы передать ход..." << Colors::Reset;
    std::cin.get();

    Utils::clearScreen();
    std::cout << Colors::BrightBoldCyan
        << "  Ход переходит игроку: " << nextPlayerName << Colors::Reset << "\n";
    std::cout << Colors::Yellow
        << "\n  " << nextPlayerName << ", нажмите Enter, чтобы увидеть поле..."
        << Colors::Reset;
    std::cin.get();

    Utils::clearScreen();
}

static void printBoardsWithLog(const Player& me,
    const Board& enemyView,
    const BattleLog& log,
    int maxLogLines)
{
    auto meLines = me.board().getPrintedLines(false);
    auto enLines = enemyView.getPrintedLines(true);

    int wMe = 0, wEn = 0;
    for (const auto& s : meLines)
    {
        wMe = std::max(wMe, Utils::visibleWidth(s));
    }
    for (const auto& s : enLines)
    {
        wEn = std::max(wEn, Utils::visibleWidth(s));
    }

    std::vector<std::string> logLines;
    logLines.push_back(std::string(Colors::Cyan) + "История боя:" + Colors::Reset);
    const auto& all = log.entries();
    int n = (int)all.size();
    int start = n > maxLogLines ? n - maxLogLines : 0;
    for (int i = start; i < n; ++i)
    {
        logLines.push_back(all[i]);
    }

    int totalRows = std::max({ (int)meLines.size(), (int)enLines.size(),
                               (int)logLines.size() });

    for (int i = 0; i < totalRows; ++i) 
    {
        std::string a = i < (int)meLines.size() ? meLines[i] : "";
        std::string b = i < (int)enLines.size() ? enLines[i] : "";
        std::string c = i < (int)logLines.size() ? logLines[i] : "";

        int wa = Utils::visibleWidth(a);
        int wb = Utils::visibleWidth(b);

        std::cout << a << std::string(std::max(0, wMe - wa), ' ') << "   ";
        std::cout << b << std::string(std::max(0, wEn - wb), ' ') << "   ";
        std::cout << c << "\n";
    }
}

void GameManager::showMainMenu() 
{
    Utils::clearScreen();
    std::cout << Colors::BrightBoldCyan << "======= МОРСКОЙ БОЙ ======= \n" << Colors::Reset;
    std::cout << Colors::Yellow
        << "1. Новая игра (2 игрока за одним ПК)\n"
        << "2. Новая игра против бота\n"
        << "3. Сетевая игра (сервер)\n"
        << "4. Сетевая игра (клиент)\n"
        << "5. Загрузить игру\n"
        << "0. Выход\n"
        << Colors::Reset;
    std::cout << "\nВыбор: ";
}

void GameManager::run() 
{
    Network::initLibrary();
    while (true) 
    {
        showMainMenu();
        int choice = -1;
        if (!Utils::readInt(choice)) continue;
        switch (choice) 
        {
            case 1: newGameHumanVsHuman(); break;
            case 2: newGameHumanVsBot(); break;
            case 3: newGameNetwork(true); break;
            case 4: newGameNetwork(false); break;
            case 5: loadGame(); break;
            case 0: Network::cleanupLibrary(); return;
            default: break;
        }
    }
}

int GameManager::inGameMenu(GameState& state) 
{
    Utils::clearScreen();
    std::cout << Colors::BrightBoldCyan << "======= Меню игры =======\n" << Colors::Reset;
    std::cout << Colors::Yellow
        << "1. Сохранить и выйти в главное меню\n"
        << "2. Выйти в главное меню без сохранения\n"
        << Colors::Reset;
    std::cout << "\nВыбор: ";
    int choice = 0;
    if (!Utils::readInt(choice)) return 0;

    if (choice == 1) 
    {
        std::cout << Colors::Yellow << "\nВведите имя файла (без расширения или с .dat): " << Colors::Reset;
        std::string name;
        if (!std::getline(std::cin, name) || name.empty()) 
        {
            std::cout << Colors::Yellow << "\nСохранение отменено. Enter..." << Colors::Reset;
            std::cin.get();
            return 0;
        }

        if (SaveLoad::nameExists(name)) 
        {
            std::cout << Colors::Yellow << "\nФайл уже существует. Перезаписать? (y/n): " << Colors::Reset;
            std::string ans;
            std::getline(std::cin, ans);
            if (ans.empty() || (ans[0] != 'y' && ans[0] != 'Y')) 
            {
                std::cout << Colors::Yellow << "\nСохранение отменено. Enter..." << Colors::Reset;
                std::cin.get();
                return 0;
            }
        }

        std::string fname = SaveLoad::saveWithName(name, state, true);
        if (!fname.empty()) 
        {
            std::cout << Colors::Green << "\nСохранено в " << fname << ". Enter..." << Colors::Reset;
        }
        else 
        {
            std::cout << Colors::BrightRed << "\nНе удалось сохранить. Enter..." << Colors::Reset;
        }
        std::cin.get();
        return 1;
    }
    if (choice == 2) return 2;
    return 0;
}

int GameManager::inGameMenuNetwork() 
{
    Utils::clearScreen();
    std::cout << Colors::BrightBoldCyan << "======= Меню игры (сеть) =======\n" << Colors::Reset;
    std::cout << Colors::Yellow
        << "1. Выйти в главное меню\n"
        << "0. Продолжить\n"
        << Colors::Reset;
    std::cout << "\nВыбор: ";
    int choice = 0;
    if (!Utils::readInt(choice)) return 0;
    return choice == 1 ? 1 : 0;
}

int GameManager::saveFileActions(const std::string& filename) 
{
    Utils::clearScreen();
    std::cout << Colors::BrightBoldCyan << "======= Файл: " << filename << " =======\n" << Colors::Reset;
    std::cout << Colors::Yellow
        << "1. Загрузить\n"
        << "2. Удалить\n"
        << "0. Назад\n"
        << Colors::Reset;
    std::cout << "\nВыбор: ";
    int choice = 0;
    if (!Utils::readInt(choice)) return 0;
    if (choice == 1) return 1;
    if (choice == 2) return 2;
    return 0;
}

std::string GameManager::chooseSaveFile() 
{
    while (true) 
    {
        auto saves = SaveLoad::listSaves();
        Utils::clearScreen();
        std::cout << Colors::BrightBoldCyan << "======= Выбор сохранения =======\n" << Colors::Reset;
        if (saves.empty()) 
        {
            std::cout << Colors::DarkGray << "(сохранений нет)\n" << Colors::Reset;
            std::cout << Colors::Yellow << "0. Назад\n" << Colors::Reset;
            std::cout << "\nВыбор: ";
            int c = 0;
            Utils::readInt(c);
            return "";
        }
        for (size_t i = 0; i < saves.size(); ++i) 
        {
            const auto& s = saves[i];
            std::cout << Colors::Yellow << (i + 1) << ". " << Colors::Reset
                << s.filename << "  [" << s.player1Name << " vs " << s.player2Name << "]  ход: "
                << Colors::Cyan << (s.currentPlayer == 0 ? s.player1Name : s.player2Name)
                << Colors::Reset << "\n";
        }
        std::cout << Colors::Yellow << "0. Назад\n" << Colors::Reset;
        std::cout << "\nВыбор: ";
        int choice = -1;
        if (!Utils::readInt(choice)) continue;

        if (choice == 0) return "";
        if (choice < 1 || choice >(int)saves.size()) continue;

        const std::string& fname = saves[choice - 1].filename;
        int action = saveFileActions(fname);
        if (action == 1) return fname;
        if (action == 2) 
        {
            SaveLoad::removeSave(fname);
            std::cout << Colors::Green << "\nУдалено. Enter..." << Colors::Reset;
            std::cin.get();
        }
    }
}

bool GameManager::playLoop(GameState& state) 
{
    HumanPlayer p1(state.player1Name);
    BotPlayer p2bot;
    HumanPlayer p2human(state.player2Name);
    Player* players[2] = { &p1, nullptr };

    if (state.botMode) players[1] = &p2bot;
    else players[1] = &p2human;

    p1.board() = state.p1Board;
    players[1]->board() = state.p2Board;

    BattleLog log;

    for (int i = 0; i < 2; ++i) 
    {
        if (!players[i]->board().allShipsPlaced()) 
        {
            Utils::clearScreen();
            std::cout << Colors::BrightBoldCyan
                << "======= Расстановка " << players[i]->name() << " =======\n"
                << Colors::Reset;
            players[i]->placeShips();

            if (HumanPlayer* hp = dynamic_cast<HumanPlayer*>(players[i])) 
            {
                if (hp->exitRequested()) return true;
            }
            if (!players[i]->board().allShipsPlaced()) return true;
            if (!state.botMode) passTurnToNext(players[1 - i]->name());
            else Utils::clearScreen();
        }
    }

    int cur = state.currentPlayer;
    while (true) 
    {
        Utils::clearScreen();
        std::cout << Colors::BrightBoldCyan
            << "======= Ход: " << players[cur]->name() << " =======\n"
            << Colors::Reset;
        std::cout << Colors::Yellow
            << "  [ 0 ] — меню (сохранить / выйти)\n\n"
            << Colors::Reset;

        if (state.botMode) 
        {
            printBoardsWithLog(*players[0], players[1]->board(), log, 12);
        }
        else 
        {
            if (cur == 0)
                printBoardsWithLog(*players[0], players[1]->board(), log, 12);
            else
                printBoardsWithLog(*players[1], players[0]->board(), log, 12);
        }

        if (state.botMode && cur == 1) 
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(900));
        }

        auto move = players[cur]->makeMove(players[1 - cur]->board());

        if (move.first == -1 && move.second == -1) 
        {
            state.p1Board = players[0]->board();
            state.p2Board = players[1]->board();
            state.currentPlayer = cur;

            int m = inGameMenu(state);
            if (m == 0) continue;
            if (m == 2) std::remove("autosave.dat");
            return true;
        }

        int result = players[1 - cur]->board().shoot(move.first, move.second);

        std::string who = players[cur]->name();
        std::string coord = std::string(1, Board::rowToLetter(move.second))
            + std::to_string(move.first);
        std::string resStr = (result == 0) ? "мимо"
            : (result == 1) ? "попал"
            : "убил";

        const char* logColor = (result == 0) ? Colors::DarkGray
            : (result == 1) ? Colors::BrightRed
            : Colors::Red;
        log.add(std::string(logColor) + who + " -> " + coord + ": " + resStr + Colors::Reset);

        Utils::clearScreen();
        std::cout << Colors::BrightBoldCyan
            << "======= Ход: " << who << " =======\n"
            << Colors::Reset;
        std::cout << Colors::Yellow
            << "  [ 0 ] — меню (сохранить / выйти)\n\n"
            << Colors::Reset;

        if (state.botMode) 
        {
            printBoardsWithLog(*players[0], players[1]->board(), log, 12);
        }
        else 
        {
            if (cur == 0)
                printBoardsWithLog(*players[0], players[1]->board(), log, 12);
            else
                printBoardsWithLog(*players[1], players[0]->board(), log, 12);
        }

        if (players[1 - cur]->board().allShipsSunk()) 
        {
            std::cout << "\n" << Colors::Green
                << "======= Победил " << who << "! =======\n"
                << Colors::Reset;
            waitEnter();
            return false;
        }

        if (result == 0) cur = 1 - cur;

        state.p1Board = players[0]->board();
        state.p2Board = players[1]->board();
        state.currentPlayer = cur;
        SaveLoad::save("autosave.dat", state);

        if (state.botMode && cur == 1) 
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(800));
        }

        if (!state.botMode) 
        {
            if (result == 0) passTurnToNext(players[cur]->name());
        }
    }
}

void GameManager::newGameHumanVsHuman() 
{
    GameState state;
    state.botMode = false;
    state.player1Name = "Игрок 1";
    state.player2Name = "Игрок 2";
    state.currentPlayer = 0;

    HumanPlayer p1(state.player1Name);
    HumanPlayer p2(state.player2Name);

    Utils::clearScreen();
    std::cout << Colors::BrightBoldCyan << "======= Расстановка Игрока 1 =======\n" << Colors::Reset;
    p1.placeShips();
    if (p1.exitRequested() || !p1.board().allShipsPlaced()) return;
    state.p1Board = p1.board();
    passTurnToNext(state.player2Name);

    Utils::clearScreen();
    std::cout << Colors::BrightBoldCyan << "======= Расстановка Игрока 2 =======\n" << Colors::Reset;
    p2.placeShips();
    if (p2.exitRequested() || !p2.board().allShipsPlaced()) return;
    state.p2Board = p2.board();
    passTurnToNext(state.player1Name);

    playLoop(state);
}

void GameManager::newGameHumanVsBot() 
{
    GameState state;
    state.botMode = true;
    state.player1Name = "Игрок";
    state.player2Name = "Bot";
    state.currentPlayer = 0;

    Utils::clearScreen();
    std::cout << Colors::BrightBoldCyan << "======= Расстановка =======\n" << Colors::Reset;
    HumanPlayer p1(state.player1Name);
    p1.placeShips();
    if (p1.exitRequested() || !p1.board().allShipsPlaced()) return;
    state.p1Board = p1.board();

    BotPlayer bot;
    bot.placeShips();
    state.p2Board = bot.board();

    playLoop(state);
}

void GameManager::newGameNetwork(bool asHost) 
{
    GameState state;
    state.botMode = false;
    state.currentPlayer = 0;

    SocketType serverSock = INVALID_SOCK;
    SocketType sock = INVALID_SOCK;
    int port = 5555;

    if (asHost) 
    {
        std::cout << Colors::Yellow
            << "Ожидание клиента на порту " << port << "...\n"
            << "(нажмите любую клавишу для отмены)\n"
            << Colors::Reset;
        serverSock = Network::createServer(port);
        if (serverSock == INVALID_SOCK) 
        {
            std::cout << Colors::BrightRed << "Не удалось открыть порт.\n" << Colors::Reset;
            waitEnter();
            return;
        }

        sock = INVALID_SOCK;
        while (true) 
        {
#ifdef _WIN32
            if (_kbhit()) 
            {
                _getch();
                Network::closeSocket(serverSock);
                std::cout << Colors::Yellow << "\nОжидание отменено.\n" << Colors::Reset;
                waitEnter();
                return;
            }
#endif
            sock = Network::acceptClientTimeout(serverSock, 200);
            if (sock != INVALID_SOCK) break;
        }

        if (sock == INVALID_SOCK) 
        {
            std::cout << Colors::BrightRed << "Ошибка accept.\n" << Colors::Reset;
            Network::closeSocket(serverSock);
            waitEnter();
            return;
        }
        state.player1Name = "Host";
        state.player2Name = "Client";
    }
    else 
    {
        std::string ip;
        std::cout << Colors::Yellow << "Введите IP сервера: " << Colors::Reset;
        std::getline(std::cin, ip);
        sock = Network::connectToServer(ip, port);
        if (sock == INVALID_SOCK) 
        {
            std::cout << Colors::BrightRed << "Не удалось подключиться.\n" << Colors::Reset;
            waitEnter();
            return;
        }
        state.player1Name = "Client";
        state.player2Name = "Host";
    }

    NetworkPlayer local(state.player1Name, sock, asHost);
    local.placeShips();
    if (local.exitRequested() || !local.board().allShipsPlaced()) 
    {
        Network::closeSocket(sock);
        if (serverSock != INVALID_SOCK) Network::closeSocket(serverSock);
        return;
    }
    local.exchangeBoards(sock);

    state.p1Board = local.board();
    state.p2Board.reset();

    playNetworkLoop(state, sock, asHost);

    Network::closeSocket(sock);
    if (serverSock != INVALID_SOCK) Network::closeSocket(serverSock);
}

bool GameManager::playNetworkLoop(GameState& state, SocketType sock, bool isHost) 
{
    NetworkPlayer local(state.player1Name, sock, isHost);
    local.board() = state.p1Board;
    Board enemyView;
    BattleLog log;

    bool myTurn = isHost;

    auto sendQuit = [&]() { Network::sendLine(sock, "QUIT"); };

    auto draw = [&](const std::string& header) 
    {
        Utils::clearScreen();
        std::cout << Colors::BrightBoldCyan
            << "======= " << header << " =======\n"
            << Colors::Reset;
        if (isHost) 
        {
            std::cout << Colors::Yellow
                << "  [ 0 ] — меню (выйти)\n"
                << Colors::Reset;
        }
        std::cout << "\n";
        printBoardsWithLog(local, enemyView, log, 12);
    };

    while (true) 
    {
        if (myTurn) 
        {
            draw("Сетевой бой — ваш ход");

            auto move = local.makeMove(enemyView);

            if (isHost && move.first == -1 && move.second == -1) 
            {
                int m = inGameMenuNetwork();
                if (m == 0) continue;
                sendQuit();
                return true;
            }

            if (!Network::sendLine(sock,
                std::to_string(move.first) + " " + std::to_string(move.second))) 
            {
                std::cout << Colors::BrightRed << "Соединение потеряно.\n" << Colors::Reset;
                waitEnter(); return false;
            }

            std::string resp;
            if (!Network::recvLine(sock, resp)) 
            {
                std::cout << Colors::BrightRed << "Соединение потеряно.\n" << Colors::Reset;
                waitEnter(); return false;
            }
            if (resp == "QUIT") 
            {
                Utils::clearScreen();
                std::cout << Colors::Yellow << "======= Соперник вышел из игры =======\n" << Colors::Reset;
                waitEnter();
                return true;
            }
            if (resp == "WIN") 
            {
                Utils::clearScreen();
                std::cout << Colors::Green << "\n======= Вы победили! =======\n" << Colors::Reset;
                waitEnter(); return false;
            }

            int result = -1;
            std::string cells;
            if (!resp.empty()) 
            {
                result = resp[0] - '0';
                if (resp.size() > 2) cells = resp.substr(2);
            }

            if (result == 0) 
            {
                enemyView.setCell(move.first, move.second, 'o');
            }
            else if (result == 1) 
            {
                enemyView.setCell(move.first, move.second, 'X');
            }
            else if (result == 2) 
            {
                enemyView.setCell(move.first, move.second, '#');
                if (!cells.empty()) 
                {
                    std::vector<std::pair<int, int>> shipCells;
                    size_t p = 0;
                    while (p < cells.size()) 
                    {
                        int cx, cy;
                        if (sscanf(cells.c_str() + p, "%d %d", &cx, &cy) != 2) break;
                        shipCells.push_back({ cx, cy });
                        size_t sp1 = cells.find(' ', p);
                        if (sp1 == std::string::npos) break;
                        size_t sp2 = cells.find(' ', sp1 + 1);
                        if (sp2 == std::string::npos) break;
                        p = sp2 + 1;
                    }
                    for (auto& c : shipCells)
                    {
                        enemyView.setCell(c.first, c.second, '#');
                    }
                    for (auto& c : shipCells) 
                    {
                        for (int ox = -1; ox <= 1; ++ox)
                        {
                            for (int oy = -1; oy <= 1; ++oy) {
                                int nx = c.first + ox, ny = c.second + oy;
                                if (nx < 0 || nx >= Board::SIZE ||
                                    ny < 0 || ny >= Board::SIZE) continue;
                                if (enemyView.at(nx, ny) == '.')
                                    enemyView.setCell(nx, ny, 'o');
                            }
                        }
                    }
                }
            }

            std::string coord = std::string(1, Board::rowToLetter(move.second))
                + std::to_string(move.first);
            std::string resStr = (result == 0) ? "мимо"
                : (result == 1) ? "попал"
                : "убил";
            const char* logColor = (result == 0) ? Colors::DarkGray
                : (result == 1) ? Colors::BrightRed
                : Colors::Red;
            log.add(std::string(logColor) + local.name() + " -> " + coord + ": " + resStr + Colors::Reset);

            draw("Сетевой бой — результат вашего хода");

            if (result == 0) myTurn = false;
        }
        else 
        {
            draw("Сетевой бой — ожидание соперника");
            std::cout << Colors::Yellow << "Ожидание хода соперника...\n" << Colors::Reset;

            std::string line;
            if (!Network::recvLine(sock, line)) 
            {
                std::cout << Colors::BrightRed << "Соединение потеряно.\n" << Colors::Reset;
                waitEnter(); return false;
            }
            if (line == "QUIT") 
            {
                Utils::clearScreen();
                std::cout << Colors::Yellow << "======= Соперник вышел из игры =======\n" << Colors::Reset;
                waitEnter();
                return true;
            }
            if (line == "WIN") 
            {
                Utils::clearScreen();
                std::cout << Colors::BrightRed << "======= Вы проиграли! =======\n" << Colors::Reset;
                waitEnter(); return false;
            }

            int x = -1, y = -1;
            if (sscanf(line.c_str(), "%d %d", &x, &y) != 2) 
            {
                std::cout << Colors::BrightRed << "Некорректные данные.\n" << Colors::Reset;
                waitEnter(); return false;
            }
            int result = local.board().shoot(x, y);

            std::string resp = std::to_string(result);
            if (result == 2) {
                for (auto& sh : local.board().shipsMutable()) 
                {
                    bool contains = false;
                    for (auto& c : sh.cells())
                    {
                        if (c.x == x && c.y == y) { contains = true; break; }
                    }
                    if (contains && sh.isSunk()) 
                    {
                        for (auto& c : sh.cells())
                        {
                            resp += " " + std::to_string(c.x) + " " + std::to_string(c.y);
                        }
                        break;
                    }
                }
            }
            Network::sendLine(sock, resp);

            if (local.board().allShipsSunk()) 
            {
                Network::sendLine(sock, "WIN");
                Utils::clearScreen();
                std::cout << Colors::BrightRed << "======= Вы проиграли! =======\n" << Colors::Reset;
                waitEnter(); return false;
            }

            std::string coord = std::string(1, Board::rowToLetter(y))
                + std::to_string(x);
            std::string resStr = (result == 0) ? "мимо"
                : (result == 1) ? "попал"
                : "убил";
            const char* logColor = (result == 0) ? Colors::DarkGray
                : (result == 1) ? Colors::BrightRed
                : Colors::Red;
            log.add(std::string(logColor) + "Соперник -> " + coord + ": " + resStr + Colors::Reset);

            draw("Сетевой бой — результат хода соперника");

            if (result == 0) myTurn = true;
        }
    }
}

void GameManager::loadGame() 
{
    std::string fname = chooseSaveFile();
    if (fname.empty()) return;

    GameState state;
    if (!SaveLoad::load(fname, state)) 
    {
        std::cout << Colors::BrightRed << "Не удалось загрузить " << fname << ".\n" << Colors::Reset;
        waitEnter();
        return;
    }
    std::cout << Colors::Green << "Загружено: " << fname << "\n" << Colors::Reset;
    std::cout << "Ход: "
        << Colors::Cyan
        << (state.currentPlayer == 0 ? state.player1Name : state.player2Name)
        << Colors::Reset << "\n";
    waitEnter();
    playLoop(state);
}