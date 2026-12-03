#include "net/curl_options.hpp"

#include "platform/platform.hpp"

namespace komono::net::detail
{

const std::string& userAgent()
{
    static const std::string value = std::string("Komono/") + KOMONO_VERSION;
    return value;
}

void applyCommonOptions(CURL* curl, const std::string& url, char* errorBuffer)
{
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_USERAGENT, userAgent().c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errorBuffer);

    // 証明書は常に検証する。同梱の CA があればディレクトリで渡し、無ければ libcurl の既定に任せる。
    // Switch の libcurl は CA ファイル (CAINFO) を 1 回で取り込むため、複数の証明書を渡すにはディレクトリを使う
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
    const std::string caDir = platform::caCertsDir();
    if (!caDir.empty())
        curl_easy_setopt(curl, CURLOPT_CAPATH, caDir.c_str());
}

}  // namespace komono::net::detail
