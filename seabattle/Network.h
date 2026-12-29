#pragma once
#include <string>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using SocketType = SOCKET;
const SocketType INVALID_SOCK = INVALID_SOCKET;
#else
using SocketType = int;
const SocketType INVALID_SOCK = -1;
#endif

class Network 
{
    public:
        static bool initLibrary();
        static void cleanupLibrary();

        static SocketType createServer(int port);
        static SocketType acceptClient(SocketType serverSock);
        static SocketType connectToServer(const std::string& host, int port);
        static void closeSocket(SocketType s);

        static bool sendLine(SocketType s, const std::string& line);
        static bool recvLine(SocketType s, std::string& out);

        static SocketType acceptClientTimeout(SocketType serverSock, int timeoutMs);
};