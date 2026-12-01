#include "HttpServer.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#define SOCKET int
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#define closesocket close
#endif

#include <cctype>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>

namespace gw {
namespace http {

namespace {

struct ClientConnection {
    SOCKET sock;
    std::string buffer;
    std::time_t lastActive;
    ClientConnection() : sock(INVALID_SOCKET), lastActive(0) {}
    ClientConnection(SOCKET s, std::time_t ts) : sock(s), lastActive(ts) {}
};

void setNonBlocking(SOCKET s) {
#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(s, FIONBIO, &mode);
#else
    int flags = fcntl(s, F_GETFL, 0);
    if (flags >= 0) {
        fcntl(s, F_SETFL, flags | O_NONBLOCK);
    }
#endif
}

std::string toLowerCopy(const std::string& s) {
    std::string out(s);
    for (size_t i = 0; i < out.size(); ++i) {
        out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
    }
    return out;
}

bool sendAll(SOCKET sock, const std::string& data) {
    size_t sentTotal = 0;
    while (sentTotal < data.size()) {
        int chunk = static_cast<int>(data.size() - sentTotal);
        if (chunk > 65536) chunk = 65536;
        int n = send(sock, data.data() + sentTotal, chunk, 0);
        if (n <= 0) {
#ifdef _WIN32
            int err = WSAGetLastError();
            if (err == WSAEWOULDBLOCK) {
                fd_set wfds;
                FD_ZERO(&wfds);
                FD_SET(sock, &wfds);
                timeval tv;
                tv.tv_sec = 2;
                tv.tv_usec = 0;
                if (select(static_cast<int>(sock) + 1, nullptr, &wfds, nullptr, &tv) > 0) {
                    continue;
                }
            }
#endif
            return false;
        }
        sentTotal += static_cast<size_t>(n);
    }
    return true;
}

} // namespace

std::string HttpServer::urlDecode(const std::string& encoded) {
    std::string out;
    out.reserve(encoded.size());
    for (size_t i = 0; i < encoded.size(); ++i) {
        if (encoded[i] == '+') {
            out.push_back(' ');
        } else if (encoded[i] == '%' && i + 2 < encoded.size() &&
                   std::isxdigit(static_cast<unsigned char>(encoded[i + 1])) &&
                   std::isxdigit(static_cast<unsigned char>(encoded[i + 2]))) {
            char hex[3] = {encoded[i + 1], encoded[i + 2], '\0'};
            char decoded = static_cast<char>(std::strtol(hex, nullptr, 16));
            out.push_back(decoded);
            i += 2;
        } else {
            out.push_back(encoded[i]);
        }
    }
    return out;
}

std::string HttpRequest::queryParam(const std::string& key) const {
    if (queryString.empty()) return "";
    size_t pos = 0;
    while (pos <= queryString.size()) {
        size_t amp = queryString.find('&', pos);
        std::string pair = (amp == std::string::npos)
                               ? queryString.substr(pos)
                               : queryString.substr(pos, amp - pos);
        size_t eq = pair.find('=');
        std::string k = (eq == std::string::npos) ? pair : pair.substr(0, eq);
        if (HttpServer::urlDecode(k) == key) {
            return (eq == std::string::npos) ? "" : HttpServer::urlDecode(pair.substr(eq + 1));
        }
        if (amp == std::string::npos) break;
        pos = amp + 1;
    }
    return "";
}

bool HttpRequest::hasQueryParam(const std::string& key) const {
    if (queryString.empty()) return false;
    size_t pos = 0;
    while (pos <= queryString.size()) {
        size_t amp = queryString.find('&', pos);
        std::string pair = (amp == std::string::npos)
                               ? queryString.substr(pos)
                               : queryString.substr(pos, amp - pos);
        size_t eq = pair.find('=');
        std::string k = (eq == std::string::npos) ? pair : pair.substr(0, eq);
        if (HttpServer::urlDecode(k) == key) {
            return true;
        }
        if (amp == std::string::npos) break;
        pos = amp + 1;
    }
    return false;
}

HttpResponse HttpResponse::json(int status, const std::string& jsonBody) {
    HttpResponse r;
    r.statusCode = status;
    r.contentType = "application/json; charset=utf-8";
    r.body = jsonBody;
    return r;
}

HttpResponse HttpResponse::text(int status, const std::string& mime, const std::string& content) {
    HttpResponse r;
    r.statusCode = status;
    r.contentType = mime;
    r.body = content;
    return r;
}

HttpServer::HttpServer(const std::string& host, int port, const std::string& webRootDir)
    : host_(host),
      port_(port),
      webRootDir_(webRootDir),
      apiHandler_(nullptr),
      apiUserData_(nullptr),
      running_(false),
      listenSock_(static_cast<unsigned long long>(INVALID_SOCKET)) {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
}

HttpServer::~HttpServer() {
    stop();
#ifdef _WIN32
    WSACleanup();
#endif
}

void HttpServer::setApiHandler(RouteHandler handler, void* userData) {
    apiHandler_ = handler;
    apiUserData_ = userData;
}

int HttpServer::port() const {
    return port_;
}

bool HttpServer::start() {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        std::cerr << "Failed to create socket\n";
        return false;
    }

    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<unsigned short>(port_));
    if (host_ == "0.0.0.0" || host_.empty()) {
        addr.sin_addr.s_addr = INADDR_ANY;
    } else {
        inet_pton(AF_INET, host_.c_str(), &addr.sin_addr);
    }

    if (bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "Failed to bind " << host_ << ":" << port_ << "\n";
        closesocket(s);
        return false;
    }

    if (listen(s, 64) == SOCKET_ERROR) {
        std::cerr << "Failed to listen on socket\n";
        closesocket(s);
        return false;
    }

    setNonBlocking(s);
    listenSock_ = static_cast<unsigned long long>(s);
    running_ = true;
    return true;
}

void HttpServer::stop() {
    running_ = false;
    SOCKET s = static_cast<SOCKET>(listenSock_);
    if (s != INVALID_SOCKET) {
        closesocket(s);
        listenSock_ = static_cast<unsigned long long>(INVALID_SOCKET);
    }
}

void HttpServer::run() {
    SOCKET listenFd = static_cast<SOCKET>(listenSock_);
    if (listenFd == INVALID_SOCKET) {
        return;
    }

    ds::DynamicArray<ClientConnection> clients;

    while (running_) {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(listenFd, &readSet);
        SOCKET maxFd = listenFd;

        for (size_t i = 0; i < clients.size(); ++i) {
            FD_SET(clients[i].sock, &readSet);
            if (clients[i].sock > maxFd) {
                maxFd = clients[i].sock;
            }
        }

        timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 200000; // 200ms tick to clean idle sockets and check running_
        int ready = select(static_cast<int>(maxFd) + 1, &readSet, nullptr, nullptr, &tv);
        std::time_t now = std::time(nullptr);

        if (ready > 0 && FD_ISSET(listenFd, &readSet)) {
            while (true) {
                SOCKET c = accept(listenFd, nullptr, nullptr);
                if (c == INVALID_SOCKET) {
                    break;
                }
                setNonBlocking(c);
                clients.pushBack(ClientConnection(c, now));
            }
        }

        for (size_t i = clients.size(); i > 0; --i) {
            size_t idx = i - 1;
            ClientConnection& conn = clients[idx];
            bool closeConn = false;

            if (ready > 0 && FD_ISSET(conn.sock, &readSet)) {
                char chunk[4096];
                int n = recv(conn.sock, chunk, sizeof(chunk), 0);
                if (n > 0) {
                    conn.buffer.append(chunk, static_cast<size_t>(n));
                    conn.lastActive = now;

                    // Check if HTTP request headers + Content-Length body are complete
                    size_t headerEnd = conn.buffer.find("\r\n\r\n");
                    if (headerEnd != std::string::npos) {
                        std::string headerBlock = conn.buffer.substr(0, headerEnd);
                        std::string lowerHdr = toLowerCopy(headerBlock);
                        size_t contentLen = 0;
                        size_t clPos = lowerHdr.find("content-length:");
                        if (clPos != std::string::npos) {
                            size_t lineEnd = lowerHdr.find("\r\n", clPos);
                            std::string valStr = headerBlock.substr(
                                clPos + 15,
                                (lineEnd == std::string::npos ? headerBlock.size() : lineEnd) - (clPos + 15));
                            contentLen = static_cast<size_t>(std::strtoull(valStr.c_str(), nullptr, 10));
                        }

                        size_t bodyStart = headerEnd + 4;
                        if (conn.buffer.size() - bodyStart >= contentLen) {
                            HttpRequest req;
                            size_t firstLineEnd = headerBlock.find("\r\n");
                            std::string reqLine = (firstLineEnd == std::string::npos)
                                                      ? headerBlock
                                                      : headerBlock.substr(0, firstLineEnd);
                            std::istringstream iss(reqLine);
                            std::string target;
                            iss >> req.method >> target;
                            req.rawPath = target;
                            size_t qPos = target.find('?');
                            if (qPos == std::string::npos) {
                                req.path = target;
                            } else {
                                req.path = target.substr(0, qPos);
                                req.queryString = target.substr(qPos + 1);
                            }
                            req.body = conn.buffer.substr(bodyStart, contentLen);

                            HttpResponse resp = handleRequest(req);
                            std::ostringstream hdr;
                            hdr << "HTTP/1.1 " << resp.statusCode << " " << statusReason(resp.statusCode) << "\r\n"
                                << "Content-Type: " << resp.contentType << "\r\n"
                                << "Content-Length: " << resp.body.size() << "\r\n"
                                << "Access-Control-Allow-Origin: *\r\n"
                                << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
                                << "Access-Control-Allow-Headers: Content-Type\r\n"
                                << "Cache-Control: no-store\r\n"
                                << "Connection: close\r\n\r\n";
                            std::string wire = hdr.str();
                            wire += resp.body;
                            sendAll(conn.sock, wire);
                            closeConn = true;
                        }
                    } else if (conn.buffer.size() > 65536) {
                        closeConn = true; // Guard against oversized malformed headers
                    }
                } else if (n == 0) {
                    closeConn = true;
                }
            }

            if (!closeConn && (now - conn.lastActive) >= 5) {
                closeConn = true;
            }

            if (closeConn) {
                closesocket(conn.sock);
                clients.removeAt(idx);
            }
        }
    }

    for (size_t i = 0; i < clients.size(); ++i) {
        closesocket(clients[i].sock);
    }
}

HttpResponse HttpServer::handleRequest(const HttpRequest& req) const {
    if (req.method == "OPTIONS") {
        return HttpResponse::text(204, "text/plain", "");
    }
    if (req.path.compare(0, 5, "/api/") == 0 || req.path == "/api") {
        if (apiHandler_ != nullptr) {
            return apiHandler_(req, apiUserData_);
        }
        return HttpResponse::json(500, "{\"ok\":false,\"error\":\"API handler not configured\"}");
    }
    if (req.method != "GET" && req.method != "HEAD") {
        return HttpResponse::json(405, "{\"ok\":false,\"error\":\"Method not allowed\"}");
    }
    return serveStaticFile(req.path);
}

HttpResponse HttpServer::serveStaticFile(const std::string& cleanPath) const {
    if (cleanPath.find("..") != std::string::npos || cleanPath.find('\\') != std::string::npos) {
        return HttpResponse::text(403, "text/plain; charset=utf-8", "Forbidden");
    }

    std::string rel = (cleanPath == "/" || cleanPath.empty()) ? "/index.html" : cleanPath;
    std::string fullPath = webRootDir_ + rel;

    std::ifstream ifs(fullPath.c_str(), std::ios::in | std::ios::binary);
    if (!ifs.is_open()) {
        // SPA fallback only for non-asset routes without extension
        if (rel.find('.') == std::string::npos) {
            fullPath = webRootDir_ + "/index.html";
            ifs.open(fullPath.c_str(), std::ios::in | std::ios::binary);
        }
        if (!ifs.is_open()) {
            return HttpResponse::text(404, "text/plain; charset=utf-8", "Not Found");
        }
    }

    std::ostringstream oss;
    oss << ifs.rdbuf();
    return HttpResponse::text(200, mimeTypeForPath(fullPath), oss.str());
}

std::string HttpServer::mimeTypeForPath(const std::string& path) {
    std::string lower = toLowerCopy(path);
    size_t dot = lower.rfind('.');
    if (dot == std::string::npos) return "application/octet-stream";
    std::string ext = lower.substr(dot);
    if (ext == ".html") return "text/html; charset=utf-8";
    if (ext == ".css") return "text/css; charset=utf-8";
    if (ext == ".js") return "application/javascript; charset=utf-8";
    if (ext == ".svg") return "image/svg+xml";
    if (ext == ".json") return "application/json; charset=utf-8";
    if (ext == ".png") return "image/png";
    if (ext == ".ico") return "image/x-icon";
    return "application/octet-stream";
}

std::string HttpServer::statusReason(int code) {
    switch (code) {
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        case 400: return "Bad Request";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 409: return "Conflict";
        case 500: return "Internal Server Error";
        default: return "OK";
    }
}

} // namespace http
} // namespace gw
