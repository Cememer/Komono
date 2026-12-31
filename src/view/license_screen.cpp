#include "view/license_screen.hpp"

#include <borealis.hpp>

#include "config/licenses.hpp"
#include "view/text_view.hpp"

using namespace brls::literals;  // "..."_i18n

namespace komono
{

namespace
{

// 見出しと操作の案内が付いた画面に content を入れて開く。B で戻る
void pushScreen(const std::string& title, brls::View* content)
{
    auto* scroll = new brls::ScrollingFrame();
    scroll->setGrow(1.0f);
    scroll->setContentView(content);

    auto* frame = new brls::AppletFrame(scroll);
    frame->setTitle(title);
    brls::Application::pushActivity(new brls::Activity(frame));
}

void openLicenseText(const License& license)
{
    const std::string text = loadLicenseText(license);
    if (text.empty())
    {
        brls::Application::notify("komono/licenses/load_failed"_i18n);
        return;
    }
    pushScreen(license.name, new TextView(text));
}

}  // namespace

void openLicenseScreen()
{
    const std::vector<License> licenses = loadLicenses();
    if (licenses.empty())
    {
        brls::Application::notify("komono/licenses/load_failed"_i18n);
        return;
    }

    brls::Style style = brls::Application::getStyle();
    auto* list        = new brls::Box(brls::Axis::COLUMN);
    list->setAlignItems(brls::AlignItems::STRETCH);
    list->setPadding(style["brls/sidebar/padding_top"], style["brls/sidebar/padding_left"],
                     style["brls/sidebar/padding_bottom"], style["brls/sidebar/padding_left"]);

    for (const License& license : licenses)
    {
        auto* cell = new brls::DetailCell();
        cell->setText(license.name);
        cell->setDetailText(license.license);
        cell->registerClickAction([license](brls::View*) {
            openLicenseText(license);
            return true;
        });
        list->addView(cell);
    }
    pushScreen("komono/licenses/title"_i18n, list);
}

}  // namespace komono
