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
      "Choose which application opens browsers, mail, files, images, media, documents, and archives. "
      "Selections are saved to your user mimeapps.list.",
      scale
  ));

  Flex* pillRow = m_searchQuery.empty() ? addPillRow(header, scale) : nullptr;
  auto& expandedCategories = expandedSections(Page::DefaultApps, "categories");
  const std::string iconTheme = icons::effectiveTheme(m_iconThemes).theme;
  const std::vector<std::filesystem::path> overrides = mime_apps::desktopSpecificFiles();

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

  if (!m_appsError.empty()) {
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
        "Application catalog unavailable", Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnErrorContainer), FontWeight::Bold
    ));
    notice->addChild(makeLabel(
        m_appsError, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnErrorContainer)
    ));
    page->addChild(std::move(notice));
  }
  if (!overrides.empty()) {
    auto warning = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .padding = Style::spaceMd * scale,
        .fill = colorSpecFromRole(ColorRole::Secondary, 0.14F),
        .radius = Style::scaledRadiusMd(scale),
        .border = colorSpecFromRole(ColorRole::Secondary, 0.45F),
        .borderWidth = Style::borderWidth,
    });
    warning->addChild(makeLabel(
        "Desktop-specific mimeapps files take precedence",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::Secondary), FontWeight::Bold
    ));
    for (const std::filesystem::path& path : overrides) {
      warning->addChild(makeLabel(
          path.string() + " can shadow $XDG_CONFIG_HOME/mimeapps.list", Style::fontSizeCaption * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    page->addChild(std::move(warning));
  }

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
  Flex* categories = addPageSection(*page, pillRow, "Categories", "categories", expandedCategories, scale, m_searchQuery.empty());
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

  (void)renderer;
  return page;
}

