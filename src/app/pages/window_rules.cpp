#include "app/window_internal.h"

using namespace settings_ui;

namespace {

  std::string joinChips(const std::vector<std::string>& chips) {
    std::string text;
    for (const std::string& chip : chips) {
      if (!text.empty()) {
        text += " · ";
      }
      text += chip;
    }
    return text;
  }

  void addRuleChipLine(Flex& parent, std::string_view label, const std::vector<std::string>& chips, float scale,
                       bool primary) {
    if (chips.empty()) {
      return;
    }
    auto row = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceXs * scale,
        .fillWidth = true,
    });
    auto caption = makeLabel(
        label, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant), FontWeight::Bold
    );
    caption->setMinWidth(54.0F * scale);
    row->addChild(std::move(caption));
    for (const std::string& chip : chips) {
      row->addChild(makeBadge(
          chip,
          primary ? colorSpecFromRole(ColorRole::Primary, 0.14F)
                  : colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.5F),
          primary ? colorSpecFromRole(ColorRole::Primary) : colorSpecFromRole(ColorRole::OnSurfaceVariant),
          scale
      ));
    }
    parent.addChild(std::move(row));
  }

  void addRuleIconButton(
      Flex& row, std::string glyph, std::string tooltip, bool enabled, float scale,
      std::function<void()> onClick
  ) {
    row.addChild(ui::button({
        .glyph = std::move(glyph),
        .glyphSize = Style::fontSizeBody * scale,
        .enabled = enabled,
        .variant = ButtonVariant::Ghost,
        .tooltip = std::move(tooltip),
        .minWidth = Style::controlHeightSm * scale,
        .minHeight = Style::controlHeightSm * scale,
        .padding = Style::spaceXs * scale,
        .styleRadius = Style::radiusMd,
        .styleRadiusScale = scale,
        .onClick = std::move(onClick),
    }));
  }

  std::string configKey(std::string_view prefix, std::size_t index, const nlohmann::json& rule) {
    return std::string(prefix) + ":" + std::to_string(index) + ":" + window_rules::fingerprint(rule);
  }

  void addRuleConfigToggle(Flex& row, bool expanded, float scale, std::function<void()> onClick) {
    row.addChild(ui::button({
        .text = "Config",
        .glyph = expanded ? "chevron-up" : "chevron-down",
        .fontSize = Style::fontSizeMini * scale,
        .glyphSize = Style::fontSizeMini * scale,
        .variant = ButtonVariant::Ghost,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = std::move(onClick),
    }));
  }

  void addRuleChips(Flex& parent, const nlohmann::json& rule, float scale) {
    addRuleChipLine(parent, "Matches", window_rules::ruleMatchChips(rule), scale, false);
    const std::vector<std::string> effects = window_rules::ruleEffectChips(rule);
    if (effects.empty()) {
      auto row = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceXs * scale,
          .fillWidth = true,
      });
      auto caption = makeLabel(
          "Changes", Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant), FontWeight::Bold
      );
      caption->setMinWidth(54.0F * scale);
      row->addChild(std::move(caption));
      row->addChild(makeLabel(
          "No properties set", Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      parent.addChild(std::move(row));
    } else {
      addRuleChipLine(parent, "Changes", effects, scale, true);
    }
  }

} // namespace

void SettingsWindow::addWindowRuleField(
    Flex& parent, const window_rules::RuleField& field, const window_rules::GeometryKeys& geometry,
    nlohmann::json& draft, float scale
) {
  const std::string key = field.key;
  const bool positionLeaf = !geometry.positionTable.empty()
      && (key == geometry.positionTable + ".x" || key == geometry.positionTable + ".y");
  if (positionLeaf) {
    return;
  }
  const nlohmann::json* value = jsonField(draft, key);
  auto block = ui::column({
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
      field.meta.label.empty() ? key : field.meta.label, Style::fontSizeBody * scale,
      colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  titleRow->addChild(makeBadge(
      value != nullptr ? "Set" : (field.group == "Match" ? "Any" : "Inherit"),
      value != nullptr ? colorSpecFromRole(ColorRole::Primary, 0.16F)
                       : colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
      value != nullptr ? colorSpecFromRole(ColorRole::Primary)
                       : colorSpecFromRole(ColorRole::OnSurfaceVariant),
      scale
  ));
  titleRow->addChild(ui::spacer());
  titleRow->addChild(ui::button({
      .text = "Clear",
      .fontSize = Style::fontSizeMini * scale,
      .enabled = value != nullptr,
      .variant = ButtonVariant::Ghost,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick =
          [this, key]() {
            if (!m_windowRuleDraft.has_value()) {
              return;
            }
            jsonEraseField(*m_windowRuleDraft, key);
            m_windowRuleError.clear();
            requestRebuild();
          },
  }));
  block->addChild(std::move(titleRow));

  std::string caption = field.path + "  ·  " + std::string(schema::kindName(field.option.kind));
  if (field.option.min.has_value() && field.option.max.has_value()) {
    caption += "  ·  range " + std::format("{}", *field.option.min) + ".." + std::format("{}", *field.option.max);
  }
  if (!field.meta.unit.empty()) {
    caption += "  ·  " + field.meta.unit;
  }
  if (m_showAdvanced) {
    block->addChild(makeLabel(caption, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
  }
  if (!field.meta.description.empty()) {
    block->addChild(makeLabel(
        field.meta.description, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }

  auto controlRow = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });

  const bool regexField = field.option.kind == schema::Kind::StringOrStringArray
      || field.option.format == "regex";
  if (regexField) {
    const bool wasArray = value != nullptr && value->is_array();
    std::string initial;
    if (value != nullptr) {
      initial = value->is_string() ? value->get<std::string>() : [&value]() {
        std::string joined;
        for (const nlohmann::json& item : *value) {
          if (!joined.empty()) {
            joined += "; ";
          }
          joined += item.is_string() ? item.get<std::string>() : item.dump();
        }
        return joined;
      }();
    }
    auto input = ui::input({
        .value = initial,
        .placeholder = std::string("Exact value or regex; use ; for multiple"),
        .fontSize = Style::fontSizeBody * scale,
        .controlHeight = Style::controlHeight * scale,
        .horizontalPadding = Style::spaceSm * scale,
        .clearButtonEnabled = true,
        .height = Style::controlHeight * scale,
        .flexGrow = 1.0F,
        .onSubmit =
            [this, key, wasArray, initial](const std::string& text) {
              if (!m_windowRuleDraft.has_value()) {
                return;
              }
              const std::string trimmed = StringUtils::trim(text);
              if (trimmed == initial) {
                return;
              }
              if (trimmed.empty()) {
                jsonEraseField(*m_windowRuleDraft, key);
                m_windowRuleError.clear();
                requestRebuild();
                return;
              }
              std::vector<std::string> patterns;
              std::string token;
              for (const char c : trimmed) {
                if (c == ';') {
                  const std::string part = StringUtils::trim(token);
                  if (!part.empty()) {
                    patterns.push_back(part);
                  }
                  token.clear();
                } else {
                  token.push_back(c);
                }
              }
              const std::string part = StringUtils::trim(token);
              if (!part.empty()) {
                patterns.push_back(part);
              }
              if (patterns.empty()) {
                jsonEraseField(*m_windowRuleDraft, key);
              } else if (wasArray || patterns.size() > 1) {
                nlohmann::json array = nlohmann::json::array();
                for (const std::string& pattern : patterns) {
                  array.push_back(pattern);
                }
                jsonSetField(*m_windowRuleDraft, key, array);
              } else {
                jsonSetField(*m_windowRuleDraft, key, patterns.front());
              }
              m_windowRuleError.clear();
              requestRebuild();
            },
        .submitOnFocusLoss = true,
    });
    input->setFlexGrow(1.0F);
    controlRow->addChild(std::move(input));
  } else if (key == "default_workspace" && field.option.kind == schema::Kind::IntOrString) {
    std::string initial;
    if (value != nullptr) {
      initial = value->is_string() ? value->get<std::string>() : value->dump();
    }
    auto input = ui::input({
        .value = initial,
        .placeholder = std::string("Index or name"),
        .fontSize = Style::fontSizeBody * scale,
        .controlHeight = Style::controlHeight * scale,
        .horizontalPadding = Style::spaceSm * scale,
        .clearButtonEnabled = true,
        .height = Style::controlHeight * scale,
        .flexGrow = 1.0F,
        .onSubmit =
            [this, key, option = field.option, initial](const std::string& text) {
              if (!m_windowRuleDraft.has_value()) {
                return;
              }
              const std::string trimmed = StringUtils::trim(text);
              if (trimmed == initial) {
                return;
              }
              if (trimmed.empty()) {
                jsonEraseField(*m_windowRuleDraft, key);
                m_windowRuleError.clear();
                requestRebuild();
                return;
              }
              int index = 0;
              const auto [end, error] =
                  std::from_chars(trimmed.data(), trimmed.data() + trimmed.size(), index);
              if (error == std::errc{} && end == trimmed.data() + trimmed.size()) {
                if ((option.min.has_value() && index < static_cast<int>(*option.min))
                    || (option.max.has_value() && index > static_cast<int>(*option.max))) {
                  m_windowRuleError = "Workspace index must be between "
                      + std::format("{}", option.min.value_or(1.0)) + " and "
                      + std::format("{}", option.max.value_or(64.0)) + ".";
                  requestRebuild();
                  return;
                }
                jsonSetField(*m_windowRuleDraft, key, index);
              } else {
                jsonSetField(*m_windowRuleDraft, key, trimmed);
              }
              m_windowRuleError.clear();
              requestRebuild();
            },
        .submitOnFocusLoss = true,
    });
    input->setFlexGrow(1.0F);
    controlRow->addChild(std::move(input));
  } else if (key == geometry.sizeArray && !geometry.sizeArray.empty()) {
    int width = 800;
    int height = 600;
    if (value != nullptr && value->is_array() && value->size() >= 2
        && (*value)[0].is_number() && (*value)[1].is_number()) {
      width = (*value)[0].get<int>();
      height = (*value)[1].get<int>();
    }
    const auto commitSize = [this, key, kind = field.option.kind](int component, int next) {
      if (!m_windowRuleDraft.has_value()) {
        return;
      }
      int currentWidth = 800;
      int currentHeight = 600;
      const auto found = m_windowRuleDraft->find(key);
      if (found != m_windowRuleDraft->end() && found->is_array() && found->size() >= 2
          && (*found)[0].is_number() && (*found)[1].is_number()) {
        currentWidth = (*found)[0].get<int>();
        currentHeight = (*found)[1].get<int>();
      }
      if (component == 0) {
        currentWidth = next;
      } else {
        currentHeight = next;
      }
      nlohmann::json array = nlohmann::json::array();
      if (kind == schema::Kind::FloatArray) {
        array.push_back(static_cast<double>(currentWidth));
        array.push_back(static_cast<double>(currentHeight));
      } else {
        array.push_back(currentWidth);
        array.push_back(currentHeight);
      }
      (*m_windowRuleDraft)[key] = std::move(array);
      m_windowRuleError.clear();
      requestRebuild();
    };
    controlRow->addChild(ui::stepper({
        .minValue = 1,
        .maxValue = 100000,
        .step = 1,
        .value = width,
        .scale = scale,
        .valueSuffix = std::string(" px"),
        .width = 160.0F * scale,
        .onValueCommitted = [commitSize](int next) { commitSize(0, next); },
    }));
    controlRow->addChild(ui::stepper({
        .minValue = 1,
        .maxValue = 100000,
        .step = 1,
        .value = height,
        .scale = scale,
        .valueSuffix = std::string(" px"),
        .width = 160.0F * scale,
        .onValueCommitted = [commitSize](int next) { commitSize(1, next); },
    }));
  } else {
    schema_form::Context context{
        .option = field.option,
        .value = value,
        .hasValue = value != nullptr,
        .managed = true,
        .enabled = true,
        .scale = scale,
        .unit = field.meta.unit,
        .defaultLabel = field.group == "Match" ? "Any" : "Inherit",
        .stage =
            [this, key](const nlohmann::json& next) {
              if (!m_windowRuleDraft.has_value()) {
                return;
              }
              jsonSetField(*m_windowRuleDraft, key, next);
              m_windowRuleError.clear();
              requestRebuild();
            },
        .clear =
            [this, key]() {
              if (!m_windowRuleDraft.has_value()) {
                return;
              }
              jsonEraseField(*m_windowRuleDraft, key);
              m_windowRuleError.clear();
              requestRebuild();
            },
    };
    auto control = schema_form::buildControl(context);
    control->setFlexGrow(1.0F);
    controlRow->addChild(std::move(control));
  }
  block->addChild(std::move(controlRow));
  parent.addChild(std::move(block));
}


void SettingsWindow::addWindowRulePositionField(
    Flex& parent, const window_rules::RuleField& field, nlohmann::json& draft, float scale
) {
  const std::string baseKey = field.key.substr(0, field.key.rfind('.'));
  const nlohmann::json* position = jsonField(draft, baseKey);
  const nlohmann::json* x = position != nullptr ? jsonField(*position, "x") : nullptr;
  const nlohmann::json* y = position != nullptr ? jsonField(*position, "y") : nullptr;
  const bool complete = x != nullptr && x->is_number_integer() && y != nullptr && y->is_number_integer();
  auto block = ui::column({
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
      "Position", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  titleRow->addChild(makeBadge(
      complete ? "Set" : "Inherit",
      complete ? colorSpecFromRole(ColorRole::Primary, 0.16F)
               : colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
      complete ? colorSpecFromRole(ColorRole::Primary) : colorSpecFromRole(ColorRole::OnSurfaceVariant),
      scale
  ));
  titleRow->addChild(ui::spacer());
  titleRow->addChild(ui::button({
      .text = "Clear",
      .fontSize = Style::fontSizeMini * scale,
      .enabled = position != nullptr,
      .variant = ButtonVariant::Ghost,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick =
          [this, baseKey]() {
            if (!m_windowRuleDraft.has_value()) {
              return;
            }
            jsonEraseField(*m_windowRuleDraft, baseKey);
            m_windowRuleError.clear();
            requestRebuild();
          },
  }));
  block->addChild(std::move(titleRow));
  if (m_showAdvanced) {
    block->addChild(makeLabel(
        field.path.substr(0, field.path.rfind('.')) + "  ·  usable-area coordinates",
        Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }
  block->addChild(makeLabel(
      "X and Y are committed together. The anchor is set separately.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  const auto commitPosition = [this, baseKey](bool xAxis, int next) {
    if (!m_windowRuleDraft.has_value()) {
      return;
    }
    int currentX = 0;
    int currentY = 0;
    if (const nlohmann::json* current = jsonField(*m_windowRuleDraft, baseKey);
        current != nullptr && current->is_object()) {
      if (const nlohmann::json* existing = jsonField(*current, "x");
          existing != nullptr && existing->is_number_integer()) {
        currentX = existing->get<int>();
      }
      if (const nlohmann::json* existing = jsonField(*current, "y");
          existing != nullptr && existing->is_number_integer()) {
        currentY = existing->get<int>();
      }
    }
    if (xAxis) {
      currentX = next;
    } else {
      currentY = next;
    }
    nlohmann::json& target = (*m_windowRuleDraft)[baseKey];
    if (!target.is_object()) {
      target = nlohmann::json::object();
    }
    target["x"] = currentX;
    target["y"] = currentY;
    if (!target.contains("anchor")) {
      target["anchor"] = "top_left";
    }
    m_windowRuleError.clear();
    requestRebuild();
  };
  auto row = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  row->addChild(ui::stepper({
      .minValue = -100000,
      .maxValue = 100000,
      .step = 1,
      .value = complete ? x->get<int>() : 0,
      .scale = scale,
      .valueSuffix = std::string(" px"),
      .width = 160.0F * scale,
      .onValueCommitted = [commitPosition](int next) { commitPosition(true, next); },
  }));
  row->addChild(ui::stepper({
      .minValue = -100000,
      .maxValue = 100000,
      .step = 1,
      .value = complete ? y->get<int>() : 0,
      .scale = scale,
      .valueSuffix = std::string(" px"),
      .width = 160.0F * scale,
      .onValueCommitted = [commitPosition](int next) { commitPosition(false, next); },
  }));
  block->addChild(std::move(row));
  parent.addChild(std::move(block));
}


std::unique_ptr<Node> SettingsWindow::buildWindowRuleEditor(float scale) {
  auto editor = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  if (!m_windowRuleDraft.has_value()) {
    return editor;
  }
  nlohmann::json& draft = *m_windowRuleDraft;
  const bool editing = m_windowRuleEditIndex.has_value();
  auto heading = ui::row({
      .align = FlexAlign::Center,
      .wrap = true,
      .gap = Style::spaceXs * scale,
      .fillWidth = true,
  });
  heading->addChild(makeLabel(
      editing ? "Edit window rule" : "New window rule", Style::fontSizeTitle * scale,
      colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  heading->addChild(makeBadge(
      editing ? "Editing" : "New", colorSpecFromRole(ColorRole::Primary, 0.16F),
      colorSpecFromRole(ColorRole::Primary), scale
  ));
  editor->addChild(std::move(heading));
  editor->addChild(makeLabel(
      "Rule properties are staged until Apply. Empty properties inherit Umbriel's normal behavior.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  auto preview = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceXs * scale,
      .padding = Style::spaceSm * scale,
      .fill = colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.25F),
      .radius = Style::scaledRadiusMd(scale),
      .border = colorSpecFromRole(ColorRole::OutlineVariant, 0.25F),
      .borderWidth = Style::borderWidth,
  });
  preview->addChild(makeLabel(
      "Preview", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant), FontWeight::Bold
  ));
  preview->addChild(makeLabel(
      window_rules::ruleTitle(draft), Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface),
      FontWeight::Bold
  ));
  addRuleChips(*preview, draft, scale);
  editor->addChild(std::move(preview));

  const std::vector<window_rules::RuleField> fields = window_rules::fieldCatalog(m_schema);
  const window_rules::GeometryKeys geometry = window_rules::geometryKeys(m_schema);
  if (fields.empty()) {
    editor->addChild(makeLabel(
        m_schemaError.empty() ? "The installed schema does not expose window_rule fields."
                              : m_schemaError,
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Error)
    ));
  }
  const auto renderField = [&](const window_rules::RuleField& field) {
    if (!geometry.positionTable.empty() && field.key == geometry.positionTable + ".x") {
      addWindowRulePositionField(*editor, field, draft, scale);
    } else {
      addWindowRuleField(*editor, field, geometry, draft, scale);
    }
  };
  const bool searching = !m_searchQuery.empty();
  const bool fullFields = m_showAdvanced || m_windowRuleFieldsExpanded || searching;
  if (!fullFields) {
    using Group = std::pair<std::string, std::vector<std::string>>;
    std::vector<Group> quickGroups;
    quickGroups.push_back({"Match", {
        "match.app_id", "match.title", "match.output", "match.workspace", "match.content_type",
        "match.is_dialog", "match.is_floating", "match.is_fullscreen", "match.is_focused",
    }});
    std::vector<std::string> opening{
        "default_floating", "default_workspace", "default_output", "default_fullscreen",
        "default_maximize", "default_scratchpad", "default_focused",
        "default_floating_size_px.width", "default_floating_size_px.height",
        "default_floating_size.width", "default_floating_size.height", "default_size",
    };
    if (!geometry.positionTable.empty()) {
      opening.push_back(geometry.positionTable + ".x");
    }
    quickGroups.push_back({"Opening", std::move(opening)});
    quickGroups.push_back({"Appearance", {
        "opacity", "blur", "dim_behind", "border_width", "corner_radius", "shadow",
    }});
    quickGroups.push_back({"Behavior", {
        "block_capture", "focus_on_activate", "allow_shortcuts_inhibit", "windowed_fullscreen",
        "vrr", "tearing", "hdr",
    }});
    for (const auto& [title, allowed] : quickGroups) {
      bool groupAdded = false;
      for (const window_rules::RuleField& field : fields) {
        if (std::ranges::find(allowed, field.key) == allowed.end()) {
          continue;
        }
        if (!geometry.positionTable.empty() && field.key == geometry.positionTable + ".y") {
          continue;
        }
        if (!groupAdded) {
          editor->addChild(ui::separator({}));
          editor->addChild(makeLabel(
              title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::Primary), FontWeight::Bold
          ));
          groupAdded = true;
        }
        renderField(field);
      }
    }
    if (!window_rules::hasSelectors(draft)) {
      editor->addChild(makeLabel(
          "This rule has no match selectors and would affect every window.",
          Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Secondary)
      ));
    }
  } else {
    static constexpr std::array<std::string_view, 5> kGroups{
        "Match", "Opening", "Live appearance", "Live behavior", "Other"};
    for (const std::string_view group : kGroups) {
      const bool hasGroup = std::ranges::any_of(fields, [group, &geometry](const window_rules::RuleField& field) {
        const bool positionLeaf = !geometry.positionTable.empty()
            && field.key == geometry.positionTable + ".y";
        return field.group == group && !positionLeaf;
      });
      if (!hasGroup) {
        continue;
      }
      editor->addChild(ui::separator({}));
      editor->addChild(makeLabel(
          group == "Opening" ? "Opening properties" : group, Style::fontSizeBody * scale,
          colorSpecFromRole(ColorRole::Primary), FontWeight::Bold
      ));
      for (const window_rules::RuleField& field : fields) {
        if (field.group != group) {
          continue;
        }
        if (!geometry.positionTable.empty() && field.key == geometry.positionTable + ".y") {
          continue;
        }
        renderField(field);
      }
      if (group == "Match" && !window_rules::hasSelectors(draft)) {
        editor->addChild(makeLabel(
            "This rule has no match selectors and would affect every window.",
            Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Secondary)
        ));
      }
    }
  }

  if (!m_showAdvanced && !searching) {
    auto fieldsRow = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    fieldsRow->addChild(ui::button({
        .text = m_windowRuleFieldsExpanded ? "Fewer fields" : "More fields",
        .glyph = m_windowRuleFieldsExpanded ? "chevron-up" : "chevron-down",
        .fontSize = Style::fontSizeCaption * scale,
        .glyphSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Ghost,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this]() {
              m_windowRuleFieldsExpanded = !m_windowRuleFieldsExpanded;
              requestRebuild();
            },
    }));
    fieldsRow->addChild(makeLabel(
        m_windowRuleFieldsExpanded ? "Showing all window-rule fields"
                                   : "Colors, effects, title bar, and other advanced fields",
        Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    editor->addChild(std::move(fieldsRow));
  }

  if (!m_windowRuleError.empty()) {
    editor->addChild(makeLabel(
        m_windowRuleError, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Error)
    ));
  }

  auto actions = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  actions->addChild(ui::spacer());
  actions->addChild(ui::button({
      .text = "Cancel",
      .fontSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Ghost,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick =
          [this]() {
            m_windowRuleDraft.reset();
            m_windowRuleEditIndex.reset();
            m_windowRuleEditFingerprint.clear();
            m_windowRuleError.clear();
            m_windowRuleFieldsExpanded = false;
            requestRebuild();
          },
  }));
  actions->addChild(ui::button({
      .text = "Save Rule",
      .fontSize = Style::fontSizeCaption * scale,
      .enabled = m_store.loaded() && !fields.empty(),
      .variant = ButtonVariant::Primary,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceMd * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick =
          [this]() {
            if (!m_windowRuleDraft.has_value()) {
              return;
            }
            nlohmann::json cleaned = *m_windowRuleDraft;
            window_rules::pruneEmpty(cleaned);
            if (const std::optional<std::string> error =
                    window_rules::validateRule(cleaned, m_schema);
                error.has_value()) {
              m_windowRuleError = *error;
              requestRebuild();
              return;
            }
            std::vector<nlohmann::json> updated = m_windowRules.managed;
            bool replaced = false;
            if (m_windowRuleEditIndex.has_value()) {
              if (*m_windowRuleEditIndex >= updated.size()
                  || window_rules::fingerprint(updated[*m_windowRuleEditIndex])
                      != m_windowRuleEditFingerprint) {
                m_windowRuleError =
                    "The managed rule list changed. Cancel the editor and reopen the rule.";
                requestRebuild();
                return;
              }
              updated[*m_windowRuleEditIndex] = cleaned;
              replaced = true;
            }
            if (!replaced) {
              updated.push_back(cleaned);
            }
            window_rules::setManagedRules(m_store, updated);
            m_windowRules.managed = std::move(updated);
            m_windowRuleDraft.reset();
            m_windowRuleEditIndex.reset();
            m_windowRuleEditFingerprint.clear();
            m_windowRuleError.clear();
            m_windowRuleFieldsExpanded = false;
            m_windowRuleCaptureNotice.clear();
            m_applyNotice.clear();
            m_applyNoticeError = false;
            requestRebuild();
          },
  }));
  editor->addChild(std::move(actions));
  return editor;
}


std::unique_ptr<Node> SettingsWindow::buildWindowRulePicker(float scale) {
  auto picker = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  picker->addChild(makeLabel(
      "Detect from open windows", Style::fontSizeTitle * scale, colorSpecFromRole(ColorRole::OnSurface),
      FontWeight::Bold
  ));
  picker->addChild(makeLabel(
      "This is a snapshot from `umbriel windows --json`; Umbriel has no compositor-side picker. The settings "
      "window itself is hidden from the list.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  auto captureRow = ui::row({
      .align = FlexAlign::Center,
      .wrap = true,
      .gap = Style::spaceMd * scale,
      .fillWidth = true,
  });
  const auto addCapture = [this, &captureRow, scale](
                              std::string_view label, bool window_rules::CaptureOptions::*member
                          ) {
    auto chunk = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceXs * scale,
    });
    chunk->addChild(ui::checkbox({
        .checked = m_windowRuleCapture.*member,
        .scale = scale,
        .onChange = [this, member](bool checked) { m_windowRuleCapture.*member = checked; },
    }));
    chunk->addChild(makeLabel(
        label, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    captureRow->addChild(std::move(chunk));
  };
  addCapture("Application ID", &window_rules::CaptureOptions::appId);
  addCapture("Size", &window_rules::CaptureOptions::size);
  addCapture("Position", &window_rules::CaptureOptions::position);
  addCapture("Title", &window_rules::CaptureOptions::title);
  addCapture("Output", &window_rules::CaptureOptions::output);
  picker->addChild(std::move(captureRow));

  auto moreCaptureRow = ui::row({
      .align = FlexAlign::Center,
      .wrap = true,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  moreCaptureRow->addChild(ui::button({
      .text = m_windowRuleCaptureAdvanced ? "Fewer capture options" : "More capture options",
      .glyph = m_windowRuleCaptureAdvanced ? "chevron-up" : "chevron-down",
      .fontSize = Style::fontSizeCaption * scale,
      .glyphSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Ghost,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick =
          [this]() {
            m_windowRuleCaptureAdvanced = !m_windowRuleCaptureAdvanced;
            requestRebuild();
          },
  }));
  moreCaptureRow->addChild(makeLabel(
      "XDG tag, content type, dialog, and force floating",
      Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  picker->addChild(std::move(moreCaptureRow));

  if (m_windowRuleCaptureAdvanced) {
    auto advancedCaptureRow = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceMd * scale,
        .fillWidth = true,
    });
    const auto addAdvancedCapture = [this, &advancedCaptureRow, scale](
                                        std::string_view label, bool window_rules::CaptureOptions::*member
                                    ) {
      auto chunk = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceXs * scale,
      });
      chunk->addChild(ui::checkbox({
          .checked = m_windowRuleCapture.*member,
          .scale = scale,
          .onChange = [this, member](bool checked) { m_windowRuleCapture.*member = checked; },
      }));
      chunk->addChild(makeLabel(
          label, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      advancedCaptureRow->addChild(std::move(chunk));
    };
    addAdvancedCapture("XDG tag", &window_rules::CaptureOptions::tag);
    addAdvancedCapture("Content type", &window_rules::CaptureOptions::contentType);
    addAdvancedCapture("Dialog", &window_rules::CaptureOptions::dialog);
    addAdvancedCapture("Force floating", &window_rules::CaptureOptions::forceFloating);
    picker->addChild(std::move(advancedCaptureRow));
  }

  picker->addChild(makeLabel(
      "Defaults capture the exact application ID and, for floating windows that are not fullscreen or "
      "maximized, the pixel size. Size and position are skipped for tiled, fullscreen, or maximized windows. "
      "Position is relative to the output's usable area.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  auto pickerActions = ui::row({
      .align = FlexAlign::Center,
      .wrap = true,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  pickerActions->addChild(ui::button({
      .text = "Use focused window",
      .fontSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Outline,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick =
          [this]() {
            std::string error;
            const umbriel::FocusedWindowInfo focused = umbriel::focusedWindow(&error);
            if (!focused.found) {
              m_windowRuleCaptureNotice = error.empty()
                  ? "No focused window was reported by Umbriel."
                  : "Could not use the focused window: " + error;
              requestRebuild();
              return;
            }
            window_rules::WindowInfo info;
            info.id = focused.id;
            info.appId = focused.appId;
            info.title = focused.title;
            const window_rules::GeometryKeys keys = window_rules::geometryKeys(m_schema);
            nlohmann::json rule = window_rules::detectRule(info, std::nullopt, m_schema, m_windowRuleCapture);
            if (!window_rules::hasSelectors(rule)) {
              m_windowRuleCaptureNotice =
                  "No selector was captured from the focused window. Enable Application ID or Title.";
              requestRebuild();
              return;
            }
            std::string notice = "Captured focused window "
                + (focused.appId.empty() ? focused.title : focused.appId) + ".";
            if (m_windowRuleCapture.size && !keys.hasSize()) {
              notice += " The installed schema exposes no floating-size key.";
            }
            m_windowRuleDraft = std::move(rule);
            m_windowRuleEditIndex.reset();
            m_windowRuleEditFingerprint.clear();
            m_windowRuleError.clear();
            m_windowRuleFieldsExpanded = false;
            m_windowRuleCaptureAdvanced = false;
            m_windowRulePickerOpen = false;
            m_windowRuleCaptureNotice = std::move(notice);
            requestRebuild();
          },
  }));
  pickerActions->addChild(ui::button({
      .text = "Refresh",
      .fontSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Outline,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick =
          [this]() {
            refreshWindowRuleWindows();
            requestRebuild();
          },
  }));
  pickerActions->addChild(ui::spacer());
  pickerActions->addChild(ui::checkbox({
      .checked = m_windowRuleShowHidden,
      .scale = scale,
      .onChange =
          [this](bool checked) {
            m_windowRuleShowHidden = checked;
            requestRebuild();
          },
  }));
  pickerActions->addChild(makeLabel(
      "Show hidden", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  pickerActions->addChild(ui::button({
      .text = "Cancel",
      .fontSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Ghost,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick =
          [this]() {
            m_windowRulePickerOpen = false;
            m_windowRuleCaptureAdvanced = false;
            m_windowRuleCaptureNotice.clear();
            requestRebuild();
          },
  }));
  picker->addChild(std::move(pickerActions));

  if (!m_windowRuleWindowsError.empty()) {
    picker->addChild(makeLabel(
        m_windowRuleWindowsError, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Error)
    ));
  }
  if (!m_windowRuleCaptureNotice.empty()) {
    picker->addChild(makeLabel(
        m_windowRuleCaptureNotice, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Primary)
    ));
  }

  const std::string query = m_searchQuery;
  const int settingsPid = static_cast<int>(::getpid());
  std::size_t visible = 0;
  for (const window_rules::WindowInfo& window : m_windowRuleWindows) {
    if (window.appId == "dev.noctalia.UmbrielSettings" || window.pid == settingsPid) {
      continue;
    }
    if (!m_windowRuleShowHidden && !window.visible) {
      continue;
    }
    const std::string title = window.title.empty()
        ? (window.appId.empty() ? std::string("Untitled window") : window.appId)
        : window.title;
    if (!query.empty() && !StringUtils::containsInsensitive(title, query)
        && !StringUtils::containsInsensitive(window.appId, query)
        && !StringUtils::containsInsensitive(window.output, query)) {
      continue;
    }
    ++visible;
    const bool geometryEligible = window.floating && !window.fullscreen && !window.maximized
        && !window.maximizedToEdges && window.w > 0 && window.h > 0;
    auto row = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .paddingV = Style::spaceXs * scale,
        .fillWidth = true,
    });
    row->addChild(ui::glyph({
        .glyph = "window",
        .glyphSize = 20.0F * scale,
        .color = colorSpecFromRole(ColorRole::Primary),
    }));
    auto text = ui::column({
        .align = FlexAlign::Stretch,
        .gap = 1.0F * scale,
        .flexGrow = 1.0F,
    });
    auto titleRow = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceXs * scale,
    });
    titleRow->addChild(makeLabel(
        title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    titleRow->addChild(makeBadge(
        window.floating ? "Float" : "Tile",
        window.floating ? colorSpecFromRole(ColorRole::Primary, 0.16F)
                        : colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
        window.floating ? colorSpecFromRole(ColorRole::Primary)
                        : colorSpecFromRole(ColorRole::OnSurfaceVariant),
        scale
    ));
    if (window.focused) {
      titleRow->addChild(makeBadge(
          "Focused", colorSpecFromRole(ColorRole::Secondary, 0.16F),
          colorSpecFromRole(ColorRole::Secondary), scale
      ));
    }
    if (window.xwayland) {
      titleRow->addChild(makeBadge(
          "Xwayland", colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
          colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
      ));
    }
    if (!geometryEligible) {
      titleRow->addChild(makeBadge(
          "No geometry", colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
          colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
      ));
    }
    text->addChild(std::move(titleRow));
    std::string detail = window.appId.empty() ? "No app id" : window.appId;
    if (!window.output.empty()) {
      detail += "  ·  " + window.output;
    }
    detail += "  ·  " + std::to_string(window.w) + "×" + std::to_string(window.h);
    if (!window.workspace.empty()) {
      detail += "  ·  " + window.workspace;
    }
    text->addChild(makeLabel(
        detail, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    row->addChild(std::move(text));
    row->addChild(ui::button({
        .text = "Use",
        .fontSize = Style::fontSizeMini * scale,
        .variant = ButtonVariant::Primary,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this, window]() {
              const auto area = m_windowRuleUsableAreas.find(window.output);
              std::optional<window_rules::UsableArea> usable;
              if (area != m_windowRuleUsableAreas.end()) {
                usable = area->second;
              }
              const window_rules::GeometryKeys keys = window_rules::geometryKeys(m_schema);
              nlohmann::json rule = window_rules::detectRule(window, usable, m_schema, m_windowRuleCapture);
              if (!window_rules::hasSelectors(rule)) {
                m_windowRuleCaptureNotice =
                    "No selector was captured. Enable Application ID or Title, or enter the rule manually.";
                requestRebuild();
                return;
              }
              const bool geometryEligible = window.floating && !window.fullscreen && !window.maximized
                  && !window.maximizedToEdges && window.w > 0 && window.h > 0;
              std::string notice = "Captured "
                  + (window.appId.empty() ? window.title : window.appId) + ".";
              if ((m_windowRuleCapture.size || m_windowRuleCapture.position) && !geometryEligible) {
                notice += " Geometry was skipped because the window is tiled, fullscreen, or maximized.";
              } else {
                if (m_windowRuleCapture.size && !keys.hasSize()) {
                  notice += " The installed schema exposes no floating-size key.";
                }
                if (m_windowRuleCapture.position
                    && (!keys.hasPosition() || !usable.has_value())) {
                  notice += " Position was skipped because no usable-area geometry was available.";
                }
              }
              m_windowRuleDraft = std::move(rule);
              m_windowRuleEditIndex.reset();
              m_windowRuleEditFingerprint.clear();
              m_windowRuleError.clear();
              m_windowRuleFieldsExpanded = false;
              m_windowRuleCaptureAdvanced = false;
              m_windowRulePickerOpen = false;
              m_windowRuleCaptureNotice = std::move(notice);
              requestRebuild();
            },
    }));
    picker->addChild(std::move(row));
    picker->addChild(ui::separator({}));
  }
  if (visible == 0) {
    picker->addChild(makeLabel(
        query.empty() ? (m_windowRuleWindows.empty()
                             ? "No windows were reported by Umbriel."
                             : "No windows are available with the current filter.")
                      : "No windows match \"" + query + "\".",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }
  return picker;
}


std::unique_ptr<Node> SettingsWindow::buildWindowRulesPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "window", "Window Rules",
      "Match windows by app, title, or state and control where they open and how they behave. Rules saved "
      "here are editable; rules from base config files are shown read-only.",
      scale
  ));

  const bool hasWindowRuleSchema = std::ranges::any_of(
      m_schema.options, [](const schema::Option& option) {
        return option.path == "window_rule" || option.path.starts_with("window_rule[].");
      }
  );
  const window_rules::Classification classification =
      window_rules::classifyEffective(m_windowRules);
  const std::string query = m_searchQuery;
  Flex* pillRow = query.empty() ? addPillRow(header, scale) : nullptr;
  auto& expanded = expandedSections(Page::WindowRules, "managed");

  {
    std::string errorText;
    if (!m_windowRulesError.empty()) {
      errorText += m_windowRulesError;
    }
    if (!m_schemaError.empty()) {
      if (!errorText.empty()) {
        errorText += "\n";
      }
      errorText += m_schemaError;
    }
    if (!hasWindowRuleSchema && m_schemaError.empty()) {
      if (!errorText.empty()) {
        errorText += "\n";
      }
      errorText += "The installed Umbriel schema does not expose window_rule fields. Upgrade Umbriel to edit window rules.";
    }
    if (!errorText.empty()) {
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
          "Window rules unavailable", Style::fontSizeBody * scale,
          colorSpecFromRole(ColorRole::OnErrorContainer), FontWeight::Bold
      ));
      notice->addChild(makeLabel(
          errorText, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnErrorContainer)
      ));
      page->addChild(std::move(notice));
    }
    if (!m_windowRuleCaptureNotice.empty()) {
      auto notice = ui::column({
          .align = FlexAlign::Stretch,
          .gap = Style::spaceXs * scale,
          .padding = Style::spaceMd * scale,
          .fill = colorSpecFromRole(ColorRole::PrimaryContainer, 0.45F),
          .radius = Style::scaledRadiusMd(scale),
          .border = colorSpecFromRole(ColorRole::Primary, 0.35F),
          .borderWidth = Style::borderWidth,
      });
      notice->addChild(makeLabel(
          m_windowRuleCaptureNotice, Style::fontSizeCaption * scale,
          colorSpecFromRole(ColorRole::OnPrimaryContainer)
      ));
      page->addChild(std::move(notice));
    }
  }

  if (m_showAdvanced && query.empty() && !m_showOverriddenOnly) {
    auto advancedBar = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    advancedBar->addChild(makeLabel(
        "Showing all advanced window-rule settings", Style::fontSizeCaption * scale,
        colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    advancedBar->addChild(ui::spacer());
    advancedBar->addChild(ui::button({
        .text = "Simple controls",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this]() {
              m_showAdvanced = false;
              m_contentScrollState.offset = 0.0F;
              requestRebuild();
            },
    }));
    page->addChild(std::move(advancedBar));
  }

  if (m_windowRuleDraft.has_value()) {
    const std::string editorTitle = m_windowRuleEditIndex.has_value() ? "Edit window rule" : "New window rule";
    Node* editorCardNode = nullptr;
    Flex* editorCard = addSection(*page, editorTitle, scale, &editorCardNode);
    addJumpPill(pillRow, editorTitle, editorCardNode, scale);
    editorCard->addChild(buildWindowRuleEditor(scale));
  } else if (m_windowRulePickerOpen) {
    Node* pickerCardNode = nullptr;
    Flex* pickerCard = addSection(*page, "Detect window", scale, &pickerCardNode);
    addJumpPill(pillRow, "Detect window", pickerCardNode, scale);
    pickerCard->addChild(buildWindowRulePicker(scale));
  } else {
    std::vector<std::optional<std::size_t>> managedEffectiveIndices(m_windowRules.managed.size());
    std::vector<bool> usedEffective(m_windowRules.effective.size(), false);
    for (std::size_t index = 0; index < m_windowRules.managed.size(); ++index) {
      const std::string key = window_rules::fingerprint(m_windowRules.managed[index]);
      for (std::size_t effective = 0; effective < m_windowRules.effective.size(); ++effective) {
        if (usedEffective[effective] || classification.origins[effective] != window_rules::Origin::Managed) {
          continue;
        }
        if (window_rules::fingerprint(m_windowRules.effective[effective]) == key) {
          managedEffectiveIndices[index] = effective;
          usedEffective[effective] = true;
          break;
        }
      }
    }
    const auto inheritedFollows = [&](std::size_t index) {
      if (index >= managedEffectiveIndices.size() || !managedEffectiveIndices[index].has_value()) {
        return false;
      }
      const std::size_t start = *managedEffectiveIndices[index];
      for (std::size_t effective = start + 1; effective < classification.origins.size(); ++effective) {
        if (classification.origins[effective] == window_rules::Origin::Inherited) {
          return true;
        }
      }
      return false;
    };
    const auto managedPrecedes = [&](std::size_t effectiveIndex) {
      for (std::size_t effective = 0; effective < effectiveIndex; ++effective) {
        if (classification.origins[effective] == window_rules::Origin::Managed) {
          return true;
        }
      }
      return false;
    };
    const auto ruleMatchesSearch = [&query](const nlohmann::json& rule) {
      if (query.empty()) {
        return true;
      }
      return StringUtils::containsInsensitive(window_rules::ruleSummary(rule), query)
          || StringUtils::containsInsensitive(window_rules::ruleTitle(rule), query)
          || StringUtils::containsInsensitive(rule.dump(), query);
    };

    Flex* managedCard = addPageSection(*page, pillRow, "Managed rules", "managed", expanded, scale, query.empty());
    managedCard->addChild(makeLabel(
        "Ordered top to bottom. Later managed rules win among managed rules; inherited rules can still win.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    std::size_t visibleManaged = 0;
    for (std::size_t index = 0; index < m_windowRules.managed.size(); ++index) {
      const nlohmann::json& rule = m_windowRules.managed[index];
      if (!ruleMatchesSearch(rule)) {
        continue;
      }
      ++visibleManaged;
      const std::string config = configKey("managed", index, rule);
      const bool configExpanded = m_windowRuleExpandedConfigs.contains(config);
      auto card = ui::column({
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
          window_rules::ruleTitle(rule), Style::fontSizeBody * scale,
          colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      if (inheritedFollows(index)) {
        titleRow->addChild(makeBadge(
            "Later", colorSpecFromRole(ColorRole::ErrorContainer, 0.3F),
            colorSpecFromRole(ColorRole::Error), scale
        ));
      }
      titleRow->addChild(ui::spacer());
      addRuleConfigToggle(*titleRow, configExpanded, scale, [this, config]() {
        if (m_windowRuleExpandedConfigs.contains(config)) {
          m_windowRuleExpandedConfigs.erase(config);
        } else {
          m_windowRuleExpandedConfigs.insert(config);
        }
        requestRebuild();
      });
      titleRow->addChild(ui::button({
          .text = "Edit",
          .glyph = "pencil",
          .fontSize = Style::fontSizeMini * scale,
          .glyphSize = Style::fontSizeMini * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick =
              [this, rule, index]() {
                m_windowRuleDraft = rule;
                m_windowRuleEditIndex = index;
                m_windowRuleEditFingerprint = window_rules::fingerprint(rule);
                m_windowRuleError.clear();
                m_windowRuleFieldsExpanded = false;
                requestRebuild();
              },
      }));
      addRuleIconButton(*titleRow, "copy", "Duplicate rule", true, scale, [this, rule, index]() {
        std::vector<nlohmann::json> updated = m_windowRules.managed;
        if (index > updated.size()) {
          return;
        }
        updated.insert(updated.begin() + static_cast<std::ptrdiff_t>(index + 1), rule);
        window_rules::setManagedRules(m_store, updated);
        m_windowRules.managed = std::move(updated);
        m_applyNotice.clear();
        m_applyNoticeError = false;
        requestRebuild();
      });
      addRuleIconButton(*titleRow, "trash", "Delete rule", true, scale, [this, index]() {
        if (index >= m_windowRules.managed.size()) {
          return;
        }
        std::vector<nlohmann::json> updated = m_windowRules.managed;
        updated.erase(updated.begin() + static_cast<std::ptrdiff_t>(index));
        window_rules::setManagedRules(m_store, updated);
        m_windowRules.managed = std::move(updated);
        m_applyNotice.clear();
        m_applyNoticeError = false;
        requestRebuild();
      });
      addRuleIconButton(
          *titleRow, "arrow-up", "Move up", index > 0, scale,
          [this, index]() {
            if (index == 0 || index >= m_windowRules.managed.size()) {
              return;
            }
            std::vector<nlohmann::json> updated = m_windowRules.managed;
            std::swap(updated[index], updated[index - 1]);
            window_rules::setManagedRules(m_store, updated);
            m_windowRules.managed = std::move(updated);
            m_applyNotice.clear();
            m_applyNoticeError = false;
            requestRebuild();
          }
      );
      addRuleIconButton(
          *titleRow, "arrow-down", "Move down", index + 1 < m_windowRules.managed.size(), scale,
          [this, index]() {
            if (index + 1 >= m_windowRules.managed.size()) {
              return;
            }
            std::vector<nlohmann::json> updated = m_windowRules.managed;
            std::swap(updated[index], updated[index + 1]);
            window_rules::setManagedRules(m_store, updated);
            m_windowRules.managed = std::move(updated);
            m_applyNotice.clear();
            m_applyNoticeError = false;
            requestRebuild();
          }
      );
      card->addChild(std::move(titleRow));
      addRuleChips(*card, rule, scale);
      if (configExpanded) {
        card->addChild(makeLabel(
            rule.dump(), Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
        ));
      }
      managedCard->addChild(std::move(card));
      managedCard->addChild(ui::separator({}));
    }
    if (visibleManaged == 0) {
      managedCard->addChild(makeLabel(
          query.empty() ? "No managed window rules." : "No managed window rules match \"" + query + "\".",
          Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    auto managedActions = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    managedActions->addChild(ui::button({
        .text = "Detect from open window",
        .glyph = "window",
        .fontSize = Style::fontSizeCaption * scale,
        .glyphSize = Style::fontSizeCaption * scale,
        .enabled = hasWindowRuleSchema && m_store.loaded(),
        .variant = ButtonVariant::Primary,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this]() {
              m_windowRulePickerOpen = true;
              m_windowRuleCaptureAdvanced = false;
              m_windowRuleCaptureNotice.clear();
              refreshWindowRuleWindows();
              requestRebuild();
            },
    }));
    managedActions->addChild(ui::button({
        .text = "Add rule manually",
        .fontSize = Style::fontSizeCaption * scale,
        .enabled = hasWindowRuleSchema && m_store.loaded(),
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this]() {
              m_windowRuleDraft = nlohmann::json::object();
              m_windowRuleEditIndex.reset();
              m_windowRuleEditFingerprint.clear();
              m_windowRuleError.clear();
              m_windowRuleFieldsExpanded = false;
              m_windowRuleCaptureNotice.clear();
              requestRebuild();
            },
    }));
    managedActions->addChild(ui::spacer());
    if (visibleManaged > 0) {
      managedActions->addChild(makeLabel(
          std::to_string(visibleManaged) + (visibleManaged == 1 ? " rule" : " rules"),
          Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    managedCard->addChild(std::move(managedActions));

    Flex* inheritedCard = addPageSection(*page, pillRow, "Inherited rules", "inherited", expanded, scale, query.empty());
    inheritedCard->addChild(makeLabel(
        "These rules are defined in config.toml or another include. They are shown read-only and stay in "
        "the file that owns them.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    std::size_t visibleInherited = 0;
    for (std::size_t index = 0; index < m_windowRules.effective.size(); ++index) {
      if (classification.origins[index] != window_rules::Origin::Inherited) {
        continue;
      }
      const nlohmann::json& rule = m_windowRules.effective[index];
      if (!ruleMatchesSearch(rule)) {
        continue;
      }
      ++visibleInherited;
      const std::string config = configKey("inherited", index, rule);
      const bool configExpanded = m_windowRuleExpandedConfigs.contains(config);
      auto card = ui::column({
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
          window_rules::ruleTitle(rule), Style::fontSizeBody * scale,
          colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      titleRow->addChild(makeBadge(
          "Inherited", colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.65F),
          colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
      ));
      if (managedPrecedes(index)) {
        titleRow->addChild(makeBadge(
            "Later", colorSpecFromRole(ColorRole::ErrorContainer, 0.3F),
            colorSpecFromRole(ColorRole::Error), scale
        ));
      }
      titleRow->addChild(ui::spacer());
      addRuleConfigToggle(*titleRow, configExpanded, scale, [this, config]() {
        if (m_windowRuleExpandedConfigs.contains(config)) {
          m_windowRuleExpandedConfigs.erase(config);
        } else {
          m_windowRuleExpandedConfigs.insert(config);
        }
        requestRebuild();
      });
      titleRow->addChild(ui::button({
          .text = "Copy to managed",
          .glyph = "copy",
          .fontSize = Style::fontSizeMini * scale,
          .glyphSize = Style::fontSizeMini * scale,
          .variant = ButtonVariant::Outline,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick =
              [this, rule]() {
                std::vector<nlohmann::json> updated = m_windowRules.managed;
                updated.push_back(rule);
                window_rules::setManagedRules(m_store, updated);
                m_windowRules.managed = std::move(updated);
                m_windowRuleCaptureNotice =
                    "Copied the inherited rule to managed rules. Review it, then press Apply.";
                m_applyNotice.clear();
                m_applyNoticeError = false;
                requestRebuild();
              },
      }));
      card->addChild(std::move(titleRow));
      addRuleChips(*card, rule, scale);
      if (configExpanded) {
        card->addChild(makeLabel(
            rule.dump(), Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
        ));
      }
      inheritedCard->addChild(std::move(card));
      inheritedCard->addChild(ui::separator({}));
    }
    if (visibleInherited == 0) {
      inheritedCard->addChild(makeLabel(
          query.empty() ? "No inherited window rules."
                        : "No inherited window rules match \"" + query + "\".",
          Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
  }

  if (!m_showAdvanced && query.empty() && !m_showOverriddenOnly) {
    auto footer = ui::row({
        .align = FlexAlign::Center,
        .justify = FlexJustify::Center,
        .fillWidth = true,
    });
    footer->addChild(ui::button({
        .text = "Show all advanced window-rule settings",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceMd * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this]() {
              m_showAdvanced = true;
              m_contentScrollState.offset = 0.0F;
              requestRebuild();
            },
    }));
    page->addChild(std::move(footer));
  }
  hideEmptyPillRow(pillRow);

  (void)renderer;
  return page;
}

