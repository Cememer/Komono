#pragma once

#include <borealis.hpp>

#include <functional>
#include <string>
#include <vector>

#include "api/quality.hpp"

namespace komono
{

class TabBar;

// 画質を選ぶ画面。今の画面の上に重ね、映像の形式 (AVC / HEVC / Original) ごとのタブに画質を並べる。
//   L・R: 形式を切り替える / 上下: 画質を選ぶ / A: 決める / B: やめる
class QualityMenu : public brls::Box
{
  public:
    using SelectHandler = std::function<void(const std::string& quality)>;

    // qualities は選択肢、current は今の画質。画質を選ぶと、この画面が閉じてから onSelect を呼ぶ
    static void open(const std::string& title, const std::vector<std::string>& qualities, const std::string& current,
                     SelectHandler onSelect);

    brls::View* getDefaultFocus() override;
    bool isTranslucent() override
    {
        return true;
    }

  private:
    QualityMenu(const std::string& title, const std::vector<std::string>& qualities, const std::string& current,
                SelectHandler onSelect);

    // 形式 1 つ分の画質の行
    struct Page
    {
        brls::Box* box;
        std::vector<brls::View*> rows;
    };

    Page buildPage(const api::QualityGroup& group, const std::string& current);
    void showPage(size_t index);
    // タブに画質の行を出したとき、最初にフォーカスを置く行
    brls::View* initialRow(size_t page) const;

    const std::vector<api::QualityGroup> groups_;
    SelectHandler onSelect_;
    std::string baseName_;  // 最後にフォーカスがあった行の画質。別の形式のタブでも同じ画質の行から始める

    TabBar* tabs_ = nullptr;
    std::vector<Page> pages_;  // groups_ と同じ順
    size_t page_ = 0;
};

// 設定の欄などに出す画質の名前。"1080p (HEVC / H.265)" の形。original なら "Original"
std::string qualityText(const std::string& quality);

}  // namespace komono
