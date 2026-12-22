#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildHotCornersPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "corner-down-right", "Hot Corners",
      "Run an Umbriel action or command when the pointer reaches a screen corner. Each corner has its own "
      "delay and action.",
      scale
  ));

  const bool controlsEnabled =
      m_schemaError.empty() && m_hotCornersError.empty() && m_store.loaded();
  const auto storeValueFor = [this](std::string_view path) -> std::optional<nlohmann::json> {
    if (const toml::node* node = m_store.get(path); node != nullptr) {
      nlohmann::json value = schema_values::tomlToJson(*node);
      if (!value.is_null()) {
        return value;
      }
    }
    return std::nullopt;
  };
  const auto resolve = [&](const schema::Option& option) {
    const auto baseline = m_hotCornersBaseline.find(option.path);
    return schema_values::resolveOrigin(
        option, storeValueFor(option.path),
        baseline == m_hotCornersBaseline.end() ? std::nullopt
                                               : std::optional<nlohmann::json>(baseline->second),
        m_hotCornersSnapshot.values
    );
  };

  const std::vector<const schema::Option*> leaves = m_schema.leaves("hot_corners");
  if (!m_schemaError.empty() || !m_hotCornersError.empty()) {
    const std::string error = !m_schemaError.empty() ? m_schemaError : m_hotCornersError;
    auto notice = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .padding = Style::spaceMd * scale,
        .fill = colorSpecFromRole(ColorRole::ErrorContainer, 0.55F),
        .radius = Style::scaledRadiusMd(scale),
        .border = colorSpecFromRole(ColorRole::Error, 0.55F),
        .borderWidth = Style::borderWidth,
    });
    notice->addChild(makeLabel(
        m_schemaError.empty() ? "Hot Corners values unavailable" : "Hot Corners schema unavailable",
        Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnErrorContainer), FontWeight::Bold
    ));
    notice->addChild(makeLabel(
        error, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnErrorContainer)
    ));
    page->addChild(std::move(notice));
  }


  const auto clearNotice = [this]() {
    m_applyNotice.clear();
    m_applyNoticeError = false;
  };
  const auto stageValue = [this, clearNotice](std::string_view path, const nlohmann::json& value) {
    if (!m_store.loaded()) {
      return;
    }
    if (value.is_boolean()) {
      m_store.setBool(path, value.get<bool>());
    } else if (value.is_number_integer()) {
      m_store.setInt(path, value.get<int>());
    } else if (value.is_number()) {
      m_store.setDouble(path, value.get<double>());
    } else if (value.is_string()) {
      m_store.setString(path, value.get<std::string>());
    }
    clearNotice();
    requestRebuild();
  };
  const auto addRow = [&](Flex& body, const schema::Option& option) {
    const schema_meta::FieldMeta meta = schema_meta::fieldMeta(option.path);
    const schema_values::Resolution resolution = resolve(option);
    const bool canReset = resolution.origin == schema_values::Origin::Managed
        || resolution.origin == schema_values::Origin::PendingReset
        || resolution.origin == schema_values::Origin::NotActive;
    const bool isAction = option.path.ends_with(".action");
    OptionRowSpec spec{
        .option = option,
        .meta = meta,
        .resolution = resolution,
        .controlsEnabled = controlsEnabled,
        .managed = m_store.contains(option.path),
        .canReset = canReset,
        .advancedDetails = m_showAdvanced,
        .defaultLabel = "Default",
        .placeholder = isAction ? std::string("e.g. overview-open or spawn kitty") : std::string{},
        .extraHint = isAction ? std::string("Examples: overview-open, window-close, or spawn kitty") : std::string{},
        .stage = [stageValue, path = option.path](const nlohmann::json& value) { stageValue(path, value); },
        .clear =
            [this, clearNotice, path = option.path]() {
              (void)m_store.remove(path);
              clearNotice();
              requestRebuild();
            },
        .reset =
            [this, clearNotice, path = option.path]() {
              (void)m_store.remove(path);
              clearNotice();
              requestRebuild();
            },
        .scale = scale,
    };
    addOptionRow(body, std::move(spec));
  };

  struct Corner {
    const char* title;
    const char* prefix;
    const char* id;
    const char* glyph;
  };
  static constexpr std::array<Corner, 4> kCorners{{
      {.title = "Top left", .prefix = "hot_corners.top_left.", .id = "top-left", .glyph = "arrow-up-left"},
      {.title = "Top right", .prefix = "hot_corners.top_right.", .id = "top-right", .glyph = "arrow-up-right"},
      {.title = "Bottom left", .prefix = "hot_corners.bottom_left.", .id = "bottom-left",
       .glyph = "arrow-down-left"},
      {.title = "Bottom right", .prefix = "hot_corners.bottom_right.", .id = "bottom-right",
       .glyph = "arrow-down-right"},
  }};

  const std::string query = m_searchQuery;
  const bool searching = !query.empty();
  const auto matches = [this, &query](const schema::Option& option, std::string_view cornerTitle) {
    if (m_showOverriddenOnly && !m_store.contains(option.path)) {
      return false;
    }
    if (query.empty()) {
      return true;
    }
    const schema_meta::FieldMeta meta = schema_meta::fieldMeta(option.path);
    return StringUtils::containsInsensitive(cornerTitle, query)
        || StringUtils::containsInsensitive(meta.label, query)
        || StringUtils::containsInsensitive(option.path, query)
        || StringUtils::containsInsensitive(meta.description, query);
  };

  const std::vector<std::string> cornerIds = {"top-left", "top-right", "bottom-left", "bottom-right"};
  const std::size_t selectedCorner = selectedTabIndex(Page::HotCorners, cornerIds);
  const auto rowsFor = [&](const Corner& corner) {
    std::vector<const schema::Option*> rows;
    for (const char* suffix : {"enabled", "delay_ms", "action"}) {
      const std::string path = std::string(corner.prefix) + suffix;
      if (const schema::Option* option = m_schema.find(path); option != nullptr && matches(*option, corner.title)) {
        rows.push_back(option);
      }
    }
    return rows;
  };
  const auto effectiveValue = [&](std::string_view path) -> nlohmann::json {
    if (const schema::Option* option = m_schema.find(path); option != nullptr) {
      const schema_values::Resolution resolution = resolve(*option);
      if (resolution.hasValue) {
        return resolution.value;
      }
    }
    return {};
  };

  std::unordered_set<std::string> expanded;
  std::size_t visibleRows = 0;
  if (searching) {
    for (const Corner& corner : kCorners) {
      const std::vector<const schema::Option*> rows = rowsFor(corner);
      if (rows.empty()) {
        continue;
      }
      Flex* card = addPageSection(*page, nullptr, corner.title, corner.id, expanded, scale, false);
      for (const schema::Option* option : rows) {
        addRow(*card, *option);
        ++visibleRows;
      }
    }
  } else {
    auto overview = addSection(*page, "Corner overview", scale);
    overview->addChild(makeLabel(
        "Each corner can run an action after its own delay. Select a corner to edit it below.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));

    const auto buildTile = [&](const Corner& corner, std::size_t index) {
      const std::string base = corner.prefix;
      const bool enabled = effectiveValue(base + "enabled").is_boolean()
          ? effectiveValue(base + "enabled").get<bool>()
          : false;
      const int delay = effectiveValue(base + "delay_ms").is_number_integer()
          ? effectiveValue(base + "delay_ms").get<int>()
          : 0;
      const std::string action = effectiveValue(base + "action").is_string()
          ? effectiveValue(base + "action").get<std::string>()
          : std::string();
      const bool selected = selectedCorner == index;

      auto tile = ui::column({
          .align = FlexAlign::Stretch,
          .gap = Style::spaceXs * scale,
          .padding = Style::spaceSm * scale,
          .fill = colorSpecFromRole(selected ? ColorRole::PrimaryContainer : ColorRole::SurfaceContainerHighest,
                                    selected ? 0.34F : 0.20F),
          .radius = Style::scaledRadiusMd(scale),
          .border = colorSpecFromRole(selected ? ColorRole::Primary : ColorRole::OutlineVariant,
                                      selected ? 0.85F : 0.26F),
          .borderWidth = (selected ? 1.5F : 1.0F) * scale,
          .minHeight = 118.0F * scale,
          .flexGrow = 1.0F,
      });
      auto tileHeader = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceXs * scale,
          .fillWidth = true,
      });
      tileHeader->addChild(ui::glyph({
          .glyph = corner.glyph,
          .glyphSize = Style::fontSizeTitle * scale,
          .color = colorSpecFromRole(selected ? ColorRole::Primary : ColorRole::OnSurfaceVariant),
      }));
      auto title = makeLabel(
          corner.title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      );
      title->setFlexGrow(1.0F);
      tileHeader->addChild(std::move(title));
      tileHeader->addChild(makeBadge(
          enabled ? "Enabled" : "Disabled",
          colorSpecFromRole(enabled ? ColorRole::Primary : ColorRole::SurfaceContainerHighest,
                            enabled ? 0.22F : 0.65F),
          colorSpecFromRole(enabled ? ColorRole::Primary : ColorRole::OnSurfaceVariant), scale
      ));
      tile->addChild(std::move(tileHeader));

      auto actionLabel = makeLabel(
          action.empty() ? "No action set" : action, Style::fontSizeCaption * scale,
          colorSpecFromRole(action.empty() ? ColorRole::OnSurfaceVariant : ColorRole::OnSurface),
          action.empty() ? FontWeight::Normal : FontWeight::SemiBold
      );
      actionLabel->setMaxLines(2);
      actionLabel->setEllipsize(TextEllipsize::End);
      actionLabel->setTooltip(action.empty() ? std::string("No action set") : action);
      tile->addChild(std::move(actionLabel));
      tile->addChild(makeLabel(
          std::format("{} ms delay", delay), Style::fontSizeMini * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      auto actions = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceXs * scale,
          .fillWidth = true,
      });
      actions->addChild(ui::spacer());
      actions->addChild(ui::button({
          .text = selected ? "Editing" : "Edit",
          .fontSize = Style::fontSizeMini * scale,
          .variant = selected ? ButtonVariant::Primary : ButtonVariant::Secondary,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick = [this, id = std::string(corner.id)]() {
            m_pageTabs[Page::HotCorners] = id;
            requestRebuild();
          },
      }));
      tile->addChild(std::move(actions));
      return tile;
    };

    auto grid = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    auto topRow = ui::row({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    topRow->addChild(buildTile(kCorners[0], 0));
    topRow->addChild(buildTile(kCorners[1], 1));
    auto bottomRow = ui::row({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    bottomRow->addChild(buildTile(kCorners[2], 2));
    bottomRow->addChild(buildTile(kCorners[3], 3));
    grid->addChild(std::move(topRow));
    grid->addChild(std::move(bottomRow));
    overview->addChild(std::move(grid));

    const Corner& corner = kCorners[std::min<std::size_t>(selectedCorner, kCorners.size() - 1)];
    Flex* editor = addPageSection(
        *page, nullptr, std::string("Edit ") + corner.title, corner.id, expanded, scale, false
    );
    for (const schema::Option* option : rowsFor(corner)) {
      addRow(*editor, *option);
      ++visibleRows;
    }
  }

  if (visibleRows == 0 && m_schemaError.empty()) {
    Flex* empty = addSection(*page, "No hot corner settings", scale);
    const std::string message = !query.empty()
        ? "No hot corner settings match \"" + query + "\"."
        : m_showOverriddenOnly ? "No overridden Hot Corner settings."
                               : "No hot corner settings were found in the Umbriel schema.";
    empty->addChild(makeLabel(message, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
  }

  (void)renderer;
  return page;
}

