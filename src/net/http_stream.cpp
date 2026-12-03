#include "net/http_stream.hpp"

#include <curl/curl.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <iterator>
#include <mutex>
#include <thread>
#include <vector>

#include "net/curl_options.hpp"

namespace komono::net
{

namespace
{

// 動いている転送のスレッドの数
std::mutex activeMutex;
std::condition_variable activeCond;
int activeTransfers = 0;

// HttpStream が手放した転送のスレッド。exited はスレッドの関数を抜ける直前に true になる。
// Switch (libnx) は pthread_detach に対応しておらず (ENOSYS を返し、std::thread::detach() が例外で落ちる)、
// 手放したスレッドも join しないと資源が残るので、ここで預かって終わったものから join する
struct RetiredThread
{
    std::thread thread;
    std::shared_ptr<const std::atomic<bool>> exited;
};

std::mutex retiredMutex;
// アプリの終了時に、終わっていないスレッドの std::thread を破棄して落ちないよう、解放しない
auto* retiredThreads = new std::vector<RetiredThread>();

// 終わったスレッドを join する。関数を抜ける直前なので、待ってもごく短い
void joinExitedThreads()
{
    std::vector<RetiredThread> exited;
    {
        std::lock_guard lock(retiredMutex);
        auto& list     = *retiredThreads;
        const auto mid = std::partition(list.begin(), list.end(), [](const RetiredThread& t) { return !*t.exited; });
        std::move(mid, list.end(), std::back_inserter(exited));
        list.erase(mid, list.end());
    }
    for (auto& t : exited)
        t.thread.join();
}

void retireThread(std::thread thread, std::shared_ptr<const std::atomic<bool>> exited)
{
    {
        std::lock_guard lock(retiredMutex);
        retiredThreads->push_back({std::move(thread), std::move(exited)});
    }
    joinExitedThreads();
}

}  // namespace

void waitForHttpStreams(int timeoutMs)
{
    {
        std::unique_lock lock(activeMutex);
        activeCond.wait_for(lock, std::chrono::milliseconds(timeoutMs), [] { return activeTransfers == 0; });
    }
    joinExitedThreads();
}

struct HttpStream::Transfer
{
    explicit Transfer(size_t bufferBytes)
        : buffer(bufferBytes)
    {
    }

    std::mutex mutex;
    std::condition_variable cond;
    std::vector<char> buffer;  // リングバッファ
    size_t head   = 0;         // 次に読む位置
    size_t size   = 0;         // 溜まっているバイト数
    bool finished = false;     // 転送が終わった (成功・失敗とも)
    std::string error;
    long httpStatus = 0;  // 転送が終わったときに入れる
    std::atomic<bool> cancelled{false};
    std::atomic<bool> exited{false};  // 転送のスレッドが関数を抜ける

    // 受け取ったデータをバッファに足す。打ち切られたら false
    bool write(const char* data, size_t length)
    {
        size_t written = 0;
        std::unique_lock lock(mutex);
        while (written < length)
        {
            // 読む側が追いつくまで受信を止める
            cond.wait(lock, [this] { return size < buffer.size() || cancelled; });
            if (cancelled)
                return false;

            const size_t tail  = (head + size) % buffer.size();
            const size_t chunk = std::min({length - written, buffer.size() - size, buffer.size() - tail});
            std::memcpy(buffer.data() + tail, data + written, chunk);
            size += chunk;
            written += chunk;
            cond.notify_all();
        }
        return true;
    }

    static size_t onWrite(char* data, size_t size, size_t count, void* userdata)
    {
        // size * count と違う値を返すと、libcurl は転送を打ち切る
        return static_cast<Transfer*>(userdata)->write(data, size * count) ? size * count : 0;
    }

    static int onProgress(void* userdata, curl_off_t, curl_off_t, curl_off_t, curl_off_t)
    {
        // 本文が届かないあいだも呼ばれるので、ここで打ち切りを確かめる
        return static_cast<Transfer*>(userdata)->cancelled ? 1 : 0;
    }

    void run(const std::string& url, const Options& options)
    {
        std::string result;
        long status = 0;
        CURL* curl  = curl_easy_init();
        if (!curl)
        {
            result = "curl_easy_init failed";
        }
        else
        {
            char errorBuffer[CURL_ERROR_SIZE] = {};
            detail::applyCommonOptions(curl, url, errorBuffer);
            curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, options.connectTimeoutSec);
            curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 1L);
            curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, options.stallTimeoutSec);
            // 4xx / 5xx は本文を読まずに失敗にする
            curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, onWrite);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, this);
            curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
            curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, onProgress);
            curl_easy_setopt(curl, CURLOPT_XFERINFODATA, this);

            const CURLcode code = curl_easy_perform(curl);
            if (code != CURLE_OK)
                result = errorBuffer[0] != '\0' ? errorBuffer : curl_easy_strerror(code);
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
            curl_easy_cleanup(curl);
        }

        std::lock_guard lock(mutex);
        finished   = true;
        error      = std::move(result);
        httpStatus = status;
        cond.notify_all();
    }
};

HttpStream::HttpStream(std::string url)
    : HttpStream(std::move(url), Options{})
{
}

HttpStream::HttpStream(std::string url, Options options)
    : url_(std::move(url))
    , transfer_(std::make_shared<Transfer>(options.bufferBytes))
{
    {
        std::lock_guard lock(activeMutex);
        activeTransfers++;
    }
    // スレッドは Transfer を共有して持つので、HttpStream が先に消えても安全に終われる
    thread_ = std::thread([transfer = transfer_, url = url_, options] {
        transfer->run(url, options);
        {
            std::lock_guard lock(activeMutex);
            activeTransfers--;
            activeCond.notify_all();
        }
        transfer->exited = true;
    });
}

HttpStream::~HttpStream()
{
    cancel();
    // 終わるのは待たずに預け、後で join する
    retireThread(std::move(thread_), std::shared_ptr<const std::atomic<bool>>(transfer_, &transfer_->exited));
}

void HttpStream::cancel()
{
    transfer_->cancelled = true;
    // 待っている read() と、バッファの空きを待っている受信の両方を起こす
    std::lock_guard lock(transfer_->mutex);
    transfer_->cond.notify_all();
}

std::string HttpStream::error() const
{
    std::lock_guard lock(transfer_->mutex);
    if (transfer_->cancelled)
        return "cancelled";
    return transfer_->error;
}

long HttpStream::httpStatus() const
{
    std::lock_guard lock(transfer_->mutex);
    return transfer_->httpStatus;
}

int64_t HttpStream::read(char* buf, size_t size)
{
    Transfer& t = *transfer_;
    std::unique_lock lock(t.mutex);
    t.cond.wait(lock, [&t] { return t.size > 0 || t.finished || t.cancelled; });

    if (t.cancelled)
        return -1;
    if (t.size == 0)
        return t.error.empty() ? 0 : -1;

    // リングバッファの末尾で折り返す分は 2 回に分けて写す
    size_t copied = 0;
    while (copied < size && t.size > 0)
    {
        const size_t chunk = std::min({size - copied, t.size, t.buffer.size() - t.head});
        std::memcpy(buf + copied, t.buffer.data() + t.head, chunk);
        t.head = (t.head + chunk) % t.buffer.size();
        t.size -= chunk;
        copied += chunk;
    }
    t.cond.notify_all();
    return static_cast<int64_t>(copied);
}

}  // namespace komono::net
