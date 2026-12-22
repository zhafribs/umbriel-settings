#include "app/window_internal.h"

using namespace settings_ui;

void SettingsWindow::addGeneralNotice(Flex& parent, float scale) {
  const bool storesLoaded = m_store.loaded() && m_outputsStore.loaded();
  if (m_applyNotice.empty() && storesLoaded) {
    return;
  }
  std::string loadError;
  if (!m_storeError.empty()) {
    loadError = m_storeError;
  } else if (!m_store.loadError().empty()) {
    loadError = m_store.loadError();
  } else if (!m_outputsStoreError.empty()) {
    loadError = m_outputsStoreError;
  } else {
    loadError = m_outputsStore.loadError();
  }
  const std::string message = m_applyNotice.empty() ? loadError : m_applyNotice;
  if (message.empty() && storesLoaded) {
    return;
  }
  const bool loadFailure = !storesLoaded;
  const bool error = m_applyNoticeError || loadFailure;
  auto notice = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceXs * scale,
      .padding = Style::spaceMd * scale,
      .fill = error ? colorSpecFromRole(ColorRole::ErrorContainer, 0.55F)
                    : colorSpecFromRole(ColorRole::PrimaryContainer, 0.45F),
      .radius = Style::scaledRadiusMd(scale),
      .border = error ? colorSpecFromRole(ColorRole::Error, 0.55F)
                      : colorSpecFromRole(ColorRole::Primary, 0.35F),
      .borderWidth = Style::borderWidth,
  });
  notice->addChild(makeLabel(
      loadFailure ? "Could not load the managed settings file"
                  : m_applyNoticeError ? "Could not apply changes" : "Settings status",
      Style::fontSizeBody * scale,
      error ? colorSpecFromRole(ColorRole::OnErrorContainer)
            : colorSpecFromRole(ColorRole::OnPrimaryContainer),
      FontWeight::Bold
  ));
  notice->addChild(makeLabel(
      message, Style::fontSizeCaption * scale,
      error ? colorSpecFromRole(ColorRole::OnErrorContainer)
            : colorSpecFromRole(ColorRole::OnPrimaryContainer)
  ));
  if (loadFailure) {
    auto actions = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    actions->addChild(ui::spacer());
    actions->addChild(ui::button({
        .text = "Reload",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Primary,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceMd * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [this]() { reloadManagedStore(); },
    }));
    notice->addChild(std::move(actions));
  }
  parent.addChild(std::move(notice));
}


void SettingsWindow::addGeneralToggle(
    Flex& parent, std::string_view path, std::string_view title, std::string_view description, bool value, float scale
) {
  const bool overridden = m_store.contains(path);
  if (m_showOverriddenOnly && !overridden) {
    return;
  }

  auto text = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceXs * scale,
      .flexGrow = 1.0F,
  });
  text->addChild(makeLabel(
      title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  text->addChild(ui::label({
      .text = std::string(description),
      .fontSize = Style::fontSizeCaption * scale,
      .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
      .maxLines = 5,
  }));

  auto actions = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
  });
  if (overridden) {
    actions->addChild(makeBadge(
        "Override", colorSpecFromRole(ColorRole::PrimaryContainer),
        colorSpecFromRole(ColorRole::OnPrimaryContainer), scale
    ));
    actions->addChild(ui::button({
        .text = "Reset",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Ghost,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .styleRadius = Style::radiusMd,
        .styleRadiusScale = scale,
        .onClick = [this, path = std::string(path)]() {
          (void)m_store.remove(path);
          m_applyNotice.clear();
          m_applyNoticeError = false;
          requestRebuild();
        },
    }));
  }
  actions->addChild(ui::toggle({
      .checked = value,
      .enabled = m_store.loaded(),
      .scale = scale,
      .onChange = [this, path = std::string(path)](bool checked) { setGeneralBool(path, checked); },
  }));

  parent.addChild(ui::row(
      {
          .align = FlexAlign::Center,
          .justify = FlexJustify::SpaceBetween,
          .gap = Style::spaceSm * scale,
          .paddingV = 2.0F * scale,
          .minHeight = Style::controlHeight * scale,
          .fillWidth = true,
      },
      std::move(text), std::move(actions)
  ));
}

std::unique_ptr<Node> SettingsWindow::buildGeneralPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "adjustments", "General",
      "Session defaults that Umbriel reads at startup or on reload. Changes are staged here, validated with "
      "`umbriel config validate`, then written to the managed override file.",
      scale
  ));

  Flex* pillRow = addPillRow(header, scale);
  auto& expanded = expandedSections(Page::General, "compositor");
  const bool compositorOverridden = m_store.contains("general.mod_key") || m_store.contains("general.xwayland")
      || m_store.contains("general.xwayland_primary_output");
  const bool startupOverridden = m_store.contains("general.show_cheatsheet")
      || m_store.contains("general.focus_on_activate")
      || m_store.contains("general.attach_modal_dialogs")
      || m_store.contains("general.honor_restored_maximize");
  const bool syncOverridden = m_store.contains("general.xwayland_native_resolution")
      || m_store.contains("general.xwayland_xsettings")
      || m_store.contains("general.nvidia_sync_workaround");
  const bool showCompositor = !m_showOverriddenOnly || compositorOverridden;
  const bool showStartup = !m_showOverriddenOnly || startupOverridden;
  const bool showSync = !m_showOverriddenOnly || syncOverridden;
  Flex* compositor = showCompositor
      ? addPageSection(*page, pillRow, "Compositor", "compositor", expanded, scale, true)
      : nullptr;

  if (compositor != nullptr && (!m_showOverriddenOnly || m_store.contains("general.mod_key"))) {
    const bool overridden = m_store.contains("general.mod_key");
    const std::optional<std::string> modKey = effectiveModKey();
    std::vector<std::string> modValues = {"Super", "Alt", "Ctrl", "Shift"};
    if (const schema::Option* option = m_schema.find("general.mod_key");
        option != nullptr && !option->values.empty()) {
      modValues = option->values;
    }
    if (modKey.has_value() && !modKey->empty()
        && std::ranges::none_of(modValues, [&modKey](const std::string& value) {
          return StringUtils::equalsInsensitive(value, *modKey);
        })) {
      modValues.push_back(*modKey);
    }
    std::vector<std::string> modOptions = {"Automatic"};
    std::size_t selectedMod = 0;
    for (std::size_t i = 0; i < modValues.size(); ++i) {
      modOptions.push_back(modValues[i]);
      if (modKey.has_value() && !modKey->empty() && StringUtils::equalsInsensitive(modValues[i], *modKey)) {
        selectedMod = i + 1;
      }
    }

    auto row = ui::row({
        .align = FlexAlign::Center,
        .justify = FlexJustify::SpaceBetween,
        .gap = Style::spaceSm * scale,
        .paddingV = 2.0F * scale,
        .minHeight = Style::controlHeight * scale,
        .fillWidth = true,
    });
    auto text = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .flexGrow = 1.0F,
    });
    text->addChild(makeLabel(
        "Mod key", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    text->addChild(ui::label({
        .text = "Mod in keybinds is a placeholder, not a physical key. For example, Mod+T uses this "
                "modifier. Automatic lets Umbriel choose: Super in a normal session, Alt when nested. "
                "Active now: "
            + (modKey.has_value() && !modKey->empty() ? *modKey : std::string("Automatic")),
        .fontSize = Style::fontSizeCaption * scale,
        .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
        .maxLines = 5,
    }));
    row->addChild(std::move(text));

    auto actions = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
    });
    if (overridden) {
      actions->addChild(makeBadge(
          "Override", colorSpecFromRole(ColorRole::PrimaryContainer),
          colorSpecFromRole(ColorRole::OnPrimaryContainer), scale
      ));
      actions->addChild(ui::button({
          .text = "Reset",
          .fontSize = Style::fontSizeCaption * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .styleRadius = Style::radiusMd,
          .styleRadiusScale = scale,
          .onClick = [this]() { setModKey({}); },
      }));
    }
    const std::vector<std::string> choices = modValues;
    actions->addChild(ui::select({
        .options = modOptions,
        .selectedIndex = selectedMod,
        .fontSize = Style::fontSizeBody * scale,
        .controlHeight = Style::controlHeight * scale,
        .glyphSize = Style::fontSizeBody * scale,
        .enabled = m_store.loaded(),
        .width = 190.0F * scale,
        .height = Style::controlHeight * scale,
        .onSelectionChanged = [this, choices](std::size_t index, std::string_view /*label*/) {
          if (index == 0 || index > choices.size()) {
            setModKey({});
          } else {
            setModKey(choices[index - 1]);
          }
        },
    }));
    row->addChild(std::move(actions));
    compositor->addChild(std::move(row));
  }

  if (compositor != nullptr) {
    addGeneralToggle(
        *compositor, "general.xwayland", "Xwayland",
        "Start Xwayland lazily for X11 applications. Changes require a compositor restart.",
        effectiveGeneralBool("general.xwayland", true), scale
    );
    if (!m_showOverriddenOnly || m_store.contains("general.xwayland_primary_output")) {
      const bool overridden = m_store.contains("general.xwayland_primary_output");
      std::string value;
      if (const toml::node* node = m_store.get("general.xwayland_primary_output"); node != nullptr) {
        value = node->value<std::string>().value_or("");
      } else {
        value = generalValues().xwaylandPrimaryOutput;
      }
      auto row = ui::row({
          .align = FlexAlign::Center,
          .justify = FlexJustify::SpaceBetween,
          .gap = Style::spaceSm * scale,
          .paddingV = 2.0F * scale,
          .minHeight = Style::controlHeight * scale,
          .fillWidth = true,
      });
      auto text = ui::column({
          .align = FlexAlign::Stretch,
          .gap = Style::spaceXs * scale,
          .flexGrow = 1.0F,
      });
      text->addChild(makeLabel(
          "Primary Xwayland output", Style::fontSizeBody * scale,
          colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      text->addChild(makeLabel(
          "Output name Xwayland treats as primary; Automatic uses the compositor default.",
          Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      row->addChild(std::move(text));
      auto actions = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceSm * scale,
      });
      if (overridden) {
        actions->addChild(ui::button({
            .text = "Reset",
            .fontSize = Style::fontSizeCaption * scale,
            .variant = ButtonVariant::Ghost,
            .minHeight = Style::controlHeightSm * scale,
            .paddingV = Style::spaceXs * scale,
            .paddingH = Style::spaceSm * scale,
            .styleRadius = Style::radiusMd,
            .styleRadiusScale = scale,
            .onClick = [this]() {
              if (!m_store.loaded()) {
                return;
              }
              (void)m_store.remove("general.xwayland_primary_output");
              m_applyNotice.clear();
              m_applyNoticeError = false;
              requestRebuild();
            },
        }));
      }
      std::vector<std::string> outputChoices;
      for (const umbriel::Output& output : m_state.outputs) {
        outputChoices.push_back(output.name);
      }
      if (!value.empty()
          && std::ranges::none_of(outputChoices, [&value](const std::string& name) {
            return StringUtils::equalsInsensitive(name, value);
          })) {
        outputChoices.push_back(value);
      }
      std::vector<std::string> outputOptions = {"Automatic"};
      std::size_t selectedOutput = 0;
      for (std::size_t i = 0; i < outputChoices.size(); ++i) {
        outputOptions.push_back(outputChoices[i]);
        if (!value.empty() && StringUtils::equalsInsensitive(outputChoices[i], value)) {
          selectedOutput = i + 1;
        }
      }
      actions->addChild(ui::select({
          .options = outputOptions,
          .selectedIndex = selectedOutput,
          .fontSize = Style::fontSizeBody * scale,
          .controlHeight = Style::controlHeight * scale,
          .glyphSize = Style::fontSizeBody * scale,
          .enabled = m_store.loaded(),
          .width = 190.0F * scale,
          .height = Style::controlHeight * scale,
          .onSelectionChanged = [this, outputChoices](std::size_t index, std::string_view /*label*/) {
            if (!m_store.loaded()) {
              return;
            }
            if (index == 0 || index > outputChoices.size()) {
              (void)m_store.remove("general.xwayland_primary_output");
            } else {
              m_store.setString("general.xwayland_primary_output", outputChoices[index - 1]);
            }
            m_applyNotice.clear();
            m_applyNoticeError = false;
            requestRebuild();
          },
      }));
      row->addChild(std::move(actions));
      compositor->addChild(std::move(row));
    }
  }

  Flex* startup = showStartup
      ? addPageSection(*page, pillRow, "Startup and focus", "startup-focus", expanded, scale, true)
      : nullptr;
  if (startup != nullptr) {
    addGeneralToggle(
        *startup, "general.show_cheatsheet", "Show keybind cheatsheet",
        "Open the cheatsheet when Umbriel starts.", effectiveGeneralBool("general.show_cheatsheet", true), scale
    );
    addGeneralToggle(
        *startup, "general.focus_on_activate", "Focus on activation",
        "Let application activation requests focus and reveal their target window.",
        effectiveGeneralBool("general.focus_on_activate", false), scale
    );
    addGeneralToggle(
        *startup, "general.attach_modal_dialogs", "Attach modal dialogs",
        "Keep dialogs on top of their parent window and move them together.",
        effectiveGeneralBool("general.attach_modal_dialogs", true), scale
    );
    addGeneralToggle(
        *startup, "general.honor_restored_maximize", "Honor restored maximize",
        "Accept maximize requests made while a window is opening.",
        effectiveGeneralBool("general.honor_restored_maximize", false), scale
    );
  }

  if (m_showAdvanced && showSync) {
    Flex* advanced = addPageSection(*page, pillRow, "Xwayland and synchronization", "xwayland-sync", expanded, scale, true);
    addGeneralToggle(
        *advanced, "general.xwayland_native_resolution", "Xwayland native resolution",
        "Show X11 applications the physical resolution on scaled outputs. Changes require a restart.",
        effectiveGeneralBool("general.xwayland_native_resolution", false), scale
    );
    addGeneralToggle(
        *advanced, "general.xwayland_xsettings", "Xwayland XSETTINGS",
        "Announce scale and cursor settings to X11 applications.",
        effectiveGeneralBool("general.xwayland_xsettings", true), scale
    );
    addGeneralToggle(
        *advanced, "general.nvidia_sync_workaround", "NVIDIA synchronization workaround",
        "Wait for GPU completion on composed NVIDIA outputs without explicit synchronization.",
        effectiveGeneralBool("general.nvidia_sync_workaround", true), scale
    );
  }

  Flex* events = addPageSection(
      *page, pillRow, "Events & screencast", "events-screencast", expanded, scale, true
  );
  const auto addGeneralString = [&](std::string_view path, std::string_view title, std::string_view description,
                                    std::string_view placeholder) {
    if (m_showOverriddenOnly && !m_store.contains(path)) {
      return;
    }
    const bool overridden = m_store.contains(path);
    std::string value;
    if (const toml::node* node = m_store.get(path); node != nullptr) {
      value = node->value<std::string>().value_or("");
    }
    auto row = ui::row({
        .align = FlexAlign::Center,
        .justify = FlexJustify::SpaceBetween,
        .gap = Style::spaceSm * scale,
        .paddingV = 2.0F * scale,
        .minHeight = Style::controlHeight * scale,
        .fillWidth = true,
    });
    auto text = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .flexGrow = 1.0F,
    });
    text->addChild(makeLabel(title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface),
                             FontWeight::Bold));
    text->addChild(makeLabel(description, Style::fontSizeCaption * scale,
                             colorSpecFromRole(ColorRole::OnSurfaceVariant)));
    row->addChild(std::move(text));
    auto actions = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
    });
    if (overridden) {
      actions->addChild(ui::button({
          .text = "Reset",
          .fontSize = Style::fontSizeCaption * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .styleRadius = Style::radiusMd,
          .styleRadiusScale = scale,
          .onClick = [this, path = std::string(path)]() {
            if (!m_store.loaded()) {
              return;
            }
            (void)m_store.remove(path);
            m_applyNotice.clear();
            m_applyNoticeError = false;
            requestRebuild();
          },
      }));
    }
    actions->addChild(ui::input({
        .value = value,
        .placeholder = std::string(placeholder),
        .fontSize = Style::fontSizeBody * scale,
        .controlHeight = Style::controlHeight * scale,
        .horizontalPadding = Style::spaceSm * scale,
        .clearButtonEnabled = true,
        .width = 250.0F * scale,
        .height = Style::controlHeight * scale,
        .onSubmit = [this, path = std::string(path)](const std::string& next) {
          if (!m_store.loaded()) {
            return;
          }
          const std::string trimmed = StringUtils::trim(next);
          if (trimmed.empty()) {
            (void)m_store.remove(path);
          } else {
            m_store.setString(path, trimmed);
          }
          m_applyNotice.clear();
          m_applyNoticeError = false;
          requestRebuild();
        },
        .submitOnFocusLoss = true,
    }));
    row->addChild(std::move(actions));
    events->addChild(std::move(row));
  };
  addGeneralString(
      "events.lid_close", "Lid close command",
      "Command run when the laptop lid closes. Empty uses the Umbriel default.", "e.g. lock-session"
  );
  addGeneralString(
      "events.lid_open", "Lid open command",
      "Command run when the laptop lid opens. Empty uses the Umbriel default.", "e.g. spawn notifications"
  );
  {
    const bool overridden = m_store.contains("screencast.disable_dynamic_confirmation");
    bool value = false;
    if (const toml::node* node = m_store.get("screencast.disable_dynamic_confirmation"); node != nullptr) {
      value = node->value<bool>().value_or(false);
    }
    if (!m_showOverriddenOnly || overridden) {
      auto row = ui::row({
          .align = FlexAlign::Center,
          .justify = FlexJustify::SpaceBetween,
          .gap = Style::spaceSm * scale,
          .paddingV = 2.0F * scale,
          .minHeight = Style::controlHeight * scale,
          .fillWidth = true,
      });
      auto text = ui::column({
          .align = FlexAlign::Stretch,
          .gap = Style::spaceXs * scale,
          .flexGrow = 1.0F,
      });
      text->addChild(makeLabel(
          "Disable dynamic confirmation", Style::fontSizeBody * scale,
          colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      text->addChild(makeLabel(
          "Skip the confirmation prompt for dynamic screencast sessions.",
          Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      row->addChild(std::move(text));
      auto actions = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceSm * scale,
      });
      if (overridden) {
        actions->addChild(ui::button({
            .text = "Reset",
            .fontSize = Style::fontSizeCaption * scale,
            .variant = ButtonVariant::Ghost,
            .minHeight = Style::controlHeightSm * scale,
            .paddingV = Style::spaceXs * scale,
            .paddingH = Style::spaceSm * scale,
            .styleRadius = Style::radiusMd,
            .styleRadiusScale = scale,
            .onClick = [this]() {
              if (!m_store.loaded()) {
                return;
              }
              (void)m_store.remove("screencast.disable_dynamic_confirmation");
              m_applyNotice.clear();
              m_applyNoticeError = false;
              requestRebuild();
            },
        }));
      }
      actions->addChild(ui::toggle({
          .checked = value,
          .scale = scale,
          .onChange = [this](bool next) {
            if (!m_store.loaded()) {
              return;
            }
            m_store.setBool("screencast.disable_dynamic_confirmation", next);
            m_applyNotice.clear();
            m_applyNoticeError = false;
            requestRebuild();
          },
      }));
      row->addChild(std::move(actions));
      events->addChild(std::move(row));
    }
  }

  if (!showCompositor && !showStartup && !(m_showAdvanced && showSync)) {
    Flex* empty = addSection(*page, "No overridden settings", scale);
    empty->addChild(makeLabel(
        "No General settings are overridden in umbriel-settings.toml.",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }

  (void)renderer;
  return page;
}

