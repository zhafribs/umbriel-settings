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

  std::unordered_set<std::string>& expanded = m_pageExpandedSections[Page::Appearance];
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

  std::size_t managedCount = 0;
  std::size_t pendingCount = 0;
  std::size_t inactiveCount = 0;
  for (const schema::Option* option : appearanceLeaves) {
    if (option == nullptr) {
      continue;
    }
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

  const std::string schemaLabel = m_schemaError.empty()
      ? (m_schema.version.empty() ? std::string("Loaded") : m_schema.version
            + (m_schema.revision.empty() ? std::string{} : " · " + m_schema.revision))
      : std::string("Unavailable");
  Flex* status = addStatusSection(*page, pillRow, "Status", scale);
  addStatusRow(*status, "Schema", schemaLabel, scale, true);
  addStatusRow(
      *status, "Effective source", m_appearanceError.empty() ? "umbriel config get appearance --json"
                                                             : m_appearanceError,
      scale, true
  );
  addStatusRow(*status, "Appearance leaves", std::to_string(appearanceLeaves.size()), scale);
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
        requestRebuild();
      },
  }));
  status->addChild(std::move(statusActions));
  status->addChild(makeLabel(
      "Managed values are written sparsely to umbriel-settings.toml. Inherited and Default rows show the "
      "effective value without writing it.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  const auto matches = [&query](const schema_meta::FieldMeta& meta, const schema::Option& option) {
    if (query.empty()) {
      return true;
    }
    return StringUtils::containsInsensitive(meta.label, query)
        || StringUtils::containsInsensitive(option.path, query)
        || StringUtils::containsInsensitive(meta.description, query);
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


  const auto stageValue = [this](std::string_view path, const nlohmann::json& value) {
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
    m_applyNotice.clear();
    m_applyNoticeError = false;
    requestRebuild();
  };

  const auto addOptionRow = [&](Flex& body, const schema::Option& option, const schema_meta::FieldMeta& meta) {
    const schema_values::Resolution resolution = resolve(option);
    const bool canReset = resolution.origin == schema_values::Origin::Managed
        || resolution.origin == schema_values::Origin::PendingReset
        || resolution.origin == schema_values::Origin::NotActive;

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
              [this, path = option.path]() {
                (void)m_store.remove(path);
                m_applyNotice.clear();
                m_applyNoticeError = false;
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
        .stage = [this, stageValue, path = option.path](const nlohmann::json& value) {
          stageValue(path, value);
        },
        .clear =
            [this, path = option.path]() {
              (void)m_store.remove(path);
              m_applyNotice.clear();
              m_applyNoticeError = false;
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

  std::size_t visibleRows = 0;
  for (const schema_meta::Section& section : schema_meta::appearanceSections()) {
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
      addOptionRow(*body, *option, meta);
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
      addOptionRow(*additional, *option, meta);
      ++visibleRows;
    }
  }
  hideEmptyPillRow(pillRow);

  if (visibleRows == 0 && m_schemaError.empty()) {
    Flex* empty = addSection(*page, "No appearance settings", scale);
    empty->addChild(makeLabel(
        query.empty() ? "No Appearance settings were found in the Umbriel schema."
                      : "No Appearance settings match \"" + query + "\".",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }

  Flex* integration = addSection(*page, "Apply", scale);
  addStatusRow(*integration, "Unapplied edits", hasPendingChanges() ? "Yes" : "No", scale);
  integration->addChild(makeLabel(
      "Reset Page removes only appearance.* leaves from the managed file. colors.* remains theme-owned and is "
      "never edited here.",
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
      .onClick = [this]() { resetAppearancePage(); },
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

