#include "Network.h"
#include <iostream>
#include <cstring>

#ifdef _WIN32
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#endif

bool Network::initLibrary() 
{
    #ifdef _WIN32
        WSADATA wsa;
        return WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
    #else
        return true;
    #endif
}

void Network::cleanupLibrary() 
{
    #ifdef _WIN32
        WSACleanup();
    #endif
}

SocketType Network::createServer(int port) 
{
    SocketType s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCK) return INVALID_SOCK;

    int opt = 1;
    #ifdef _WIN32
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
    #else
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    #endif

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(s, (sockaddr*)&addr, sizeof(addr)) != 0) 
    {
        closeSocket(s);
        return INVALID_SOCK;
    }
    if (listen(s, 1) != 0) 
    {
        closeSocket(s);
        return INVALID_SOCK;
    }
    return s;
}

SocketType Network::acceptClient(SocketType serverSock) 
{
    return accept(serverSock, nullptr, nullptr);
}

SocketType Network::acceptClientTimeout(SocketType serverSock, int timeoutMs) 
{
    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(serverSock, &readSet);

    timeval tv;
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;

    #ifdef _WIN32
        int sel = select(0, &readSet, nullptr, nullptr, &tv);
    #else
        int sel = select(serverSock + 1, &readSet, nullptr, nullptr, &tv);
    #endif

    if (sel <= 0) 
    {
        return INVALID_SOCK;
    }
    return accept(serverSock, nullptr, nullptr);
}

SocketType Network::connectToServer(const std::string& host, int port) 
{
    SocketType s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCK) return INVALID_SOCK;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) <= 0) 
    {
        closeSocket(s);
        return INVALID_SOCK;
    }
    if (connect(s, (sockaddr*)&addr, sizeof(addr)) != 0) 
    {
        closeSocket(s);
        return INVALID_SOCK;
    }
    return s;
}

void Network::closeSocket(SocketType s) 
{
    if (s == INVALID_SOCK) return;
    #ifdef _WIN32
        closesocket(s);
    #else
        close(s);
    #endif
}

bool Network::sendLine(SocketType s, const std::string& line) 
{
    std::string data = line + "\n";
    int total = (int)data.size();
    int sent = 0;
    while (sent < total) 
    {
        int n = send(s, data.c_str() + sent, total - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

bool Network::recvLine(SocketType s, std::string& out) 
{
    out.clear();
    char c;
    while (true) 
    {
        int n = recv(s, &c, 1, 0);
        if (n <= 0) return false;
        if (c == '\n') break;
        out += c;
    }
    return true;
}