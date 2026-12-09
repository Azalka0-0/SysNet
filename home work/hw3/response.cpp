#include "response.hpp"

#include <sstream>
#include <utility>

Response::Response(const std::string& version, HttpCode code)
    : version(version), code(code) {
    AddHeader("Connection", "close");
}

void Response::AddHeader(std::string name, std::string value) {
    headers[std::move(name)] = std::move(value);
}

void Response::AddData(MimeType mimeType, std::string data) {
    this->data = std::move(data);
    AddHeader("Content-Type", ContentType());
    AddHeader("Content-Length", std::to_string(this->data.size()));
}

std::string Response::StatusText() const {
    switch (code) {
        case HttpCode::OK: return "OK";
        case HttpCode::BAD_REQUEST: return "Bad Request";
        case HttpCode::FORBIDDEN: return "Forbidden";
        case HttpCode::NOT_FOUND: return "Not Found";
        case HttpCode::METHOD_NOT_ALLOWED: return "Method Not Allowed";
        case HttpCode::INTERNAL_SERVER_ERROR: return "Internal Server Error";
    }
    return "Unknown";
}

std::string Response::ContentType() const {
    // В этой работе сервер отдаёт только обычный текст.
    return "text/plain; charset=utf-8";
}

std::string Response::Serialize() const {
    std::ostringstream output;
    output << version << ' ' << static_cast<int>(code) << ' ' << StatusText() << "\r\n";
    for (const auto& header : headers) {
        output << header.first << ": " << header.second << "\r\n";
    }
    output << "\r\n" << data;
    return output.str();
}
