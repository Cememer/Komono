#pragma once

#include <curl/curl.h>

#include <string>

// net 層の中だけで使う、libcurl の共通の設定
namespace komono::net::detail
{

// User-Agent ("Komono/<版>")
const std::string& userAgent();

// URL・User-Agent・証明書の検証など、どの取得にも付ける設定をする。
// errorBuffer は CURL_ERROR_SIZE 以上の大きさで、転送が終わるまで残しておく
void applyCommonOptions(CURL* curl, const std::string& url, char* errorBuffer);

}  // namespace komono::net::detail
