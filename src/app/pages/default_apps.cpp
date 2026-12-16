#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildDefaultAppsPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "world", "Default Apps",
      "Only $XDG_CONFIG_HOME/mimeapps.list is written. Lower-precedence mimeapps files and desktop-entry "
      "MIME declarations remain read-only inputs.",
      scale
  ));

  Flex* pillRow = m_searchQuery.empty() ? addPillRow(header, scale) : nullptr;
  auto& expandedSections = m_pageExpandedSections[Page::DefaultApps];
  const std::string iconTheme = icons::effectiveTheme(m_iconThemes).theme;
  const std::vector<std::filesystem::path> overrides = mime_apps::desktopSpecificFiles();
  std::size_t explicitDefaults = 0;
  for (const auto& [id, choice] : m_defaultApps.loadedChoices) {
    (void)id;
    if (choice.has_value()) {
      ++explicitDefaults;
    }
  }

  const auto choiceFor = [this](const default_apps::Category& category) {
    if (m_defaultApps.resetRequested) {
      return std::optional<std::string>{};
    }
    const auto found = m_defaultApps.choices.find(category.id);
    return found == m_defaultApps.choices.end() ? std::optional<std::string>{} : found->second;
  };
  const auto appName = [this](std::string_view id) {
    const desktop_entry::App* app = desktop_entry::find(m_appCatalog, id);
    return app == nullptr ? std::string(id) : app->name;
  };
  const auto makeAppIcon = [&](const desktop_entry::App& app, float box) -> std::unique_ptr<Node> {
    const auto imageFor = [&](const std::string& path) -> std::unique_ptr<Node> {
      return ui::image({
          .fit = ImageFit::Contain,
          .width = box,
          .height = box,
          .configure =
              [&renderer, path, box](Image& image) {
                image.setSourceFile(renderer, path, {.targetSize = static_cast<int>(box * 2.0F), .mipmap = true});
              },
      });
    };
    std::error_code ec;
    if (!app.icon.empty() && app.icon.front() == '/') {
      if (std::filesystem::is_regular_file(app.icon, ec) && !ec) {
        return imageFor(app.icon);
      }
    } else if (!app.icon.empty()) {
      if (const std::optional<std::filesystem::path> path =
              icon_theme::findIcon(m_iconThemes, iconTheme, app.icon, 24, 1);
          path.has_value()) {
        return imageFor(path->string());
      }
    }
    return ui::glyph({
        .glyph = "apps",
        .glyphSize = box * 0.75F,
        .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
    });
  };

  Flex* status = addStatusSection(*page, pillRow, "Status", scale);
  addStatusRow(*status, "MIME apps file", mime_apps::writablePath().string(), scale, true);
  addStatusRow(*status, "Desktop entries", std::to_string(m_appCatalog.apps.size()), scale);
  addStatusRow(*status, "Explicit defaults", std::to_string(explicitDefaults), scale);
  addStatusRow(*status, "Catalog", m_appsLoaded ? "Loaded" : "Not scanned", scale);
  if (!m_appsError.empty()) {
    addStatusRow(*status, "Scan", m_appsError, scale, true);
  }
  for (const std::filesystem::path& path : overrides) {
    addStatusRow(*status, "Override warning", path.string() + " can shadow the generic file", scale, true);
  }
  status->addChild(makeLabel(
      "Desktop-specific mimeapps files take precedence over $XDG_CONFIG_HOME/mimeapps.list. This page writes "
      "only the generic config-home file.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  auto rescanRow = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  rescanRow->addChild(ui::spacer());
  rescanRow->addChild(ui::button({
      .text = "Rescan applications",
      .fontSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Outline,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() { reloadAppCatalog(); requestRebuild(); },
  }));
  status->addChild(std::move(rescanRow));

  if (m_appCatalog.apps.empty()) {
    Flex* emptyApps = addSection(*page, "No applications", scale);
    emptyApps->addChild(makeLabel(
        m_appsError.empty() ? "No desktop entries were found." : m_appsError,
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    emptyApps->addChild(makeLabel(
        "Searched paths:", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    for (const std::filesystem::path& directory : applicationDirs()) {
      emptyApps->addChild(makeLabel(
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
        .text = "Rescan applications",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [this]() { reloadAppCatalog(); requestRebuild(); },
    }));
    emptyApps->addChild(std::move(actions));
  }

  const std::string query = m_searchQuery;
  const bool expanded = !m_expandedCategory.empty();
  const auto categoryMatches = [&](const default_apps::Category& category) {
    if (query.empty()) {
      return true;
    }
    const std::optional<std::string> choice = choiceFor(category);
    const std::optional<std::string> effective = default_apps::effectiveChoice(category, m_appCatalog);
    if (StringUtils::containsInsensitive(category.title, query)
        || (choice.has_value() && StringUtils::containsInsensitive(*choice, query))
        || (choice.has_value() && StringUtils::containsInsensitive(appName(*choice), query))
        || (effective.has_value() && StringUtils::containsInsensitive(*effective, query))
        || (effective.has_value() && StringUtils::containsInsensitive(appName(*effective), query))) {
      return true;
    }
    return std::ranges::any_of(category.mimeTypes, [&query](const std::string& mime) {
      return StringUtils::containsInsensitive(mime, query);
    });
  };

  std::size_t visibleCategories = 0;
  Flex* categories = addPageSection(*page, pillRow, "Categories", "categories", expandedSections, scale, m_searchQuery.empty());
  for (const default_apps::Category& category : default_apps::categories()) {
    if (!expanded && !categoryMatches(category)) {
      continue;
    }
    ++visibleCategories;
    const std::optional<std::string> choice = choiceFor(category);
    const std::optional<std::string> effective = default_apps::effectiveChoice(category, m_appCatalog);
    const bool categoryExpanded = m_expandedCategory == category.id;

    auto row = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .paddingV = Style::spaceXs * scale,
        .fillWidth = true,
    });
    row->addChild(ui::glyph({
        .glyph = category.glyph,
        .glyphSize = 22.0F * scale,
        .color = colorSpecFromRole(ColorRole::Primary),
    }));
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
        category.title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    if (categoryExpanded) {
      titleRow->addChild(makeBadge(
          "Open", colorSpecFromRole(ColorRole::Primary, 0.16F), colorSpecFromRole(ColorRole::Primary), scale
      ));
    }
    text->addChild(std::move(titleRow));

    std::string current;
    if (choice.has_value()) {
      const desktop_entry::App* app = desktop_entry::find(m_appCatalog, *choice);
      current = app == nullptr ? *choice + "  (not installed)" : app->name;
    } else if (effective.has_value()) {
      current = "Automatic — " + appName(*effective);
    } else {
      current = "No associated app";
    }
    text->addChild(makeLabel(
        current, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    row->addChild(std::move(text));
    row->addChild(ui::button({
        .text = categoryExpanded ? "Close" : "Change",
        .fontSize = Style::fontSizeMini * scale,
        .variant = ButtonVariant::Ghost,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this, id = category.id, categoryExpanded]() {
              if (categoryExpanded) {
                m_expandedCategory.clear();
              } else {
                m_expandedCategory = id;
              }
              requestRebuild();
            },
    }));
    categories->addChild(std::move(row));

    if (!categoryExpanded) {
      categories->addChild(ui::separator({}));
      continue;
    }

    const std::vector<std::string> associations =
        category.mimeTypes.empty() ? std::vector<std::string>{}
                                   : mime_apps::associationsFor(category.mimeTypes.front(), m_appCatalog);
    const std::vector<std::string> allCandidates = default_apps::candidates(category, m_appCatalog, associations);
    std::vector<const desktop_entry::App*> filtered;
    for (const std::string& id : allCandidates) {
      const desktop_entry::App* app = desktop_entry::find(m_appCatalog, id);
      if (app == nullptr) {
        continue;
      }
      if (!query.empty() && !StringUtils::containsInsensitive(app->name, query)
          && !StringUtils::containsInsensitive(app->id, query)
          && !StringUtils::containsInsensitive(app->genericName, query)) {
        continue;
      }
      filtered.push_back(app);
    }
    const bool truncated = filtered.size() > 60;
    if (truncated) {
      filtered.resize(60);
    }

    auto picker = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .padding = Style::spaceMd * scale,
        .fill = colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.3F),
        .radius = Style::scaledRadiusMd(scale),
        .fillWidth = true,
    });
    auto automatic = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .paddingV = Style::spaceXs * scale,
        .fillWidth = true,
    });
    automatic->addChild(ui::radioButton({
        .checked = !choice.has_value(),
        .scale = scale,
        .onChange =
            [this, categoryId = category.id](bool checked) {
              if (!checked) {
                return;
              }
              m_defaultApps.choose(categoryId, std::nullopt);
              m_applyNotice.clear();
              m_applyNoticeError = false;
              requestRebuild();
            },
    }));
    auto automaticText = ui::column({
        .align = FlexAlign::Stretch,
        .gap = 1.0F * scale,
        .flexGrow = 1.0F,
    });
    automaticText->addChild(makeLabel(
        "Automatic", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    automaticText->addChild(makeLabel(
        effective.has_value() ? "Currently resolves to " + appName(*effective) + "."
                              : "No associated application is available.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    automatic->addChild(std::move(automaticText));
    picker->addChild(std::move(automatic));
    picker->addChild(ui::separator({}));

    if (filtered.empty()) {
      picker->addChild(makeLabel(
          !query.empty() ? "No applications match \"" + query + "\"." : "No candidate applications were found.",
          Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    for (const desktop_entry::App* app : filtered) {
      auto candidate = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceSm * scale,
          .paddingV = Style::spaceXs * scale,
          .fillWidth = true,
      });
      candidate->addChild(ui::radioButton({
          .checked = choice.has_value() && *choice == app->id,
          .scale = scale,
          .onChange =
              [this, categoryId = category.id, appId = app->id](bool checked) {
                if (!checked) {
                  return;
                }
                m_defaultApps.choose(categoryId, appId);
                m_applyNotice.clear();
                m_applyNoticeError = false;
                requestRebuild();
              },
      }));
      candidate->addChild(makeAppIcon(*app, 24.0F * scale));
      auto candidateText = ui::column({
          .align = FlexAlign::Stretch,
          .gap = 1.0F * scale,
          .flexGrow = 1.0F,
      });
      auto candidateTitle = ui::row({
          .align = FlexAlign::Center,
          .wrap = true,
          .gap = Style::spaceXs * scale,
      });
      candidateTitle->addChild(makeLabel(
          app->name, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      if (effective.has_value() && *effective == app->id) {
        candidateTitle->addChild(makeBadge(
            "Current", colorSpecFromRole(ColorRole::Primary, 0.16F), colorSpecFromRole(ColorRole::Primary), scale
        ));
      }
      if (app->noDisplay) {
        candidateTitle->addChild(makeBadge(
            "Hidden from menus", colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.65F),
            colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
        ));
      }
      if (std::ranges::find(associations, app->id) == associations.end()) {
        candidateTitle->addChild(makeBadge(
            "Not associated", colorSpecFromRole(ColorRole::Secondary, 0.14F),
            colorSpecFromRole(ColorRole::Secondary), scale
        ));
      }
      candidateText->addChild(std::move(candidateTitle));
      candidateText->addChild(makeLabel(
          app->id, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      candidate->addChild(std::move(candidateText));
      picker->addChild(std::move(candidate));
      picker->addChild(ui::separator({}));
    }
    if (truncated) {
      picker->addChild(makeLabel(
          "Search to narrow.", Style::fontSizeCaption * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    categories->addChild(std::move(picker));
    categories->addChild(ui::separator({}));
  }

  if (!expanded && visibleCategories == 0) {
    Flex* empty = addSection(*page, "No categories", scale);
    empty->addChild(makeLabel(
        "No categories match \"" + query + "\".", Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    empty->addChild(makeLabel(
        "Application paths:", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    for (const std::filesystem::path& directory : applicationDirs()) {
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
        .text = "Rescan applications",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [this]() { reloadAppCatalog(); requestRebuild(); },
    }));
    empty->addChild(std::move(actions));
  }

  Flex* integration = addSection(*page, "Apply", scale);
  addStatusRow(*integration, "Unapplied edits", hasPendingChanges() ? "Yes" : "No", scale);
  integration->addChild(makeLabel(
      "Reset Page stages removal of every category MIME default from $XDG_CONFIG_HOME/mimeapps.list. "
      "Lower-precedence files are never edited, so their defaults can show through after reset.",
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
      .onClick = [this]() { resetDefaultAppsPage(); },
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

