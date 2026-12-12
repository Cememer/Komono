#pragma once

#include <memory>
#include <optional>
#include <string>

#include "api/channel.hpp"
#include "api/video.hpp"

namespace komono::net
{
class HttpClient;
struct HttpResponse;
}

namespace komono::api
{

// API の呼び出しに失敗した理由
enum class ApiErrorKind
{
    Network,  // サーバーに繋がらない (名前解決・接続・TLS・タイムアウト)
    Http,     // サーバーがエラーを返した (4xx / 5xx)
    Parse,    // 応答の形が想定と違う
};

struct ApiError
{
    ApiErrorKind kind = ApiErrorKind::Network;
    long httpStatus   = 0;
    std::string detail;  // ログ用の詳しい理由
};

// API の結果。value が無ければ error に理由が入る
template <typename T>
struct ApiResult
{
    std::optional<T> value;
    ApiError error;

    explicit operator bool() const
    {
        return value.has_value();
    }
};

// KonomiTV サーバーの API クライアント。
// 呼び出しは通信が終わるまで戻らないため、UI のスレッドからは呼ばない。
// 接続を使い回すため、1 つのインスタンスを複数のスレッドから同時に使ってはいけない。
class KonomiTVClient
{
  public:
    // serverUrl は normalizeServerUrl() で整えたもの
    explicit KonomiTVClient(std::string serverUrl);
    ~KonomiTVClient();

    const std::string& serverUrl() const
    {
        return serverUrl_;
    }

    // GET /api/channels
    ApiResult<ChannelList> fetchChannels();

    // GET /api/channels/{display_channel_id}。放送中と次の番組も入る
    ApiResult<Channel> fetchChannel(const std::string& displayChannelId);

    // GET /api/channels/{display_channel_id}/logo。画像 (ふつうは PNG) のバイト列を返す
    ApiResult<std::string> fetchLogo(const std::string& displayChannelId);

    // GET /api/videos。録画番組を新しい順に 30 件ずつ返す。page は 1 から。範囲外なら空のページになる
    ApiResult<RecordedProgramPage> fetchVideos(int page);

    // GET /api/videos/{video_id}/thumbnail。画像 (WebP) のバイト列を返す
    ApiResult<std::string> fetchVideoThumbnail(int videoId);

    // 録画の配信のプレイリストを取得する。quality は videoQualities() のどれか。
    // sessionId は視聴ごとに決める値で、サーバーは 1 つの番組と画質に結び付ける (変えるときは別の値にする)
    ApiResult<std::vector<VideoSegment>> fetchVideoSegments(int videoId, const std::string& quality,
                                                            const std::string& sessionId);

    // 録画の配信のセッションを保つ。サーバーは 10 秒要求が無いとセッションを破棄する
    ApiResult<std::string> keepVideoAlive(int videoId, const std::string& quality, const std::string& sessionId);

    // ライブ配信 (MPEG-TS) の URL。再生は mpv が直接この URL を開く
    static std::string liveStreamUrl(const std::string& serverUrl, const std::string& displayChannelId,
                                     const std::string& quality);

    // ライブ配信の状態を Server-Sent Events で受け取る URL (イベント API)。
    // 「チューナーを起動しています…」などの状態や、配信できなかった理由が届く
    static std::string liveStreamEventsUrl(const std::string& serverUrl, const std::string& displayChannelId,
                                           const std::string& quality);

    // liveStreamUrl() の形の URL から、同じ配信のイベント API の URL を作る。形が違えば空 (テスト再生用)
    static std::string liveStreamEventsUrlFor(const std::string& liveStreamUrl);

  private:
    ApiResult<std::string> get(const std::string& path);
    static ApiResult<std::string> toResult(net::HttpResponse response);

    std::string serverUrl_;
    std::unique_ptr<net::HttpClient> http_;
};

}  // namespace komono::api
