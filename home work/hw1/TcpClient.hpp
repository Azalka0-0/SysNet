#pragma once

#include "TcpSocket.hpp"

// Клиент наследуется приватно: наружу открываются только нужные операции.
class TcpClient : private TcpSocket {
public:
    TcpClient() = default;

    using TcpSocket::sendText;
    using TcpSocket::receiveText;

    void connect(const std::string& ip, unsigned short port) {
        connectTo(ip, port);
    }

private:
    explicit TcpClient(int socketFd) : TcpSocket(socketFd) {}
    friend class TcpServer;
};
