#pragma once

#include <nlohmann/json.hpp>

namespace komono::api
{

// object の key の値を返す。null や欠けている項目は fallback にする。
// サーバーの版で項目が増減しても読めるようにする
template <typename T>
T valueOr(const nlohmann::json& object, const char* key, T fallback)
{
    const auto it = object.find(key);
    if (it == object.end() || it->is_null())
        return fallback;
    return it->get<T>();
}

}  // namespace komono::api
