#include "view/text_view.hpp"

#include <yoga/YGNode.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace komono
{

namespace
{

constexpr float FONT_SIZE   = 18;
constexpr float LINE_HEIGHT = 26;
constexpr float PADDING_X   = 60;
constexpr float PADDING_Y   = 24;
constexpr size_t TAB_WIDTH  = 8;

YGSize measureTextView(YGNodeRef node, float width, YGMeasureMode, float, YGMeasureMode)
{
    auto* view = static_cast<TextView*>(YGNodeGetContext(node));
    if (std::isnan(width))
        width = 0;
    return {width, view->layoutText(width)};
}

// 行に分ける。タブは空白に直し、改ページなどの制御文字は除く
std::vector<std::string> splitLines(const std::string& text)
{
    std::vector<std::string> lines(1);
    for (const char c : text)
    {
        std::string& line = lines.back();
        if (c == '\n')
            lines.emplace_back();
        else if (c == '\t')
            line.append(TAB_WIDTH - line.size() % TAB_WIDTH, ' ');
        else if (static_cast<unsigned char>(c) >= 0x20)
            line.push_back(c);
    }
    while (lines.size() > 1 && lines.back().empty())
        lines.pop_back();
    return lines;
}

}  // namespace

TextView::TextView(const std::string& text)
    : source_(splitLines(text))
{
    YGNodeSetMeasureFunc(ygNode, measureTextView);
}

void TextView::applyFont(NVGcontext* vg) const
{
    nvgFontSize(vg, FONT_SIZE);
    nvgFontFaceId(vg, brls::Application::getDefaultFont());
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
}

float TextView::layoutText(float width)
{
    if (width != layoutWidth_)
    {
        layoutWidth_ = width;
        lines_.clear();

        NVGcontext* vg       = brls::Application::getNVGContext();
        const float rowWidth = width - PADDING_X * 2;
        applyFont(vg);
        for (const std::string& line : source_)
        {
            // nvgTextBreakLines は行頭の空白を捨てるので、収まる行には使わない
            if (rowWidth <= 0 || line.empty() || nvgTextBounds(vg, 0, 0, line.c_str(), nullptr, nullptr) <= rowWidth)
            {
                lines_.push_back(line);
                continue;
            }

            const char* start = line.c_str();
            NVGtextRow row;
            while (nvgTextBreakLines(vg, start, nullptr, rowWidth, &row, 1) > 0)
            {
                lines_.emplace_back(row.start, row.end);
                start = row.next;
            }
        }
    }
    return static_cast<float>(lines_.size()) * LINE_HEIGHT + PADDING_Y * 2;
}

void TextView::draw(NVGcontext* vg, float x, float y, float, float, brls::Style, brls::FrameContext* ctx)
{
    applyFont(vg);
    nvgFillColor(vg, a(ctx->theme["brls/text"]));

    // 画面の上端から下端までに掛かる行だけを描く
    const float top    = y + PADDING_Y;
    const float count  = static_cast<float>(lines_.size());
    const auto toIndex = [count](float row) { return static_cast<size_t>(std::clamp(row, 0.0f, count)); };
    const size_t begin = toIndex(std::floor(-top / LINE_HEIGHT));
    const size_t end   = toIndex(std::ceil((brls::Application::contentHeight - top) / LINE_HEIGHT));
    for (size_t i = begin; i < end; i++)
        nvgText(vg, x + PADDING_X, top + static_cast<float>(i) * LINE_HEIGHT, lines_[i].c_str(), nullptr);
}

}  // namespace komono
