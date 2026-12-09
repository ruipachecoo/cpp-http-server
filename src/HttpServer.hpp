#pragma once

#include "HttpTypes.hpp"
#include "SocketGuard.hpp"
#include <atomic>
#include <map>
#include <string>

class HttpServer {
public:
    HttpServer();
    ~HttpServer();

    void addRoute(const std::string& method, const std::string& path, RouteHandler handler);
    void start(unsigned short port);
    void stop();

private:
    using RouteKey = std::pair<std::string, std::string>;

    std::map<RouteKey, RouteHandler> routes_;
    std::atomic<bool> running_;
    SocketHandle listenSocket_;

    void handleClient(SocketHandle clientSocket) const;
    HttpRequest parseRequest(const std::string& rawRequest) const;
    HttpResponse routeRequest(const HttpRequest& request) const;
    std::string receiveRequest(SOCKET clientSocket) const;
    void sendResponse(SOCKET clientSocket, const HttpResponse& response) const;
};
