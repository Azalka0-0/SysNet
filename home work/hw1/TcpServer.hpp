#pragma once

#include "TcpClient.hpp"

// Сервер использует TcpSocket, но предоставляет отдельный интерфейс.
class TcpServer : private TcpSocket {
public:
    TcpServer() = default;

    void start(const std::string& ip, unsigned short port, int backlog = 5) {
        bindAndListen(ip, port, backlog);
    }

    TcpClient acceptClient() {
        const int clientSocket = ::accept(socketForAccept(), nullptr, nullptr);
        if (clientSocket < 0) {
            throw std::runtime_error(std::string("accept: ") +
                                     std::strerror(errno));
        }
        return TcpClientFromSocket(clientSocket);
    }

private:
    // Доступ к дескриптору и создание клиентского объекта остаются
    // внутри реализации серверной части.
    int socketForAccept() const {
        return socketHandle();
    }

    static TcpClient TcpClientFromSocket(int fd) {
        return TcpClient(fd);
    }
};
