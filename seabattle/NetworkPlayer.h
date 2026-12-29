#pragma once
#include "Player.h"
#include "Network.h"

class NetworkPlayer : public Player 
{
    public:
        NetworkPlayer(const std::string& name, SocketType sock, bool isHost)
            : Player(name), sock_(sock), isHost_(isHost) {
        }

        void placeShips() override;
        std::pair<int, int> makeMove(const Board& enemyBoard) override;

        SocketType socket() const { return sock_; }
        bool isHost() const { return isHost_; }

        void exchangeBoards(SocketType sock);

    private:
        SocketType sock_;
        bool isHost_;
};