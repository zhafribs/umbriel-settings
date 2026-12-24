#include "app/window_internal.h"

#include "core/schema/animation_presets.h"

#include <algorithm>

using namespace settings_ui;

namespace {

  std::string_view animationGroupHelp(std::string_view id) {
    static const std::unordered_map<std::string, std::string_view> kHelp{
        {"global",
         "Defaults for every event. Event cards override these when set; a spring curve sets its own length, so "
         "Duration is ignored with springs."},
        {"border", "Fades the focused window border color when focus changes."},
        {"dialogs",
         "Darkens a parent window while a modal dialog is attached. Dim stays active even when animations are off."},
        {"dim_unfocused",
         "Darkens unfocused windows without making them transparent. Dim stays active even when animations are off."},
        {"layers",
         "Animates layer-shell surfaces such as bars, panels, menus, and notifications when they appear or disappear."},
        {"overview",
         "Opening and closing the overview. Filmstrip curve controls workspace preview movement with wheel, "
         "keyboard, or touchpad."},
        {"scratchpad",
         "Shows and hides scratchpads and controls the dim/blur backdrop. Dim and blur stay active when animations "
         "are off."},
        {"windows_in",
         "New windows opening. Style picks built-in motion; Scale is the starting size for Popin; Effect replaces "
         "Style and Scale with a custom preset."},
        {"windows_out",
         "Closing windows. Style picks built-in motion; Scale is the ending size for Popin; Effect replaces Style "
         "and Scale with a custom preset."},
        {"windows_minimize",
         "Floating windows shrinking toward the bottom center when minimized, then reversing on restore. Scale 1.0 "
         "fades without shrinking."},
        {"windows_move",
         "Window position changes during moves, reflow, maximize, and restore. Resize is animated separately."},
        {"windows_opacity",
         "Fades window and title-bar opacity and blur when focus changes and window rules change opacity."},
        {"windows_resize",
         "Window size changes during layout updates. Apps redraw at their own pace; disable to resize instantly."},
        {"windows_drag",
         "Optional spring physics while dragging: the window bends and trails the pointer, then settles. Requires "
         "the animation master switch."},
        {"workspaces",
         "Workspace switching. Slide is built in; Reveal needs a custom animation Effect preset such as "
         "workspace_wipe."},
    };
    const auto found = kHelp.find(std::string(id));
    return found == kHelp.end() ? std::string_view{} : found->second;
  }

} // namespace

std::unique_ptr<Node> SettingsWindow::buildAnimationsPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "sparkles", "Animations",
      "Choose a motion feel, tune common transitions, or open advanced settings for every event.",
      scale
  ));

  const std::string query = m_searchQuery;
  const bool searching = !query.empty();
  Flex* pillRow = nullptr;
  if (!searching) {
    pillRow = addPillRow(header, scale);
  }

  struct Group {
    std::string id;
    std::string title;
    std::vector<const schema::Option*> options;
  };
  static constexpr std::pair<std::string_view, std::string_view> kGroupOrder[] = {
      {"global", "General"},          {"border", "Border"},
      {"dialogs", "Dialogs"},         {"dim_unfocused", "Dim unfocused"},
      {"layers", "Layers"},           {"overview", "Overview"},
      {"scratchpad", "Scratchpad"},   {"windows_in", "Windows in"},
      {"windows_out", "Windows out"}, {"windows_minimize", "Windows minimize"},
      {"windows_move", "Windows move"}, {"windows_opacity", "Windows opacity"},
      {"windows_resize", "Windows resize"}, {"windows_drag", "Windows drag"},
      {"workspaces", "Workspaces"},
  };
  const auto groupFor = [](std::string_view path) -> std::string {
    const std::string_view prefix = "animation.";
    if (!path.starts_with(prefix)) {
      return "global";
    }
    const std::string_view rest = path.substr(prefix.size());
    const std::size_t dot = rest.find('.');
    if (dot == std::string_view::npos) {
      return "global";
    }
    return std::string(rest.substr(0, dot));
  };
  std::vector<Group> groups;
  const auto findGroup = [&](std::string_view id) -> Group* {
    for (Group& group : groups) {
      if (group.id == id) {
        return &group;
      }
    }
    return nullptr;
  };
  for (const auto& [id, title] : kGroupOrder) {
    groups.push_back(Group{.id = std::string(id), .title = std::string(title)});
  }
  for (const schema::Option* option : m_schema.leaves("animation")) {
    if (option == nullptr) {
      continue;
    }
    const std::string id = groupFor(option->path);
    Group* group = findGroup(id);
    if (group == nullptr) {
      groups.push_back(Group{.id = id, .title = std::string(schema_meta::sectionTitle(id))});
      group = &groups.back();
    }
    group->options.push_back(option);
  }

  std::vector<std::string> namedCurves;
  for (const auto& [path, value] : m_animationSnapshot.values) {
    (void)value;
    for (const std::string_view prefix : {"animation.springs.", "animation.beziers."}) {
      if (!path.starts_with(prefix)) {
        continue;
      }
      const std::string rest = path.substr(prefix.size());
      const std::size_t dot = rest.find('.');
      const std::string name = dot == std::string::npos ? rest : rest.substr(0, dot);
      if (!name.empty()) {
        namedCurves.push_back(name);
      }
    }
  }
  std::sort(namedCurves.begin(), namedCurves.end());
  namedCurves.erase(std::unique(namedCurves.begin(), namedCurves.end()), namedCurves.end());

  std::unordered_set<std::string>& expanded = expandedSections(Page::Animations, "global");
  const bool controlsEnabled = m_schemaError.empty() && m_animationError.empty() && m_store.loaded();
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
    const auto baseline = m_animationBaseline.find(option.path);
    return schema_values::resolveOrigin(
        option, storeValueFor(option.path),
        baseline == m_animationBaseline.end() ? std::nullopt : std::optional<nlohmann::json>(baseline->second),
        m_animationSnapshot.values
    );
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
  const auto matches = [this, &query](const schema::Option& option) {
    if (m_showOverriddenOnly && !m_store.contains(option.path)) {
      return false;
    }
    if (query.empty()) {
      return true;
    }
    const schema_meta::FieldMeta meta = schema_meta::fieldMeta(option.path);
    return StringUtils::containsInsensitive(meta.label, query)
        || StringUtils::containsInsensitive(option.path, query)
        || StringUtils::containsInsensitive(meta.description, query);
  };

  if (!m_schemaError.empty() || !m_animationError.empty()) {
    const std::string error = !m_schemaError.empty() ? m_schemaError : m_animationError;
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
        m_schemaError.empty() ? "Animation values unavailable" : "Animation schema unavailable",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnErrorContainer), FontWeight::Bold
    ));
    notice->addChild(makeLabel(
        error, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnErrorContainer)
    ));
    page->addChild(std::move(notice));
  }

  if (m_schemaError.empty() && !searching && !m_showOverriddenOnly && !m_showAdvanced) {
    const auto effectiveValue = [&](std::string_view path) -> std::optional<nlohmann::json> {
      const schema::Option* option = m_schema.find(path);
      if (option == nullptr) {
        return std::nullopt;
      }
      const schema_values::Resolution resolution = resolve(*option);
      return resolution.hasValue ? std::optional<nlohmann::json>(resolution.value) : std::nullopt;
    };

    const auto applyOverride = [this, clearNotice](
                                   std::string_view curvePath, std::string_view durationPath,
                                   const animation_presets::CurveOverride& override
                               ) {
      if (!m_store.loaded()) {
        return;
      }
      if (override.curve.has_value()) {
        m_store.setString(curvePath, *override.curve);
      } else {
        (void)m_store.remove(curvePath);
      }
      if (override.durationMs.has_value()) {
        m_store.setInt(durationPath, *override.durationMs);
      } else {
        (void)m_store.remove(durationPath);
      }
      clearNotice();
      requestRebuild();
    };

    const auto buildSchemaControl = [&](const schema::Option& option) -> std::unique_ptr<Node> {
      const schema_values::Resolution resolution = resolve(option);
      const schema_meta::FieldMeta meta = schema_meta::fieldMeta(option.path);
      schema_form::Context context{
          .option = option,
          .value = resolution.hasValue ? &resolution.value : nullptr,
          .hasValue = resolution.hasValue,
          .managed = m_store.contains(option.path),
          .enabled = controlsEnabled,
          .scale = scale,
          .unit = meta.unit,
          .defaultLabel = "Default",
          .stage = [stageValue, path = option.path](const nlohmann::json& value) { stageValue(path, value); },
          .clear =
              [this, clearNotice, path = option.path]() {
                (void)m_store.remove(path);
                clearNotice();
                requestRebuild();
              },
      };
      return schema_form::buildControl(context);
    };

    const auto makeToggle = [&](std::string_view path) -> std::unique_ptr<Node> {
      const schema::Option* option = m_schema.find(path);
      if (option == nullptr) {
        return nullptr;
      }
      bool checked = option->hasDefault && option->defaultValue.is_boolean() && option->defaultValue.get<bool>();
      if (const std::optional<nlohmann::json> value = effectiveValue(path);
          value.has_value() && value->is_boolean()) {
        checked = value->get<bool>();
      }
      return ui::toggle({
          .checked = checked,
          .enabled = controlsEnabled,
          .scale = scale,
          .onChange =
              [this, clearNotice, path = std::string(path)](bool next) {
                if (!m_store.loaded()) {
                  return;
                }
                m_store.setBool(path, next);
                clearNotice();
                requestRebuild();
              },
      });
    };

    const auto makeOptionControl = [&](std::string_view path) -> std::unique_ptr<Node> {
      const schema::Option* option = m_schema.find(path);
      return option == nullptr ? nullptr : buildSchemaControl(*option);
    };

    const auto makeStyleSelect = [&](std::string_view path) -> std::unique_ptr<Node> {
      const schema::Option* option = m_schema.find(path);
      if (option == nullptr || option->values.empty()) {
        return nullptr;
      }
      const auto styleLabel = [](std::string_view value) {
        if (value == "popin") {
          return std::string("Pop in");
        }
        std::string label(value);
        if (!label.empty() && label[0] >= 'a' && label[0] <= 'z') {
          label[0] = static_cast<char>(label[0] - ('a' - 'A'));
        }
        return label;
      };
      std::vector<std::string> labels;
      labels.reserve(option->values.size());
      for (const std::string& value : option->values) {
        labels.push_back(styleLabel(value));
      }
      std::string current = option->hasDefault && option->defaultValue.is_string()
          ? option->defaultValue.get<std::string>()
          : std::string{};
      if (const std::optional<nlohmann::json> value = effectiveValue(path);
          value.has_value() && value->is_string() && !value->get_ref<const std::string&>().empty()) {
        current = value->get<std::string>();
      }
      std::size_t selected = 0;
      for (std::size_t i = 0; i < option->values.size(); ++i) {
        if (option->values[i] == current) {
          selected = i;
          break;
        }
      }
      return ui::select({
          .options = std::move(labels),
          .selectedIndex = selected,
          .fontSize = Style::fontSizeBody * scale,
          .controlHeight = Style::controlHeight * scale,
          .glyphSize = Style::fontSizeBody * scale,
          .enabled = controlsEnabled,
          .width = 140.0F * scale,
          .height = Style::controlHeight * scale,
          .onSelectionChanged =
              [this, clearNotice, path = std::string(path), values = option->values](
                  std::size_t index, std::string_view /*label*/
              ) {
                if (index >= values.size() || !m_store.loaded()) {
                  return;
                }
                m_store.setString(path, values[index]);
                clearNotice();
                requestRebuild();
              },
      });
    };

    const auto makeLabeled = [&](std::string_view label, std::unique_ptr<Node> control) -> std::unique_ptr<Node> {
      if (control == nullptr) {
        return nullptr;
      }
      auto row = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceXs * scale,
      });
      row->addChild(makeLabel(
          label, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      row->addChild(std::move(control));
      return row;
    };

    const auto makeSpeedSelect = [&](std::string_view basePath) -> std::unique_ptr<Node> {
      const std::string curvePath = std::string(basePath) + ".curve";
      const std::string durationPath = std::string(basePath) + ".duration_ms";
      const schema::Option* curveOption = m_schema.find(curvePath);
      const schema::Option* durationOption = m_schema.find(durationPath);
      if (curveOption == nullptr || durationOption == nullptr) {
        return nullptr;
      }
      std::optional<std::string> curveValue;
      if (const std::optional<nlohmann::json> value = effectiveValue(curvePath);
          value.has_value() && value->is_string() && !value->get_ref<const std::string&>().empty()) {
        curveValue = value->get<std::string>();
      }
      std::optional<std::string_view> curve;
      if (curveValue.has_value()) {
        curve = *curveValue;
      }
      std::optional<int> duration;
      if (const std::optional<nlohmann::json> value = effectiveValue(durationPath);
          value.has_value() && value->is_number_integer()) {
        duration = value->get<int>();
      }
      const animation_presets::Speed current =
          animation_presets::speedFor(curve, duration, m_store.contains(durationPath));
      std::vector<std::string> labels = {"Inherit", "Slow", "Normal", "Fast"};
      std::vector<animation_presets::Speed> values{
          animation_presets::Speed::Inherit,
          animation_presets::Speed::Slow,
          animation_presets::Speed::Normal,
          animation_presets::Speed::Fast,
      };
      std::size_t selected = 0;
      for (std::size_t i = 0; i < values.size(); ++i) {
        if (values[i] == current) {
          selected = i;
          break;
        }
      }
      if (current == animation_presets::Speed::Custom) {
        labels.push_back("Custom");
        values.push_back(animation_presets::Speed::Custom);
        selected = labels.size() - 1;
      }
      return ui::select({
          .options = std::move(labels),
          .selectedIndex = selected,
          .fontSize = Style::fontSizeBody * scale,
          .controlHeight = Style::controlHeight * scale,
          .glyphSize = Style::fontSizeBody * scale,
          .enabled = controlsEnabled,
          .width = 150.0F * scale,
          .height = Style::controlHeight * scale,
          .onSelectionChanged =
              [apply = applyOverride, curvePath, durationPath, values = std::move(values)](
                  std::size_t index, std::string_view /*label*/
              ) {
                if (index >= values.size() || values[index] == animation_presets::Speed::Custom) {
                  return;
                }
                apply(curvePath, durationPath, animation_presets::speedValues(values[index]));
              },
      });
    };

    const auto makeMotionFeelSelect = [&]() -> std::unique_ptr<Node> {
      const schema::Option* curveOption = m_schema.find("animation.curve");
      const schema::Option* durationOption = m_schema.find("animation.duration_ms");
      if (curveOption == nullptr || durationOption == nullptr) {
        return nullptr;
      }
      std::optional<std::string> curveValue;
      if (const std::optional<nlohmann::json> value = effectiveValue("animation.curve");
          value.has_value() && value->is_string() && !value->get_ref<const std::string&>().empty()) {
        curveValue = value->get<std::string>();
      }
      std::optional<std::string_view> curve;
      if (curveValue.has_value()) {
        curve = *curveValue;
      }
      std::optional<int> duration;
      if (const std::optional<nlohmann::json> value = effectiveValue("animation.duration_ms");
          value.has_value() && value->is_number_integer()) {
        duration = value->get<int>();
      }
      const animation_presets::MotionFeel current = animation_presets::motionFeelFor(
          curve, duration, m_store.contains("animation.duration_ms")
      );
      std::vector<std::string> labels = {"Balanced", "Gentle", "Snappy", "Playful"};
      std::vector<animation_presets::MotionFeel> values{
          animation_presets::MotionFeel::Balanced,
          animation_presets::MotionFeel::Gentle,
          animation_presets::MotionFeel::Snappy,
          animation_presets::MotionFeel::Playful,
      };
      std::size_t selected = 0;
      for (std::size_t i = 0; i < values.size(); ++i) {
        if (values[i] == current) {
          selected = i;
          break;
        }
      }
      if (current == animation_presets::MotionFeel::Custom) {
        labels.push_back("Custom");
        values.push_back(animation_presets::MotionFeel::Custom);
        selected = labels.size() - 1;
      }
      return ui::select({
          .options = std::move(labels),
          .selectedIndex = selected,
          .fontSize = Style::fontSizeBody * scale,
          .controlHeight = Style::controlHeight * scale,
          .glyphSize = Style::fontSizeBody * scale,
          .enabled = controlsEnabled,
          .width = 170.0F * scale,
          .height = Style::controlHeight * scale,
          .onSelectionChanged =
              [apply = applyOverride, values = std::move(values)](std::size_t index, std::string_view /*label*/) {
                if (index >= values.size() || values[index] == animation_presets::MotionFeel::Custom) {
                  return;
                }
                apply("animation.curve", "animation.duration_ms",
                      animation_presets::motionFeelValues(values[index]));
              },
      });
    };

    const auto addSimpleRow = [&](Flex& parent, std::string_view title, std::string_view description,
                                  auto&&... controls) {
      auto actions = ui::row({
          .align = FlexAlign::Center,
          .wrap = true,
          .gap = Style::spaceSm * scale,
      });
      const auto addControl = [&](auto&& control) {
        if (control != nullptr) {
          actions->addChild(std::move(control));
        }
      };
      (addControl(std::move(controls)), ...);
      if (actions->children().empty()) {
        return;
      }
      auto copy = ui::column({
          .align = FlexAlign::Stretch,
          .gap = 2.0F * scale,
          .minWidth = 220.0F * scale,
          .flexGrow = 1.0F,
      });
      copy->addChild(makeLabel(
          title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      copy->addChild(ui::label({
          .text = std::string(description),
          .fontSize = Style::fontSizeCaption * scale,
          .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
          .maxLines = 3,
      }));
      auto row = ui::row({
          .align = FlexAlign::Center,
          .justify = FlexJustify::SpaceBetween,
          .wrap = true,
          .gap = Style::spaceSm * scale,
          .paddingV = Style::spaceXs * scale,
          .fillWidth = true,
      });
      row->addChild(std::move(copy));
      row->addChild(std::move(actions));
      parent.addChild(std::move(row));
    };

    const auto addEventRow = [&](Flex& card, std::string_view title, std::string_view description,
                                 std::string_view basePath, bool withStyle) {
      std::unique_ptr<Node> styleControl;
      if (withStyle) {
        styleControl = makeLabeled("Style", makeStyleSelect(std::string(basePath) + ".style"));
      }
      addSimpleRow(
          card, title, description, makeToggle(std::string(basePath) + ".enabled"), std::move(styleControl),
          makeLabeled("Speed", makeSpeedSelect(basePath))
      );
    };

    Flex* motion = addSection(*page, "Motion feel", scale);
    addSimpleRow(
        *motion, "Animations",
        "Master switch for all animations. Shades, dim, and blur still apply when off.",
        makeToggle("animation.enabled")
    );
    addSimpleRow(
        *motion, "Motion feel",
        "Default for events using Inherit speed. Gentle is slow, Snappy is quick, Playful is bouncy.",
        makeMotionFeelSelect()
    );

    Flex* everyday = addSection(*page, "Everyday motion", scale);
    everyday->addChild(makeLabel(
        "Common transitions. Speed overrides Motion feel for one event; Style picks the built-in motion.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    {
      struct EventRow {
        std::string_view title;
        std::string_view description;
        std::string_view basePath;
        bool withStyle;
      };
      static constexpr EventRow kEverydayRows[] = {
          {"New windows", "Opening transition: Pop in, Zoom, Slide, Fade, or None.", "animation.windows_in", true},
          {"Closing windows", "Closing transition: Fade, Slide, Pop in, or Zoom.", "animation.windows_out", true},
          {"Workspaces", "Switching workspaces with Slide (or Reveal via Advanced).", "animation.workspaces", true},
          {"Window move", "Movement during reflow, maximize, and restore.", "animation.windows_move", false},
          {"Window resize", "Size changes during layout updates.", "animation.windows_resize", false},
          {"Overview", "Opening and closing the overview.", "animation.overview", false},
      };
      for (const EventRow& row : kEverydayRows) {
        addEventRow(*everyday, row.title, row.description, row.basePath, row.withStyle);
      }
    }

    Flex* more = addSection(*page, "More motion", scale);
    more->addChild(makeLabel(
        "Less common effects. Dim and blur stay active when animations are off.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    {
      struct EventRow {
        std::string_view title;
        std::string_view description;
        std::string_view basePath;
      };
      static constexpr EventRow kMoreRows[] = {
          {"Minimize", "Floating windows shrinking toward bottom center when minimized.", "animation.windows_minimize"},
          {"Focus fade", "Fades window opacity and blur when focus changes.", "animation.windows_opacity"},
          {"Border", "Fades the focused window border color.", "animation.border"},
          {"Layers", "Bars, panels, menus, and notifications appearing or disappearing.", "animation.layers"},
      };
      for (const EventRow& row : kMoreRows) {
        addEventRow(*more, row.title, row.description, row.basePath, false);
      }
    }
    addSimpleRow(
        *more, "Dialogs", "Darkens a parent window while a modal dialog is attached.",
        makeToggle("animation.dialogs.enabled"),
        makeLabeled("Dim", makeOptionControl("animation.dialogs.dim"))
    );
    addSimpleRow(
        *more, "Dim unfocused", "Darkens unfocused windows without making them transparent.",
        makeToggle("animation.dim_unfocused.enabled"),
        makeLabeled("Dim", makeOptionControl("animation.dim_unfocused.dim"))
    );
    addSimpleRow(
        *more, "Scratchpad", "Shows and hides scratchpads, with a desktop shade or blur behind them.",
        makeToggle("animation.scratchpad.enabled"),
        makeLabeled("Dim", makeOptionControl("animation.scratchpad.dim")),
        makeLabeled("Blur", makeOptionControl("animation.scratchpad.blur"))
    );
    addSimpleRow(
        *more, "Drag physics",
        "Bend and trail windows while dragging, then let them settle. Spring tuning is under Advanced.",
        makeToggle("animation.windows_drag.physics")
    );

    auto advancedFooter = ui::row({
        .align = FlexAlign::Center,
        .justify = FlexJustify::Center,
        .fillWidth = true,
    });
    advancedFooter->addChild(ui::button({
        .text = "Show all advanced animation settings",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceMd * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [this]() {
          m_showAdvanced = true;
          m_contentScrollState.offset = 0.0F;
          requestRebuild();
        },
    }));
    page->addChild(std::move(advancedFooter));

    hideEmptyPillRow(pillRow);
    (void)renderer;
    return page;
  }

  if (m_showAdvanced && !searching && !m_showOverriddenOnly) {
    auto advancedBar = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    advancedBar->addChild(makeLabel(
        "Showing all advanced animation settings", Style::fontSizeCaption * scale,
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
        .onClick = [this]() {
          m_showAdvanced = false;
          m_contentScrollState.offset = 0.0F;
          requestRebuild();
        },
    }));
    page->addChild(std::move(advancedBar));
  }

  std::size_t visibleRows = 0;
  for (const Group& group : groups) {
    Flex* body = nullptr;
    for (const schema::Option* option : group.options) {
      if (!matches(*option)) {
        continue;
      }
      if (body == nullptr) {
        body = addPageSection(*page, pillRow, group.title, group.id, expanded, scale, !searching);
        if (!searching) {
          const std::string_view intro = animationGroupHelp(group.id);
          if (!intro.empty()) {
            body->addChild(makeLabel(
                intro, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
            ));
          }
        }
      }
      const schema_meta::FieldMeta meta = schema_meta::fieldMeta(option->path);
      const schema_values::Resolution resolution = resolve(*option);
      const bool canReset = resolution.origin == schema_values::Origin::Managed
          || resolution.origin == schema_values::Origin::PendingReset
          || resolution.origin == schema_values::Origin::NotActive;
      OptionRowSpec spec{
          .option = *option,
          .meta = meta,
          .resolution = resolution,
          .controlsEnabled = controlsEnabled,
          .managed = m_store.contains(option->path),
          .canReset = canReset,
          .advancedDetails = m_showAdvanced,
          .stage = [stageValue, path = option->path](const nlohmann::json& value) { stageValue(path, value); },
          .clear =
              [this, clearNotice, path = option->path]() {
                (void)m_store.remove(path);
                clearNotice();
                requestRebuild();
              },
          .reset =
              [this, clearNotice, path = option->path]() {
                (void)m_store.remove(path);
                clearNotice();
                requestRebuild();
              },
          .scale = scale,
          .namedCurves = namedCurves,
      };
      addOptionRow(*body, std::move(spec));
      ++visibleRows;
    }
  }
  hideEmptyPillRow(pillRow);

  if (visibleRows == 0 && m_schemaError.empty()) {
    Flex* empty = addSection(*page, "No animation settings", scale);
    const std::string message = !query.empty()
        ? "No Animation settings match \"" + query + "\"."
        : m_showOverriddenOnly ? "No overridden Animation settings."
                               : "No Animation settings were found in the Umbriel schema.";
    empty->addChild(makeLabel(message, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
  }

  (void)renderer;
  return page;
}
