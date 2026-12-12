#pragma once

#include <borealis.hpp>

#include <string>

namespace komono
{

// アプリの最初の画面。左のサイドバーで「テレビを見る」(ChannelListTab)・「ビデオを見る」(VideoListTab)・
// 「設定」(SettingsTab) を切り替える。
// テスト用の URL が指定されていれば、X でその URL を再生できる。
class MainActivity : public brls::Activity
{
  public:
    explicit MainActivity(std::string testStreamUrl = {});

    CONTENT_FROM_XML_RES("activity/main.xml");

    void onContentAvailable() override;

  private:
    std::string testStreamUrl_;
};

}  // namespace komono
