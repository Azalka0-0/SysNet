#include "network_common.hpp"

#include <iostream>
#include <string>
#include <exception>

int main() {
    try {
        Socket client;

        sockaddr_in serverAddress{};
        serverAddress.sin_family = AF_INET;
        serverAddress.sin_port = htons(SERVER_PORT);

        if (::inet_pton(AF_INET, SERVER_IP, &serverAddress.sin_addr) != 1) {
            throw std::runtime_error("Некорректный адрес сервера");
        }

        if (::connect(client.get(),
                      reinterpret_cast<sockaddr*>(&serverAddress),
                      sizeof(serverAddress)) < 0) {
            throw std::runtime_error(std::string("connect: ") + std::strerror(errno));
        }

        std::cout << "[Клиент] Подключение к серверу выполнено.\n";

        const std::string serverMessage = receiveLine(client.get());
        if (serverMessage == "WAIT") {
            std::cout << "[Клиент] Вы подключились. Ожидаем второго игрока...\n";
        } else if (serverMessage != "START") {
            std::cout << "[Сервер] " << serverMessage << '\n';
            return 0;
        }

        std::string startMessage = serverMessage;
        if (startMessage == "WAIT") {
            startMessage = receiveLine(client.get());
        }

        if (startMessage != "START") {
            std::cout << "[Клиент] Сервер не начал игру.\n";
            return 0;
        }

        std::cout << "\nИгра началась!\n";
        std::cout << "Выберите: R — камень, P — бумага, S — ножницы: ";

        std::string choice;
        std::getline(std::cin, choice);

        const char normalized = normalizeChoice(choice);
        if (normalized == '?') {
            std::cout << "[Клиент] Неверный выбор. Используйте R, P или S.\n";
            sendLine(client.get(), choice);
        } else {
            sendLine(client.get(), std::string(1, normalized));
            std::cout << "[Клиент] Вы выбрали: " << choiceName(normalized) << '\n';
        }

        std::cout << "[Клиент] Ожидание результата...\n";
        const std::string result = receiveLine(client.get());

        if (result.empty()) {
            std::cout << "[Клиент] Сервер закрыл соединение без результата.\n";
        } else {
            std::cout << "\n[РЕЗУЛЬТАТ] " << result << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "[Ошибка клиента] " << error.what() << '\n';
        return 1;
    }

    return 0;
}
