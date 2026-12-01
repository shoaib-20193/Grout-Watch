#ifndef GROUTWATCH_HTTP_API_ROUTES_H
#define GROUTWATCH_HTTP_API_ROUTES_H

#include "HttpServer.h"
#include "service/CatalogIndex.h"
#include "service/UserStateManager.h"

namespace gw {
namespace http {

struct ApiContext {
    service::CatalogIndex& catalog;
    service::UserStateManager& users;

    ApiContext(service::CatalogIndex& cat, service::UserStateManager& usr)
        : catalog(cat), users(usr) {}
};

// Dispatches /api/* HTTP requests to CatalogIndex and UserStateManager.
HttpResponse handleApiRoute(const HttpRequest& req, void* userData);

} // namespace http
} // namespace gw

#endif // GROUTWATCH_HTTP_API_ROUTES_H
