#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildKeybindsPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);
  addKeybindNotice(header, scale);

  header.addChild(buildPageHero(
      "keyboard", "Keybinds",
      "Every active binding, read from `umbriel config get keybinds --json` — the merged result of "
      "config.toml and every include. Managed overrides are written to umbriel-settings.toml.",
      scale
  ));

  const bool searching = !m_searchQuery.empty();
  Flex* pillRow = searching ? nullptr : addPillRow(header, scale);
  auto& expanded = m_pageExpandedSections[Page::Keybinds];
  std::vector<const keybinds::Binding*> managedBindings;
  managedBindings.reserve(m_keybinds.bindings.size());
  std::vector<std::string> groups;
  for (const keybinds::Binding& binding : m_keybinds.bindings) {
    if (m_keybindManagedOnly && !binding.managed) {
      continue;
    }
    managedBindings.push_back(&binding);
    if (groups.empty() || groups.back() != binding.group) {
      groups.push_back(binding.group);
    }
  }

  std::vector<TabDefinition> tabs{{.id = "all", .label = "All"}};
  std::vector<std::string> pillIds{"all"};
  for (const std::string& group : groups) {
    tabs.push_back({.id = group, .label = group});
    pillIds.push_back(group);
  }
  const std::size_t pillIndex = selectedTabIndex(Page::Keybinds, pillIds);
  const std::string selectedTab = pillIds[pillIndex];
  const auto storedTab = m_pageTabs.find(Page::Keybinds);
  if (storedTab == m_pageTabs.end()
      || std::ranges::find(pillIds, storedTab->second) == pillIds.end()) {
    m_pageTabs[Page::Keybinds] = "all";
  }

  std::vector<const keybinds::Binding*> visibleBindings;
  visibleBindings.reserve(managedBindings.size());
  for (const keybinds::Binding* bindingPtr : managedBindings) {
    const keybinds::Binding& binding = *bindingPtr;
    if (!searching && selectedTab != "all" && binding.group != selectedTab) {
      continue;
    }
    if (searching) {
      const std::string title = keybinds::actionTitle(binding);
      const bool matches = StringUtils::containsInsensitive(binding.chord, m_searchQuery)
          || StringUtils::containsInsensitive(binding.action, m_searchQuery)
          || StringUtils::containsInsensitive(title, m_searchQuery)
          || StringUtils::containsInsensitive(binding.description, m_searchQuery)
          || StringUtils::containsInsensitive(binding.group, m_searchQuery)
          || (binding.release.has_value() && StringUtils::containsInsensitive(*binding.release, m_searchQuery));
      if (!matches) {
        continue;
      }
    }
    visibleBindings.push_back(&binding);
  }

  Flex* summary = addStatusSection(*page, pillRow, "Summary", scale);
  addStatusRow(*summary, "Active bindings", std::to_string(m_keybinds.bindings.size()), scale);
  addStatusRow(*summary, "Managed overrides", std::to_string(m_keybinds.managedCount), scale);
  if (m_keybinds.inactiveCount > 0) {
    addStatusRow(*summary, "Inactive overrides", std::to_string(m_keybinds.inactiveCount), scale);
  }
  if (searching || m_keybindManagedOnly || selectedTab != "all") {
    addStatusRow(
        *summary, "Showing",
        std::to_string(visibleBindings.size()) + " of " + std::to_string(m_keybinds.bindings.size()), scale
    );
  }
  addStatusRow(*summary, "Source", "umbriel config get keybinds --json", scale, true);
  summary->addChild(makeLabel(
      "Inherited bindings are read-only in the app; changing one requires editing the file that owns it. "
      "Managed bindings only take effect for chords that config.toml and later includes do not define.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  Flex* add = addPageSection(*page, pillRow, "Add a keybind", "add-keybind", expanded, scale, !searching);
  auto addRow = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  addRow->addChild(ui::keybindRecorder({
      .chord = m_newKeybindChord,
      .scale = scale,
      .unsetPlaceholder = "Record chord",
      .recordingPlaceholder = "Press keys…",
      .modifierPolicy = ModifierPolicy::Optional,
      .width = 190.0F * scale,
      .onCommit = [this](KeyChord chord) { m_newKeybindChord = chord; },
      .onReject = [this](KeybindRejection reason) {
        m_keybindNotice = reason == KeybindRejection::Modifier
            ? "That chord uses a modifier the recorder cannot capture here."
            : "That chord cannot be used as a global keybind.";
        m_keybindNoticeError = true;
        requestRebuild();
      },
      .configure =
          [this](KeybindRecorder& recorder) {
            recorder.setAllowSuper(true);
            recorder.setEscapeCancels(true);
            recorder.setOnRecordingChanged([this](bool recording) { setKeybindRecording(recording); });
          },
  }));
  addRow->addChild(ui::input({
      .out = &m_keybindActionInput,
      .value = m_newKeybindAction,
      .placeholder = "Action or command, e.g. window-close or spawn kitty",
      .fontSize = Style::fontSizeBody * scale,
      .controlHeight = Style::controlHeight * scale,
      .horizontalPadding = Style::spaceSm * scale,
      .clearButtonEnabled = true,
      .height = Style::controlHeight * scale,
      .flexGrow = 1.0F,
      .onChange = [this](const std::string& value) { m_newKeybindAction = value; },
  }));
  addRow->addChild(ui::button({
      .text = "Add",
      .fontSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Primary,
      .minHeight = Style::controlHeight * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceMd * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() { addKeybind(); },
  }));
  add->addChild(std::move(addRow));
  add->addChild(makeLabel(
      "The chord is captured with a keyboard-shortcuts inhibitor, so chords already owned by Umbriel can be "
      "recorded here. Mouse and wheel binds remain read-only for now.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  if (!searching && !groups.empty()) {
    page->addChild(buildPillRow(tabs, selectedTab, scale, [this](std::string id) {
      selectTab(Page::Keybinds, std::move(id));
    }));
  }

  const auto addFooter = [&]() {
    Flex* integration = addSection(*page, "Apply", scale);
    addStatusRow(*integration, "Unapplied edits", hasPendingChanges() ? "Yes" : "No", scale);
    integration->addChild(makeLabel(
        "Apply writes staged keybind changes to umbriel-settings.toml and reloads Umbriel. Discard drops "
        "pending keybind edits.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    auto actions = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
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
  };

  if (m_keybinds.bindings.empty()) {
    Flex* empty = addSection(*page, "No bindings", scale);
    empty->addChild(makeLabel(
        m_keybinds.error.empty() ? "No keybinds were returned by Umbriel." : m_keybinds.error,
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    addFooter();
    return page;
  }

  if (visibleBindings.empty()) {
    Flex* empty = addSection(*page, searching ? "No matches" : "No keybinds", scale);
    std::string message;
    if (searching) {
      message = "No keybinds match \"" + m_searchQuery + "\".";
    } else if (selectedTab != "all") {
      message = "No keybinds in " + selectedTab + ".";
    } else if (m_keybindManagedOnly) {
      message = "No managed keybinds yet. Add a new managed binding above, then press Apply.";
    } else {
      message = "No keybinds to show.";
    }
    empty->addChild(makeLabel(message, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
    addFooter();
    return page;
  }

  std::string currentGroup;
  Flex* groupBody = nullptr;
  for (const keybinds::Binding* bindingPtr : visibleBindings) {
    const keybinds::Binding& binding = *bindingPtr;
    if (binding.group != currentGroup) {
      currentGroup = binding.group;
      const std::string groupKey = "group-" + currentGroup;
      groupBody = addPageSection(*page, pillRow, currentGroup, groupKey, expanded, scale, !searching);
    }
    if (groupBody == nullptr) {
      continue;
    }
    const bool shadowed = binding.managed && binding.actionShadowed;

    auto row = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
    });
    auto top = ui::row({
        .align = FlexAlign::Center,
        .justify = FlexJustify::Start,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });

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
        keybinds::actionTitle(binding), Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface),
        FontWeight::Bold
    ));
    if (shadowed) {
      titleRow->addChild(makeBadge(
          "Not active", colorSpecFromRole(ColorRole::ErrorContainer, 0.3F),
          colorSpecFromRole(ColorRole::Error), scale
      ));
    } else {
      titleRow->addChild(makeBadge(
          binding.managed ? "Override" : "Inherited",
          binding.managed ? colorSpecFromRole(ColorRole::Primary, 0.16F)
                          : colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.65F),
          binding.managed ? colorSpecFromRole(ColorRole::Primary) : colorSpecFromRole(ColorRole::OnSurfaceVariant),
          scale
      ));
    }
    if (!binding.keyboardEditable) {
      titleRow->addChild(makeBadge(
          "Read-only", colorSpecFromRole(ColorRole::Secondary, 0.14F), colorSpecFromRole(ColorRole::Secondary), scale
      ));
    }
    text->addChild(std::move(titleRow));

    std::string detail = binding.action;
    if (binding.hasRelease()) {
      detail += "  ·  release: " + *binding.release;
    }
    if (!binding.repeat) {
      detail += "  ·  no repeat";
    }
    if (binding.allowWhenLocked) {
      detail += "  ·  when locked";
    }
    if (binding.allowWhenInhibited) {
      detail += "  ·  when inhibited";
    }
    if (binding.cooldownMs.has_value()) {
      detail += "  ·  cooldown " + std::to_string(*binding.cooldownMs) + " ms";
    }
    if (!detail.empty()) {
      text->addChild(makeLabel(
          detail, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    if (shadowed) {
      text->addChild(makeLabel(
          binding.activeAction.empty()
              ? "Umbriel is using the inherited action. This chord is also defined in config.toml or a later include."
              : "Umbriel is using \"" + binding.activeAction
                    + "\". This chord is also defined in config.toml or a later include.",
          Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Error)
      ));
    }
    top->addChild(std::move(text));

    if (binding.managed && binding.keyboardEditable) {
      const std::optional<KeyChord> chord = keybinds::parseChord(binding.chord, m_keybindModKey);
      top->addChild(ui::keybindRecorder({
          .chord = chord,
          .scale = scale,
          .unsetPlaceholder = "Rebind",
          .recordingPlaceholder = "Press keys…",
          .modifierPolicy = ModifierPolicy::Optional,
          .width = 180.0F * scale,
          .onCommit =
              [this, binding](KeyChord value) {
                commitKeybindChord(binding, keybinds::formatChord(value, m_keybindModKey));
              },
          .onReject = [this](KeybindRejection) {
            m_keybindNotice = "That chord cannot be captured as a global keybind.";
            m_keybindNoticeError = true;
            requestRebuild();
          },
          .configure =
              [this](KeybindRecorder& recorder) {
                recorder.setAllowSuper(true);
                recorder.setEscapeCancels(true);
                recorder.setOnRecordingChanged([this](bool recording) { setKeybindRecording(recording); });
              },
      }));
    } else {
      top->addChild(makeBadge(
          binding.chord, colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.7F),
          colorSpecFromRole(ColorRole::OnSurface), scale
      ));
    }

    if (binding.managed && !shadowed) {
      top->addChild(ui::button({
          .text = "Edit",
          .fontSize = Style::fontSizeMini * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick =
              [this, chord = binding.chord, action = binding.action]() {
                m_editingKeybindChord = chord;
                m_editingKeybindAction = action;
                requestRebuild();
              },
      }));
    }
    if (binding.managed) {
      top->addChild(ui::button({
          .glyph = "trash",
          .fontSize = Style::fontSizeMini * scale,
          .glyphSize = Style::fontSizeBody * scale,
          .variant = ButtonVariant::Ghost,
          .tooltip = "Remove managed override",
          .minWidth = Style::controlHeightSm * scale,
          .minHeight = Style::controlHeightSm * scale,
          .padding = Style::spaceXs * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick = [this, chord = binding.chord]() { deleteKeybind(chord); },
      }));
    }
    row->addChild(std::move(top));

    if (binding.managed && !shadowed && m_editingKeybindChord == binding.chord) {
      auto editRow = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceXs * scale,
          .fillWidth = true,
      });
      editRow->addChild(ui::input({
          .out = &m_keybindEditInput,
          .value = m_editingKeybindAction,
          .placeholder = "Action or command",
          .fontSize = Style::fontSizeCaption * scale,
          .controlHeight = Style::controlHeightSm * scale,
          .horizontalPadding = Style::spaceSm * scale,
          .clearButtonEnabled = true,
          .height = Style::controlHeightSm * scale,
          .flexGrow = 1.0F,
          .onChange = [this](const std::string& value) { m_editingKeybindAction = value; },
      }));
      editRow->addChild(ui::button({
          .text = "Save",
          .fontSize = Style::fontSizeMini * scale,
          .variant = ButtonVariant::Primary,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick =
              [this, chord = binding.chord]() {
                const std::string value =
                    m_keybindEditInput != nullptr ? m_keybindEditInput->value() : m_editingKeybindAction;
                commitKeybindAction(chord, value);
              },
      }));
      editRow->addChild(ui::button({
          .text = "Cancel",
          .fontSize = Style::fontSizeMini * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick =
              [this]() {
                m_editingKeybindChord.clear();
                m_editingKeybindAction.clear();
                requestRebuild();
              },
      }));
      row->addChild(std::move(editRow));
    }

    groupBody->addChild(std::move(row));
    groupBody->addChild(ui::separator({}));
  }

  addFooter();
  (void)renderer;
  return page;
}

