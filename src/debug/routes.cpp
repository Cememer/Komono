#include "debug/routes.hpp"

#include <map>
#include <utility>

namespace komono::debug
{

namespace
{

std::map<std::pair<std::string, std::string>, RouteHandler>& routes()
{
    static std::map<std::pair<std::string, std::string>, RouteHandler> table;
    return table;
}

}  // namespace

void addRoute(const std::string& method, const std::string& path, RouteHandler handler)
{
    routes()[{method, path}] = std::move(handler);
}

void removeRoute(const std::string& method, const std::string& path)
{
    routes().erase({method, path});
}

HttpResponse dispatch(const HttpRequest& request)
{
    const auto it = routes().find({request.method, request.path});
    if (it == routes().end())
        return errorResponse(404, "not found (some paths are available only while the player is open)");
    return it->second(request);
}

HttpResponse jsonResponse(const nlohmann::json& json)
{
    // mpv の値には UTF-8 でない文字が入りうるので、例外にせず置き換える
    return {200, "application/json", json.dump(2, ' ', false, nlohmann::json::error_handler_t::replace) + "\n"};
}

HttpResponse errorResponse(int status, const std::string& message)
{
    HttpResponse response = jsonResponse({{"error", message}});
    response.status       = status;
    return response;
}

}  // namespace komono::debug
