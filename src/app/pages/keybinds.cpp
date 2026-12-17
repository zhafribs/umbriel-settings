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
  std::vector<const keybinds::Binding*> visibleBindings;
  visibleBindings.reserve(m_keybinds.bindings.size());
  std::vector<std::string> groups;
  for (const keybinds::Binding& binding : m_keybinds.bindings) {
    if (m_showOverriddenOnly && !binding.managed) {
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
    if (groups.empty() || groups.back() != binding.group) {
      groups.push_back(binding.group);
    }
  }
  const std::string firstGroupKey = groups.empty() ? std::string{} : "group-" + groups.front();
  auto& expanded = expandedSections(Page::Keybinds, firstGroupKey);

  std::vector<const keybinds::Action*> unboundActions;
  if (!m_showOverriddenOnly) {
    for (const keybinds::Action& action : m_keybinds.unboundActions) {
      if (searching && !StringUtils::containsInsensitive(action.name, m_searchQuery)
          && !StringUtils::containsInsensitive(action.description, m_searchQuery)
          && !StringUtils::containsInsensitive(action.group, m_searchQuery)) {
        continue;
      }
      unboundActions.push_back(&action);
    }
  }

  if (!searching) {
  Flex* add = addSection(*page, "Add a keybind", scale);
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
  }

  const auto addUnboundActions = [&]() {
    if (unboundActions.empty()) {
      return;
    }
    const std::string title = "Unbound actions (" + std::to_string(unboundActions.size()) + ")";
    Flex* section = addPageSection(*page, pillRow, title, "unbound-actions", expanded, scale, !searching);
    section->addChild(makeLabel(
        "Umbriel actions no binding uses yet. Record a chord to bind one; it is saved as a managed override.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    for (const keybinds::Action* action : unboundActions) {
      auto row = ui::row({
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
      text->addChild(makeLabel(
          action->description.empty() ? action->name : action->description, Style::fontSizeBody * scale,
          colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      text->addChild(makeLabel(
          action->name + "  ·  " + action->group, Style::fontSizeCaption * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      row->addChild(std::move(text));
      row->addChild(ui::keybindRecorder({
          .chord = std::nullopt,
          .scale = scale,
          .unsetPlaceholder = "Bind chord",
          .recordingPlaceholder = "Press keys…",
          .modifierPolicy = ModifierPolicy::Optional,
          .width = 180.0F * scale,
          .onCommit =
              [this, name = action->name](KeyChord chord) {
                bindAvailableAction(name, keybinds::formatChord(chord, m_keybindModKey));
              },
          .onReject =
              [this](KeybindRejection) {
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
      section->addChild(std::move(row));
    }
  };

  if (m_keybinds.bindings.empty()) {
    Flex* empty = addSection(*page, "No bindings", scale);
    empty->addChild(makeLabel(
        m_keybinds.error.empty() ? "No keybinds were returned by Umbriel." : m_keybinds.error,
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    addUnboundActions();
    return page;
  }

  if (visibleBindings.empty()) {
    Flex* empty = addSection(*page, searching ? "No matches" : "No keybinds", scale);
    std::string message;
    if (searching) {
      message = "No keybinds match \"" + m_searchQuery + "\".";
    } else if (m_showOverriddenOnly) {
      message = "No managed keybinds yet. Add a new binding above, then press Apply.";
    } else {
      message = "No keybinds to show.";
    }
    empty->addChild(makeLabel(message, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
    addUnboundActions();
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
        .paddingV = 2.0F * scale,
        .minHeight = Style::controlHeight * scale,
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
    } else if (binding.managed) {
      titleRow->addChild(makeBadge(
          "Override", colorSpecFromRole(ColorRole::PrimaryContainer),
          colorSpecFromRole(ColorRole::OnPrimaryContainer), scale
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

    top->addChild(ui::button({
        .text = binding.managed ? "Edit" : "Override",
        .fontSize = Style::fontSizeMini * scale,
        .variant = ButtonVariant::Ghost,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this, binding]() {
              m_editingKeybindChord = binding.chord;
              m_editingKeybindAction = binding.action;
              m_editingKeybindRelease = binding.release.value_or("");
              m_editingKeybindSubmap = binding.submap.value_or("");
              requestRebuild();
            },
    }));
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

    if (!m_editingKeybindChord.empty() && m_editingKeybindChord == binding.chord) {
      auto editBox = ui::column({
          .align = FlexAlign::Stretch,
          .gap = Style::spaceXs * scale,
          .fillWidth = true,
      });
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
      editRow->addChild(ui::input({
          .out = &m_keybindEditReleaseInput,
          .value = m_editingKeybindRelease,
          .placeholder = "Release action (optional)",
          .fontSize = Style::fontSizeCaption * scale,
          .controlHeight = Style::controlHeightSm * scale,
          .horizontalPadding = Style::spaceSm * scale,
          .clearButtonEnabled = true,
          .height = Style::controlHeightSm * scale,
          .flexGrow = 1.0F,
          .onChange = [this](const std::string& value) { m_editingKeybindRelease = value; },
      }));
      editRow->addChild(ui::input({
          .out = &m_keybindEditSubmapInput,
          .value = m_editingKeybindSubmap,
          .placeholder = "Submap (optional)",
          .fontSize = Style::fontSizeCaption * scale,
          .controlHeight = Style::controlHeightSm * scale,
          .horizontalPadding = Style::spaceSm * scale,
          .clearButtonEnabled = true,
          .width = 130.0F * scale,
          .height = Style::controlHeightSm * scale,
          .onChange = [this](const std::string& value) { m_editingKeybindSubmap = value; },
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
                const std::string action =
                    m_keybindEditInput != nullptr ? m_keybindEditInput->value() : m_editingKeybindAction;
                const std::string release = m_keybindEditReleaseInput != nullptr
                    ? m_keybindEditReleaseInput->value()
                    : m_editingKeybindRelease;
                const std::string submap = m_keybindEditSubmapInput != nullptr
                    ? m_keybindEditSubmapInput->value()
                    : m_editingKeybindSubmap;
                commitKeybindAction(chord, action, release, submap);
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
                m_editingKeybindRelease.clear();
                m_editingKeybindSubmap.clear();
                requestRebuild();
              },
      }));
      editBox->addChild(std::move(editRow));

      const auto updateOptions = [this, binding](
                                     bool repeat, bool locked, bool inhibited,
                                     std::optional<int> cooldown
                                 ) {
        if (!m_store.loaded()) {
          return;
        }
        keybinds::Binding updated = binding;
        updated.repeat = repeat;
        updated.allowWhenLocked = locked;
        updated.allowWhenInhibited = inhibited;
        updated.cooldownMs = cooldown;
        updated.managed = true;
        keybinds::writeBinding(m_store, updated);
        m_keybindNotice = "Keybind options staged. Press Apply to write them to the managed settings file.";
        m_keybindNoticeError = false;
        reloadKeybinds();
        requestRebuild();
      };
      auto optionsRow = ui::row({
          .align = FlexAlign::Center,
          .wrap = true,
          .gap = Style::spaceMd * scale,
          .fillWidth = true,
      });
      const auto addOptionToggle = [&](std::string_view label, bool checked,
                                       std::function<void(bool)> onChange) {
        optionsRow->addChild(ui::checkbox({
            .checked = checked,
            .scale = scale,
            .onChange = std::move(onChange),
        }));
        optionsRow->addChild(makeLabel(
            label, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
        ));
      };
      addOptionToggle("Repeat", binding.repeat, [updateOptions, binding](bool value) {
        updateOptions(value, binding.allowWhenLocked, binding.allowWhenInhibited, binding.cooldownMs);
      });
      addOptionToggle("Allow when locked", binding.allowWhenLocked, [updateOptions, binding](bool value) {
        updateOptions(binding.repeat, value, binding.allowWhenInhibited, binding.cooldownMs);
      });
      addOptionToggle("Allow when inhibited", binding.allowWhenInhibited, [updateOptions, binding](bool value) {
        updateOptions(binding.repeat, binding.allowWhenLocked, value, binding.cooldownMs);
      });
      optionsRow->addChild(makeLabel(
          "Cooldown", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      optionsRow->addChild(ui::stepper({
          .minValue = 0,
          .maxValue = 60000,
          .step = 50,
          .value = binding.cooldownMs.value_or(0),
          .scale = scale,
          .valueSuffix = " ms",
          .width = 150.0F * scale,
          .onValueCommitted = [updateOptions, binding](int value) {
            updateOptions(
                binding.repeat, binding.allowWhenLocked, binding.allowWhenInhibited,
                value > 0 ? std::optional<int>(value) : std::nullopt
            );
          },
      }));
      editBox->addChild(std::move(optionsRow));
      row->addChild(std::move(editBox));
    }

    groupBody->addChild(std::move(row));
  }

  addUnboundActions();
  (void)renderer;
  return page;
}
