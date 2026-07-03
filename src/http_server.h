#pragma once
#include <string>
#include <vector>
#include <functional>
#include <unordered_map>
#include <sstream>
#include <iostream>
#include <thread>
#include <atomic>
#include <mutex>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    using socklen_t = int;
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #include <arpa/inet.h>
    #define SOCKET int
    #define INVALID_SOCKET (-1)
    #define SOCKET_ERROR (-1)
    #define closesocket close
#endif

struct HttpRequest {
    std::string method;
    std::string path;
    std::string body;
    std::unordered_map<std::string, std::string> headers;
};

struct HttpResponse {
    int         status = 200;
    std::string content_type = "text/plain";
    std::string body;
};

using RouteHandler = std::function<HttpResponse(const HttpRequest&)>;

class HttpServer {
public:
    HttpServer(int port = 8080) : port_(port) {}

    ~HttpServer() { stop(); }

    void get(const std::string& path, RouteHandler handler) {
        routes_["GET:" + path] = std::move(handler);
    }

    void post(const std::string& path, RouteHandler handler) {
        routes_["POST:" + path] = std::move(handler);
    }

    bool start() {
#ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
#endif

        server_sock_ = socket(AF_INET, SOCK_STREAM, 0);
        if (server_sock_ == INVALID_SOCKET) return false;

        int opt = 1;
        setsockopt(server_sock_, SOL_SOCKET, SO_REUSEADDR,
#ifdef _WIN32
            (const char*)&opt,
#else
            &opt,
#endif
            sizeof(opt));

        sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons((u_short)port_);

        if (bind(server_sock_, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            closesocket(server_sock_);
            return false;
        }

        if (listen(server_sock_, 10) == SOCKET_ERROR) {
            closesocket(server_sock_);
            return false;
        }

        running_ = true;
        server_thread_ = std::thread([this] { accept_loop(); });
        return true;
    }

    void stop() {
        running_ = false;
        if (server_sock_ != INVALID_SOCKET) {
            closesocket(server_sock_);
            server_sock_ = INVALID_SOCKET;
        }
        if (server_thread_.joinable())
            server_thread_.join();
#ifdef _WIN32
        WSACleanup();
#endif
    }

    int port() const { return port_; }

private:
    void accept_loop() {
        while (running_) {
            sockaddr_in client_addr = {};
            socklen_t client_len = sizeof(client_addr);
            SOCKET client = accept(server_sock_, (sockaddr*)&client_addr, &client_len);
            if (client == INVALID_SOCKET) continue;

            handle_client(client);
            closesocket(client);
        }
    }

    void handle_client(SOCKET client) {
        char buf[8192] = {};
        int recvd = recv(client, buf, sizeof(buf) - 1, 0);
        if (recvd <= 0) return;

        HttpRequest req;
        parse_request(std::string(buf, recvd), req);

        HttpResponse resp;
        std::string route_key = req.method + ":" + req.path;
        auto it = routes_.find(route_key);
        if (it != routes_.end()) {
            resp = it->second(req);
        } else {
            // 尝试匹配前缀路由（如 /api/ 前缀的路由）
            bool found = false;
            for (const auto& [key, handler] : routes_) {
                // key 格式: "METHOD:/api/prefix"
                auto colon = key.find(':');
                if (colon == std::string::npos) continue;
                std::string key_method = key.substr(0, colon);
                std::string key_path = key.substr(colon + 1);
                if (key_method == req.method && key_path.size() > 1 && key_path.back() == '*') {
                    std::string prefix = key_path.substr(0, key_path.size() - 1);
                    if (req.path.compare(0, prefix.size(), prefix) == 0) {
                        resp = handler(req);
                        found = true;
                        break;
                    }
                }
            }
            if (!found) {
                resp.status = 404;
                resp.body = "Not Found";
            }
        }

        std::string raw = build_response(resp);
        send(client, raw.c_str(), (int)raw.size(), 0);
    }

    void parse_request(const std::string& raw, HttpRequest& req) {
        std::istringstream ss(raw);
        std::string line;
        std::getline(ss, line);
        if (!line.empty() && line.back() == '\r') line.pop_back();

        // 解析请求行: METHOD /path HTTP/1.1
        size_t p1 = line.find(' ');
        size_t p2 = line.find(' ', p1 + 1);
        if (p1 != std::string::npos && p2 != std::string::npos) {
            req.method = line.substr(0, p1);
            req.path = line.substr(p1 + 1, p2 - p1 - 1);
        }

        // 解析请求头
        while (std::getline(ss, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) break;
            auto colon = line.find(':');
            if (colon != std::string::npos) {
                std::string key = line.substr(0, colon);
                std::string val = line.substr(colon + 1);
                // 去除值前导空格
                if (!val.empty() && val[0] == ' ') val = val.substr(1);
                req.headers[key] = val;
            }
        }

        // 解析请求体
        auto it = req.headers.find("Content-Length");
        if (it != req.headers.end()) {
            int len = std::stoi(it->second);
            // 找到 body 起始位置（\r\n\r\n 之后）
            size_t body_start = raw.find("\r\n\r\n");
            if (body_start != std::string::npos) {
                req.body = raw.substr(body_start + 4, len);
            }
        }
    }

    static std::string build_response(const HttpResponse& resp) {
        std::ostringstream ss;
        ss << "HTTP/1.1 " << resp.status << " OK\r\n";
        ss << "Content-Type: " << resp.content_type << "; charset=utf-8\r\n";
        ss << "Content-Length: " << resp.body.size() << "\r\n";
        ss << "Access-Control-Allow-Origin: *\r\n";
        ss << "Connection: close\r\n";
        ss << "\r\n";
        ss << resp.body;
        return ss.str();
    }

    int port_;
    SOCKET server_sock_ = INVALID_SOCKET;
    std::thread server_thread_;
    std::atomic<bool> running_{false};
    std::unordered_map<std::string, RouteHandler> routes_;
};