#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildAppearancePage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "palette", "Appearance",
      "Window frame, blur, shadows, title bars, and tab bars are edited through Umbriel's runtime schema. "
      "Theme-owned colors are read from the active Umbriel theme and are not edited here.",
      scale
  ));

  const std::string query = m_searchQuery;
  const bool searching = !query.empty();
  const std::vector<const schema::Option*> appearanceLeaves = m_schema.leaves("appearance");
  std::set<std::string> curated;
  for (const schema_meta::Section& section : schema_meta::appearanceSections()) {
    for (const std::string& path : section.paths) {
      curated.insert(path);
    }
  }
  std::vector<const schema::Option*> additionalLeaves;
  for (const schema::Option* option : appearanceLeaves) {
    if (option != nullptr && !curated.contains(option->path)) {
      additionalLeaves.push_back(option);
    }
  }

  const auto& appearanceSections = schema_meta::appearanceSections();
  std::unordered_set<std::string>& expanded = expandedSections(
      Page::Appearance, appearanceSections.empty() ? std::string_view{} : appearanceSections.front().id
  );
  Flex* pillRow = nullptr;
  if (!searching) {
    pillRow = addPillRow(header, scale);
  }

  const bool controlsEnabled =
      m_schemaError.empty() && m_appearanceError.empty() && m_store.loaded();
  const auto storeValueFor = [this](std::string_view path) -> std::optional<nlohmann::json> {
    if (const toml::node* node = m_store.get(path); node != nullptr) {
      nlohmann::json value = schema_values::tomlToJson(*node);
      if (!value.is_null()) {
        return value;
      }
    }
    return std::nullopt;
  };
  const auto baselineValueFor = [this](std::string_view path) -> std::optional<nlohmann::json> {
    const auto found = m_appearanceBaseline.find(std::string(path));
    return found == m_appearanceBaseline.end() ? std::nullopt : std::optional<nlohmann::json>(found->second);
  };
  const auto resolve = [&](const schema::Option& option) {
    return schema_values::resolveOrigin(
        option, storeValueFor(option.path), baselineValueFor(option.path), m_appearanceSnapshot.values
    );
  };

  if (!m_schemaError.empty() || !m_appearanceError.empty()) {
    const std::string error = !m_schemaError.empty() ? m_schemaError : m_appearanceError;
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
        m_schemaError.empty() ? "Appearance values unavailable" : "Appearance schema unavailable",
        Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnErrorContainer), FontWeight::Bold
    ));
    notice->addChild(makeLabel(
        error, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnErrorContainer)
    ));
    page->addChild(std::move(notice));
  }

  const auto matches = [this, &query](const schema_meta::FieldMeta& meta, const schema::Option& option) {
    if (m_showOverriddenOnly && !m_store.contains(option.path)) {
      return false;
    }
    if (query.empty()) {
      return true;
    }
    return StringUtils::containsInsensitive(meta.label, query)
        || StringUtils::containsInsensitive(option.path, query)
        || StringUtils::containsInsensitive(meta.description, query);
  };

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
    } else if (value.is_array()) {
      std::vector<std::string> items;
      for (const nlohmann::json& item : value) {
        if (item.is_string()) {
          items.push_back(item.get<std::string>());
        }
      }
      m_store.setStringArray(path, items);
    }
    clearNotice();
    requestRebuild();
  };

  const auto addRow = [&](Flex& body, const schema::Option& option, const schema_meta::FieldMeta& meta) {
    const schema_values::Resolution resolution = resolve(option);
    const bool canReset = resolution.origin == schema_values::Origin::Managed
        || resolution.origin == schema_values::Origin::PendingReset
        || resolution.origin == schema_values::Origin::NotActive;
    OptionRowSpec spec{
        .option = option,
        .meta = meta,
        .resolution = resolution,
        .controlsEnabled = controlsEnabled,
        .managed = m_store.contains(option.path),
        .canReset = canReset,
        .advancedDetails = m_showAdvanced,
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

  std::size_t visibleRows = 0;
  for (const schema_meta::Section& section : appearanceSections) {
    Flex* body = nullptr;
    for (const std::string& path : section.paths) {
      const schema::Option* option = m_schema.find(path);
      if (option == nullptr) {
        continue;
      }
      const schema_meta::FieldMeta meta = schema_meta::fieldMeta(path);
      if (!matches(meta, *option)) {
        continue;
      }
      if (body == nullptr) {
        body = addPageSection(*page, pillRow, section.title, section.id, expanded, scale, !searching);
      }
      addRow(*body, *option, meta);
      ++visibleRows;
    }
  }

  {
    Flex* additional = nullptr;
    for (const schema::Option* option : additionalLeaves) {
      const schema_meta::FieldMeta meta = schema_meta::autoMeta(option->path);
      if (!matches(meta, *option)) {
        continue;
      }
      if (additional == nullptr) {
        additional = addPageSection(*page, pillRow, "Additional", "additional", expanded, scale, !searching);
      }
      addRow(*additional, *option, meta);
      ++visibleRows;
    }
  }
  hideEmptyPillRow(pillRow);

  if (visibleRows == 0 && m_schemaError.empty()) {
    Flex* empty = addSection(*page, "No appearance settings", scale);
    const std::string message = !query.empty()
        ? "No Appearance settings match \"" + query + "\"."
        : m_showOverriddenOnly ? "No overridden Appearance settings."
                               : "No Appearance settings were found in the Umbriel schema.";
    empty->addChild(makeLabel(message, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
  }

  (void)renderer;
  return page;
}
