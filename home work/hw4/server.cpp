#include "include/network_common.hpp"
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>

constexpr int PORT = 12345;
std::mutex output_mutex;

std::string current_time() {
    const std::time_t now = std::time(nullptr);
    std::tm local_time{};
#ifdef _WIN32
    localtime_s(&local_time, &now);
#else
    localtime_r(&now, &local_time);
#endif
    std::ostringstream result;
    result << std::put_time(&local_time, "%Y-%m-%d %H:%M:%S");
    return result.str();
}

void handle_client(socket_t client_socket) {
    std::string applicant, description, priority, hours_text;
    const bool received = recv_string(client_socket, applicant) &&
                          recv_string(client_socket, description) &&
                          recv_string(client_socket, priority) &&
                          recv_string(client_socket, hours_text);

    if (!received) {
        std::lock_guard<std::mutex> lock(output_mutex);
        std::cerr << "Не удалось получить заявку: соединение прервано или данные повреждены.\n";
        close_socket(client_socket);
        return;
    }

    double hours = 0.0;
    try {
        std::size_t parsed = 0;
        hours = std::stod(hours_text, &parsed);
        if (parsed != hours_text.size()) throw std::invalid_argument("invalid number");
    } catch (...) {
        std::lock_guard<std::mutex> lock(output_mutex);
        std::cerr << "Получено некорректное значение времени решения.\n";
        close_socket(client_socket);
        return;
    }

    const std::string timestamp = current_time();
    std::ostringstream ticket;
    ticket << "Дата и время: " << timestamp << '\n'
           << "Заявитель: " << applicant << '\n'
           << "Описание проблемы: " << description << '\n'
           << "Приоритет: " << priority << '\n'
           << "Время решения (ч): " << std::fixed << std::setprecision(2) << hours << '\n'
           << "----------------------------------------\n";

    {
        std::lock_guard<std::mutex> lock(output_mutex);
        std::cout << "\n=== Получена новая заявка ===\n" << ticket.str() << std::flush;
        std::ofstream file("tickets.txt", std::ios::app);
        if (file) file << ticket.str();
        else std::cerr << "Не удалось открыть файл tickets.txt для записи.\n";
    }
    close_socket(client_socket);
}

int main() {
    if (!Startup()) {
        std::cerr << "Не удалось инициализировать сетевую библиотеку.\n";
        return 1;
    }

    socket_t server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        std::cerr << "Не удалось создать серверный сокет.\n";
        Cleanup();
        return 1;
    }

    int option = 1;
#ifdef _WIN32
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&option), sizeof(option));
#else
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &option, sizeof(option));
#endif

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);

    if (bind(server_socket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR) {
        std::cerr << "Ошибка привязки порта " << PORT << ".\n";
        close_socket(server_socket);
        Cleanup();
        return 1;
    }
    if (listen(server_socket, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Не удалось запустить прослушивание порта.\n";
        close_socket(server_socket);
        Cleanup();
        return 1;
    }

    std::cout << "Сервер техподдержки запущен. Порт: " << PORT << '\n'
              << "Заявки будут сохраняться в tickets.txt. Ожидание клиентов...\n";
    while (true) {
        socket_t client_socket = accept(server_socket, nullptr, nullptr);
        if (client_socket == INVALID_SOCKET) {
            std::lock_guard<std::mutex> lock(output_mutex);
            std::cerr << "Ошибка при принятии подключения. Код: " << socket_error() << '\n';
            continue;
        }
        std::thread(handle_client, client_socket).detach();
    }

    close_socket(server_socket);
    Cleanup();
    return 0;
}
