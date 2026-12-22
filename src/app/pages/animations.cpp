#include "app/window_internal.h"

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
      "Motion for windows, workspaces, the overview, dialogs, and scratchpads. Curves, durations, effects, "
      "and drag physics are adjusted here.",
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

  if (!searching) {
    Flex* basics = addSection(*page, "How animations work", scale);
    const auto addLine = [&](std::string_view text) {
      basics->addChild(makeLabel(
          text, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    };
    addLine("Each card controls one event. Enabled turns it on or off, Duration sets length in milliseconds, "
            "and Curve shapes the motion. Unset rows inherit the defaults from General. A spring curve sets its "
            "own length, so Duration is ignored with springs.");
    addLine("Curve accepts a built-in name (easeout, snappy, bouncy, elastic), a cubic Bezier like "
            "\"0.1,0.9,0.2,1\", or a spring like \"spring:1,900\". Lower damping bounces more; higher stiffness "
            "settles faster.");
    addLine("Style picks the built-in transition for windows and workspaces. Scale sets the Popin/Minimize size. "
            "Effect chooses a custom animation preset and replaces Style/Scale. Dim and Blur control shades and "
            "blur behind dialogs, unfocused windows, and scratchpads.");
    addLine("Example: make windows open faster -> Windows in -> set Curve to spring:1,1400, or set Curve to "
            "easeout and lower Duration to 150 ms.");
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
