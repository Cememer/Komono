#include "net/http_client.hpp"

#include <curl/curl.h>

#include "platform/platform.hpp"

namespace komono::net
{

namespace
{

constexpr long CONNECT_TIMEOUT_SEC = 5;
constexpr long TIMEOUT_SEC         = 20;

size_t appendBody(char* data, size_t size, size_t count, void* userdata)
{
    auto* body = static_cast<std::string*>(userdata);
    body->append(data, size * count);
    return size * count;
}

}  // namespace

void globalInit()
{
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

void globalCleanup()
{
    curl_global_cleanup();
}

HttpClient::HttpClient()
    : curl_(curl_easy_init())
{
}

HttpClient::~HttpClient()
{
    if (curl_)
        curl_easy_cleanup(curl_);
}

HttpResponse HttpClient::get(const std::string& url)
{
    HttpResponse response;
    if (!curl_)
    {
        response.error = "curl_easy_init failed";
        return response;
    }

    // 前の取得の設定を消してから設定し直す(接続とセッションのキャッシュは残る)
    curl_easy_reset(curl_);

    char errorBuffer[CURL_ERROR_SIZE] = {};
    const std::string userAgent       = std::string("Komono/") + KOMONO_VERSION;

    curl_easy_setopt(curl_, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl_, CURLOPT_USERAGENT, userAgent.c_str());
    curl_easy_setopt(curl_, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl_, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl_, CURLOPT_CONNECTTIMEOUT, CONNECT_TIMEOUT_SEC);
    curl_easy_setopt(curl_, CURLOPT_TIMEOUT, TIMEOUT_SEC);
    // 対応している圧縮方式 (gzip など) をすべて受け付ける。チャンネル一覧の JSON が小さくなる
    curl_easy_setopt(curl_, CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(curl_, CURLOPT_ERRORBUFFER, errorBuffer);
    curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, appendBody);
    curl_easy_setopt(curl_, CURLOPT_WRITEDATA, &response.body);

    // 証明書は常に検証する。同梱の CA があればディレクトリで渡し、無ければ libcurl の既定に任せる。
    // Switch の libcurl は CA ファイル (CAINFO) を 1 回で取り込むため、複数の証明書を渡すにはディレクトリを使う
    curl_easy_setopt(curl_, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl_, CURLOPT_SSL_VERIFYHOST, 2L);
    const std::string caDir = platform::caCertsDir();
    if (!caDir.empty())
        curl_easy_setopt(curl_, CURLOPT_CAPATH, caDir.c_str());

    const CURLcode code = curl_easy_perform(curl_);
    if (code != CURLE_OK)
    {
        response.error = errorBuffer[0] != '\0' ? errorBuffer : curl_easy_strerror(code);
        return response;
    }

    curl_easy_getinfo(curl_, CURLINFO_RESPONSE_CODE, &response.status);
    return response;
}

}  // namespace komono::net
