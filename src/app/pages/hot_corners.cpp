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
      "Each corner can run an Umbriel action or a spawn command after an optional delay. Disabled corners "
      "do nothing, and an empty action is ignored even when the corner is enabled.",
      scale
  ));

  Flex* pillRow = m_searchQuery.empty() ? addPillRow(header, scale) : nullptr;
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
  std::size_t managedCount = 0;
  std::size_t pendingCount = 0;
  std::size_t inactiveCount = 0;
  for (const schema::Option* option : leaves) {
    if (m_store.contains(option->path)) {
      ++managedCount;
    }
    switch (resolve(*option).origin) {
    case schema_values::Origin::PendingReset:
      ++pendingCount;
      break;
    case schema_values::Origin::NotActive:
      ++inactiveCount;
      break;
    default:
      break;
    }
  }

  const std::string schemaLabel = m_schemaError.empty()
      ? (m_schema.version.empty() ? std::string("Loaded") : m_schema.version
            + (m_schema.revision.empty() ? std::string{} : " · " + m_schema.revision))
      : std::string("Unavailable");
  Flex* status = addStatusSection(*page, pillRow, "Status", scale);
  addStatusRow(*status, "Schema", schemaLabel, scale, true);
  addStatusRow(*status, "Hot corner leaves", std::to_string(leaves.size()), scale);
  addStatusRow(*status, "Managed", std::to_string(managedCount), scale);
  addStatusRow(*status, "Pending reset", std::to_string(pendingCount), scale);
  addStatusRow(*status, "Not active", std::to_string(inactiveCount), scale);
  auto statusActions = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  statusActions->addChild(ui::spacer());
  statusActions->addChild(ui::button({
      .text = "Refresh",
      .fontSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Outline,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() {
        loadSchema();
        refreshHotCorners();
        requestRebuild();
      },
  }));
  status->addChild(std::move(statusActions));
  status->addChild(makeLabel(
      "Managed keys are written sparsely to umbriel-settings.toml. Delays are in milliseconds and actions "
      "use the same syntax as keybind actions.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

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
  const auto formatNumber = [](double value) {
    std::string text = std::format("{:.3F}", value);
    while (!text.empty() && text.back() == '0') {
      text.pop_back();
    }
    if (!text.empty() && text.back() == '.') {
      text.pop_back();
    }
    return text;
  };

  const auto addRow = [&](Flex& body, const schema::Option& option) {
    const schema_meta::FieldMeta meta = schema_meta::fieldMeta(option.path);
    const schema_values::Resolution resolution = resolve(option);
    const bool canReset = resolution.origin == schema_values::Origin::Managed
        || resolution.origin == schema_values::Origin::PendingReset
        || resolution.origin == schema_values::Origin::NotActive;
    const bool isAction = option.path.ends_with(".action");

    auto row = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .paddingV = Style::spaceSm * scale,
        .fillWidth = true,
    });
    auto titleRow = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceXs * scale,
        .fillWidth = true,
    });
    titleRow->addChild(makeLabel(
        meta.label.empty() ? option.path : meta.label, Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    addOriginBadges(*titleRow, resolution, scale);
    titleRow->addChild(ui::spacer());
    if (canReset) {
      titleRow->addChild(ui::button({
          .text = "Reset",
          .fontSize = Style::fontSizeMini * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick =
              [this, clearNotice, path = option.path]() {
                (void)m_store.remove(path);
                clearNotice();
                requestRebuild();
              },
      }));
    }

    schema_form::Context context{
        .option = option,
        .value = resolution.hasValue ? &resolution.value : nullptr,
        .hasValue = resolution.hasValue,
        .managed = m_store.contains(option.path),
        .enabled = controlsEnabled,
        .scale = scale,
        .unit = meta.unit,
        .defaultLabel = "Default",
        .placeholder = isAction ? std::string("e.g. overview-open or spawn kitty") : std::string{},
        .stage = [stageValue, path = option.path](const nlohmann::json& value) {
          stageValue(path, value);
        },
        .clear =
            [this, clearNotice, path = option.path]() {
              (void)m_store.remove(path);
              clearNotice();
              requestRebuild();
            },
    };
    auto control = schema_form::buildControl(context);
    const bool inlineBool = isInlineBoolOption(option);
    if (inlineBool) {
      titleRow->addChild(std::move(control));
    }
    row->addChild(std::move(titleRow));

    std::string caption = option.path + "  ·  " + std::string(schema::kindName(option.kind));
    if (option.min.has_value() && option.max.has_value()) {
      caption += "  ·  range " + formatNumber(*option.min) + ".." + formatNumber(*option.max);
    }
    if (option.hasDefault) {
      caption += "  ·  default " + option.defaultValue.dump();
    }
    if (!option.format.empty()) {
      caption += "  ·  format " + option.format;
    }
    row->addChild(makeLabel(
        caption, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    if (!meta.description.empty()) {
      row->addChild(makeLabel(
          meta.description, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    if (option.path.ends_with(".action")) {
      row->addChild(makeLabel(
          "Examples: overview-open, window-close, or spawn kitty",
          Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }

    if (!inlineBool) {
      control->setFlexGrow(1.0F);
      auto controlRow = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceSm * scale,
          .fillWidth = true,
      });
      controlRow->addChild(std::move(control));
      row->addChild(std::move(controlRow));
    }

    body.addChild(std::move(row));
    body.addChild(ui::separator({}));
  };

  struct Corner {
    const char* title;
    const char* prefix;
    const char* id;
  };
  static constexpr std::array<Corner, 4> kCorners{{
      {.title = "Top left", .prefix = "hot_corners.top_left.", .id = "top-left"},
      {.title = "Top right", .prefix = "hot_corners.top_right.", .id = "top-right"},
      {.title = "Bottom left", .prefix = "hot_corners.bottom_left.", .id = "bottom-left"},
      {.title = "Bottom right", .prefix = "hot_corners.bottom_right.", .id = "bottom-right"},
  }};

  const std::string query = m_searchQuery;
  const bool searching = !query.empty();
  std::unordered_set<std::string>& expanded = m_pageExpandedSections[Page::HotCorners];
  const auto matches = [&](const schema::Option& option, std::string_view cornerTitle) {
    if (query.empty()) {
      return true;
    }
    const schema_meta::FieldMeta meta = schema_meta::fieldMeta(option.path);
    return StringUtils::containsInsensitive(cornerTitle, query)
        || StringUtils::containsInsensitive(meta.label, query)
        || StringUtils::containsInsensitive(option.path, query)
        || StringUtils::containsInsensitive(meta.description, query);
  };

  std::size_t visibleRows = 0;
  for (const Corner& corner : kCorners) {
    std::vector<const schema::Option*> rows;
    for (const char* suffix : {"enabled", "delay_ms", "action"}) {
      const std::string path = std::string(corner.prefix) + suffix;
      if (const schema::Option* option = m_schema.find(path); option != nullptr && matches(*option, corner.title)) {
        rows.push_back(option);
      }
    }
    if (rows.empty()) {
      continue;
    }
    const std::string key = std::string("corner-") + corner.id;
    Flex* card = addPageSection(*page, pillRow, corner.title, key, expanded, scale, !searching);
    for (const schema::Option* option : rows) {
      addRow(*card, *option);
      ++visibleRows;
    }
  }

  if (visibleRows == 0 && m_schemaError.empty()) {
    Flex* empty = addSection(*page, "No hot corner settings", scale);
    empty->addChild(makeLabel(
        query.empty() ? "No hot corner settings were found in the Umbriel schema."
                      : "No hot corner settings match \"" + query + "\".",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }

  Flex* integration = addSection(*page, "Apply", scale);
  addStatusRow(*integration, "Unapplied edits", hasPendingChanges() ? "Yes" : "No", scale);
  integration->addChild(makeLabel(
      "Reset Page removes all managed hot_corners.* keys. Other sections and theme colors are untouched.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  auto actions = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  actions->addChild(ui::button({
      .text = "Reset Page",
      .fontSize = Style::fontSizeCaption * scale,
      .enabled = !m_schema.options.empty() && m_store.loaded(),
      .variant = ButtonVariant::Outline,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() { resetHotCornersPage(); },
  }));
  actions->addChild(ui::spacer());
  actions->addChild(ui::button({
      .text = "Discard",
      .fontSize = Style::fontSizeCaption * scale,
      .enabled = hasPendingChanges(),
      .variant = ButtonVariant::Ghost,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() { discardChanges(); },
  }));
  actions->addChild(ui::button({
      .text = "Apply",
      .fontSize = Style::fontSizeCaption * scale,
      .enabled = hasPendingChanges() && m_store.loaded(),
      .variant = ButtonVariant::Primary,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceMd * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() { applyChanges(); },
  }));
  integration->addChild(std::move(actions));

  (void)renderer;
  return page;
}

