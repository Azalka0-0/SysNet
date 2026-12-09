#ifndef RESPONSE_HPP
#define RESPONSE_HPP

#include <map>
#include <string>

enum class HttpCode {
    OK = 200,
    BAD_REQUEST = 400,
    FORBIDDEN = 403,
    NOT_FOUND = 404,
    METHOD_NOT_ALLOWED = 405,
    INTERNAL_SERVER_ERROR = 500
};

enum class MimeType {
    TEXT_PLAIN,
    HTML
};

class Response {
public:
    Response(const std::string& version, HttpCode code);

    void AddHeader(std::string name, std::string value);
    void AddData(MimeType mimeType, std::string data);
    std::string Serialize() const;

private:
    std::string version;
    HttpCode code;
    std::map<std::string, std::string> headers;
    std::string data;

    std::string StatusText() const;
    std::string ContentType() const;
};

#endif
