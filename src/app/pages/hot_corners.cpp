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
    struct PreviewDisplay {
      std::string name;
      std::string mode;
      int x = 0;
      int y = 0;
      float width = 1920.0F;
      float height = 1080.0F;
    };
    std::vector<PreviewDisplay> displays;
    for (const umbriel::Output& output : m_state.outputs) {
      if (!outputBool(output.name, "enabled", output.enabled)) {
        continue;
      }
      const std::string mode = outputString(output.name, "mode").value_or(output.mode);
      auto [modeWidth, modeHeight] = modeDimensions(mode);
      if (modeWidth <= 0 || modeHeight <= 0) {
        modeWidth = output.width;
        modeHeight = output.height;
      }
      if (modeWidth <= 0 || modeHeight <= 0) {
        continue;
      }
      const double outputScale = std::max(0.01, outputDouble(output.name, "scale", output.scale));
      float logicalWidth = static_cast<float>(modeWidth) / static_cast<float>(outputScale);
      float logicalHeight = static_cast<float>(modeHeight) / static_cast<float>(outputScale);
      if (rotatedTransform(outputString(output.name, "transform").value_or(output.transform))) {
        std::swap(logicalWidth, logicalHeight);
      }
      const auto [x, y] = outputPosition(output);
      displays.push_back(PreviewDisplay{
          .name = output.name,
          .mode = mode,
          .x = x,
          .y = y,
          .width = std::max(1.0F, logicalWidth),
          .height = std::max(1.0F, logicalHeight),
      });
    }
    if (displays.empty()) {
      displays.push_back(PreviewDisplay{.name = "Desktop"});
    }

    float minX = std::numeric_limits<float>::max();
    float minY = std::numeric_limits<float>::max();
    float maxX = std::numeric_limits<float>::lowest();
    float maxY = std::numeric_limits<float>::lowest();
    for (const PreviewDisplay& display : displays) {
      minX = std::min(minX, static_cast<float>(display.x));
      minY = std::min(minY, static_cast<float>(display.y));
      maxX = std::max(maxX, static_cast<float>(display.x) + display.width);
      maxY = std::max(maxY, static_cast<float>(display.y) + display.height);
    }
    const float modelWidth = std::max(1.0F, maxX - minX);
    const float modelHeight = std::max(1.0F, maxY - minY);

    const float availableWidth = std::clamp(
        m_sceneWidth - 300.0F * scale, 420.0F * scale, 1080.0F * scale
    );
    const float baseWidth = availableWidth / scale;
    const float baseHeight = std::clamp(baseWidth * modelHeight / modelWidth, 240.0F, 620.0F);
    const float previewWidth = baseWidth * scale;
    const float previewHeight = baseHeight * scale;
    const float previewPadding = 22.0F * scale;
    const float modelScale = std::min(
        (previewWidth - 2.0F * previewPadding) / modelWidth,
        (previewHeight - 2.0F * previewPadding) / modelHeight
    );
    const float contentWidth = modelWidth * modelScale;
    const float contentHeight = modelHeight * modelScale;
    const float contentLeft = (previewWidth - contentWidth) / 2.0F;
    const float contentTop = (previewHeight - contentHeight) / 2.0F;
    const float contentRight = contentLeft + contentWidth;
    const float contentBottom = contentTop + contentHeight;
    const float hotspotWidth = std::min(230.0F * scale, std::max(140.0F * scale, contentWidth * 0.34F));
    const float hotspotHeight = 88.0F * scale;

    Flex* card = addSection(*page, "Desktop corners", scale);
    card->addChild(makeLabel(
        "Click a corner in the desktop preview or use the corner buttons below, then adjust its settings here.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));

    auto preview = ui::box({
        .fill = colorSpecFromRole(ColorRole::SurfaceContainer, 0.28F),
        .border = colorSpecFromRole(ColorRole::OutlineVariant, 0.35F),
        .borderWidth = 1.0F * scale,
        .radius = Style::scaledRadiusLg(scale),
        .width = previewWidth,
        .height = previewHeight,
    });
    preview->setClipChildren(true);

    for (float gx = 64.0F * scale; gx < previewWidth; gx += 64.0F * scale) {
      auto line = ui::box({
          .fill = colorSpecFromRole(ColorRole::OutlineVariant, 0.07F),
          .width = 1.0F * scale,
          .height = previewHeight,
      });
      line->setPosition(gx, 0.0F);
      preview->addChild(std::move(line));
    }
    for (float gy = 64.0F * scale; gy < previewHeight; gy += 64.0F * scale) {
      auto line = ui::box({
          .fill = colorSpecFromRole(ColorRole::OutlineVariant, 0.07F),
          .width = previewWidth,
          .height = 1.0F * scale,
      });
      line->setPosition(0.0F, gy);
      preview->addChild(std::move(line));
    }

    for (const PreviewDisplay& display : displays) {
      const float x = contentLeft + (static_cast<float>(display.x) - minX) * modelScale;
      const float y = contentTop + (static_cast<float>(display.y) - minY) * modelScale;
      const float width = display.width * modelScale;
      const float height = display.height * modelScale;
      auto surface = ui::box({
          .fill = colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.20F),
          .border = colorSpecFromRole(ColorRole::OutlineVariant, 0.30F),
          .borderWidth = 1.0F * scale,
          .radius = Style::scaledRadiusSm(scale),
          .width = width,
          .height = height,
      });
      surface->setPosition(x, y);
      preview->addChild(std::move(surface));

      auto caption = ui::column({
          .align = FlexAlign::Center,
          .justify = FlexJustify::Center,
          .gap = 2.0F * scale,
          .width = width,
          .height = height,
      });
      caption->addChild(ui::glyph({
          .glyph = "device-desktop",
          .glyphSize = Style::fontSizeBody * scale,
          .color = colorSpecFromRole(ColorRole::OutlineVariant, 0.9F),
      }));
      caption->addChild(makeLabel(
          display.name, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      if (const auto [modeWidth, modeHeight] = modeDimensions(display.mode); modeWidth > 0 && modeHeight > 0) {
        caption->addChild(makeLabel(
            std::format("{} × {}", modeWidth, modeHeight), Style::fontSizeMini * scale,
            colorSpecFromRole(ColorRole::OnSurfaceVariant)
        ));
      }
      caption->setPosition(x, y);
      preview->addChild(std::move(caption));
    }

    for (std::size_t index = 0; index < kCorners.size(); ++index) {
      const Corner& corner = kCorners[index];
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
      const bool right = index == 1 || index == 3;
      const bool bottom = index >= 2;

      auto hotspot = ui::inputArea({});
      hotspot->setPosition(right ? contentRight - hotspotWidth : contentLeft,
                           bottom ? contentBottom - hotspotHeight : contentTop);
      hotspot->setSize(hotspotWidth, hotspotHeight);
      hotspot->setZIndex(10);
      hotspot->setAcceptedButtons(InputArea::buttonMask(BTN_LEFT));
      hotspot->setOnPress([this, id = std::string(corner.id)](const InputArea::PointerData& data) {
        if (data.button == BTN_LEFT && !data.pressed) {
          m_pageTabs[Page::HotCorners] = id;
          requestRebuild();
        }
      });

      hotspot->addChild(ui::box({
          .fill = colorSpecFromRole(selected ? ColorRole::PrimaryContainer : ColorRole::SurfaceContainerHighest,
                                    selected ? 0.42F : 0.42F),
          .border = colorSpecFromRole(selected ? ColorRole::Primary : ColorRole::OutlineVariant,
                                      selected ? 0.95F : 0.35F),
          .borderWidth = (selected ? 2.0F : 1.0F) * scale,
          .radius = Style::scaledRadiusMd(scale),
          .width = hotspotWidth,
          .height = hotspotHeight,
      }));

      auto content = ui::column({
          .align = FlexAlign::Stretch,
          .gap = 2.0F * scale,
          .padding = Style::spaceSm * scale,
          .width = hotspotWidth,
          .height = hotspotHeight,
      });
      auto header = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceXs * scale,
          .fillWidth = true,
      });
      header->addChild(ui::glyph({
          .glyph = corner.glyph,
          .glyphSize = Style::fontSizeBody * scale,
          .color = colorSpecFromRole(selected ? ColorRole::Primary : ColorRole::OnSurfaceVariant),
      }));
      auto title = makeLabel(
          corner.title, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      );
      title->setMaxLines(1);
      title->setEllipsize(TextEllipsize::End);
      title->setFlexGrow(1.0F);
      header->addChild(std::move(title));
      header->addChild(makeBadge(
          enabled ? "On" : "Off",
          colorSpecFromRole(enabled ? ColorRole::Primary : ColorRole::SurfaceContainerHighest,
                            enabled ? 0.24F : 0.65F),
          colorSpecFromRole(enabled ? ColorRole::Primary : ColorRole::OnSurfaceVariant), scale
      ));
      content->addChild(std::move(header));
      auto actionLabel = makeLabel(
          action.empty() ? "No action" : action, Style::fontSizeMini * scale,
          colorSpecFromRole(action.empty() ? ColorRole::OnSurfaceVariant : ColorRole::OnSurface),
          action.empty() ? FontWeight::Normal : FontWeight::SemiBold
      );
      actionLabel->setMaxLines(1);
      actionLabel->setEllipsize(TextEllipsize::End);
      actionLabel->setTooltip(action.empty() ? std::string("No action set") : action);
      content->addChild(std::move(actionLabel));
      content->addChild(makeLabel(
          std::format("{} ms", delay), Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      hotspot->addChild(std::move(content));
      preview->addChild(std::move(hotspot));
    }
    card->addChild(std::move(preview));

    std::vector<TabDefinition> cornerTabs;
    cornerTabs.reserve(kCorners.size());
    for (const Corner& corner : kCorners) {
      cornerTabs.push_back(TabDefinition{.id = corner.id, .label = corner.title});
    }
    card->addChild(buildPillRow(
        cornerTabs, cornerIds[std::min<std::size_t>(selectedCorner, cornerIds.size() - 1)], scale,
        [this](std::string id) {
          m_pageTabs[Page::HotCorners] = std::move(id);
          requestRebuild();
        }
    ));

    card->addChild(ui::separator({}));
    const Corner& corner = kCorners[std::min<std::size_t>(selectedCorner, kCorners.size() - 1)];
    auto editorHeader = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceXs * scale,
        .fillWidth = true,
    });
    editorHeader->addChild(ui::glyph({
        .glyph = corner.glyph,
        .glyphSize = Style::fontSizeTitle * scale,
        .color = colorSpecFromRole(ColorRole::Primary),
    }));
    editorHeader->addChild(makeLabel(
        std::string("Edit ") + corner.title, Style::fontSizeTitle * scale,
        colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    card->addChild(std::move(editorHeader));
    for (const schema::Option* option : rowsFor(corner)) {
      addRow(*card, *option);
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

