#include "network_common.hpp"
#include "response.hpp"

#include <cerrno>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

constexpr int PORT = 8080;
constexpr std::size_t BUFFER_SIZE = 8192;

fs::path ExecutableDirectory(const char* argv0) {
    // Если путь относительный, превращаем его в абсолютный.
    std::error_code error;
    fs::path executable = fs::absolute(argv0 ? argv0 : ".", error);
    if (error) {
        return fs::current_path();
    }
    return executable.parent_path();
}

std::string MakeResponse(HttpCode code, const std::string& body) {
    Response response("HTTP/1.1", code);
    response.AddData(MimeType::TEXT_PLAIN, body);
    return response.Serialize();
}

bool IsAllowedExtension(const fs::path& path) {
    std::string extension = path.extension().string();
    for (char& ch : extension) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return extension == ".txt" || extension == ".log";
}

std::string DecodeRequestPath(const std::string& request) {
    std::istringstream input(request);
    std::string method, target, version;

    if (!(input >> method >> target >> version)) {
        return {};
    }
    if (method != "GET") {
        return {};
    }

    const std::size_t queryPosition = target.find('?');
    if (queryPosition != std::string::npos) {
        target.resize(queryPosition);
    }

    // Декодируем URL-последовательности %XX.
    std::string decoded;
    for (std::size_t i = 0; i < target.size(); ++i) {
        if (target[i] == '%' && i + 2 < target.size()) {
            auto hexValue = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return -1;
            };
            const int high = hexValue(target[i + 1]);
            const int low = hexValue(target[i + 2]);
            if (high < 0 || low < 0) return {};
            decoded.push_back(static_cast<char>(high * 16 + low));
            i += 2;
        } else {
            decoded.push_back(target[i]);
        }
    }
    return decoded;
}

bool SendAll(socket_t socket, const std::string& message) {
    std::size_t sent = 0;
    while (sent < message.size()) {
        const ssize_t count = send(socket, message.data() + sent, message.size() - sent, 0);
        if (count < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        if (count == 0) return false;
        sent += static_cast<std::size_t>(count);
    }
    return true;
}

void HandleClient(socket_t clientSocket, const fs::path& root) {
    char buffer[BUFFER_SIZE];
    const ssize_t received = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (received <= 0) return;

    std::string request(buffer, static_cast<std::size_t>(received));
    std::istringstream requestLine(request);
    std::string method, target, version;

    if (!(requestLine >> method >> target >> version)) {
        SendAll(clientSocket, MakeResponse(HttpCode::BAD_REQUEST, "400 Bad Request\n"));
        return;
    }
    if (method != "GET") {
        SendAll(clientSocket, MakeResponse(HttpCode::METHOD_NOT_ALLOWED, "405 Method Not Allowed\n"));
        return;
    }

    std::string relative = DecodeRequestPath(request);
    if (relative.empty() || relative == "/") {
        const std::string page =
            "HTTP server is running.\n"
            "Available test files:\n"
            "/homework/example.txt\n"
            "/homework/example.log\n";
        SendAll(clientSocket, MakeResponse(HttpCode::OK, page));
        return;
    }

    // Убираем начальный '/' и запрещаем попытки выйти из корневой папки.
    while (!relative.empty() && relative.front() == '/') {
        relative.erase(relative.begin());
    }

    fs::path relativePath(relative);
    if (relativePath.is_absolute() || !IsAllowedExtension(relativePath)) {
        SendAll(clientSocket, MakeResponse(HttpCode::FORBIDDEN, "403 Forbidden\n"));
        return;
    }

    for (const auto& part : relativePath) {
        if (part == "..") {
            SendAll(clientSocket, MakeResponse(HttpCode::FORBIDDEN, "403 Forbidden\n"));
            return;
        }
    }

    std::error_code error;
    const fs::path fullPath = fs::weakly_canonical(root / relativePath, error);
    const fs::path canonicalRoot = fs::weakly_canonical(root, error);
    if (error) {
        SendAll(clientSocket, MakeResponse(HttpCode::NOT_FOUND, "404 Not Found\n"));
        return;
    }

    // Проверяем, что канонический путь остаётся внутри корневой папки.
    auto rootIt = canonicalRoot.begin();
    auto fileIt = fullPath.begin();
    for (; rootIt != canonicalRoot.end() && fileIt != fullPath.end(); ++rootIt, ++fileIt) {
        if (*rootIt != *fileIt) break;
    }
    if (rootIt != canonicalRoot.end()) {
        SendAll(clientSocket, MakeResponse(HttpCode::FORBIDDEN, "403 Forbidden\n"));
        return;
    }

    std::ifstream file(fullPath, std::ios::binary);
    if (!file.is_open()) {
        SendAll(clientSocket, MakeResponse(HttpCode::NOT_FOUND, "404 Not Found\n"));
        return;
    }

    std::ostringstream contents;
    contents << file.rdbuf();
    SendAll(clientSocket, MakeResponse(HttpCode::OK, contents.str()));
}

int main(int argc, char* argv[]) {
    if (!Startup()) {
        std::cerr << "Socket initialization failed\n";
        return 1;
    }

    const fs::path root = ExecutableDirectory(argc > 0 ? argv[0] : nullptr);

    socket_t serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        std::cerr << "Could not create socket: " << std::strerror(errno) << '\n';
        Cleanup();
        return 1;
    }

    int reuse = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);

    if (bind(serverSocket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        std::cerr << "Could not bind port " << PORT << ": " << std::strerror(errno) << '\n';
        CloseSocket(serverSocket);
        Cleanup();
        return 1;
    }

    if (listen(serverSocket, 10) < 0) {
        std::cerr << "Could not listen: " << std::strerror(errno) << '\n';
        CloseSocket(serverSocket);
        Cleanup();
        return 1;
    }

    std::cout << "HTTP server started: http://127.0.0.1:" << PORT << "/\n";
    std::cout << "Root folder: " << root << "\n";
    std::cout << "Press Ctrl+C to stop the server.\n";

    while (true) {
        sockaddr_in clientAddress{};
        socklen_t clientLength = sizeof(clientAddress);
        socket_t clientSocket = accept(
            serverSocket,
            reinterpret_cast<sockaddr*>(&clientAddress),
            &clientLength
        );
        if (clientSocket == INVALID_SOCKET) {
            if (errno == EINTR) continue;
            std::cerr << "Accept failed: " << std::strerror(errno) << '\n';
            continue;
        }

        HandleClient(clientSocket, root);
        CloseSocket(clientSocket);
    }

    CloseSocket(serverSocket);
    Cleanup();
    return 0;
}
