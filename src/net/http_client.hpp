#pragma once

#include <string>

typedef void CURL;

namespace komono::net
{

// HTTP の応答。error が空でなければ、通信そのものに失敗している(名前解決・接続・TLS など)
struct HttpResponse
{
    long status = 0;
    std::string body;
    std::string error;

    bool ok() const
    {
        return error.empty() && status >= 200 && status < 300;
    }
};

// libcurl の初期化と後始末。アプリの起動時と終了時に 1 回ずつ呼ぶ
void globalInit();
void globalCleanup();

// libcurl の easy ハンドルをラップする HTTP クライアント。
// 同じインスタンスで続けて取得すると接続 (TLS のセッション) を使い回すため、ロゴのように
// 同じサーバーから何度も取得するときは 1 つのインスタンスを使う。
// 呼び出しは処理が終わるまで戻らない。1 つのインスタンスを複数のスレッドから同時に使ってはいけない。
class HttpClient
{
  public:
    HttpClient();
    ~HttpClient();

    HttpClient(const HttpClient&)            = delete;
    HttpClient& operator=(const HttpClient&) = delete;

    HttpResponse get(const std::string& url);
    // 本文の無い PUT
    HttpResponse put(const std::string& url);

  private:
    HttpResponse perform(const std::string& url, const char* method);

    CURL* curl_ = nullptr;
};

}  // namespace komono::net
