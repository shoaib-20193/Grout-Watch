#ifndef GROUTWATCH_HTTP_SERVER_H
#define GROUTWATCH_HTTP_SERVER_H

#include "ds/DynamicArray.h"
#include <string>

namespace gw {
namespace http {

struct HttpRequest {
    std::string method;
    std::string rawPath;
    std::string path;
    std::string queryString;
    std::string body;

    // Extracts a URL-decoded query parameter by name; returns empty string if absent.
    std::string queryParam(const std::string& key) const;
    bool hasQueryParam(const std::string& key) const;
};

struct HttpResponse {
    int statusCode;
    std::string contentType;
    std::string body;

    HttpResponse() : statusCode(200), contentType("application/json; charset=utf-8") {}
    static HttpResponse json(int status, const std::string& jsonBody);
    static HttpResponse text(int status, const std::string& mime, const std::string& content);
};

typedef HttpResponse (*RouteHandler)(const HttpRequest& req, void* userData);

/**
 * @brief Lightweight single-threaded select()-based HTTP/1.1 server for local desktop browser access.
 */
class HttpServer {
public:
    HttpServer(const std::string& host, int port, const std::string& webRootDir);
    ~HttpServer();

    void setApiHandler(RouteHandler handler, void* userData);

    // Binds and listens; returns false on port conflict or socket failure.
    bool start();

    // Runs blocking server loop until stop() is called.
    void run();

    // Signals the server loop to exit cleanly.
    void stop();

    int port() const;

    static std::string urlDecode(const std::string& encoded);

private:
    std::string host_;
    int port_;
    std::string webRootDir_;
    RouteHandler apiHandler_;
    void* apiUserData_;
    bool running_;

    // Platform socket descriptor stored as unsigned long long to avoid pulling winsock2.h into header
    unsigned long long listenSock_;

    HttpResponse handleRequest(const HttpRequest& req) const;
    HttpResponse serveStaticFile(const std::string& cleanPath) const;
    static std::string mimeTypeForPath(const std::string& path);
    static std::string statusReason(int code);
};

} // namespace http
} // namespace gw

#endif // GROUTWATCH_HTTP_SERVER_H
