#include "api/server_url.hpp"

#include <algorithm>
#include <cctype>

namespace komono::api
{

namespace
{

constexpr const char* KONOMITV_LOCAL_SUFFIX = ".local.konomi.tv";

std::string trim(const std::string& s)
{
    const char* spaces = " \t\r\n";
    const auto begin   = s.find_first_not_of(spaces);
    if (begin == std::string::npos)
        return {};
    const auto end = s.find_last_not_of(spaces);
    return s.substr(begin, end - begin + 1);
}

std::string toLower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

bool endsWith(const std::string& s, const std::string& suffix)
{
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// "192.168.1.10" のような IPv4 アドレスか
bool isIPv4(const std::string& host)
{
    int parts = 0;
    size_t pos = 0;
    while (pos <= host.size())
    {
        size_t dot = host.find('.', pos);
        if (dot == std::string::npos)
            dot = host.size();
        const std::string part = host.substr(pos, dot - pos);
        if (part.empty() || part.size() > 3 || !std::all_of(part.begin(), part.end(), ::isdigit) ||
            std::stoi(part) > 255)
            return false;
        parts++;
        pos = dot + 1;
    }
    return parts == 4;
}

}  // namespace

std::string normalizeServerUrl(const std::string& input)
{
    std::string url = trim(input);

    // スキーム
    std::string rest;
    const auto schemeEnd = url.find("://");
    if (schemeEnd == std::string::npos)
    {
        rest = url;
    }
    else
    {
        const std::string scheme = toLower(url.substr(0, schemeEnd));
        if (scheme != "https" && scheme != "http")
            return {};
        rest = url.substr(schemeEnd + 3);
    }

    // ホスト[:ポート] と パス に分ける
    const auto pathBegin = rest.find('/');
    std::string authority = rest.substr(0, pathBegin);
    std::string path      = pathBegin == std::string::npos ? "" : rest.substr(pathBegin);
    while (!path.empty() && path.back() == '/')
        path.pop_back();

    std::string host = authority;
    std::string port;
    const auto colon = authority.rfind(':');
    if (colon != std::string::npos)
    {
        host = authority.substr(0, colon);
        port = authority.substr(colon + 1);
        if (port.empty() || port.size() > 5 || !std::all_of(port.begin(), port.end(), ::isdigit))
            return {};
    }
    host = toLower(host);
    if (host.empty() || host.find_first_of(" \t@?#") != std::string::npos)
        return {};

    if (isIPv4(host))
    {
        std::replace(host.begin(), host.end(), '.', '-');
        host += KONOMITV_LOCAL_SUFFIX;
    }
    if (port.empty() && endsWith(host, KONOMITV_LOCAL_SUFFIX))
        port = std::to_string(DEFAULT_PORT);

    std::string result = "https://" + host;
    if (!port.empty())
        result += ":" + port;
    return result + path;
}

}  // namespace komono::api
