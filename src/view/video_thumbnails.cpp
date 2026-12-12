#include "view/video_thumbnails.hpp"

#include <borealis.hpp>

#include <deque>
#include <mutex>
#include <optional>
#include <unordered_map>

#include "api/konomitv_client.hpp"

namespace komono
{

namespace
{

// 一覧での表示 (192x108) を 1080p の画面で出しても粗く見えない大きさ
constexpr int MAX_WIDTH  = 320;
constexpr int MAX_HEIGHT = 180;

// 取得した WebP。複数のスレッドから使う
class Cache
{
  public:
    static Cache& shared()
    {
        static Cache cache;
        return cache;
    }

    std::optional<std::string> find(const std::string& key)
    {
        std::lock_guard lock(mutex_);
        const auto it = images_.find(key);
        return it == images_.end() ? std::nullopt : std::make_optional(it->second);
    }

    void put(const std::string& key, const std::string& image)
    {
        std::lock_guard lock(mutex_);
        if (!images_.emplace(key, image).second)
            return;
        order_.push_back(key);
        if (order_.size() > MAX_IMAGES)
        {
            images_.erase(order_.front());
            order_.pop_front();
        }
    }

  private:
    static constexpr size_t MAX_IMAGES = 500;

    std::mutex mutex_;
    std::unordered_map<std::string, std::string> images_;
    std::deque<std::string> order_;  // 入れた順
};

}  // namespace

struct VideoThumbnails::State : std::enable_shared_from_this<VideoThumbnails::State>
{
    std::string serverUrl;
    Handler handler;  // UI のスレッドからだけ使う

    std::mutex mutex;
    std::deque<int> queue;
    bool running = false;  // 取得のスレッドが動いている
    bool closed  = false;

    // 取得のスレッドで、queue が空になるまで続ける
    void run()
    {
        // 1 つのクライアントで続けて取得し、接続を使い回す
        api::KonomiTVClient client(serverUrl);
        while (true)
        {
            int id = 0;
            {
                std::lock_guard lock(mutex);
                if (closed || queue.empty())
                {
                    running = false;
                    return;
                }
                id = queue.front();
                queue.pop_front();
            }

            std::optional<RgbaImage> image = load(client, id);
            brls::sync([self = shared_from_this(), id, image = std::move(image)] {
                if (self->handler)
                    self->handler(id, image ? &*image : nullptr);
            });
        }
    }

    std::optional<RgbaImage> load(api::KonomiTVClient& client, int id)
    {
        const std::string key           = serverUrl + "\n" + std::to_string(id);
        std::optional<std::string> data = Cache::shared().find(key);
        if (!data)
        {
            api::ApiResult<std::string> result = client.fetchVideoThumbnail(id);
            if (!result)
            {
                brls::Logger::warning("videos: failed to fetch thumbnail of {}: {}", id, result.error.detail);
                return std::nullopt;
            }
            data = std::move(result.value);
            Cache::shared().put(key, *data);
        }

        std::optional<RgbaImage> image = decodeWebp(*data, MAX_WIDTH, MAX_HEIGHT);
        if (!image)
            brls::Logger::warning("videos: failed to decode thumbnail of {}", id);
        return image;
    }
};

VideoThumbnails::VideoThumbnails(std::string serverUrl, Handler handler)
    : state_(std::make_shared<State>())
{
    state_->serverUrl = std::move(serverUrl);
    state_->handler   = std::move(handler);
}

VideoThumbnails::~VideoThumbnails()
{
    state_->handler = nullptr;
    std::lock_guard lock(state_->mutex);
    state_->closed = true;
}

void VideoThumbnails::request(std::vector<int> videoIds)
{
    {
        std::lock_guard lock(state_->mutex);
        state_->queue.assign(videoIds.begin(), videoIds.end());
        if (state_->queue.empty() || state_->running)
            return;
        state_->running = true;
    }
    // 一覧の取得を待たせないよう、brls::async の 1 本のスレッドではなく、スレッドプールで動かす
    brls::async([state = state_] { state->run(); }, true);
}

}  // namespace komono
