#include "TcpClient.hpp"

#include <iostream>
#include <string>
#include <exception>

int main() {
    try {
        TcpClient client;
        client.connect("127.0.0.1", 12345);

        std::cout << "[Client] Подключено. Введите сообщение (.exit для выхода).\n";

        std::string message;
        while (std::getline(std::cin, message)) {
            if (message == ".exit") break;
            if (message.empty()) continue;

            client.sendText(message);
            const std::string reply = client.receiveText();

            if (reply.empty()) {
                std::cout << "[Client] Сервер отключился.\n";
                break;
            }
            std::cout << "[Server] " << reply << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "[Client error] " << error.what() << '\n';
        return 1;
    }

    return 0;
}
