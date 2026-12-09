#include "include/network_common.hpp"
#include <cmath>
#include <iostream>
#include <string>

constexpr const char* SERVER_IP = "127.0.0.1";
constexpr int PORT = 12345;

std::string read_required(const std::string& prompt) {
    std::string value;
    do {
        std::cout << prompt;
        std::getline(std::cin, value);
        if (value.empty()) std::cout << "Поле не должно быть пустым. Попробуйте ещё раз.\n";
    } while (value.empty());
    return value;
}

int main() {
    std::cout << "=== Отправка заявки в техническую поддержку ===\n";
    const std::string applicant = read_required("Имя заявителя: ");
    const std::string description = read_required("Описание проблемы: ");

    std::string priority;
    while (true) {
        std::cout << "Приоритет (низкий / средний / высокий / критический): ";
        std::getline(std::cin, priority);
        if (priority == "низкий" || priority == "средний" ||
            priority == "высокий" || priority == "критический") break;
        std::cout << "Выберите один из предложенных вариантов.\n";
    }

    double hours = 0.0;
    while (true) {
        std::cout << "Ожидаемое время решения (в часах, например 2.5): ";
        std::string input;
        std::getline(std::cin, input);
        try {
            std::size_t parsed = 0;
            hours = std::stod(input, &parsed);
            if (parsed == input.size() && std::isfinite(hours) && hours >= 0.0) break;
        } catch (...) {}
        std::cout << "Введите корректное неотрицательное число (дробная часть через точку).\n";
    }

    if (!Startup()) {
        std::cerr << "Не удалось инициализировать сетевую библиотеку.\n";
        return 1;
    }
    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET) {
        std::cerr << "Не удалось создать сокет.\n";
        Cleanup();
        return 1;
    }

    sockaddr_in server_address{};
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(PORT);
    if (inet_pton(AF_INET, SERVER_IP, &server_address.sin_addr) != 1) {
        std::cerr << "Некорректный IP-адрес сервера.\n";
        close_socket(sock);
        Cleanup();
        return 1;
    }
    if (connect(sock, reinterpret_cast<sockaddr*>(&server_address), sizeof(server_address)) == SOCKET_ERROR) {
        std::cerr << "Не удалось подключиться к серверу. Убедитесь, что он запущен.\n";
        close_socket(sock);
        Cleanup();
        return 1;
    }

    const std::string hours_text = std::to_string(hours);
    const bool sent = send_string(sock, applicant) && send_string(sock, description) &&
                      send_string(sock, priority) && send_string(sock, hours_text);
    if (sent) std::cout << "\nЗаявка успешно отправлена на сервер!\n";
    else std::cerr << "Не удалось полностью отправить заявку.\n";

    close_socket(sock);
    Cleanup();
    return sent ? 0 : 1;
}
