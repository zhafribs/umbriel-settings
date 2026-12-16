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
  const bool compositorOverridden = m_store.contains("general.mod_key") || m_store.contains("general.xwayland");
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
    std::size_t selected = 0;
    if (modKey.has_value() && !modKey->empty()) {
      selected = StringUtils::equalsInsensitive(*modKey, "alt") ? 2 : 1;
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
        "Modifier key", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    text->addChild(ui::label({
        .text = "The key represented by Mod in keybinds. Automatic removes the managed override and follows "
                "the base config or Umbriel's default.",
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
    actions->addChild(ui::segmented({
        .options = std::vector<ui::SegmentedOption>{
            {.label = "Automatic"},
            {.label = "Super"},
            {.label = "Alt"},
        },
        .selectedIndex = selected,
        .fontSize = Style::fontSizeCaption * scale,
        .scale = scale,
        .compact = true,
        .enabled = m_store.loaded(),
        .onChange = [this](std::size_t index) {
          setModKey(index == 0 ? std::string_view{} : index == 1 ? std::string_view("Super") : std::string_view("Alt"));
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

