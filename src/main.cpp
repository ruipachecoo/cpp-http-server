#include "HttpServer.hpp"
#include <exception>
#include <iostream>

int main() {
    try {
        HttpServer server;

        server.addRoute("GET", "/", [](const HttpRequest&) {
            HttpResponse response;
            response.headers["Content-Type"] = "text/html; charset=utf-8";
            response.body = "<h1>Hello from C++ Windows HTTP Server!</h1>";
            return response;
        });

        server.addRoute("GET", "/health", [](const HttpRequest&) {
            HttpResponse response;
            response.headers["Content-Type"] = "application/json";
            response.body = R"({"status":"ok"})";
            return response;
        });

        server.addRoute("POST", "/echo", [](const HttpRequest& request) {
            HttpResponse response;
            response.headers["Content-Type"] = "text/plain; charset=utf-8";
            response.body = request.body;
            return response;
        });

        server.start(8080);
    } catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << std::endl;
        return 1;
    }

    return 0;
}
