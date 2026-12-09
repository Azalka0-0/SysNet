#ifndef NETWORK_COMMON_HPP
#define NETWORK_COMMON_HPP

// Минимальная POSIX-обёртка для сокетов macOS/Linux.
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

using socket_t = int;
constexpr socket_t INVALID_SOCKET = -1;

inline bool Startup() {
    // Для POSIX-сокетов отдельная инициализация не требуется.
    return true;
}

inline void Cleanup() {
    // Для POSIX-сокетов отдельная очистка не требуется.
}

inline void CloseSocket(socket_t socket) {
    if (socket != INVALID_SOCKET) {
        close(socket);
    }
}

#endif
