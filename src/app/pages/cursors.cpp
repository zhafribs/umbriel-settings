#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildCursorsPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "mouse-2", "Cursors",
      "Umbriel owns the live cursor through [input.cursor]. GTK settings and GSettings are synced so desktop "
      "applications follow the same theme and size.",
      scale
  ));

  Flex* pillRow = m_searchQuery.empty() ? addPillRow(header, scale) : nullptr;
  auto& expanded = m_pageExpandedSections[Page::Cursors];
  settings::Store savedCursorStore;
  bool savedCursorLoaded = false;
  if (!m_store.path().empty()) {
    savedCursorStore.setPath(m_store.path());
    savedCursorLoaded = savedCursorStore.load();
  }
  const cursors::Effective effective = cursors::effective(
      m_store, m_state, savedCursorLoaded ? &savedCursorStore : nullptr
  );
  const std::vector<cursors::Target> detectedTargets = cursors::targets();
  const bool gsettingsAvailable = gsettings::available("org.gnome.desktop.interface", "cursor-theme");
  const std::string query = m_searchQuery;
  const auto knownTheme = [this](std::string_view id) {
    return std::ranges::any_of(m_cursorThemes, [id](const cursor_theme::Theme& theme) { return theme.id == id; });
  };
  const auto matches = [&query](std::string_view id, std::string_view name) {
    return query.empty() || StringUtils::containsInsensitive(id, query)
        || StringUtils::containsInsensitive(name, query);
  };
  const bool systemDefaultSelected = m_cursorDraft.resetAll || m_cursorDraft.resetTheme
      || (m_cursorDraft.theme.empty() && m_cursorDraft.loadedTheme.empty());
  const auto systemDefaultLabel = [&]() {
    return m_cursorDraft.resetAll || m_cursorDraft.resetTheme || m_cursorDraft.theme.empty()
        ? std::string("System default")
        : m_cursorDraft.theme;
  };

  const auto makePreview = [&](std::string_view themeId, std::string_view name, float box,
                               int preferred) -> std::unique_ptr<Node> {
    const std::optional<std::filesystem::path> path = cursor_theme::findCursor(m_cursorThemes, themeId, name);
    if (path.has_value()) {
      if (const std::optional<cursor_theme::Image> image = cursor_theme::load(*path, preferred);
          image.has_value() && !image->rgba.empty() && image->width > 0 && image->height > 0) {
        return ui::image({
            .fit = ImageFit::Contain,
            .width = box,
            .height = box,
            .configure =
                [&renderer, data = image->rgba, width = image->width, height = image->height](Image& control) {
                  control.setSourceRaw(
                      renderer, data.data(), data.size(), width, height, width * 4, PixmapFormat::RGBA, true
                  );
                },
        });
      }
    }
    return ui::glyph({
        .glyph = "mouse",
        .glyphSize = box * 0.65F,
        .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
    });
  };

  const bool managedCursor = m_store.contains("input.cursor.theme")
      || m_store.contains("input.cursor.size");
  Flex* status = addStatusSection(*page, pillRow, "Status", scale);
  addStatusRow(*status, "Selected theme", systemDefaultLabel(), scale);
  addStatusRow(
      *status, "Live theme", effective.liveTheme.empty() ? "System default" : effective.liveTheme, scale
  );
  addStatusRow(*status, "Live theme source", effective.liveThemeSource, scale);
  addStatusRow(*status, "Selected size", std::to_string(m_cursorDraft.size) + " px", scale);
  addStatusRow(
      *status, "Live size", std::to_string(effective.liveSize) + " px  ·  " + effective.liveSizeSource,
      scale, true
  );
  addStatusRow(
      *status, "Managed override", managedCursor ? "Yes" : "No", scale
  );
  if (m_cursorDraft.size != m_cursorDraft.loadedSize) {
    addStatusRow(*status, "Size edit", "Staged", scale);
  }
  if (effective.themeShadowed) {
    addStatusRow(*status, "Theme override", "Not active — saved but the live value comes from elsewhere", scale, true);
  }
  if (effective.sizeShadowed) {
    addStatusRow(*status, "Size override", "Not active — saved but the live value comes from elsewhere", scale, true);
  }
  addStatusRow(*status, "Themes found", std::to_string(m_cursorThemes.size()), scale);
  addStatusRow(*status, "GSettings", gsettingsAvailable ? "Available" : "Unavailable", scale);
  addStatusRow(*status, "Catalog", m_cursorThemesLoaded ? "Loaded" : "Not scanned", scale);
  if (!m_cursorError.empty()) {
    addStatusRow(*status, "Scan", m_cursorError, scale, true);
  }
  for (const cursors::Target& target : detectedTargets) {
    addStatusRow(
        *status, target.label, target.path.string() + (target.exists ? "" : "  (will create)"), scale, true
    );
  }
  status->addChild(makeLabel(
      "Umbriel exports XCURSOR_THEME and XCURSOR_SIZE at startup. Already-running Qt/X11/libXcursor "
      "applications may keep the old environment until Umbriel restarts.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  if (effective.themeShadowed || effective.sizeShadowed) {
    auto warning = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .padding = Style::spaceMd * scale,
        .fill = colorSpecFromRole(ColorRole::ErrorContainer, 0.45F),
        .radius = Style::scaledRadiusMd(scale),
        .border = colorSpecFromRole(ColorRole::Error, 0.45F),
        .borderWidth = Style::borderWidth,
    });
    warning->addChild(makeLabel(
        "Managed cursor values are saved but not active",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnErrorContainer), FontWeight::Bold
    ));
    warning->addChild(makeLabel(
        "The base configuration or the file that owns the live cursor sets a different value. Edit that "
        "file to change the live cursor; the managed Umbriel values remain stored here.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnErrorContainer)
    ));
    status->addChild(std::move(warning));
  }
  auto rescanRow = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  rescanRow->addChild(ui::spacer());
  rescanRow->addChild(ui::button({
      .text = "Refresh",
      .fontSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Outline,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() {
        refreshEnvironment();
        reloadCursorThemes();
        requestRebuild();
      },
  }));
  status->addChild(std::move(rescanRow));

  Flex* themesSection = addPageSection(*page, pillRow, "Cursor themes", "themes", expanded, scale, m_searchQuery.empty());
  themesSection->addChild(makeLabel(
      "Selecting a theme writes Umbriel [input.cursor], GTK cursor keys, and the GSettings cursor theme.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  auto defaultRow = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .paddingV = Style::spaceXs * scale,
      .fillWidth = true,
  });
  defaultRow->addChild(ui::radioButton({
      .checked = systemDefaultSelected,
      .scale = scale,
      .onChange =
          [this](bool checked) {
            if (!checked) {
              return;
            }
            m_cursorDraft.resetThemeOnly();
            m_applyNotice.clear();
            m_applyNoticeError = false;
            requestRebuild();
          },
  }));
  auto defaultText = ui::column({
      .align = FlexAlign::Stretch,
      .gap = 1.0F * scale,
      .flexGrow = 1.0F,
  });
  defaultText->addChild(makeLabel(
      "System default", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  defaultText->addChild(makeLabel(
      "Remove the managed cursor theme and reset GSettings, keeping the selected size.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  defaultRow->addChild(std::move(defaultText));
  themesSection->addChild(std::move(defaultRow));
  themesSection->addChild(ui::separator({}));

  const auto addThemeRow = [&](const cursor_theme::Theme* /*theme*/, std::string_view id, std::string_view name,
                               bool missing) {
    auto row = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .paddingV = Style::spaceXs * scale,
        .fillWidth = true,
    });
    const bool current = id == effective.liveTheme;
    const bool staged = id == m_cursorDraft.theme && m_cursorDraft.theme != m_cursorDraft.loadedTheme;
    row->addChild(ui::radioButton({
        .checked = !m_cursorDraft.resetAll && !m_cursorDraft.resetTheme && m_cursorDraft.theme == id,
        .enabled = !missing,
        .scale = scale,
        .onChange =
            [this, id = std::string(id), missing](bool checked) {
              if (!checked || missing) {
                return;
              }
              if (m_cursorDraft.resetAll) {
                m_cursorDraft.size = m_cursorDraft.loadedSize;
              }
              m_cursorDraft.theme = id;
              m_cursorDraft.resetTheme = false;
              m_cursorDraft.resetAll = false;
              m_applyNotice.clear();
              m_applyNoticeError = false;
              requestRebuild();
            },
    }));

    auto preview = ui::row({
        .align = FlexAlign::Center,
        .gap = 2.0F * scale,
    });
    static constexpr std::string_view kPreviewCursors[] = {"left_ptr", "xterm", "hand2", "watch"};
    for (const std::string_view cursorName : kPreviewCursors) {
      preview->addChild(makePreview(missing ? std::string_view{} : id, cursorName, 24.0F * scale, 24));
    }
    row->addChild(std::move(preview));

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
        name.empty() ? id : name, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface),
        FontWeight::Bold
    ));
    if (current) {
      titleRow->addChild(makeBadge(
          "Current", colorSpecFromRole(ColorRole::Primary, 0.16F), colorSpecFromRole(ColorRole::Primary), scale
      ));
    }
    if (staged) {
      titleRow->addChild(makeBadge(
          "Staged", colorSpecFromRole(ColorRole::Secondary, 0.16F), colorSpecFromRole(ColorRole::Secondary), scale
      ));
    }
    if (effective.themeShadowed && id == m_cursorDraft.theme) {
      titleRow->addChild(makeBadge(
          "Not active", colorSpecFromRole(ColorRole::ErrorContainer, 0.3F),
          colorSpecFromRole(ColorRole::Error), scale
      ));
    }
    if (missing) {
      titleRow->addChild(makeBadge(
          "Missing", colorSpecFromRole(ColorRole::ErrorContainer, 0.3F), colorSpecFromRole(ColorRole::Error), scale
      ));
    }
    text->addChild(std::move(titleRow));
    text->addChild(makeLabel(id, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
    row->addChild(std::move(text));
    themesSection->addChild(std::move(row));
    themesSection->addChild(ui::separator({}));
  };

  std::vector<std::string> missingIds;
  if (!effective.liveTheme.empty() && !knownTheme(effective.liveTheme)) {
    missingIds.push_back(effective.liveTheme);
  }
  if (!m_cursorDraft.theme.empty() && !knownTheme(m_cursorDraft.theme)
      && std::ranges::find(missingIds, m_cursorDraft.theme) == missingIds.end()) {
    missingIds.push_back(m_cursorDraft.theme);
  }
  std::size_t missingShown = 0;
  for (const std::string& id : missingIds) {
    if (matches(id, id)) {
      addThemeRow(nullptr, id, id, true);
      ++missingShown;
    }
  }

  std::vector<const cursor_theme::Theme*> visibleThemes;
  visibleThemes.reserve(m_cursorThemes.size());
  for (const cursor_theme::Theme& theme : m_cursorThemes) {
    if (!matches(theme.id, theme.name.empty() ? theme.id : theme.name)) {
      continue;
    }
    visibleThemes.push_back(&theme);
  }
  std::ranges::sort(visibleThemes, [&effective, this](const cursor_theme::Theme* lhs, const cursor_theme::Theme* rhs) {
    const bool lhsCurrent = lhs->id == effective.liveTheme;
    const bool rhsCurrent = rhs->id == effective.liveTheme;
    if (lhsCurrent != rhsCurrent) {
      return lhsCurrent;
    }
    const bool lhsStaged = lhs->id == m_cursorDraft.theme && lhs->id != effective.liveTheme;
    const bool rhsStaged = rhs->id == m_cursorDraft.theme && rhs->id != effective.liveTheme;
    if (lhsStaged != rhsStaged) {
      return lhsStaged;
    }
    const std::string lhsName = StringUtils::toLower(lhs->name.empty() ? lhs->id : lhs->name);
    const std::string rhsName = StringUtils::toLower(rhs->name.empty() ? rhs->id : rhs->name);
    if (lhsName != rhsName) {
      return lhsName < rhsName;
    }
    return lhs->id < rhs->id;
  });
  for (const cursor_theme::Theme* theme : visibleThemes) {
    addThemeRow(theme, theme->id, theme->name.empty() ? theme->id : theme->name, false);
  }

  if (visibleThemes.empty() && missingShown == 0) {
    Flex* empty = addSection(*page, "No cursor themes", scale);
    const std::string emptyMessage = !query.empty() ? "No cursor themes match \"" + query + "\"."
        : (m_cursorThemes.empty() ? (m_cursorError.empty() ? "No cursor themes were found." : m_cursorError)
                                  : "No visible cursor themes.");
    empty->addChild(makeLabel(
        emptyMessage, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    empty->addChild(makeLabel(
        "Searched paths:", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    for (const std::filesystem::path& directory : xdg::cursorSearchDirs()) {
      empty->addChild(makeLabel(
          "  " + directory.string(), Style::fontSizeCaption * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    auto actions = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    actions->addChild(ui::spacer());
    actions->addChild(ui::button({
        .text = "Refresh",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [this]() {
          refreshEnvironment();
          reloadCursorThemes();
          requestRebuild();
        },
    }));
    empty->addChild(std::move(actions));
  }

  Flex* sizeSection = addPageSection(*page, pillRow, "Size", "size", expanded, scale, m_searchQuery.empty());
  auto sizeRow = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  sizeRow->addChild(makeLabel(
      "Cursor size", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  sizeRow->addChild(ui::spacer());
  sizeRow->addChild(ui::stepper({
      .minValue = 1,
      .maxValue = 512,
      .step = 1,
      .value = m_cursorDraft.size,
      .scale = scale,
      .valueSuffix = " px",
      .width = 170.0F * scale,
      .onValueCommitted =
          [this](int value) {
            m_cursorDraft.setSize(std::clamp(value, 1, 512));
            m_applyNotice.clear();
            m_applyNoticeError = false;
            requestRebuild();
          },
  }));
  sizeSection->addChild(std::move(sizeRow));
  sizeSection->addChild(makeLabel(
      "Umbriel applies the managed size on config reload. GTK and GSettings receive the same value.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  Flex* previewSection = addPageSection(*page, pillRow, "Preview", "preview", expanded, scale, m_searchQuery.empty());
  const std::string previewTheme = m_cursorDraft.resetAll || m_cursorDraft.resetTheme || m_cursorDraft.theme.empty()
      ? effective.liveTheme
      : m_cursorDraft.theme;
  const int previewPixels = std::clamp(m_cursorDraft.size, 1, 256);
  const float previewBox = static_cast<float>(previewPixels) * scale;
  previewSection->addChild(makeLabel(
      "left_ptr · " + std::to_string(m_cursorDraft.size) + " px", Style::fontSizeCaption * scale,
      colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  auto preview = ui::row({
      .align = FlexAlign::Center,
      .justify = FlexJustify::Center,
      .gap = Style::spaceSm * scale,
      .padding = Style::spaceMd * scale,
      .fill = colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.35F),
      .radius = Style::scaledRadiusMd(scale),
      .fillWidth = true,
  });
  preview->addChild(makePreview(previewTheme, "left_ptr", std::max(previewBox, 32.0F * scale), m_cursorDraft.size));
  previewSection->addChild(std::move(preview));
  previewSection->addChild(makeLabel(
      "Large preview uses the selected size, with a minimum of 32 px and a maximum of 256 px for layout.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  Flex* integration = addSection(*page, "Apply", scale);
  addStatusRow(*integration, "Unapplied edits", hasPendingChanges() ? "Yes" : "No", scale);
  integration->addChild(makeLabel(
      "Reset Page stages removal of the managed Umbriel cursor keys, GTK keys, and GSettings values. Apply "
      "publishes Umbriel TOML when changed and updates GTK/GSettings externally.",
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
      .enabled = true,
      .variant = ButtonVariant::Outline,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() { resetCursorsPage(); },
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

