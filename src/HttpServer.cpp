#include "HttpServer.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>

HttpServer::HttpServer() : running_(false) {}

HttpServer::~HttpServer() {
    stop();
}

void HttpServer::addRoute(const std::string& method, const std::string& path, RouteHandler handler) {
    routes_[{method, path}] = std::move(handler);
}

void HttpServer::start(unsigned short port) {
    WinsockSession winsock;

    SOCKET rawSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (rawSocket == INVALID_SOCKET) {
        throw std::runtime_error("Failed to create socket: " + std::to_string(WSAGetLastError()));
    }
    listenSocket_.reset(rawSocket);

    int optValue = 1;
    setsockopt(listenSocket_.get(), SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&optValue), sizeof(optValue));

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(port);

    if (bind(listenSocket_.get(), reinterpret_cast<sockaddr*>(&serverAddress), sizeof(serverAddress)) == SOCKET_ERROR) {
        throw std::runtime_error("Bind failed: " + std::to_string(WSAGetLastError()));
    }

    if (listen(listenSocket_.get(), SOMAXCONN) == SOCKET_ERROR) {
        throw std::runtime_error("Listen failed: " + std::to_string(WSAGetLastError()));
    }

    running_ = true;
    std::cout << "Server listening on http://localhost:" << port << std::endl;

    while (running_) {
        SOCKET rawClient = accept(listenSocket_.get(), nullptr, nullptr);
        if (rawClient == INVALID_SOCKET) {
            if (!running_) {
                break;
            }
            std::cerr << "Accept failed: " << WSAGetLastError() << std::endl;
            continue;
        }

        handleClient(SocketHandle(rawClient));
    }
}

void HttpServer::stop() {
    running_ = false;
    listenSocket_.reset();
}

void HttpServer::handleClient(SocketHandle clientSocket) const {
    std::string rawRequest = receiveRequest(clientSocket.get());
    if (rawRequest.empty()) {
        return;
    }

    HttpRequest request = parseRequest(rawRequest);
    std::cout << request.method << " " << request.path << std::endl;

    HttpResponse response = routeRequest(request);
    sendResponse(clientSocket.get(), response);
}

std::string HttpServer::receiveRequest(SOCKET clientSocket) const {
    constexpr int bufferSize = 4096;
    char buffer[bufferSize];
    int bytesReceived = recv(clientSocket, buffer, bufferSize, 0);
    if (bytesReceived <= 0) {
        return "";
    }
    return std::string(buffer, bytesReceived);
}

void HttpServer::sendResponse(SOCKET clientSocket, const HttpResponse& response) const {
    std::string serialized = response.serialize();
    int totalSent = 0;
    int totalSize = static_cast<int>(serialized.size());

    while (totalSent < totalSize) {
        int sent = send(clientSocket, serialized.data() + totalSent, totalSize - totalSent, 0);
        if (sent == SOCKET_ERROR) {
            std::cerr << "Send failed: " << WSAGetLastError() << std::endl;
            break;
        }
        totalSent += sent;
    }
}

HttpRequest HttpServer::parseRequest(const std::string& rawRequest) const {
    HttpRequest request;
    std::size_t headerEnd = rawRequest.find("\r\n\r\n");
    std::string headerSection = (headerEnd != std::string::npos)
        ? rawRequest.substr(0, headerEnd)
        : rawRequest;

    if (headerEnd != std::string::npos) {
        request.body = rawRequest.substr(headerEnd + 4);
    }

    std::istringstream stream(headerSection);
    std::string requestLine;
    if (std::getline(stream, requestLine)) {
        if (!requestLine.empty() && requestLine.back() == '\r') {
            requestLine.pop_back();
        }
        std::istringstream lineStream(requestLine);
        lineStream >> request.method >> request.path >> request.version;
    }

    std::string headerLine;
    while (std::getline(stream, headerLine)) {
        if (!headerLine.empty() && headerLine.back() == '\r') {
            headerLine.pop_back();
        }
        std::size_t colonPos = headerLine.find(':');
        if (colonPos != std::string::npos) {
            std::string key = headerLine.substr(0, colonPos);
            std::string value = headerLine.substr(colonPos + 1);
            std::size_t firstNonSpace = value.find_first_not_of(" \t");
            if (firstNonSpace != std::string::npos) {
                value = value.substr(firstNonSpace);
            }
            request.headers[key] = value;
        }
    }

    return request;
}

HttpResponse HttpServer::routeRequest(const HttpRequest& request) const {
    auto it = routes_.find({request.method, request.path});
    if (it != routes_.end()) {
        return it->second(request);
    }

    HttpResponse notFound;
    notFound.statusCode = 404;
    notFound.statusText = "Not Found";
    notFound.body = "404 Not Found";
    return notFound;
}
