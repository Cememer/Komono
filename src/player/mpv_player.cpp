#include "player/mpv_player.hpp"

#include <chrono>
#include <cstring>

#include <mpv/client.h>
#include <mpv/render_gl.h>

#include <borealis.hpp>

#include "platform/platform.hpp"
#include "player/curl_stream_protocol.hpp"

namespace komono
{

namespace
{

void* getProcAddress(void* /*ctx*/, const char* name)
{
    return platform::getGLProcAddress(name);
}

// mpv のログを Borealis のロガーに流す
void logMessage(const mpv_event_log_message& msg)
{
    std::string text = msg.text ? msg.text : "";
    if (!text.empty() && text.back() == '\n')
        text.pop_back();

    switch (msg.log_level)
    {
        case MPV_LOG_LEVEL_FATAL:
        case MPV_LOG_LEVEL_ERROR:
            brls::Logger::error("[mpv/{}] {}", msg.prefix, text);
            break;
        case MPV_LOG_LEVEL_WARN:
            brls::Logger::warning("[mpv/{}] {}", msg.prefix, text);
            break;
        case MPV_LOG_LEVEL_INFO:
            brls::Logger::info("[mpv/{}] {}", msg.prefix, text);
            break;
        default:
            brls::Logger::debug("[mpv/{}] {}", msg.prefix, text);
            break;
    }
}

// mpv のオプションを設定する。古い mpv に無い値 (deinterlace=auto は 0.38 から) などで
// 失敗しても再生はできるので、ログに残すだけにする
void setOption(mpv_handle* mpv, const char* key, const char* value)
{
    const int err = mpv_set_option_string(mpv, key, value);
    if (err < 0)
        brls::Logger::warning("mpv option {}={} was not applied: {}", key, value, mpv_error_string(err));
}

// map から key の値を探す。無ければ nullptr
const mpv_node* findNode(const mpv_node& map, const char* key)
{
    if (map.format != MPV_FORMAT_NODE_MAP)
        return nullptr;
    for (int i = 0; i < map.u.list->num; i++)
        if (std::strcmp(map.u.list->keys[i], key) == 0)
            return &map.u.list->values[i];
    return nullptr;
}

// 先読みの終わりの間際に移ると、すぐに続きを待つことになる。この秒数より手前なら先読みの中とみなす
constexpr double CACHE_END_MARGIN_SEC = 1.0;

}  // namespace

MpvPlayer::MpvPlayer()
{
    if (!initialize())
    {
        brls::Logger::error("Failed to initialize mpv");
        state_ = PlayerState::Error;
    }
}

MpvPlayer::~MpvPlayer()
{
    // 描画コンテキストは mpv 本体より先に、GL コンテキストのあるスレッドで破棄する
    if (render_)
        mpv_render_context_free(render_);
    if (mpv_)
        mpv_terminate_destroy(mpv_);
}

bool MpvPlayer::initialize()
{
    mpv_ = mpv_create();
    if (!mpv_)
        return false;

    const std::pair<const char*, const char*> commonOptions[] = {
        {"vo", "libmpv"},
        {"idle", "yes"},
        {"terminal", "no"},
        {"user-agent", "Komono/" KOMONO_VERSION},
        // ライブ配信なので、数秒ぶん先読みしつつメモリを使いすぎないようにする
        {"cache", "yes"},
        {"demuxer-max-bytes", "32MiB"},
        {"demuxer-max-back-bytes", "8MiB"},
        // original 画質 (放送そのままの 1080i の MPEG-2) は、インターレースの印が付いたフレームだけ
        // bwdif (mode=send_field) で 1 フィールドを 1 フレームにして、59.94fps で出す。
        // KonomiTV が変換した H.264 / HEVC はプログレッシブなので、何もしない
        {"deinterlace", "auto"},
        // 画面はメインループが vsync ごとに描く。既定 (0.05 秒) では mpv_render_context_render() が
        // フレームの表示予定時刻まで止まり、30fps の映像だと UI まで 30fps に落ちるので、待たせない
        {"video-timing-offset", "0"},
    };
    for (const auto& [key, value] : commonOptions)
        setOption(mpv_, key, value);
    for (const auto& [key, value] : platform::mpvOptions())
        setOption(mpv_, key.c_str(), value.c_str());

    // データのディレクトリに mpv.conf を置くと、mpv_initialize() で読まれて上の設定を上書きする。
    // 再生の設定を、ビルドし直さずに実機で試すために使う (無ければ何もしない)
    const std::string configDir = platform::dataDir();
    setOption(mpv_, "config-dir", configDir.c_str());
    setOption(mpv_, "config", "yes");

    mpv_request_log_messages(mpv_, brls::Logger::getLogLevel() >= brls::LogLevel::LOG_DEBUG ? "v" : "info");

    if (mpv_initialize(mpv_) < 0)
        return false;

    // http / https は libcurl で受信する (FFmpeg の通信は使わない)
    if (!registerCurlStreamProtocol(mpv_, &streams_))
        return false;

    mpv_opengl_init_params glParams{};
    glParams.get_proc_address = getProcAddress;

    int advancedControl = 0;
    mpv_render_param params[] = {
        {MPV_RENDER_PARAM_API_TYPE, const_cast<char*>(MPV_RENDER_API_TYPE_OPENGL)},
        {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &glParams},
        {MPV_RENDER_PARAM_ADVANCED_CONTROL, &advancedControl},
        {MPV_RENDER_PARAM_INVALID, nullptr},
    };
    if (mpv_render_context_create(&render_, mpv_, params) < 0)
    {
        render_ = nullptr;
        return false;
    }
    mpv_render_context_set_update_callback(render_, onRenderUpdate, this);

    brls::Logger::info("mpv initialized ({}, {})", platform::name(), getString("mpv-version"));
    return true;
}

void MpvPlayer::onRenderUpdate(void* ctx)
{
    // mpv のスレッドから呼ばれる。描画はメインスレッドで行うので印だけ付ける
    static_cast<MpvPlayer*>(ctx)->updatePending_ = true;
}

void MpvPlayer::load(const std::string& url)
{
    loadTarget(toCurlStreamUrl(url), url);
}

void MpvPlayer::loadSegments(std::vector<std::string> urls)
{
    if (!mpv_ || urls.empty())
        return;
    // 10 秒や 30 秒の移動を、なるべく読み込み直さずに済ませるため、ライブ配信より多く溜める
    // (1080p で 10 秒は約 13 MB、30 秒は約 40 MB)
    mpv_set_property_string(mpv_, "demuxer-max-bytes", "56MiB");
    mpv_set_property_string(mpv_, "demuxer-max-back-bytes", "48MiB");
    // 録画のセグメントは、約 6 秒ぶんの音声をまとめて映像より先に送ってくる。FFmpeg は既定では 7 秒ぶん読むと
    // 解析を打ち切り、映像の大きさが分からないまま再生を始める。Switch 2 の h264_viddec は大きさが無いと
    // デコーダーを作れず映像が出ないので、映像に届くまで読ませる (揃えばすぐに終わるので、開始は遅れない)
    mpv_set_property_string(mpv_, "demuxer-lavf-analyzeduration", "30");

    const std::string name = urls.front();
    loadTarget(streams_.segments.add(std::move(urls)), name);
}

void MpvPlayer::loadTarget(const std::string& target, const std::string& name)
{
    if (!mpv_)
        return;

    brls::Logger::info("Load: {}", name);
    errorMessage_.clear();
    streams_.errors.take();
    loadStart_ = std::chrono::steady_clock::now();
    setState(PlayerState::Loading);

    const char* cmd[] = {"loadfile", target.c_str(), "replace", nullptr};
    mpv_command_async(mpv_, 0, cmd);
}

void MpvPlayer::setPaused(bool paused)
{
    if (!mpv_)
        return;
    int flag = paused ? 1 : 0;
    mpv_set_property_async(mpv_, 0, "pause", MPV_FORMAT_FLAG, &flag);
}

double MpvPlayer::position() const
{
    return mpv_ && state_ == PlayerState::Playing ? getDouble("time-pos") : 0;
}

bool MpvPlayer::seekInCache(double seconds)
{
    if (!mpv_ || state_ != PlayerState::Playing || !isCached(seconds))
        return false;

    const std::string target = std::to_string(seconds);
    const char* cmd[]        = {"seek", target.c_str(), "absolute+exact", nullptr};
    return mpv_command_async(mpv_, 0, cmd) >= 0;
}

bool MpvPlayer::isCached(double seconds) const
{
    mpv_node state;
    if (mpv_get_property(mpv_, "demuxer-cache-state", MPV_FORMAT_NODE, &state) < 0)
        return false;

    bool cached = false;
    const mpv_node* ranges = findNode(state, "seekable-ranges");
    if (ranges && ranges->format == MPV_FORMAT_NODE_ARRAY)
    {
        for (int i = 0; i < ranges->u.list->num && !cached; i++)
        {
            const mpv_node& range = ranges->u.list->values[i];
            const mpv_node* start = findNode(range, "start");
            const mpv_node* end   = findNode(range, "end");
            cached = start && end && start->format == MPV_FORMAT_DOUBLE && end->format == MPV_FORMAT_DOUBLE &&
                     seconds >= start->u.double_ && seconds <= end->u.double_ - CACHE_END_MARGIN_SEC;
        }
    }
    mpv_free_node_contents(&state);
    return cached;
}

void MpvPlayer::stop()
{
    if (!mpv_)
        return;

    const char* cmd[] = {"stop", nullptr};
    mpv_command_async(mpv_, 0, cmd);
}

void MpvPlayer::processEvents()
{
    if (!mpv_)
        return;

    while (true)
    {
        mpv_event* event = mpv_wait_event(mpv_, 0);
        if (event->event_id == MPV_EVENT_NONE)
            break;
        handleEvent(*event);
    }
}

void MpvPlayer::handleEvent(const mpv_event& event)
{
    switch (event.event_id)
    {
        case MPV_EVENT_LOG_MESSAGE:
            logMessage(*static_cast<mpv_event_log_message*>(event.data));
            break;

        case MPV_EVENT_START_FILE:
            setState(PlayerState::Loading);
            break;

        case MPV_EVENT_FILE_LOADED:
            brls::Logger::info("File loaded ({:.2f}s after load)", secondsSinceLoad());
            break;

        case MPV_EVENT_PLAYBACK_RESTART:
            if (state_ != PlayerState::Playing)
                brls::Logger::info("Playback started ({:.2f}s after load)", secondsSinceLoad());
            setState(PlayerState::Playing);
            break;

        case MPV_EVENT_END_FILE:
        {
            auto* end = static_cast<mpv_event_end_file*>(event.data);
            if (end->reason == MPV_END_FILE_REASON_ERROR)
            {
                // 受信に失敗していれば、mpv のエラー (形式が分からない、など) よりそちらの理由を出す
                errorMessage_ = streams_.errors.take();
                if (errorMessage_.empty())
                    errorMessage_ = mpv_error_string(end->error);
                brls::Logger::error("Playback failed: {}", errorMessage_);
                setState(PlayerState::Error);
            }
            else if (end->reason == MPV_END_FILE_REASON_EOF)
            {
                // 再生中に通信が切れたときも、mpv はファイルの終わりとして扱うことがある
                errorMessage_ = streams_.errors.take();
                if (!errorMessage_.empty())
                    brls::Logger::error("Playback stopped: {}", errorMessage_);
                setState(errorMessage_.empty() ? PlayerState::Ended : PlayerState::Error);
            }
            else
            {
                setState(PlayerState::Idle);
            }
            break;
        }

        default:
            break;
    }
}

bool MpvPlayer::render(unsigned int fbo, int width, int height, bool force)
{
    if (!render_)
        return false;

    bool hasFrame = false;
    if (updatePending_.exchange(false))
        hasFrame = (mpv_render_context_update(render_) & MPV_RENDER_UPDATE_FRAME) != 0;
    frames_.onRender(hasFrame);

    const auto start = std::chrono::steady_clock::now();
    FrameRecord record;
    record.timeUs   = std::chrono::duration_cast<std::chrono::microseconds>(start.time_since_epoch()).count();
    record.newFrame = hasFrame;
    if (!hasFrame && !force)
    {
        trace_.add(record);
        return false;
    }
    if (hasFrame)
        readTarget(record);

    // FBO のテクスチャは nanovg が GL の向きのまま読むので、上下は反転しない
    mpv_opengl_fbo target{static_cast<int>(fbo), width, height, 0};
    mpv_render_param params[] = {
        {MPV_RENDER_PARAM_OPENGL_FBO, &target},
        {MPV_RENDER_PARAM_INVALID, nullptr},
    };
    mpv_render_context_render(render_, params);
    const auto elapsed = std::chrono::steady_clock::now() - start;
    if (hasFrame)
        frames_.onRenderTime(elapsed);
    record.renderUs =
        static_cast<int32_t>(std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count());
    trace_.add(record);
    return true;
}

void MpvPlayer::readTarget(FrameRecord& record) const
{
    mpv_render_frame_info info{};
    if (mpv_render_context_get_info(render_, {MPV_RENDER_PARAM_NEXT_FRAME_INFO, &info}) < 0 || info.target_time <= 0)
        return;
    const int64_t now = mpv_get_time_us(mpv_);
    // mpv 0.37 以降は、説明と違ってナノ秒で入っている
    const int64_t target  = info.target_time > now * 100 ? info.target_time / 1000 : info.target_time;
    record.hasTarget      = true;
    record.targetOffsetUs = static_cast<int32_t>(target - now);
}

std::string MpvPlayer::setProperty(const std::string& name, const std::string& value)
{
    if (!mpv_)
        return "mpv is not initialized";
    const int err = mpv_set_property_string(mpv_, name.c_str(), value.c_str());
    if (err < 0)
        return mpv_error_string(err);
    brls::Logger::info("mpv property {}={}", name, value);
    return {};
}

void MpvPlayer::setState(PlayerState state)
{
    if (state_ == state)
        return;
    state_ = state;
    if (stateListener_)
        stateListener_(state);
}

double MpvPlayer::secondsSinceLoad() const
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - loadStart_).count();
}

PlayerStats MpvPlayer::stats() const
{
    PlayerStats s;
    if (!mpv_)
        return s;
    s.hwdec         = getString("hwdec-current");
    // Switch 2 の h264_viddec のように、mpv の hwdec を通さないハードウェアデコーダーもあるので、
    // デコーダーの名前も取る。短い名前 (decoder) がない版の mpv では説明 (decoder-desc) を使う
    s.decoder = getString("current-tracks/video/decoder");
    if (s.decoder.empty())
        s.decoder = getString("current-tracks/video/decoder-desc");
    s.videoCodec    = getString("video-codec");
    s.width         = getInt("video-params/w");
    s.height        = getInt("video-params/h");
    s.fps           = getDouble("estimated-vf-fps");
    s.deinterlace   = getFlag("deinterlace-active");
    s.frameDrops    = getInt("frame-drop-count");
    s.decoderDrops  = getInt("decoder-frame-drop-count");
    s.receiveBps    = getDouble("cache-speed") * 8.0;
    s.cachedSeconds = getDouble("demuxer-cache-duration");
    s.videoBps      = getDouble("video-bitrate");
    return s;
}

std::string MpvPlayer::getString(const char* name) const
{
    char* value = mpv_get_property_string(mpv_, name);
    if (!value)
        return {};
    std::string result = value;
    mpv_free(value);
    return result;
}

long long MpvPlayer::getInt(const char* name) const
{
    int64_t value = 0;
    mpv_get_property(mpv_, name, MPV_FORMAT_INT64, &value);
    return value;
}

double MpvPlayer::getDouble(const char* name) const
{
    double value = 0;
    mpv_get_property(mpv_, name, MPV_FORMAT_DOUBLE, &value);
    return value;
}

bool MpvPlayer::getFlag(const char* name) const
{
    int value = 0;
    mpv_get_property(mpv_, name, MPV_FORMAT_FLAG, &value);
    return value != 0;
}

}  // namespace komono
