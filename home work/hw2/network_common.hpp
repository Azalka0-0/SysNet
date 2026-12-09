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

constexpr unsigned short SERVER_PORT = 12345;
constexpr const char* SERVER_IP = "127.0.0.1";

// Небольшой RAII-класс: сокет автоматически закрывается при уничтожении объекта.
class Socket {
public:
    Socket() : fd_(::socket(AF_INET, SOCK_STREAM, 0)) {
        if (fd_ < 0) {
            throw std::runtime_error(std::string("socket: ") + std::strerror(errno));
        }
    }

    explicit Socket(int fd) : fd_(fd) {
        if (fd_ < 0) {
            throw std::runtime_error("Получен некорректный сокет");
        }
    }

    ~Socket() { close(); }

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    Socket(Socket&& other) noexcept : fd_(std::exchange(other.fd_, -1)) {}

    Socket& operator=(Socket&& other) noexcept {
        if (this != &other) {
            close();
            fd_ = std::exchange(other.fd_, -1);
        }
        return *this;
    }

    int get() const noexcept { return fd_; }

    void close() noexcept {
        if (fd_ >= 0) {
            ::close(fd_);
            fd_ = -1;
        }
    }

private:
    int fd_ = -1;
};

inline void sendLine(int socketFd, const std::string& message) {
    const std::string data = message + '\n';
    std::size_t totalSent = 0;

    while (totalSent < data.size()) {
        const ssize_t sent = ::send(socketFd, data.data() + totalSent,
                                    data.size() - totalSent, 0);
        if (sent < 0) {
            if (errno == EINTR) continue;
            throw std::runtime_error(std::string("send: ") + std::strerror(errno));
        }
        if (sent == 0) {
            throw std::runtime_error("Соединение закрыто во время отправки");
        }
        totalSent += static_cast<std::size_t>(sent);
    }
}

// Читает ровно одну строку, не теряя данные следующей строки.
inline std::string receiveLine(int socketFd) {
    std::string result;
    char ch = '\0';

    while (true) {
        const ssize_t received = ::recv(socketFd, &ch, 1, 0);
        if (received < 0) {
            if (errno == EINTR) continue;
            throw std::runtime_error(std::string("recv: ") + std::strerror(errno));
        }
        if (received == 0) {
            if (result.empty()) return {};
            return result;
        }
        if (ch == '\n') return result;
        if (ch != '\r') result += ch;
        if (result.size() > 1024) {
            throw std::runtime_error("Получено слишком длинное сообщение");
        }
    }
}

inline char normalizeChoice(const std::string& input) {
    if (input.empty()) return '?';

    char choice = input[0];
    if (choice >= 'a' && choice <= 'z') {
        choice = static_cast<char>(choice - 'a' + 'A');
    }

    if (choice == 'R' || choice == 'P' || choice == 'S') return choice;
    return '?';
}

inline std::string choiceName(char choice) {
    switch (choice) {
        case 'R': return "Камень";
        case 'P': return "Бумага";
        case 'S': return "Ножницы";
        default: return "Неизвестный выбор";
    }
}

// Возвращает 0 при ничьей, 1 — победа первого игрока, 2 — второго.
inline int evaluateRound(char player1, char player2) {
    if (player1 == player2) return 0;

    if ((player1 == 'R' && player2 == 'S') ||
        (player1 == 'S' && player2 == 'P') ||
        (player1 == 'P' && player2 == 'R')) {
        return 1;
    }

    return 2;
}
