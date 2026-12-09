#include "TcpServer.hpp"

#include <iostream>
#include <string>
#include <exception>

int main() {
    try {
        TcpServer server;
        server.start("127.0.0.1", 12345);

        std::cout << "[Server] Ожидание подключения на 127.0.0.1:12345...\n";
        TcpClient client = server.acceptClient();
        std::cout << "[Server] Клиент подключился.\n";

        while (true) {
            const std::string message = client.receiveText();
            if (message.empty()) {
                std::cout << "[Server] Клиент отключился.\n";
                break;
            }

            std::cout << "[Client] " << message << '\n';
            client.sendText("Сообщение получено: " + message);
        }
    } catch (const std::exception& error) {
        std::cerr << "[Server error] " << error.what() << '\n';
        return 1;
    }

    return 0;
}
