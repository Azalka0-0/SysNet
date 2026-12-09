#include "network_common.hpp"

#include <iostream>
#include <string>
#include <exception>

int main() {
    try {
        Socket server;
        int reuseAddress = 1;

        if (::setsockopt(server.get(), SOL_SOCKET, SO_REUSEADDR,
                         &reuseAddress, sizeof(reuseAddress)) < 0) {
            throw std::runtime_error(std::string("setsockopt: ") + std::strerror(errno));
        }

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(SERVER_PORT);
        address.sin_addr.s_addr = htonl(INADDR_ANY);

        if (::bind(server.get(), reinterpret_cast<sockaddr*>(&address),
                   sizeof(address)) < 0) {
            throw std::runtime_error(std::string("bind: ") + std::strerror(errno));
        }

        if (::listen(server.get(), 2) < 0) {
            throw std::runtime_error(std::string("listen: ") + std::strerror(errno));
        }

        std::cout << "[Сервер] Ожидание двух игроков на порту "
                  << SERVER_PORT << "...\n";

        sockaddr_in clientAddress{};
        socklen_t clientLength = sizeof(clientAddress);

        Socket player1(::accept(server.get(),
                                reinterpret_cast<sockaddr*>(&clientAddress),
                                &clientLength));
        if (player1.get() < 0) {
            throw std::runtime_error(std::string("accept игрока 1: ") + std::strerror(errno));
        }
        std::cout << "[Сервер] Игрок 1 подключился.\n";
        sendLine(player1.get(), "WAIT");

        clientLength = sizeof(clientAddress);
        Socket player2(::accept(server.get(),
                                reinterpret_cast<sockaddr*>(&clientAddress),
                                &clientLength));
        if (player2.get() < 0) {
            throw std::runtime_error(std::string("accept игрока 2: ") + std::strerror(errno));
        }
        std::cout << "[Сервер] Игрок 2 подключился. Игра начинается!\n";

        sendLine(player1.get(), "START");
        sendLine(player2.get(), "START");

        std::cout << "[Сервер] Ожидание выбора первого игрока...\n";
        const std::string input1 = receiveLine(player1.get());

        std::cout << "[Сервер] Ожидание выбора второго игрока...\n";
        const std::string input2 = receiveLine(player2.get());

        if (input1.empty() || input2.empty()) {
            if (!input1.empty()) sendLine(player1.get(), "Один из игроков отключился. Игра завершена.");
            if (!input2.empty()) sendLine(player2.get(), "Один из игроков отключился. Игра завершена.");
            std::cout << "[Сервер] Игрок отключился до завершения раунда.\n";
            return 0;
        }

        const char choice1 = normalizeChoice(input1);
        const char choice2 = normalizeChoice(input2);

        std::string result1;
        std::string result2;

        if (choice1 == '?' || choice2 == '?') {
            result1 = "Неверный ввод одного из игроков. Раунд отменён.";
            result2 = result1;
        } else {
            const int winner = evaluateRound(choice1, choice2);
            const std::string summary =
                "Игрок 1: " + choiceName(choice1) +
                " | Игрок 2: " + choiceName(choice2) + ". ";

            if (winner == 0) {
                result1 = summary + "НИЧЬЯ!";
                result2 = summary + "НИЧЬЯ!";
            } else if (winner == 1) {
                result1 = summary + "ВЫ ПОБЕДИЛИ!";
                result2 = summary + "ВЫ ПРОИГРАЛИ.";
            } else {
                result1 = summary + "ВЫ ПРОИГРАЛИ.";
                result2 = summary + "ВЫ ПОБЕДИЛИ!";
            }
        }

        sendLine(player1.get(), result1);
        sendLine(player2.get(), result2);

        std::cout << "[Сервер] Раунд завершён.\n";
    } catch (const std::exception& error) {
        std::cerr << "[Ошибка сервера] " << error.what() << '\n';
        return 1;
    }

    return 0;
}
