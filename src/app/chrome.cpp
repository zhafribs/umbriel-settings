#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildHeader(float scale) {
  auto header = ui::row({
      .align = FlexAlign::Center,
      .justify = FlexJustify::SpaceBetween,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });

  header->addChild(ui::label({
      .text = "Settings",
      .fontSize = Style::fontSizeTitle * scale,
      .fontWeight = FontWeight::Bold,
      .color = colorSpecFromRole(ColorRole::OnSurface),
      .flexGrow = 1.0F,
  }));
  header->addChild(ui::button({
      .glyph = "refresh",
      .glyphSize = Style::fontSizeBody * scale,
      .variant = ButtonVariant::Ghost,
      .tooltip = "Reload configuration and managed settings (Ctrl+R)",
      .minWidth = Style::controlHeightSm * scale,
      .minHeight = Style::controlHeightSm * scale,
      .padding = Style::spaceXs * scale,
      .styleRadius = Style::radiusMd,
      .styleRadiusScale = scale,
      .onClick = [this]() { reloadConfiguration(); },
      .configure = [](Button& button) { button.setTabStop(false); },
  }));
  header->addChild(ui::button({
      .glyph = "close",
      .glyphSize = Style::fontSizeBody * scale,
      .variant = ButtonVariant::Default,
      .tooltip = "Close (Esc)",
      .minWidth = Style::controlHeightSm * scale,
      .minHeight = Style::controlHeightSm * scale,
      .padding = Style::spaceXs * scale,
      .styleRadius = Style::radiusMd,
      .styleRadiusScale = scale,
      .onClick = [this]() { close(); },
      .configure = [](Button& button) { button.setTabStop(false); },
  }));

  return header;
}


std::unique_ptr<Node> SettingsWindow::buildFilterRow(float scale) {
  auto filters = ui::row({
      .align = FlexAlign::Center,
      .justify = FlexJustify::Start,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });

  const std::string placeholder = m_activePage == Page::Appearance ? "Search appearance…"
      : m_activePage == Page::Input                               ? "Search input…"
      : m_activePage == Page::Layout                              ? "Search layout…"
      : m_activePage == Page::WindowRules                         ? "Search window rules…"
      : m_activePage == Page::RulesDevices                        ? "Search rules and devices…"
      : m_activePage == Page::Icons                               ? "Search icon themes…"
      : m_activePage == Page::Cursors                             ? "Search cursor themes…"
      : m_activePage == Page::HotCorners                          ? "Search hot corners…"
      : m_activePage == Page::DefaultApps                         ? "Search default apps…"
      : m_activePage == Page::Keybinds                           ? "Search keybinds…"
      : m_activePage == Page::Advanced                            ? "Search all settings…"
                                                                  : "Search pages…";
  filters->addChild(ui::input({
      .out = &m_searchInput,
      .value = m_searchQuery,
      .placeholder = placeholder,
      .fontSize = Style::fontSizeBody * scale,
      .controlHeight = Style::controlHeight * scale,
      .horizontalPadding = Style::spaceSm * scale,
      .clearButtonEnabled = true,
      .width = 300.0F * scale,
      .height = Style::controlHeight * scale,
      .onChange =
          [this](const std::string& value) {
            if (m_searchQuery != value) {
              m_contentScrollState.offset = 0.0F;
            }
            m_restoreSearchCaret = m_searchInput != nullptr;
            if (m_searchInput != nullptr) {
              const std::int32_t raw = m_searchInput->textInputState().cursor;
              const std::size_t caret = static_cast<std::size_t>(std::max<std::int32_t>(raw, 0));
              m_searchCaret = std::min({caret, m_searchInput->value().size(), value.size()});
            }
            m_searchQuery = value;
            m_pendingResetPage = false;
            m_focusSearchOnRebuild = true;
            m_surface->requestLayout();
            requestRebuild();
          },
  }));

  filters->addChild(ui::spacer());

  if (m_activePage != Page::Advanced) {
    filters->addChild(makeLabel(
        "Advanced", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    filters->addChild(ui::toggle({
        .checked = m_showAdvanced,
        .scale = scale,
        .onChange =
            [this](bool value) {
              m_showAdvanced = value;
              m_pendingResetPage = false;
              requestRebuild();
            },
    }));
  }

  if (pageSupportsOverriddenFilter()) {
    filters->addChild(makeLabel(
        "Overridden", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    filters->addChild(ui::toggle({
        .checked = m_showOverriddenOnly,
        .scale = scale,
        .onChange =
            [this](bool value) {
              m_showOverriddenOnly = value;
              m_pendingResetPage = false;
              m_contentScrollState.offset = 0.0F;
              requestRebuild();
            },
    }));
  }

  if (pageSupportsReset() && m_store.loaded()) {
    const bool confirming = m_pendingResetPage;
    const std::string label = confirming ? std::string("Confirm Reset") : resetPageLabel();
    filters->addChild(ui::button({
        .text = label,
        .fontSize = Style::fontSizeCaption * scale,
        .variant = confirming ? ButtonVariant::Destructive : ButtonVariant::Ghost,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .styleRadius = Style::radiusMd,
        .styleRadiusScale = scale,
        .onClick =
            [this, confirming]() {
              if (!confirming) {
                m_pendingResetPage = true;
                requestRebuild();
                return;
              }
              m_pendingResetPage = false;
              resetCurrentPage();
            },
    }));
  }

  if (!m_trialId.empty()) {
    const long long remainingMs = std::max(0LL, m_trialDeadlineMs - [this]() {
      return std::chrono::duration_cast<std::chrono::milliseconds>(
                 std::chrono::system_clock::now().time_since_epoch()
      )
          .count();
    }());
    filters->addChild(makeLabel(
        std::format("Trial · {}s", (remainingMs + 999) / 1000), Style::fontSizeCaption * scale,
        colorSpecFromRole(ColorRole::OnSurfaceVariant), FontWeight::Bold
    ));
    filters->addChild(ui::button({
        .text = "Keep",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .styleRadius = Style::radiusMd,
        .styleRadiusScale = scale,
        .onClick = [this]() { keepTrial(); },
    }));
    filters->addChild(ui::button({
        .text = "Go back",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Ghost,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .styleRadius = Style::radiusMd,
        .styleRadiusScale = scale,
        .onClick = [this]() { revertTrial(); },
    }));
  }

  if (hasPendingChanges()) {
    if (canTryDisplays()) {
      filters->addChild(ui::button({
          .text = "Try",
          .fontSize = Style::fontSizeCaption * scale,
          .enabled = canTryDisplays(),
          .variant = ButtonVariant::Outline,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .styleRadius = Style::radiusMd,
          .styleRadiusScale = scale,
          .onClick = [this]() { tryChanges(); },
      }));
    }
    filters->addChild(ui::button({
        .text = "Discard",
        .fontSize = Style::fontSizeCaption * scale,
        .enabled = hasPendingChanges(),
        .variant = ButtonVariant::Ghost,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .styleRadius = Style::radiusMd,
        .styleRadiusScale = scale,
        .onClick = [this]() { discardChanges(); },
    }));
    filters->addChild(ui::button({
        .text = "Apply",
        .fontSize = Style::fontSizeCaption * scale,
        .enabled = hasPendingChanges() && m_store.loaded(),
        .variant = ButtonVariant::Primary,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .styleRadius = Style::radiusMd,
        .styleRadiusScale = scale,
        .onClick = [this]() { openReview(); },
    }));
  }

  return filters;
}


std::unique_ptr<Node> SettingsWindow::buildSidebar(float scale) {
  auto sidebar = ui::scrollView({
      .state = &m_sidebarScrollState,
      .scrollbarVisible = true,
      .viewportPaddingH = 0.0F,
      .viewportPaddingV = 0.0F,
      .fill = colorSpecFromRole(ColorRole::Surface),
      .styleRadius = Style::radiusXl,
      .styleRadiusScale = scale,
      .minWidth = kSidebarWidth * scale,
      .fillHeight = true,
      .width = kSidebarWidth * scale,
      .configure = [](ScrollView& view) { view.clearBorder(); },
  });

  auto* nav = sidebar->content();
  nav->setDirection(FlexDirection::Vertical);
  nav->setAlign(FlexAlign::Stretch);
  nav->setGap(2.0F * scale);
  nav->setPadding(6.0F * scale);

  const bool filteringContent = isContentSearchPage(m_activePage) && !m_searchQuery.empty();
  std::size_t visible = 0;
  std::string_view currentGroup;
  for (const Page page : allPages()) {
    const PageInfo& info = pageInfo(page);
    if (!filteringContent && !pageMatchesSearch(info)) {
      continue;
    }
    const std::string_view group = pageGroup(page);
    if (!group.empty() && group != currentGroup) {
      currentGroup = group;
      auto groupRow = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceXs * scale,
          .paddingV = 4.0F * scale,
          .paddingH = 10.0F * scale,
          .fillWidth = true,
      });
      auto groupLabel = makeLabel(
          group, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant), FontWeight::Bold
      );
      groupLabel->setFlexGrow(1.0F);
      groupRow->addChild(std::move(groupLabel));
      nav->addChild(std::move(groupRow));
    }
    ++visible;
    const bool selected = (m_searchQuery.empty() || filteringContent) && m_activePage == page;
    nav->addChild(ui::button({
        .text = std::string(info.title),
        .glyph = std::string(info.glyph),
        .fontSize = Style::fontSizeCaption * scale,
        .glyphSize = 18.0F * scale,
        .contentAlign = ButtonContentAlign::Start,
        .variant = selected ? ButtonVariant::TabActive : ButtonVariant::Tab,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = 10.0F * scale,
        .gap = 6.0F * scale,
        .styleRadius = Style::radiusMd,
        .styleRadiusScale = scale,
        .onClick = [this, page]() { selectPage(page, true); },
        .configure = [selected](Button& button) {
          if (selected && button.label() != nullptr) {
            button.label()->setFontWeight(FontWeight::Bold);
          }
          button.setTabStop(false);
        },
    }));
  }

  if (visible == 0) {
    nav->addChild(ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .padding = Style::spaceSm * scale,
    }, makeLabel("No settings match", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant))));
  }

  return sidebar;
}


bool SettingsWindow::pageMatchesSearch(const PageInfo& info) const {
  if (m_searchQuery.empty()) {
    return true;
  }
  return StringUtils::containsInsensitive(info.title, m_searchQuery)
      || StringUtils::containsInsensitive(info.description, m_searchQuery)
      || StringUtils::containsInsensitive(info.keywords, m_searchQuery);
}


bool SettingsWindow::pageSupportsOverriddenFilter() const {
  switch (m_activePage) {
  case Page::General:
  case Page::Appearance:
  case Page::Animations:
  case Page::Input:
  case Page::Layout:
  case Page::HotCorners:
    return true;
  default:
    return false;
  }
}

bool SettingsWindow::pageSupportsReset() const {
  switch (m_activePage) {
  case Page::General:
  case Page::Appearance:
  case Page::Displays:
  case Page::Input:
  case Page::Layout:
  case Page::WindowRules:
  case Page::RulesDevices:
  case Page::HotCorners:
  case Page::Autostart:
    return true;
  default:
    return false;
  }
}

std::string SettingsWindow::resetPageLabel() const {
  if (m_activePage == Page::Displays) {
    return "Reset Displays";
  }
  return "Reset Page";
}

void SettingsWindow::resetCurrentPage() {
  switch (m_activePage) {
  case Page::General:
    resetGeneralPage();
    break;
  case Page::Appearance:
    resetAppearancePage();
    break;
  case Page::Animations:
    resetAnimationPage();
    break;
  case Page::Displays:
    resetDisplaysPage();
    break;
  case Page::Input:
    resetInputPage();
    break;
  case Page::Layout:
    resetLayoutPage();
    break;
  case Page::WindowRules:
    resetWindowRules();
    break;
  case Page::RulesDevices:
    resetTableRules();
    break;
  case Page::HotCorners:
    resetHotCornersPage();
    break;
  case Page::Autostart:
    resetAutostartPage();
    break;
  case Page::Icons:
    resetIconsPage();
    break;
  case Page::Cursors:
    resetCursorsPage();
    break;
  case Page::DefaultApps:
    resetDefaultAppsPage();
    break;
  default:
    break;
  }
}

std::unordered_set<std::string>& SettingsWindow::expandedSections(Page page, std::string_view firstKey) {
  auto [it, inserted] = m_pageExpandedSections.try_emplace(page);
  if (inserted && !firstKey.empty()) {
    it->second.insert(std::string(firstKey));
  }
  return it->second;
}


std::size_t SettingsWindow::selectedTabIndex(
    Page page, const std::vector<std::string>& ids
) const {
  if (ids.empty()) {
    return 0;
  }
  const auto found = m_pageTabs.find(page);
  if (found == m_pageTabs.end()) {
    return 0;
  }
  const auto selected = std::ranges::find(ids, found->second);
  return selected == ids.end() ? 0 : static_cast<std::size_t>(selected - ids.begin());
}


void SettingsWindow::selectTab(Page page, std::string id) {
  m_pageTabs[page] = std::move(id);
  m_contentScrollState.offset = 0.0F;
  requestRebuild();
}


void SettingsWindow::selectPage(Page page, bool clearSearch) {
  const bool pageChanged = m_activePage != page;
  const bool queryChanged = clearSearch && !m_searchQuery.empty();
  if (pageChanged || queryChanged) {
    m_contentScrollState.offset = 0.0F;
  }
  m_activePage = page;
  m_restoreSearchCaret = false;
  m_pendingResetPage = false;
  if (clearSearch) {
    m_searchQuery.clear();
  }
  requestRebuild();
}


std::unique_ptr<Node> SettingsWindow::buildContent(Renderer& renderer, float scale) {
  auto scroll = ui::scrollView({
      .state = &m_contentScrollState,
      .scrollbarVisible = true,
      .viewportPaddingH = 2.0F * scale,
      .viewportPaddingV = Style::spaceSm * scale,
      .fillHeight = true,
      .flexGrow = 1.0F,
      .onScrollChanged = [](float /*offset*/) {},
      .configure = [](ScrollView& view) {
        view.clearFill();
        view.clearBorder();
      },
  });

  auto* content = scroll->content();
  content->setDirection(FlexDirection::Vertical);
  content->setAlign(FlexAlign::Stretch);
  content->setGap(Style::spaceMd * scale);

  if (m_reviewOpen) {
    content = static_cast<Flex*>(content->addChild(buildReviewPage(scale)));
    return scroll;
  }

  auto pageColumn = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });
  content = static_cast<Flex*>(content->addChild(std::move(pageColumn)));

  // Pin the notice, hero, and section shortcut row above the scroll so the
  // shortcuts stay reachable on every page, like Noctalia Settings.
  const bool usesHeader = isContentSearchPage(m_activePage) || m_searchQuery.empty();
  std::unique_ptr<Node> host;
  Flex* header = nullptr;
  if (usesHeader) {
    auto column = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceMd * scale,
        .flexGrow = 1.0F,
    });
    header = static_cast<Flex*>(column->addChild(ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceMd * scale,
    })));
    column->addChild(std::move(scroll));
    host = std::move(column);
  }

  if (isContentSearchPage(m_activePage)) {
    // Content-search pages filter their own rows while the search field is active.
    switch (m_activePage) {
    case Page::Appearance:
      content->addChild(buildAppearancePage(renderer, scale, *header));
      break;
    case Page::Input:
      content->addChild(buildInputPage(renderer, scale, *header));
      break;
    case Page::Keybinds:
      content->addChild(buildKeybindsPage(renderer, scale, *header));
      break;
    case Page::Layout:
      content->addChild(buildLayoutPage(renderer, scale, *header));
      break;
    case Page::WindowRules:
      content->addChild(buildWindowRulesPage(renderer, scale, *header));
      break;
    case Page::RulesDevices:
      content->addChild(buildRulesDevicesPage(renderer, scale, *header));
      break;
    case Page::HotCorners:
      content->addChild(buildHotCornersPage(renderer, scale, *header));
      break;
    case Page::Icons:
      content->addChild(buildIconsPage(renderer, scale, *header));
      break;
    case Page::Cursors:
      content->addChild(buildCursorsPage(renderer, scale, *header));
      break;
    case Page::DefaultApps:
      content->addChild(buildDefaultAppsPage(renderer, scale, *header));
      break;
    case Page::Advanced:
      content->addChild(buildAdvancedPage(renderer, scale, *header));
      break;
    case Page::Backups:
      content->addChild(buildBackupsPage(renderer, scale, *header));
      break;
    case Page::Overview:
    case Page::General:
    case Page::Animations:
    case Page::Displays:
    case Page::Autostart:
    case Page::Count:
      break;
    }
  } else if (!m_searchQuery.empty()) {
    content->addChild(buildSearchResults(scale));
  } else {
    switch (m_activePage) {
    case Page::Overview:
      content->addChild(buildOverview(scale, *header));
      break;
    case Page::General:
      content->addChild(buildGeneralPage(renderer, scale, *header));
      break;
    case Page::Animations:
      content->addChild(buildAnimationsPage(renderer, scale, *header));
      break;
    case Page::Displays:
      content->addChild(buildDisplaysPage(renderer, scale, *header));
      break;
    case Page::Autostart:
      content->addChild(buildAutostartPage(renderer, scale, *header));
      break;
    case Page::Backups:
      content->addChild(buildBackupsPage(renderer, scale, *header));
      break;
    case Page::Appearance:
    case Page::Input:
    case Page::Layout:
    case Page::WindowRules:
    case Page::RulesDevices:
    case Page::HotCorners:
    case Page::Icons:
    case Page::Cursors:
    case Page::DefaultApps:
    case Page::Advanced:
    case Page::Keybinds:
    case Page::Count:
      break;
    }
  }

  return host != nullptr ? std::move(host) : std::move(scroll);
}

