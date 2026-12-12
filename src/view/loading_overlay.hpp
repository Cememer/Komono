#pragma once

#include <borealis.hpp>

#include <string>

namespace komono
{

// 映像の上に重ねる、読み込み中・エラーの表示。
// 読み込み中はスピナーと「チューナーを起動しています…」などの文を、
// エラーのときは理由と「B 戻る」の案内を、画面の中央に出す。
// 見出し (チャンネル名) を設定していれば、文の上に出す。
class LoadingOverlay : public brls::Box
{
  public:
    LoadingOverlay();

    // 見出し。空なら出さない
    void setTitle(const std::string& title);

    void showLoading(const std::string& text);
    // retryLabel を渡すと、「B 戻る」の前に「A (retryLabel)」の案内も出す
    void showError(const std::string& text, const std::string& retryLabel = "");
    void hide();

  private:
    brls::ProgressSpinner* spinner_ = nullptr;
    brls::Label* title_             = nullptr;
    brls::Label* message_           = nullptr;
    brls::Label* hint_              = nullptr;
};

}  // namespace komono
