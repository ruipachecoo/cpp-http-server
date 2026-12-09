#pragma once

#include <functional>
#include <map>
#include <string>

struct HttpRequest {
    std::string method;
    std::string path;
    std::string version;
    std::map<std::string, std::string> headers;
    std::string body;
};

struct HttpResponse {
    int statusCode = 200;
    std::string statusText = "OK";
    std::map<std::string, std::string> headers;
    std::string body;

    std::string serialize() const;
};

using RouteHandler = std::function<HttpResponse(const HttpRequest&)>;

inline std::string HttpResponse::serialize() const {
    std::string result = "HTTP/1.1 " + std::to_string(statusCode) + " " + statusText + "\r\n";

    std::map<std::string, std::string> finalHeaders = headers;
    if (finalHeaders.find("Content-Length") == finalHeaders.end()) {
        finalHeaders["Content-Length"] = std::to_string(body.size());
    }
    if (finalHeaders.find("Connection") == finalHeaders.end()) {
        finalHeaders["Connection"] = "close";
    }
    if (finalHeaders.find("Content-Type") == finalHeaders.end()) {
        finalHeaders["Content-Type"] = "text/plain; charset=utf-8";
    }

    for (const auto& pair : finalHeaders) {
        result += pair.first + ": " + pair.second + "\r\n";
    }

    result += "\r\n";
    result += body;
    return result;
}
