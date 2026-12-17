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
        || path == "input.touchpad.scroll_factor.vertical"
        || path == "input.mouse.scroll_factor.horizontal"
        || path == "input.mouse.scroll_factor.vertical";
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

  const auto& inputSections = schema_meta::inputSections();
  std::unordered_set<std::string>& expanded = expandedSections(
      Page::Input, inputSections.empty() ? std::string_view{} : inputSections.front().id
  );
  Flex* pillRow = nullptr;
  if (!searching) {
    pillRow = addPillRow(header, scale);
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
    const std::string factorPath(option.path);
    const std::string horizontalPath = factorPath + ".horizontal";
    const std::string verticalPath = factorPath + ".vertical";
    const toml::node* parentNode = m_store.get(factorPath);
    const bool parentStored = parentNode != nullptr;
    const bool parentIsTable = parentStored && parentNode->is_table();
    const bool childStored = m_store.contains(horizontalPath) || m_store.contains(verticalPath);
    const bool managedAny = parentStored || childStored;

    int mode = 0;
    if (parentIsTable) {
      mode = 2;
    } else if (parentStored) {
      mode = 1;
    } else if (effectiveNumber(factorPath).has_value()) {
      mode = 1;
    } else if (effectiveNumber(horizontalPath).has_value() || effectiveNumber(verticalPath).has_value()) {
      mode = 2;
    }

    const double uniformBase = effectiveNumber(factorPath).value_or(1.0);
    const double uniformValue = storeNumber(factorPath).value_or(uniformBase);
    const double horizontalValue =
        storeNumber(horizontalPath).value_or(effectiveNumber(horizontalPath).value_or(uniformValue));
    const double verticalValue =
        storeNumber(verticalPath).value_or(effectiveNumber(verticalPath).value_or(uniformValue));

    schema_values::Resolution resolution = resolve(option);
    if (resolution.origin != schema_values::Origin::NotActive) {
      if (managedAny) {
        resolution.origin = schema_values::Origin::Managed;
      } else if (m_inputBaseline.contains(std::string(factorPath))
                 || m_inputBaseline.contains(std::string(horizontalPath))
                 || m_inputBaseline.contains(std::string(verticalPath))) {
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
    const auto stageUniform = [this, saveNotice, factorPath, horizontalPath, verticalPath](double value) {
      (void)m_store.remove(horizontalPath);
      (void)m_store.remove(verticalPath);
      m_store.setDouble(factorPath, value);
      saveNotice();
      requestRebuild();
    };
    const auto stagePerAxis = [this, saveNotice, factorPath, horizontalPath, verticalPath](double horizontal, double vertical) {
      toml::table table;
      table.insert("horizontal", horizontal);
      table.insert("vertical", vertical);
      m_store.setTable(factorPath, std::move(table));
      saveNotice();
      requestRebuild();
    };

    auto copy = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .flexGrow = 1.0F,
    });
    copy->addChild(makeLabel(
        meta.label, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    if (!meta.description.empty()) {
      copy->addChild(makeLabel(
          meta.description, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    if (m_showAdvanced) {
      copy->addChild(makeLabel(
          optionTechnicalDetails(option), Style::fontSizeMini * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }

    auto actions = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
    });
    addEffectiveBadges(*actions, resolution, scale);
    if (managedAny) {
      actions->addChild(ui::button({
          .text = "Reset",
          .fontSize = Style::fontSizeCaption * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .styleRadius = Style::radiusMd,
          .styleRadiusScale = scale,
          .onClick = [this, saveNotice, factorPath, horizontalPath, verticalPath]() {
            (void)m_store.remove(factorPath);
            (void)m_store.remove(horizontalPath);
            (void)m_store.remove(verticalPath);
            saveNotice();
            requestRebuild();
          },
      }));
    }
    std::vector<ui::SegmentedOption> modes;
    modes.push_back({.label = "Default"});
    modes.push_back({.label = "Uniform"});
    modes.push_back({.label = "Per-axis"});
    actions->addChild(ui::segmented({
        .options = std::move(modes),
        .selectedIndex = static_cast<std::size_t>(mode),
        .fontSize = Style::fontSizeCaption * scale,
        .scale = scale,
        .compact = true,
        .enabled = controlsEnabled,
        .onChange =
            [this, saveNotice, managedAny, mode, stageUniform, stagePerAxis, uniformValue,
             horizontalValue, verticalValue, factorPath, horizontalPath, verticalPath](std::size_t index) {
              if (index == 0) {
                if (!managedAny) {
                  return;
                }
                (void)m_store.remove(factorPath);
                (void)m_store.remove(horizontalPath);
                (void)m_store.remove(verticalPath);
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
    body.addChild(ui::row(
        {
            .align = FlexAlign::Center,
            .justify = FlexJustify::SpaceBetween,
            .gap = Style::spaceSm * scale,
            .paddingV = 2.0F * scale,
            .minHeight = Style::controlHeight * scale,
            .fillWidth = true,
        },
        std::move(copy), std::move(actions)
    ));

    const auto addSlider = [&](double value, std::function<void(double)> onChanged,
                               std::function<void(double)> onDragEnd) {
      auto valueLabel = ui::label({
          .text = formatNumber(value),
          .fontSize = Style::fontSizeMini * scale,
          .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
          .minWidth = 48.0F * scale,
          .maxLines = 1,
      });
      Label* valueLabelPtr = valueLabel.get();
      auto slider = ui::slider({
          .minValue = option.min.value_or(0.1),
          .maxValue = option.max.value_or(10.0),
          .step = 0.1,
          .value = value,
          .enabled = controlsEnabled,
          .width = 180.0F * scale,
          .height = Style::controlHeight * scale,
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
      return ui::row(
          {
              .align = FlexAlign::Center,
              .gap = Style::spaceSm * scale,
          },
          std::move(slider), std::move(valueLabel)
      );
    };
    auto values = std::make_shared<std::pair<double, double>>(horizontalValue, verticalValue);
    auto controls = ui::column({
        .align = FlexAlign::End,
        .gap = Style::spaceXs * scale,
        .paddingV = Style::spaceXs * scale,
        .fillWidth = true,
    });
    if (mode == 1) {
      controls->addChild(addSlider(
          uniformValue,
          [](double) {},
          [stageUniform](double value) { stageUniform(value); }
      ));
    } else if (mode == 2) {
      controls->addChild(addSlider(
          horizontalValue,
          [values](double value) { values->first = value; },
          [values, stagePerAxis](double value) {
            values->first = value;
            stagePerAxis(values->first, values->second);
          }
      ));
      controls->addChild(addSlider(
          verticalValue,
          [values](double value) { values->second = value; },
          [values, stagePerAxis](double value) {
            values->second = value;
            stagePerAxis(values->first, values->second);
          }
      ));
    }
    if (mode != 0) {
      body.addChild(std::move(controls));
    }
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
      const bool scrollFactor = path == "input.touchpad.scroll_factor"
          || path == "input.mouse.scroll_factor";
      if (scrollFactor) {
        addScrollFactorRow(*body, *option);
      } else {
        addRow(*body, *option, meta);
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
      addRow(*additional, *option, meta);
      ++visibleRows;
    }
  }
  hideEmptyPillRow(pillRow);

  if (visibleRows == 0 && m_schemaError.empty()) {
    Flex* empty = addSection(*page, "No input settings", scale);
    const std::string message = !query.empty()
        ? "No Input settings match \"" + query + "\"."
        : m_showOverriddenOnly ? "No overridden Input settings."
                               : "No Input settings were found in the Umbriel schema.";
    empty->addChild(makeLabel(message, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
  }

  (void)renderer;
  return page;
}

