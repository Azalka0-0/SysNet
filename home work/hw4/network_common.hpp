#pragma once

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    using socket_t = SOCKET;
    using netsize_t = int;
    constexpr socket_t INVALID_SOCKET_VALUE = INVALID_SOCKET;
    inline int socket_error() { return WSAGetLastError(); }
    inline void close_socket(socket_t s) { if (s != INVALID_SOCKET) closesocket(s); }
    inline bool Startup() {
        WSADATA data{};
        return WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }
    inline void Cleanup() { WSACleanup(); }
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #include <cerrno>
    using socket_t = int;
    using netsize_t = std::size_t;
    constexpr socket_t INVALID_SOCKET_VALUE = -1;
    inline int socket_error() { return errno; }
    inline void close_socket(socket_t s) { if (s >= 0) ::close(s); }
    inline bool Startup() { return true; }
    inline void Cleanup() {}
    #define INVALID_SOCKET INVALID_SOCKET_VALUE
    #define SOCKET_ERROR (-1)
#endif

#include <cstdint>
#include <string>

// TCP is a byte stream, so every field is sent with a length prefix.
inline bool send_all(socket_t sock, const char* data, std::size_t size) {
    std::size_t sent = 0;
    while (sent < size) {
#ifdef _WIN32
        int n = ::send(sock, data + sent, static_cast<int>(size - sent), 0);
#else
        ssize_t n = ::send(sock, data + sent, size - sent, 0);
#endif
        if (n <= 0) return false;
        sent += static_cast<std::size_t>(n);
    }
    return true;
}

inline bool recv_all(socket_t sock, char* data, std::size_t size) {
    std::size_t received = 0;
    while (received < size) {
#ifdef _WIN32
        int n = ::recv(sock, data + received, static_cast<int>(size - received), 0);
#else
        ssize_t n = ::recv(sock, data + received, size - received, 0);
#endif
        if (n <= 0) return false;
        received += static_cast<std::size_t>(n);
    }
    return true;
}

inline bool send_string(socket_t sock, const std::string& value) {
    if (value.size() > 1024 * 1024) return false;
    const std::uint32_t length = htonl(static_cast<std::uint32_t>(value.size()));
    return send_all(sock, reinterpret_cast<const char*>(&length), sizeof(length)) &&
           (value.empty() || send_all(sock, value.data(), value.size()));
}

inline bool recv_string(socket_t sock, std::string& value) {
    std::uint32_t network_length = 0;
    if (!recv_all(sock, reinterpret_cast<char*>(&network_length), sizeof(network_length))) return false;
    const std::uint32_t length = ntohl(network_length);
    if (length > 1024 * 1024) return false;
    value.assign(length, '\0');
    return length == 0 || recv_all(sock, value.data(), length);
}
