#pragma once

#include <borealis.hpp>

namespace komono
{

// アプリの最初の画面。M0 時点ではタイトルだけの空の画面を出す。
class MainActivity : public brls::Activity
{
  public:
    CONTENT_FROM_XML_RES("activity/main.xml");
};

}  // namespace komono
