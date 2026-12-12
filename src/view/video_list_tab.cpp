#include "view/video_list_tab.hpp"

#include <algorithm>

#include "api/konomitv_client.hpp"
#include "config/settings.hpp"
#include "view/api_error_text.hpp"
#include "view/video_player_activity.hpp"
#include "view/video_row.hpp"
#include "view/video_thumbnails.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

// 画面に出ている行の前後に、この行数だけサムネイルを用意しておく
constexpr size_t THUMBNAIL_MARGIN_ROWS = 8;
// 残りがこの行数を切ったら、続きを取得する
constexpr size_t FETCH_AHEAD_ROWS = 12;
// 続きの取得に失敗したとき、次に試すまでの間隔 (ms)
constexpr long RETRY_INTERVAL_MS = 5000;

}  // namespace

VideoListTab::VideoListTab()
{
    inflateFromXMLRes("xml/tabs/video_list.xml");

    serverUrl_ = SettingsStore::shared().get().serverUrl;
    if (serverUrl_.empty())
    {
        hasMore_ = false;
        showMessage("komono/channels/no_server"_i18n);
        return;
    }

    thumbnails_ = std::make_unique<VideoThumbnails>(
        serverUrl_, [this](int videoId, const RgbaImage* image) { onThumbnail(videoId, image); });

    showMessage("komono/videos/loading"_i18n);
    fetchNextPage();
}

VideoListTab::~VideoListTab() = default;

brls::View* VideoListTab::create()
{
    return new VideoListTab();
}

void VideoListTab::showMessage(const std::string& text)
{
    message_->setText(text);
    message_->setVisibility(brls::Visibility::VISIBLE);
    scroll_->setVisibility(brls::Visibility::GONE);
}

void VideoListTab::fetchNextPage()
{
    if (fetching_ || !hasMore_)
        return;
    fetching_ = true;

    auto alive            = aliveToken_.watch();
    const std::string url = serverUrl_;
    const int page        = nextPage_;
    brls::async([this, alive, url, page] {
        api::KonomiTVClient client(url);
        api::ApiResult<api::RecordedProgramPage> result = client.fetchVideos(page);

        brls::sync([this, alive, page, result] {
            if (!*alive)
                return;
            fetching_ = false;

            if (!result)
            {
                brls::Logger::warning("videos: failed to fetch page {}: {}", page, result.error.detail);
                if (entries_.empty())
                    showMessage(apiErrorTextWithDetail(result.error));
                // タブを開いているあいだ、間を空けて取得し直す
                brls::delay(RETRY_INTERVAL_MS, [this, alive] {
                    if (*alive)
                        fetchNextPage();
                });
                return;
            }
            nextPage_++;
            appendRows(*result.value);
        });
    });
}

void VideoListTab::appendRows(const api::RecordedProgramPage& page)
{
    if (page.programs.empty())
        hasMore_ = false;

    for (const api::RecordedProgram& recorded : page.programs)
    {
        // 一覧を見ているあいだに録画が増えると、ページの境目がずれて同じ録画がもう一度届く
        const size_t index = entries_.size();
        if (!indexById_.emplace(recorded.id, index).second)
            continue;

        auto* row = new VideoRow(recorded);
        row->registerClickAction([this, index](brls::View*) {
            play(index);
            return true;
        });
        list_->addView(row);
        entries_.push_back({recorded, row, ThumbnailState::None});
    }

    if (static_cast<int>(entries_.size()) >= page.total)
        hasMore_ = false;

    if (entries_.empty())
    {
        showMessage("komono/videos/empty"_i18n);
        return;
    }
    message_->setVisibility(brls::Visibility::GONE);
    scroll_->setVisibility(brls::Visibility::VISIBLE);
    // 足した行が画面の近くにあれば、サムネイルを取得する
    visible_ = {};
}

void VideoListTab::draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style,
                        brls::FrameContext* ctx)
{
    brls::Box::draw(vg, x, y, width, height, style, ctx);

    if (entries_.empty() || rangePending_)
        return;

    const float top    = std::max(0.0f, scroll_->getContentOffsetY() - list_->getPaddingTop());
    const float bottom = scroll_->getContentOffsetY() + scroll_->getHeight();
    Range range;
    range.begin = std::min(entries_.size(), static_cast<size_t>(top / VideoRow::PITCH));
    range.end   = std::min(entries_.size(), static_cast<size_t>(std::max(0.0f, bottom) / VideoRow::PITCH) + 1);
    if (range.begin == visible_.begin && range.end == visible_.end)
        return;

    // 描画の途中で配置やテクスチャを変えないよう、反映は次のフレームに回す
    rangePending_ = true;
    auto alive    = aliveToken_.watch();
    brls::sync([this, alive, range] {
        if (!*alive)
            return;
        rangePending_ = false;
        onVisibleRangeChanged(range);
    });
}

void VideoListTab::onVisibleRangeChanged(Range range)
{
    visible_ = range;
    updateThumbnails();
    if (range.end + FETCH_AHEAD_ROWS >= entries_.size())
        fetchNextPage();
}

void VideoListTab::updateThumbnails()
{
    const size_t begin = visible_.begin > THUMBNAIL_MARGIN_ROWS ? visible_.begin - THUMBNAIL_MARGIN_ROWS : 0;
    const size_t end   = std::min(entries_.size(), visible_.end + THUMBNAIL_MARGIN_ROWS);

    std::vector<int> wanted;
    const auto want = [this, &wanted](size_t index) {
        if (entries_[index].thumbnail == ThumbnailState::None)
            wanted.push_back(entries_[index].recorded.id);
    };
    // 見えている行、その先、その手前の順に取得する
    for (size_t i = visible_.begin; i < end; i++)
        want(i);
    for (size_t i = visible_.begin; i > begin; i--)
        want(i - 1);

    for (size_t i = 0; i < entries_.size(); i++)
    {
        if (i >= begin && i < end)
            continue;
        if (entries_[i].thumbnail == ThumbnailState::Shown)
        {
            entries_[i].row->clearThumbnail();
            entries_[i].thumbnail = ThumbnailState::None;
        }
    }
    thumbnails_->request(std::move(wanted));
}

void VideoListTab::onThumbnail(int videoId, const RgbaImage* image)
{
    const auto it = indexById_.find(videoId);
    if (it == indexById_.end())
        return;

    Entry& entry = entries_[it->second];
    if (!image)
    {
        entry.thumbnail = ThumbnailState::Failed;
        return;
    }
    // 届くまでのあいだに離れていたら使わない
    if (it->second + THUMBNAIL_MARGIN_ROWS < visible_.begin || it->second >= visible_.end + THUMBNAIL_MARGIN_ROWS)
        return;
    entry.row->setThumbnail(*image);
    entry.thumbnail = ThumbnailState::Shown;
}

void VideoListTab::play(size_t index)
{
    const api::RecordedProgram& recorded = entries_[index].recorded;
    if (!recorded.isPlayable())
    {
        brls::Application::notify("komono/videos/cannot_play"_i18n);
        return;
    }
    brls::Application::pushActivity(
        new VideoPlayerActivity(serverUrl_, recorded, SettingsStore::shared().get().videoQuality));
}

}  // namespace komono
