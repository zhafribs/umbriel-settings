#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildOverview(float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);
  header.addChild(buildPageHero(
      "settings", "Overview", "Compositor status, configuration locations, connected displays, and theme source", scale
  ));

  Flex* pillRow = addPillRow(header, scale);
  auto& expanded = expandedSections(Page::Overview, "environment");
  Flex* environment = addPageSection(*page, pillRow, "Environment", "environment", expanded, scale, true);
  addStatusRow(
      *environment, "Compositor",
      m_state.compositorRunning ? (m_state.version.empty() ? "Umbriel" : m_state.version) : "Not detected",
      scale
  );
  addStatusRow(*environment, "Base config", m_state.configPath.string(), scale, true);
  addStatusRow(
      *environment, "Override file",
      m_state.managedExists ? m_state.managedPath.string() : "Not created yet",
      scale, true
  );
  addStatusRow(
      *environment, "Override include",
      m_state.includePresent ? "Present in config.toml" : "Added on first Apply",
      scale
  );
  addStatusRow(
      *environment, "Editing model", "Sparse overrides; the base config is never rewritten", scale
  );

  std::string outputs;
  for (const umbriel::Output& output : m_state.outputs) {
    if (!outputs.empty()) {
      outputs += "  ·  ";
    }
    outputs += output.name;
    if (!output.mode.empty()) {
      outputs += " (" + output.mode + ")";
    }
  }
  addStatusRow(*environment, "Outputs", outputs.empty() ? "No active outputs" : outputs, scale, true);
  addStatusRow(
      *environment, "Palette",
      app::hasNoctaliaPalette() ? "Following Noctalia's palette"
          : m_state.colors.has_value() ? "Following Umbriel's effective [colors]"
                                       : "Built-in fallback palette",
      scale
  );

  if (m_showAdvanced) {
    Flex* build = addPageSection(*page, pillRow, "Build details", "build-details", expanded, scale, true);
    addStatusRow(
        *build, "UI library",
        std::format("Noctalia noctalia-ui {} (vendored)", UMBRIEL_NOCTALIA_UI_VERSION), scale
    );
    addStatusRow(*build, "App ID", "dev.noctalia.UmbrielSettings", scale);
    std::string binary = std::format("umbriel-settings {}", UMBRIEL_SETTINGS_VERSION);
    const std::string_view revision = UMBRIEL_SETTINGS_REVISION;
    if (!revision.empty() && revision != "unknown") {
      binary += std::format(" ({})", revision);
    }
    addStatusRow(*build, "Binary", binary, scale);
    addStatusRow(*build, "Asset root", m_assets.appRoot.string(), scale, true);
  }

  return page;
}

