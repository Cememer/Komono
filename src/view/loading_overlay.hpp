#pragma once

#include <borealis.hpp>

#include <string>

namespace komono
{

// 映像の上に重ねる、読み込み中・エラーの表示。
// 読み込み中はスピナーと「チューナーを起動しています…」などの文を、
// エラーのときは理由と「B 戻る」の案内を、画面の中央に出す。
class LoadingOverlay : public brls::Box
{
  public:
    LoadingOverlay();

    void showLoading(const std::string& text);
    void showError(const std::string& text);
    void hide();

  private:
    brls::ProgressSpinner* spinner_ = nullptr;
    brls::Label* message_           = nullptr;
    brls::Label* hint_              = nullptr;
};

}  // namespace komono
