#include "app/window_internal.h"

#include "core/system/command.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <vector>

using namespace settings_ui;

namespace {

  std::string joinOptionLabels(const std::vector<std::string>& labels) {
    std::string joined;
    for (const std::string& label : labels) {
      if (!joined.empty()) {
        joined += "  ·  ";
      }
      joined += label;
    }
    return joined;
  }

  std::string shellQuote(std::string_view value) {
    std::string quoted = "'";
    for (const char c : value) {
      if (c == '\'') {
        quoted += "'\\''";
      } else {
        quoted += c;
      }
    }
    quoted += '\'';
    return quoted;
  }

  std::filesystem::path keybindsFile(const std::filesystem::path& configPath) {
    const std::filesystem::path candidate = configPath.parent_path() / "config.d" / "keybinds.toml";
    std::error_code error;
    if (std::filesystem::exists(candidate, error) && !error) {
      return candidate;
    }
    return configPath;
  }

  std::string displayPath(const std::filesystem::path& path) {
    std::string text = path.string();
    if (const char* home = std::getenv("HOME"); home != nullptr && home[0] != '\0') {
      const std::string prefix(home);
      if (text == prefix) {
        return "~";
      }
      if (text.starts_with(prefix + "/")) {
        return "~" + text.substr(prefix.size());
      }
    }
    return text;
  }

  void openKeybindsFile(const std::filesystem::path& path) {
    const std::string quoted = shellQuote(path.string());
    // gio resolves application/toml through the text/plain/editor fallback;
    // xdg-open falls back to $BROWSER and Firefox downloads the .toml file.
    const command::Result spawned =
        command::run({"umbriel", "msg", "spawn", "gio open " + quoted}, std::chrono::milliseconds(3000));
    if (!spawned.ok()) {
      const command::Result gio = command::run({"gio", "open", path.string()}, std::chrono::milliseconds(1500));
      if (!gio.ok()) {
        (void)command::run({"xdg-open", path.string()}, std::chrono::milliseconds(1500));
      }
    }
  }

} // namespace

std::unique_ptr<Node> SettingsWindow::buildKeybindsPage(
    Renderer& /*renderer*/, float scale, Flex& header
) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);
  header.addChild(buildPageHero(
      "command", "Keybinds",
      "Read-only shortcut reference, grouped by category and sorted by keybind stroke", scale
  ));

  auto notice = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .paddingV = Style::spaceSm * scale,
      .paddingH = Style::spaceMd * scale,
      .fill = colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.32F),
      .radius = Style::scaledRadiusMd(scale),
      .border = colorSpecFromRole(ColorRole::OutlineVariant, 0.32F),
      .borderWidth = Style::borderWidth,
      .fillWidth = true,
  });
  notice->addChild(ui::glyph({
      .glyph = "command",
      .glyphSize = Style::fontSizeTitle * scale,
      .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
  }));
  auto noticeText = ui::column({
      .align = FlexAlign::Stretch,
      .gap = 2.0F * scale,
      .flexGrow = 1.0F,
  });
  noticeText->addChild(makeLabel(
      "Read-only", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  noticeText->addChild(makeLabel(
      "Keybinds are owned by your configuration files. Change them there, then press Reload.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  notice->addChild(std::move(noticeText));
  page->addChild(std::move(notice));

  if (!m_state.keybindsLoaded) {
    Flex* empty = addSection(*page, "Keybinds unavailable", scale);
    empty->addChild(makeLabel(
        "Start Umbriel to read the effective keybindings, then press Reload.",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    return page;
  }

  struct EntryView {
    const umbriel::Keybind* source = nullptr;
    std::string title;
    std::vector<std::string> optionLabels;
    std::string joinedOptions;
    umbriel::KeybindCategory category = umbriel::KeybindCategory::Other;
  };

  const std::string query = m_searchQuery;
  const bool searching = !query.empty();
  const auto& categories = umbriel::keybindCategories();
  std::vector<EntryView> entries;
  entries.reserve(m_state.keybinds.size());
  for (const umbriel::Keybind& entry : m_state.keybinds) {
    EntryView view{
        .source = &entry,
        .title = umbriel::humanizeKeybindAction(entry.action),
        .optionLabels = umbriel::humanizeKeybindOptions(entry.options),
        .category = umbriel::keybindCategory(entry),
    };
    view.joinedOptions = joinOptionLabels(view.optionLabels);
    if (!m_searchQuery.empty()) {
      std::string_view categoryTitle;
      for (const umbriel::KeybindCategoryInfo& info : categories) {
        if (info.category == view.category) {
          categoryTitle = info.title;
          break;
        }
      }
      if (!StringUtils::containsInsensitive(entry.chord, m_searchQuery)
          && !StringUtils::containsInsensitive(entry.action, m_searchQuery)
          && !StringUtils::containsInsensitive(entry.options, m_searchQuery)
          && !StringUtils::containsInsensitive(view.title, m_searchQuery)
          && !StringUtils::containsInsensitive(view.joinedOptions, m_searchQuery)
          && !StringUtils::containsInsensitive(categoryTitle, m_searchQuery)) {
        continue;
      }
    }
    entries.push_back(std::move(view));
  }

  std::ranges::stable_sort(entries, [](const EntryView& lhs, const EntryView& rhs) {
    return umbriel::keybindChordLess(lhs.source->chord, rhs.source->chord);
  });

  std::vector<std::vector<const EntryView*>> grouped(categories.size());
  for (const EntryView& entry : entries) {
    for (std::size_t i = 0; i < categories.size(); ++i) {
      if (categories[i].category == entry.category) {
        grouped[i].push_back(&entry);
        break;
      }
    }
  }
  const std::size_t categoryCount =
      static_cast<std::size_t>(std::ranges::count_if(grouped, [](const auto& group) { return !group.empty(); }));

  auto summary = ui::row({
      .align = FlexAlign::Center,
      .wrap = true,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  summary->addChild(makeLabel(
      std::format("Effective keybinds ({})", m_state.keybinds.size()), Style::fontSizeTitle * scale,
      colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  if (!m_searchQuery.empty()) {
    summary->addChild(makeBadge(
        std::format("{} matching", entries.size()), colorSpecFromRole(ColorRole::Primary, 0.16F),
        colorSpecFromRole(ColorRole::Primary), scale
    ));
    summary->addChild(ui::spacer());
    summary->addChild(makeLabel(
        "Search covers keybind, action, and options", Style::fontSizeCaption * scale,
        colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  } else {
    summary->addChild(makeBadge(
        std::format("{} categor{}", categoryCount, categoryCount == 1 ? "y" : "ies"),
        colorSpecFromRole(ColorRole::Primary, 0.16F), colorSpecFromRole(ColorRole::Primary), scale
    ));
    summary->addChild(ui::spacer());
    const std::filesystem::path keybindPath = keybindsFile(m_state.configPath);
    summary->addChild(ui::button({
        .text = displayPath(keybindPath),
        .glyph = "file-text",
        .fontSize = Style::fontSizeCaption * scale,
        .glyphSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Outline,
        .tooltip = "Open keybinds file in editor",
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [keybindPath]() { openKeybindsFile(keybindPath); },
    }));
  }
  page->addChild(std::move(summary));

  if (entries.empty()) {
    Flex* empty = addSection(*page, "No keybinds match", scale);
    empty->addChild(makeLabel(
        "No keybinds match \"" + m_searchQuery + "\".",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    return page;
  }

  Flex* pillRow = searching ? nullptr : addPillRow(header, scale);
  std::string firstCategory;
  for (std::size_t index = 0; index < categories.size(); ++index) {
    if (!grouped[index].empty()) {
      firstCategory = std::string(categories[index].title);
      break;
    }
  }
  std::unordered_set<std::string>& expanded = expandedSections(Page::Keybinds, firstCategory);

  const auto makeChord = [&](std::string_view chord) {
    auto row = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = 4.0F * scale,
        .minWidth = 190.0F * scale,
        .maxWidth = 270.0F * scale,
    });
    bool first = true;
    std::size_t start = 0;
    while (start <= chord.size()) {
      const std::size_t plus = chord.find('+', start);
      const std::size_t end = plus == std::string_view::npos ? chord.size() : plus;
      const std::string_view token = chord.substr(start, end - start);
      if (!token.empty()) {
        if (!first) {
          row->addChild(makeLabel(
              "+", Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
          ));
        }
        row->addChild(makeBadge(
            token, colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.7F),
            colorSpecFromRole(ColorRole::OnSurface), scale
        ));
        first = false;
      }
      if (plus == std::string_view::npos) {
        break;
      }
      start = plus + 1;
    }
    return row;
  };

  const auto makeCategoryHeader = [&](const umbriel::KeybindCategoryInfo& info, std::size_t count) {
    auto cardHeader = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    cardHeader->addChild(ui::glyph({
        .glyph = std::string(info.glyph),
        .glyphSize = Style::fontSizeTitle * scale,
        .color = colorSpecFromRole(ColorRole::Primary),
    }));
    cardHeader->addChild(makeLabel(
        info.title, Style::fontSizeTitle * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    cardHeader->addChild(makeBadge(
        std::format("{} shortcut{}", count, count == 1 ? "" : "s"),
        colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
        colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
    ));
    return cardHeader;
  };

  const auto addCategoryRows = [&](Flex& body, const std::vector<const EntryView*>& group) {
    for (const EntryView* entry : group) {
      auto row = ui::row({
          .align = FlexAlign::Center,
          .wrap = true,
          .gap = Style::spaceMd * scale,
          .paddingV = 6.0F * scale,
          .fillWidth = true,
      });
      row->addChild(makeChord(entry->source->chord));

      auto copy = ui::column({
          .align = FlexAlign::Stretch,
          .gap = 2.0F * scale,
          .flexGrow = 1.0F,
      });
      auto action = makeLabel(
          entry->title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::SemiBold
      );
      action->setMaxLines(2);
      action->setEllipsize(TextEllipsize::End);
      action->setTooltip(entry->source->action);
      copy->addChild(std::move(action));
      if (!entry->joinedOptions.empty()) {
        copy->addChild(ui::label({
            .text = entry->joinedOptions,
            .fontSize = Style::fontSizeMini * scale,
            .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
            .maxLines = 2,
        }));
      }
      row->addChild(std::move(copy));
      body.addChild(std::move(row));
    }
  };

  for (std::size_t index = 0; index < categories.size(); ++index) {
    const std::vector<const EntryView*>& group = grouped[index];
    if (group.empty()) {
      continue;
    }
    const umbriel::KeybindCategoryInfo& info = categories[index];
    auto headerRow = makeCategoryHeader(info, group.size());
    Flex* body = nullptr;
    if (searching) {
      body = addSectionWithHeader(*page, std::move(headerRow), scale);
    } else {
      body = addCollapsibleSectionWithHeader(
          *page, pillRow, std::move(headerRow), info.title, info.title, expanded, scale
      );
    }
    addCategoryRows(*body, group);
  }
  hideEmptyPillRow(pillRow);

  return page;
}
