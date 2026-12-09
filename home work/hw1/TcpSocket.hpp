#pragma once

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string>
#include <utility>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

// Базовый класс: владеет системным сокетом и закрывает его в деструкторе (RAII).
class TcpSocket {
protected:
    explicit TcpSocket(int socket_fd) : socket_(socket_fd) {
        if (socket_ < 0) {
            throw std::runtime_error("Получен некорректный сокет");
        }
    }

    TcpSocket() : socket_(::socket(AF_INET, SOCK_STREAM, 0)) {
        if (socket_ < 0) {
            throw std::runtime_error(std::string("Не удалось создать сокет: ") +
                                     std::strerror(errno));
        }
    }

    void bindAndListen(const std::string& ip, unsigned short port,
                       int backlog = 5) {
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);

        if (::inet_pton(AF_INET, ip.c_str(), &address.sin_addr) != 1) {
            throw std::runtime_error("Некорректный IPv4-адрес");
        }

        int reuse = 1;
        if (::setsockopt(socket_, SOL_SOCKET, SO_REUSEADDR,
                         &reuse, sizeof(reuse)) < 0) {
            throw std::runtime_error(std::string("setsockopt: ") +
                                     std::strerror(errno));
        }

        if (::bind(socket_, reinterpret_cast<sockaddr*>(&address),
                   sizeof(address)) < 0) {
            throw std::runtime_error(std::string("bind: ") +
                                     std::strerror(errno));
        }

        if (::listen(socket_, backlog) < 0) {
            throw std::runtime_error(std::string("listen: ") +
                                     std::strerror(errno));
        }
    }

    void connectTo(const std::string& ip, unsigned short port) {
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);

        if (::inet_pton(AF_INET, ip.c_str(), &address.sin_addr) != 1) {
            throw std::runtime_error("Некорректный IPv4-адрес");
        }

        if (::connect(socket_, reinterpret_cast<sockaddr*>(&address),
                      sizeof(address)) < 0) {
            throw std::runtime_error(std::string("connect: ") +
                                     std::strerror(errno));
        }
    }

    void sendText(const std::string& message) {
        // Перевод строки отделяет одно сообщение от следующего.
        const std::string data = message + '\n';
        std::size_t sentTotal = 0;

        while (sentTotal < data.size()) {
            const ssize_t sent = ::send(socket_, data.data() + sentTotal,
                                        data.size() - sentTotal, 0);
            if (sent < 0) {
                if (errno == EINTR) continue;
                throw std::runtime_error(std::string("send: ") +
                                         std::strerror(errno));
            }
            if (sent == 0) {
                throw std::runtime_error("Соединение закрыто во время отправки");
            }
            sentTotal += static_cast<std::size_t>(sent);
        }
    }

    // Возвращает одно сообщение. Пустая строка означает отключение клиента,
    // если перед этим не осталось непрочитанных данных.
    std::string receiveText() {
        while (true) {
            const std::size_t newline = receiveBuffer_.find('\n');
            if (newline != std::string::npos) {
                std::string message = receiveBuffer_.substr(0, newline);
                receiveBuffer_.erase(0, newline + 1);
                return message;
            }

            char buffer[1024];
            const ssize_t received = ::recv(socket_, buffer, sizeof(buffer), 0);

            if (received < 0) {
                if (errno == EINTR) continue;
                throw std::runtime_error(std::string("recv: ") +
                                         std::strerror(errno));
            }

            if (received == 0) {
                if (!receiveBuffer_.empty()) {
                    std::string remaining = std::move(receiveBuffer_);
                    receiveBuffer_.clear();
                    return remaining;
                }
                return {};
            }

            receiveBuffer_.append(buffer, static_cast<std::size_t>(received));
        }
    }

    int socketHandle() const noexcept {
        return socket_;
    }

    void closeSocket() noexcept {
        if (socket_ >= 0) {
            ::close(socket_);
            socket_ = -1;
        }
    }

    ~TcpSocket() {
        closeSocket();
    }

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    TcpSocket(TcpSocket&& other) noexcept
        : socket_(std::exchange(other.socket_, -1)),
          receiveBuffer_(std::move(other.receiveBuffer_)) {}

    TcpSocket& operator=(TcpSocket&& other) noexcept {
        if (this != &other) {
            closeSocket();
            socket_ = std::exchange(other.socket_, -1);
            receiveBuffer_ = std::move(other.receiveBuffer_);
        }
        return *this;
    }

private:
    int socket_ = -1;
    std::string receiveBuffer_;
};
