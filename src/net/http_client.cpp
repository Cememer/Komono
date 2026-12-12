#include "net/http_client.hpp"

#include <curl/curl.h>

#include "net/curl_options.hpp"
#include "net/http_stream.hpp"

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
    // 打ち切った受信のスレッドが libcurl を使い終わるのを待ってから後始末する
    waitForHttpStreams(3000);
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
    return perform(url, nullptr);
}

HttpResponse HttpClient::put(const std::string& url)
{
    return perform(url, "PUT");
}

HttpResponse HttpClient::perform(const std::string& url, const char* method)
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
    detail::applyCommonOptions(curl_, url, errorBuffer);
    // 無ければ GET
    if (method)
        curl_easy_setopt(curl_, CURLOPT_CUSTOMREQUEST, method);
    curl_easy_setopt(curl_, CURLOPT_CONNECTTIMEOUT, CONNECT_TIMEOUT_SEC);
    curl_easy_setopt(curl_, CURLOPT_TIMEOUT, TIMEOUT_SEC);
    // 対応している圧縮方式 (gzip など) をすべて受け付ける。チャンネル一覧の JSON が小さくなる
    curl_easy_setopt(curl_, CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, appendBody);
    curl_easy_setopt(curl_, CURLOPT_WRITEDATA, &response.body);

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
