#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildInputPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "keyboard", "Input",
      "Keyboard, pointer, touchpad, tablet, touch, and cursor behavior come from Umbriel's runtime schema. "
      "Cursor theme and size live on the Cursors page; per-device overrides stay file-managed.",
      scale
  ));

  const bool controlsEnabled =
      m_schemaError.empty() && m_inputError.empty() && m_store.loaded();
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
    const auto found = m_inputBaseline.find(std::string(path));
    return found == m_inputBaseline.end() ? std::nullopt : std::optional<nlohmann::json>(found->second);
  };
  const auto resolve = [&](const schema::Option& option) {
    return schema_values::resolveOrigin(
        option, storeValueFor(option.path), baselineValueFor(option.path), m_inputSnapshot.values
    );
  };

  const auto isHidden = [](std::string_view path) {
    return path == "input.cursor.theme" || path == "input.cursor.size"
        || path == "input.touchpad.scroll_factor.horizontal"
        || path == "input.touchpad.scroll_factor.vertical";
  };
  std::vector<const schema::Option*> visibleLeaves;
  for (const schema::Option* option : m_schema.leaves("input")) {
    if (option != nullptr && !isHidden(option->path)) {
      visibleLeaves.push_back(option);
    }
  }

  const std::string query = m_searchQuery;
  const bool searching = !query.empty();
  std::set<std::string> curated;
  for (const schema_meta::Section& section : schema_meta::inputSections()) {
    for (const std::string& path : section.paths) {
      curated.insert(path);
    }
  }
  std::vector<const schema::Option*> additionalLeaves;
  for (const schema::Option* option : visibleLeaves) {
    if (!curated.contains(option->path)) {
      additionalLeaves.push_back(option);
    }
  }

  std::unordered_set<std::string>& expanded = m_pageExpandedSections[Page::Input];
  Flex* pillRow = nullptr;
  if (!searching) {
    pillRow = addPillRow(header, scale);
  }

  std::size_t inputLeafCount = 0;
  for (const schema::Option* option : m_schema.leaves("input")) {
    if (option != nullptr && option->path != "input.cursor.theme" && option->path != "input.cursor.size") {
      ++inputLeafCount;
    }
  }

  std::size_t managedCount = 0;
  std::size_t pendingCount = 0;
  std::size_t inactiveCount = 0;
  for (const schema::Option* option : visibleLeaves) {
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

  std::size_t deviceCount = 0;
  if (m_inputError.empty()) {
    const auto found = m_inputSnapshot.values.find("input.device");
    if (found != m_inputSnapshot.values.end() && found->second.is_array()) {
      deviceCount = found->second.size();
    }
  }

  if (!m_schemaError.empty() || !m_inputError.empty()) {
    const std::string error = !m_schemaError.empty() ? m_schemaError : m_inputError;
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
        m_schemaError.empty() ? "Input values unavailable" : "Input schema unavailable",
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
      *status, "Effective source",
      m_inputError.empty() ? "umbriel config get input --json" : m_inputError, scale, true
  );
  addStatusRow(*status, "Input leaves", std::to_string(inputLeafCount), scale);
  addStatusRow(*status, "Managed", std::to_string(managedCount), scale);
  addStatusRow(*status, "Pending reset", std::to_string(pendingCount), scale);
  addStatusRow(*status, "Not active", std::to_string(inactiveCount), scale);
  addStatusRow(*status, "Per-device overrides", std::to_string(deviceCount), scale);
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
      "Managed values are written sparsely to umbriel-settings.toml. Cursor theme and size are edited on the "
      "Cursors page, and [[input.device]] overrides are left alone.",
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
      if (std::ranges::all_of(value, [](const nlohmann::json& item) { return item.is_string(); })) {
        std::vector<std::string> items;
        for (const nlohmann::json& item : value) {
          items.push_back(item.get<std::string>());
        }
        m_store.setStringArray(path, items);
      } else if (std::ranges::all_of(value, [](const nlohmann::json& item) { return item.is_number(); })) {
        std::vector<double> items;
        for (const nlohmann::json& item : value) {
          items.push_back(item.get<double>());
        }
        m_store.setDoubleArray(path, items);
      }
    }
    clearNotice();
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
    if (!option.values.empty() && option.kind == schema::Kind::String) {
      caption += "  ·  values";
      for (const std::string& value : option.values) {
        caption += " " + value;
      }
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

  const auto storeNumber = [this](std::string_view path) -> std::optional<double> {
    const toml::node* node = m_store.get(path);
    if (node == nullptr) {
      return std::nullopt;
    }
    const nlohmann::json value = schema_values::tomlToJson(*node);
    return value.is_number() ? std::optional<double>(value.get<double>()) : std::nullopt;
  };
  const auto effectiveNumber = [this](std::string_view path) -> std::optional<double> {
    const auto found = m_inputSnapshot.values.find(std::string(path));
    if (found != m_inputSnapshot.values.end() && found->second.is_number()) {
      return found->second.get<double>();
    }
    return std::nullopt;
  };

  const auto addScrollFactorRow = [&](Flex& body, const schema::Option& option) {
    const schema_meta::FieldMeta meta = schema_meta::fieldMeta(option.path);
    const toml::node* parentNode = m_store.get(kInputScrollFactor);
    const bool parentStored = parentNode != nullptr;
    const bool parentIsTable = parentStored && parentNode->is_table();
    const bool childStored = m_store.contains(kInputScrollHorizontal) || m_store.contains(kInputScrollVertical);
    const bool managedAny = parentStored || childStored;

    int mode = 0;
    if (parentIsTable) {
      mode = 2;
    } else if (parentStored) {
      mode = 1;
    } else if (effectiveNumber(kInputScrollFactor).has_value()) {
      mode = 1;
    } else if (effectiveNumber(kInputScrollHorizontal).has_value() || effectiveNumber(kInputScrollVertical).has_value()) {
      mode = 2;
    }

    const double uniformBase = effectiveNumber(kInputScrollFactor).value_or(1.0);
    const double uniformValue = storeNumber(kInputScrollFactor).value_or(uniformBase);
    const double horizontalValue =
        storeNumber(kInputScrollHorizontal).value_or(effectiveNumber(kInputScrollHorizontal).value_or(uniformValue));
    const double verticalValue =
        storeNumber(kInputScrollVertical).value_or(effectiveNumber(kInputScrollVertical).value_or(uniformValue));

    schema_values::Resolution resolution = resolve(option);
    if (resolution.origin != schema_values::Origin::NotActive) {
      if (managedAny) {
        resolution.origin = schema_values::Origin::Managed;
      } else if (m_inputBaseline.contains(std::string(kInputScrollFactor))
                 || m_inputBaseline.contains(std::string(kInputScrollHorizontal))
                 || m_inputBaseline.contains(std::string(kInputScrollVertical))) {
        resolution.origin = schema_values::Origin::PendingReset;
      } else if (mode != 0) {
        resolution.origin = schema_values::Origin::Inherited;
      } else {
        resolution.origin = schema_values::Origin::Default;
      }
    }

    auto saveNotice = [this]() {
      m_applyNotice.clear();
      m_applyNoticeError = false;
    };
    const auto stageUniform = [this, saveNotice](double value) {
      (void)m_store.remove(kInputScrollHorizontal);
      (void)m_store.remove(kInputScrollVertical);
      m_store.setDouble(kInputScrollFactor, value);
      saveNotice();
      requestRebuild();
    };
    const auto stagePerAxis = [this, saveNotice](double horizontal, double vertical) {
      toml::table table;
      table.insert("horizontal", horizontal);
      table.insert("vertical", vertical);
      m_store.setTable(kInputScrollFactor, std::move(table));
      saveNotice();
      requestRebuild();
    };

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
        meta.label, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    addOriginBadges(*titleRow, resolution, scale);
    titleRow->addChild(ui::spacer());
    if (managedAny) {
      titleRow->addChild(ui::button({
          .text = "Reset",
          .fontSize = Style::fontSizeMini * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick = [this, saveNotice]() {
            (void)m_store.remove(kInputScrollFactor);
            (void)m_store.remove(kInputScrollHorizontal);
            (void)m_store.remove(kInputScrollVertical);
            saveNotice();
            requestRebuild();
          },
      }));
    }
    row->addChild(std::move(titleRow));

    std::string caption =
        option.path + "  ·  " + std::string(schema::kindName(option.kind)) + "  ·  range "
        + formatNumber(option.min.value_or(0.0)) + ".." + formatNumber(option.max.value_or(0.0));
    row->addChild(makeLabel(
        caption, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    row->addChild(makeLabel(
        meta.description, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));

    std::vector<ui::SegmentedOption> modes;
    modes.push_back({.label = "Default"});
    modes.push_back({.label = "Uniform"});
    modes.push_back({.label = "Per-axis"});
    row->addChild(ui::segmented({
        .options = std::move(modes),
        .selectedIndex = static_cast<std::size_t>(mode),
        .fontSize = Style::fontSizeCaption * scale,
        .scale = scale,
        .compact = true,
        .enabled = controlsEnabled,
        .width = 320.0F * scale,
        .onChange =
            [this, saveNotice, managedAny, mode, stageUniform, stagePerAxis, uniformValue,
             horizontalValue, verticalValue](std::size_t index) {
              if (index == 0) {
                if (!managedAny) {
                  return;
                }
                (void)m_store.remove(kInputScrollFactor);
                (void)m_store.remove(kInputScrollHorizontal);
                (void)m_store.remove(kInputScrollVertical);
                saveNotice();
                requestRebuild();
                return;
              }
              if (index == 1) {
                if (mode != 1 || !managedAny) {
                  stageUniform(uniformValue);
                }
                return;
              }
              if (mode != 2 || !managedAny) {
                stagePerAxis(horizontalValue, verticalValue);
              }
            },
    }));

    const auto addSlider = [&](double value, std::function<void(double)> onChanged,
                               std::function<void(double)> onDragEnd) {
      auto valueLabel = ui::label({
          .text = formatNumber(value),
          .fontSize = Style::fontSizeMini * scale,
          .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
      });
      Label* valueLabelPtr = valueLabel.get();
      auto slider = ui::slider({
          .minValue = option.min.value_or(0.1),
          .maxValue = option.max.value_or(10.0),
          .step = 0.1,
          .value = value,
          .enabled = controlsEnabled,
          .flexGrow = 1.0F,
          .onValueChanged =
              [valueLabelPtr, onChanged](double next) {
                std::string text = std::format("{:.3F}", next);
                while (!text.empty() && text.back() == '0') {
                  text.pop_back();
                }
                if (!text.empty() && text.back() == '.') {
                  text.pop_back();
                }
                valueLabelPtr->setText(text);
                onChanged(next);
              },
      });
      Slider* sliderPtr = slider.get();
      sliderPtr->setOnDragEnd([sliderPtr, value, onDragEnd]() {
        if (std::abs(sliderPtr->value() - value) > 1e-9) {
          onDragEnd(sliderPtr->value());
        }
      });
      auto column = ui::column({
          .align = FlexAlign::Stretch,
          .gap = Style::spaceXs * scale,
          .fillWidth = true,
      });
      column->addChild(std::move(slider));
      column->addChild(std::move(valueLabel));
      return column;
    };
    auto values = std::make_shared<std::pair<double, double>>(horizontalValue, verticalValue);
    if (mode == 1) {
      row->addChild(addSlider(
          uniformValue,
          [](double) {},
          [stageUniform](double value) { stageUniform(value); }
      ));
    } else if (mode == 2) {
      row->addChild(addSlider(
          horizontalValue,
          [values](double value) { values->first = value; },
          [values, stagePerAxis](double value) {
            values->first = value;
            stagePerAxis(values->first, values->second);
          }
      ));
      row->addChild(addSlider(
          verticalValue,
          [values](double value) { values->second = value; },
          [values, stagePerAxis](double value) {
            values->second = value;
            stagePerAxis(values->first, values->second);
          }
      ));
    }

    body.addChild(std::move(row));
    body.addChild(ui::separator({}));
  };

  std::size_t visibleRows = 0;
  for (const schema_meta::Section& section : schema_meta::inputSections()) {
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
      if (path == kInputScrollFactor) {
        addScrollFactorRow(*body, *option);
      } else {
        addOptionRow(*body, *option, meta);
      }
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
    Flex* empty = addSection(*page, "No input settings", scale);
    empty->addChild(makeLabel(
        query.empty() ? "No Input settings were found in the Umbriel schema."
                      : "No Input settings match \"" + query + "\".",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }

  Flex* integration = addSection(*page, "Apply", scale);
  addStatusRow(*integration, "Unapplied edits", hasPendingChanges() ? "Yes" : "No", scale);
  integration->addChild(makeLabel(
      "Reset Page removes input.* leaves from the managed file but keeps input.cursor.theme, input.cursor.size, "
      "and per-device [[input.device]] rules.",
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
      .onClick = [this]() { resetInputPage(); },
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

