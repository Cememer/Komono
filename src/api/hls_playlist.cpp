#include "api/hls_playlist.hpp"

#include <cstdlib>
#include <sstream>

namespace komono::api
{

namespace
{

constexpr const char* EXTINF = "#EXTINF:";

// playlistUrl と同じディレクトリにあるものとして、絶対 URL にする
std::string resolveUrl(const std::string& uri, const std::string& playlistUrl)
{
    if (uri.rfind("http://", 0) == 0 || uri.rfind("https://", 0) == 0)
        return uri;

    if (uri[0] == '/')
    {
        // "https://host:port" まで
        const size_t scheme = playlistUrl.find("://");
        const size_t path   = playlistUrl.find('/', scheme == std::string::npos ? 0 : scheme + 3);
        return playlistUrl.substr(0, path) + uri;
    }

    const std::string base = playlistUrl.substr(0, playlistUrl.find('?'));
    return base.substr(0, base.rfind('/') + 1) + uri;
}

}  // namespace

std::vector<VideoSegment> parseHlsPlaylist(const std::string& text, const std::string& playlistUrl)
{
    std::vector<VideoSegment> segments;
    std::istringstream lines(text);
    std::string line;
    double start    = 0;
    double duration = 0;
    while (std::getline(lines, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;

        if (line.rfind(EXTINF, 0) == 0)
        {
            duration = std::strtod(line.c_str() + std::char_traits<char>::length(EXTINF), nullptr);
        }
        else if (line[0] != '#')
        {
            segments.push_back({resolveUrl(line, playlistUrl), start, duration});
            start += duration;
            duration = 0;
        }
    }
    return segments;
}

}  // namespace komono::api
