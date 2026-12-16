#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildSearchResults(float scale) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  page->addChild(makeLabel(
      "Search results", Style::fontSizeHeader * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  page->addChild(makeLabel(
      "Showing pages that match \"" + m_searchQuery + "\".", Style::fontSizeCaption * scale,
      colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  std::size_t matches = 0;
  for (const Page entry : allPages()) {
    const PageInfo& info = pageInfo(entry);
    if (!pageMatchesSearch(info)) {
      continue;
    }
    ++matches;
    auto card = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .configure =
            [scale](Flex& flex) {
              flex.setCardStyle(scale, 0.4F);
              flex.setPadding(Style::spaceSm * scale, Style::spaceMd * scale);
            },
    });
    auto row = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    row->addChild(ui::glyph({
        .glyph = std::string(info.glyph),
        .glyphSize = Style::fontSizeTitle * scale,
        .color = colorSpecFromRole(ColorRole::Primary),
    }));
    row->addChild(makeLabel(
        info.title, Style::fontSizeTitle * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    card->addChild(std::move(row));
    card->addChild(makeLabel(
        info.description, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    auto open = ui::button({
        .text = "Open " + std::string(info.title),
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Secondary,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [this, entry]() { selectPage(entry, true); },
    });
    card->addChild(std::move(open));
    page->addChild(std::move(card));
  }

  if (matches == 0) {
    page->addChild(makeLabel(
        "No settings found. Try a different page name or config key.", Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }
  return page;
}

