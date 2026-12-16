#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildAutostartPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "rocket", "Autostart",
      "Commands run once when Umbriel starts. The managed list replaces the inherited list rather than "
      "appending to it; the first edit creates a managed copy. Changes take effect on the next startup "
      "or restart.",
      scale
  ));

  Flex* pillRow = addPillRow(header, scale);
  auto& expanded = m_pageExpandedSections[Page::Autostart];
  std::vector<std::string> effectiveItems;
  bool effectivePresent = false;
  if (m_autostartError.empty()) {
    const auto found = m_autostartSnapshot.values.find("general.autostart");
    if (found != m_autostartSnapshot.values.end() && found->second.is_array()) {
      effectivePresent = true;
      for (const nlohmann::json& item : found->second) {
        if (item.is_string()) {
          effectiveItems.push_back(item.get<std::string>());
        }
      }
    }
  }

  const bool managedPresent = m_store.contains("general.autostart");
  std::vector<std::string> managedItems;
  if (managedPresent) {
    if (const toml::node* node = m_store.get("general.autostart"); node != nullptr) {
      const nlohmann::json value = schema_values::tomlToJson(*node);
      if (value.is_array()) {
        for (const nlohmann::json& item : value) {
          if (item.is_string()) {
            managedItems.push_back(item.get<std::string>());
          }
        }
      }
    }
  }
  std::vector<std::string> displayItems = managedPresent ? managedItems : effectiveItems;

  const auto toJsonArray = [](const std::vector<std::string>& items) {
    nlohmann::json array = nlohmann::json::array();
    for (const std::string& item : items) {
      array.push_back(item);
    }
    return array;
  };
  const nlohmann::json managedJson = toJsonArray(managedItems);
  const nlohmann::json effectiveJson = toJsonArray(effectiveItems);
  const bool savedShadowed = m_autostartBaseline.has_value() && effectivePresent
      && *m_autostartBaseline != effectiveJson;
  const bool staged = managedPresent
      && (!m_autostartBaseline.has_value() || managedJson != *m_autostartBaseline);

  std::string source = "Unset";
  if (savedShadowed) {
    source = managedPresent ? "Not active" : "Pending reset";
  } else if (managedPresent) {
    source = "Managed";
  } else if (m_autostartBaseline.has_value()) {
    source = "Pending reset";
  } else if (!m_autostartError.empty()) {
    source = "Unavailable";
  } else if (effectivePresent && !effectiveItems.empty()) {
    source = "Inherited";
  } else if (effectivePresent) {
    source = "Default";
  }
  const std::string effectiveCount =
      m_autostartError.empty() ? std::to_string(effectiveItems.size()) : std::string("Unavailable");

  Flex* status = addStatusSection(*page, pillRow, "Status", scale);
  addStatusRow(*status, "Effective commands", effectiveCount, scale);
  addStatusRow(*status, "Source", source, scale);
  addStatusRow(
      *status, "Managed override",
      managedPresent && savedShadowed ? "Yes · not active"
          : managedPresent             ? "Yes · replaces inherited"
                                       : "No",
      scale
  );
  addStatusRow(*status, "Displayed commands", std::to_string(displayItems.size()), scale);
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
        refreshAutostart();
        requestRebuild();
      },
  }));
  status->addChild(std::move(statusActions));
  status->addChild(makeLabel(
      "Restart required: commands run at startup, so applied changes appear on the next Umbriel startup.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  if (!m_autostartError.empty()) {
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
        "Autostart configuration unavailable", Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnErrorContainer), FontWeight::Bold
    ));
    notice->addChild(makeLabel(
        m_autostartError, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnErrorContainer)
    ));
    page->addChild(std::move(notice));
  }

  Flex* card = addPageSection(*page, pillRow, "Startup commands", "startup-commands", expanded, scale, true);
  auto sourceRow = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  const std::string sourceTitle = source == "Managed" ? "Managed list"
      : source == "Not active"                       ? "Managed list · not active"
      : source == "Pending reset"                    ? "Inherited list · pending reset"
      : source == "Inherited"                        ? "Inherited list"
      : source == "Default"                          ? "Default list"
      : source == "Unavailable"                      ? "Autostart unavailable"
                                                     : "No autostart list";
  sourceRow->addChild(makeLabel(
      sourceTitle, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  if (source == "Managed") {
    sourceRow->addChild(makeBadge(
        "Managed", colorSpecFromRole(ColorRole::Primary, 0.16F), colorSpecFromRole(ColorRole::Primary), scale
    ));
  } else if (source == "Not active") {
    sourceRow->addChild(makeBadge(
        "Not active", colorSpecFromRole(ColorRole::ErrorContainer, 0.3F),
        colorSpecFromRole(ColorRole::Error), scale
    ));
  } else if (source == "Pending reset") {
    sourceRow->addChild(makeBadge(
        "Pending reset", colorSpecFromRole(ColorRole::Secondary, 0.16F),
        colorSpecFromRole(ColorRole::Secondary), scale
    ));
  } else {
    sourceRow->addChild(makeBadge(
        source, colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
        colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
    ));
  }
  if (staged) {
    sourceRow->addChild(makeBadge(
        "Staged", colorSpecFromRole(ColorRole::Secondary, 0.16F),
        colorSpecFromRole(ColorRole::Secondary), scale
    ));
  }
  card->addChild(std::move(sourceRow));
  if (source == "Not active") {
    card->addChild(makeLabel(
        "config.toml or a later include also defines general.autostart, so this managed list is ignored. "
        "Edit the owning file or remove the base list to make this override active.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Error)
    ));
  }
  card->addChild(makeLabel(
      "The managed array replaces the inherited list. Adding, removing, or reordering here stages a "
      "managed copy; Reset Page returns to the inherited list.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  if (!m_store.loaded()) {
    card->addChild(makeLabel(
        "The managed settings file is not loaded; autostart editing is disabled.",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::Error)
    ));
  } else if (!managedPresent && !m_autostartError.empty()) {
    card->addChild(makeLabel(
        "The effective autostart list is unavailable. Refresh before creating a managed replacement.",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::Error)
    ));
  } else {
    auto editor = std::make_unique<ListEditor>();
    editor->setScale(scale);
    editor->setAddPlaceholder("Command, e.g. noctalia");
    editor->setDragTooltip("Reorder");
    ListEditor* editorPtr = editor.get();
    (void)wireListEditor(
        *editorPtr, displayItems,
        [this](const std::vector<std::string>& items) {
          if (!m_store.loaded()) {
            return;
          }
          m_store.setStringArray("general.autostart", items);
          m_applyNotice.clear();
          m_applyNoticeError = false;
          requestRebuild();
        }
    );
    card->addChild(std::move(editor));
  }
  card->addChild(makeLabel(
      "Commands are plain shell command lines. A managed empty list suppresses the inherited autostart list.",
      Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  Flex* integration = addSection(*page, "Apply", scale);
  addStatusRow(*integration, "Unapplied edits", hasPendingChanges() ? "Yes" : "No", scale);
  integration->addChild(makeLabel(
      "Reset Page removes the managed general.autostart array. The inherited list returns after Apply and "
      "the next startup.",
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
      .enabled = m_store.loaded(),
      .variant = ButtonVariant::Outline,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() { resetAutostartPage(); },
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

