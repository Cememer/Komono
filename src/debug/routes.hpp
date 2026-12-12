#pragma once

#include <functional>
#include <string>

#include <nlohmann/json.hpp>

#include "debug/http_server.hpp"

// 画面ごとにデバッグサーバーの受け口を足すための登録表。すべてメインスレッドで使う
namespace komono::debug
{

using RouteHandler = std::function<HttpResponse(const HttpRequest&)>;

void addRoute(const std::string& method, const std::string& path, RouteHandler handler);
void removeRoute(const std::string& method, const std::string& path);

// 登録がなければ 404 を返す
HttpResponse dispatch(const HttpRequest& request);

HttpResponse jsonResponse(const nlohmann::json& json);
HttpResponse errorResponse(int status, const std::string& message);

}  // namespace komono::debug
