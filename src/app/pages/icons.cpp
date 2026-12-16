#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildIconsPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "apps", "Icons",
      "Icon themes are read from the XDG icon directories. Noctalia follows GSettings and GTK, while Qt and "
      "KDE configuration is kept in sync only when those environments are detected.",
      scale
  ));

  Flex* pillRow = m_searchQuery.empty() ? addPillRow(header, scale) : nullptr;
  auto& expanded = m_pageExpandedSections[Page::Icons];
  const icons::EffectiveTheme effective = icons::effectiveTheme(m_iconThemes);
  const std::vector<icons::Target> detectedTargets = icons::targets();
  const auto knownTheme = [this](std::string_view id) {
    return std::ranges::any_of(m_iconThemes, [id](const icon_theme::Theme& theme) { return theme.id == id; });
  };
  const std::string query = m_searchQuery;
  const auto matches = [&query](std::string_view id, std::string_view name) {
    return query.empty() || StringUtils::containsInsensitive(id, query)
        || StringUtils::containsInsensitive(name, query);
  };

  Flex* status = addStatusSection(*page, pillRow, "Status", scale);
  addStatusRow(
      *status, "Effective theme", effective.theme.empty() ? "System default" : effective.theme, scale
  );
  addStatusRow(*status, "Source", effective.source, scale);
  addStatusRow(*status, "Themes found", std::to_string(m_iconThemes.size()), scale);
  addStatusRow(*status, "Catalog", m_iconThemesLoaded ? "Loaded" : "Not scanned", scale);
  if (!m_iconsError.empty()) {
    addStatusRow(*status, "Scan", m_iconsError, scale, true);
  }
  for (const icons::Target& target : detectedTargets) {
    addStatusRow(
        *status, target.label, target.path.string() + (target.exists ? "" : "  (will create)"), scale, true
    );
  }
  status->addChild(makeLabel(
      "Noctalia uses the GTK/GSettings icon theme. Qt and KDE files are updated only when their configuration "
      "or platform integration is present.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  auto rescanRow = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  rescanRow->addChild(ui::spacer());
  rescanRow->addChild(ui::button({
      .text = "Rescan themes",
      .fontSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Outline,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() { reloadIconThemes(); requestRebuild(); },
  }));
  status->addChild(std::move(rescanRow));

  Flex* themesSection = addPageSection(*page, pillRow, "Icon themes", "themes", expanded, scale, m_searchQuery.empty());
  themesSection->addChild(makeLabel(
      "Selecting a theme writes GTK settings, detected Qt/KDE targets, and the GSettings icon-theme override.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  auto defaultRow = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .paddingV = Style::spaceXs * scale,
      .fillWidth = true,
  });
  defaultRow->addChild(ui::radioButton({
      .checked = m_icons.resetRequested || (m_icons.theme.empty() && m_icons.loadedTheme.empty()),
      .scale = scale,
      .onChange =
          [this](bool checked) {
            if (!checked) {
              return;
            }
            m_icons.reset();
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
      "Remove managed icon keys and reset the GSettings override.", Style::fontSizeCaption * scale,
      colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  defaultRow->addChild(std::move(defaultText));
  themesSection->addChild(std::move(defaultRow));
  themesSection->addChild(ui::separator({}));

  const auto addThemeRow = [&](const icon_theme::Theme* theme, std::string_view id, std::string_view name,
                               bool missing) {
    auto row = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .paddingV = Style::spaceXs * scale,
        .fillWidth = true,
    });
    const bool current = !missing && id == effective.theme;
    const bool hidden = theme != nullptr && theme->hidden;
    row->addChild(ui::radioButton({
        .checked = !m_icons.resetRequested && m_icons.theme == id,
        .enabled = !missing,
        .scale = scale,
        .onChange =
            [this, id = std::string(id), missing](bool checked) {
              if (!checked || missing) {
                return;
              }
              m_icons.theme = id;
              m_icons.resetRequested = false;
              m_applyNotice.clear();
              m_applyNoticeError = false;
              requestRebuild();
            },
    }));

    auto preview = ui::row({
        .align = FlexAlign::Center,
        .gap = 2.0F * scale,
    });
    struct PreviewIcon {
      std::string_view names[4];
      std::string_view glyph;
    };
    static constexpr PreviewIcon kPreviewIcons[] = {
        {{"folder", "folder-activities", "folder-applications", "desktop"}, "folder"},
        {{"user-home", "go-home", "home", "desktop"}, "home"},
        {{"text-x-generic", "text-plain", "document-multiple", "document-new"}, "file-text"},
        {{"image-x-generic", "image", "photo", "favorites"}, "photo"},
    };
    const icon_theme::Theme* ownTheme = nullptr;
    if (!missing) {
      const auto found = std::ranges::find_if(m_iconThemes, [id](const icon_theme::Theme& theme) {
        return theme.id == id;
      });
      if (found != m_iconThemes.end()) {
        ownTheme = &*found;
      }
    }
    for (const PreviewIcon& icon : kPreviewIcons) {
      std::optional<std::filesystem::path> path;
      if (ownTheme != nullptr) {
        for (const std::string_view candidateName : icon.names) {
          path = icon_theme::findIconInTheme(*ownTheme, candidateName, 24, 1);
          if (path.has_value()) {
            break;
          }
        }
      }
      if (!path.has_value() && !missing) {
        path = icon_theme::findIcon(m_iconThemes, id, icon.names[0], 24, 1);
      }
      if (path.has_value()) {
        preview->addChild(ui::image({
            .fit = ImageFit::Contain,
            .width = 24.0F * scale,
            .height = 24.0F * scale,
            .configure =
                [&renderer, path = *path, scale](Image& image) {
                  image.setSourceFile(
                      renderer, path.string(),
                      {.targetSize = static_cast<int>(48.0F * scale), .mipmap = true}
                  );
                },
        }));
      } else {
        preview->addChild(ui::glyph({
            .glyph = std::string(icon.glyph),
            .glyphSize = 16.0F * scale,
            .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
        }));
      }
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
    if (missing) {
      titleRow->addChild(makeBadge(
          "Missing", colorSpecFromRole(ColorRole::ErrorContainer, 0.3F), colorSpecFromRole(ColorRole::Error), scale
      ));
    }
    if (hidden) {
      titleRow->addChild(makeBadge(
          "Hidden", colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.65F),
          colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
      ));
    }
    text->addChild(std::move(titleRow));
    text->addChild(makeLabel(id, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
    if (theme != nullptr && !theme->comment.empty()) {
      text->addChild(makeLabel(
          theme->comment, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    row->addChild(std::move(text));
    themesSection->addChild(std::move(row));
    themesSection->addChild(ui::separator({}));
  };

  const std::string missingTheme =
      !m_icons.theme.empty() && !knownTheme(m_icons.theme) ? m_icons.theme : std::string{};
  const bool missingShown = !missingTheme.empty() && matches(missingTheme, missingTheme);
  if (missingShown) {
    addThemeRow(nullptr, missingTheme, missingTheme, true);
  }

  std::vector<const icon_theme::Theme*> visibleThemes;
  visibleThemes.reserve(m_iconThemes.size());
  for (const icon_theme::Theme& theme : m_iconThemes) {
    if (theme.hidden && theme.id != effective.theme && theme.id != m_icons.theme) {
      continue;
    }
    if (!matches(theme.id, theme.name.empty() ? theme.id : theme.name)) {
      continue;
    }
    visibleThemes.push_back(&theme);
  }
  std::ranges::sort(visibleThemes, [&effective](const icon_theme::Theme* lhs, const icon_theme::Theme* rhs) {
    const bool lhsCurrent = lhs->id == effective.theme;
    const bool rhsCurrent = rhs->id == effective.theme;
    if (lhsCurrent != rhsCurrent) {
      return lhsCurrent;
    }
    const std::string lhsName = StringUtils::toLower(lhs->name.empty() ? lhs->id : lhs->name);
    const std::string rhsName = StringUtils::toLower(rhs->name.empty() ? rhs->id : rhs->name);
    if (lhsName != rhsName) {
      return lhsName < rhsName;
    }
    return lhs->id < rhs->id;
  });
  for (const icon_theme::Theme* theme : visibleThemes) {
    addThemeRow(theme, theme->id, theme->name.empty() ? theme->id : theme->name, false);
  }

  if (visibleThemes.empty() && !missingShown) {
    Flex* empty = addSection(*page, "No icon themes", scale);
    const std::string emptyMessage = !query.empty()
        ? "No icon themes match \"" + query + "\"."
        : (m_iconThemes.empty() ? (m_iconsError.empty() ? "No icon themes were found." : m_iconsError)
                                : "No visible icon themes.");
    empty->addChild(makeLabel(
        emptyMessage, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    empty->addChild(makeLabel(
        "Searched paths:", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    for (const std::filesystem::path& directory : xdg::iconBaseDirs()) {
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
        .text = "Rescan themes",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [this]() { reloadIconThemes(); requestRebuild(); },
    }));
    empty->addChild(std::move(actions));
  }

  Flex* integration = addSection(*page, "Apply", scale);
  addStatusRow(*integration, "Unapplied edits", hasPendingChanges() ? "Yes" : "No", scale);
  integration->addChild(makeLabel(
      "Reset Page stages removal of every managed icon key and a GSettings reset. Apply writes only the files "
      "that are detected or configured for this session.",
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
      .onClick = [this]() { resetIconsPage(); },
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

