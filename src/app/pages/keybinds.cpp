#include "app/window_internal.h"

#include <format>
#include <string>
#include <vector>

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildKeybindsPage(
    Renderer& /*renderer*/, float scale, Flex& header
) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);
  header.addChild(buildPageHero(
      "command", "Keybinds", "Read-only list of the shortcuts Umbriel is currently using", scale
  ));

  auto notice = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceXs * scale,
      .padding = Style::spaceMd * scale,
      .fill = colorSpecFromRole(ColorRole::PrimaryContainer, 0.35F),
      .radius = Style::scaledRadiusMd(scale),
      .border = colorSpecFromRole(ColorRole::Primary, 0.3F),
      .borderWidth = Style::borderWidth,
  });
  notice->addChild(makeLabel(
      "Managed outside this app", Style::fontSizeBody * scale,
      colorSpecFromRole(ColorRole::OnPrimaryContainer), FontWeight::Bold
  ));
  notice->addChild(makeLabel(
      "Keybinds are owned by your configuration files. Change them there, then press Reload.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnPrimaryContainer)
  ));
  page->addChild(std::move(notice));

  Flex* pillRow = addPillRow(header, scale);
  auto& expanded = expandedSections(Page::Keybinds, "keybinds");

  std::vector<umbriel::Keybind> entries;
  entries.reserve(m_state.keybinds.size());
  for (const umbriel::Keybind& entry : m_state.keybinds) {
    if (!m_searchQuery.empty()
        && !StringUtils::containsInsensitive(entry.chord, m_searchQuery)
        && !StringUtils::containsInsensitive(entry.action, m_searchQuery)
        && !StringUtils::containsInsensitive(entry.options, m_searchQuery)) {
      continue;
    }
    entries.push_back(entry);
  }

  const std::string title = m_state.keybindsLoaded
      ? std::format("Effective keybinds ({})", entries.size())
      : "Effective keybinds";
  Flex* section = addPageSection(*page, pillRow, title, "keybinds", expanded, scale, true);

  if (!m_state.keybindsLoaded) {
    section->addChild(makeLabel(
        "Start Umbriel to read the effective keybindings, then press Reload.",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    return page;
  }
  if (entries.empty()) {
    section->addChild(makeLabel(
        "No keybinds match \"" + m_searchQuery + "\".",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    return page;
  }

  for (const umbriel::Keybind& entry : entries) {
    auto row = ui::row({
        .align = FlexAlign::Center,
        .justify = FlexJustify::SpaceBetween,
        .gap = Style::spaceMd * scale,
        .paddingV = 4.0F * scale,
        .fillWidth = true,
    });

    auto chord = makeLabel(
        entry.chord, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Primary), FontWeight::Bold
    );
    chord->setMinWidth(180.0F * scale);
    chord->setMaxLines(2);
    row->addChild(std::move(chord));

    auto copy = ui::column({
        .align = FlexAlign::Stretch,
        .gap = 2.0F * scale,
        .flexGrow = 1.0F,
    });
    auto action = makeLabel(
        entry.action, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface)
    );
    action->setMaxLines(3);
    action->setEllipsize(TextEllipsize::End);
    copy->addChild(std::move(action));
    if (!entry.options.empty()) {
      copy->addChild(ui::label({
          .text = entry.options,
          .fontSize = Style::fontSizeMini * scale,
          .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
          .maxLines = 2,
      }));
    }
    row->addChild(std::move(copy));
    section->addChild(std::move(row));
  }

  return page;
}
