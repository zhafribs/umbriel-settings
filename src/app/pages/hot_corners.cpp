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
  };
  static constexpr std::array<Corner, 4> kCorners{{
      {.title = "Top left", .prefix = "hot_corners.top_left.", .id = "top-left"},
      {.title = "Top right", .prefix = "hot_corners.top_right.", .id = "top-right"},
      {.title = "Bottom left", .prefix = "hot_corners.bottom_left.", .id = "bottom-left"},
      {.title = "Bottom right", .prefix = "hot_corners.bottom_right.", .id = "bottom-right"},
  }};

  const std::string query = m_searchQuery;
  const bool searching = !query.empty();
  std::unordered_set<std::string>& expanded = expandedSections(Page::HotCorners, "corner-top-left");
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
    const std::string message = !query.empty()
        ? "No hot corner settings match \"" + query + "\"."
        : m_showOverriddenOnly ? "No overridden Hot Corner settings."
                               : "No hot corner settings were found in the Umbriel schema.";
    empty->addChild(makeLabel(message, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
  }

  (void)renderer;
  return page;
}

