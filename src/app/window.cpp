#include "app/window_internal.h"
#include "ui/controls/select_dropdown_popup.h"

using namespace settings_ui;

SettingsWindow::SettingsWindow() = default;
SettingsWindow::~SettingsWindow() {
  saveDraft();
  destroyWindow();
}

const SettingsWindow::PageInfo& SettingsWindow::pageInfo(Page page) {
  static constexpr PageInfo kOverview{
      .title = "Overview",
      .glyph = "settings",
      .description = "Compositor status, configuration locations, displays, and theme source",
      .keywords = "overview status home start environment compositor configuration outputs palette build",
  };
  static constexpr PageInfo kGeneral{
      .title = "General",
      .glyph = "adjustments",
      .description = "Mod key, Xwayland, startup, focus, and session events",
      .keywords = "general mod key modifier xwayland cheatsheet focus activate dialogs maximize startup",
  };
  static constexpr PageInfo kAppearance{
      .title = "Appearance",
      .glyph = "palette",
      .description = "Window frames, blur, shadows, title bars, and tabs",
      .keywords = "appearance look theme border radius blur shadow title bar tab",
  };
  static constexpr PageInfo kAnimations{
      .title = "Animations",
      .glyph = "sparkles",
      .description = "Motion for windows, workspaces, overview, and dialogs",
      .keywords = "animation animations motion duration curve spring bezier border dialogs windows overview scratchpad workspaces",
  };
  static constexpr PageInfo kDisplays{
      .title = "Displays",
      .glyph = "device-desktop",
      .description = "Monitors, modes, scaling, arrangement, VRR, and HDR",
      .keywords = "display monitor output screen mode scale rotate position",
  };
  static constexpr PageInfo kInput{
      .title = "Input",
      .glyph = "keyboard",
      .description = "Keyboard, mouse, touchpad, tablet, touch, and pointer",
      .keywords = "input keyboard mouse touchpad trackpad cursor pointer",
  };
  static constexpr PageInfo kKeybinds{
      .title = "Keybinds",
      .glyph = "command",
      .description = "Read-only list of active shortcuts",
      .keywords = "keybinds keys shortcuts bindings chords read-only nix",
  };
  static constexpr PageInfo kLayout{
      .title = "Layout & Workspaces",
      .glyph = "layout",
      .description = "Layout modes, gaps, scrolling, master, tabs, and workspaces",
      .keywords = "layout workspace gap strut scrolling dwindle master stacking tabs overview",
      .id = "layout",
  };
  static constexpr PageInfo kWindowRules{
      .title = "Window Rules",
      .glyph = "window",
      .description = "Match windows and control how they open and behave",
      .keywords = "window rule rules app id title floating size position opacity blur border",
      .id = "windowrules",
  };
  static constexpr PageInfo kRulesDevices{
      .title = "Rules & Devices",
      .glyph = "stack-2",
      .description = "Layer rules, scratchpads, input devices, and security rules",
      .keywords = "layer rules scratchpad scratchpads input device devices security context rule rules",
      .id = "rulesdevices",
  };
  static constexpr PageInfo kHotCorners{
      .title = "Hot Corners",
      .glyph = "corner-down-right",
      .description = "Run actions from screen corners",
      .keywords = "hot corners corner action delay overview spawn shortcut",
      .id = "hotcorners",
  };
  static constexpr PageInfo kAutostart{
      .title = "Autostart",
      .glyph = "rocket",
      .description = "Programs started when Umbriel launches",
      .keywords = "autostart startup launch command exec session",
      .id = "autostart",
  };
  static constexpr PageInfo kIcons{
      .title = "Icons",
      .glyph = "apps",
      .description = "Icon theme for applications",
      .keywords = "icons icon theme apps gtk qt desktop",
  };
  static constexpr PageInfo kCursors{
      .title = "Cursors",
      .glyph = "mouse-2",
      .description = "Pointer theme, size, and previews",
      .keywords = "cursor pointer mouse theme size xcursor",
  };
  static constexpr PageInfo kDefaultApps{
      .title = "Default Apps",
      .glyph = "world",
      .description = "Browser, mail, files, media, documents, and archives",
      .keywords = "default apps mime browser mail media documents files xdg",
  };
  static constexpr PageInfo kAdvanced{
      .title = "Advanced",
      .glyph = "sparkles",
      .description = "All options accepted by this Umbriel version",
      .keywords = "advanced all schema expert raw settings",
  };
  static constexpr PageInfo kBackups{
      .title = "Backups",
      .glyph = "history",
      .description = "Timestamped snapshots taken before saves",
      .keywords = "backups history restore revert snapshots",
  };

  switch (page) {
  case Page::Overview:
    return kOverview;
  case Page::General:
    return kGeneral;
  case Page::Appearance:
    return kAppearance;
  case Page::Animations:
    return kAnimations;
  case Page::Displays:
    return kDisplays;
  case Page::Input:
    return kInput;
  case Page::Keybinds:
    return kKeybinds;
  case Page::Layout:
    return kLayout;
  case Page::WindowRules:
    return kWindowRules;
  case Page::RulesDevices:
    return kRulesDevices;
  case Page::HotCorners:
    return kHotCorners;
  case Page::Autostart:
    return kAutostart;
  case Page::Icons:
    return kIcons;
  case Page::Cursors:
    return kCursors;
  case Page::DefaultApps:
    return kDefaultApps;
  case Page::Advanced:
    return kAdvanced;
  case Page::Backups:
    return kBackups;
  case Page::Count:
    break;
  }
  return kOverview;
}

std::string_view SettingsWindow::pageGroup(Page page) {
  switch (page) {
  case Page::Overview:
    return {};
  case Page::General:
  case Page::Displays:
  case Page::Autostart:
  case Page::HotCorners:
    return "Desktop";
  case Page::Appearance:
  case Page::Animations:
  case Page::Icons:
  case Page::Cursors:
    return "Appearance";
  case Page::Input:
  case Page::Keybinds:
    return "Input";
  case Page::Layout:
  case Page::WindowRules:
  case Page::RulesDevices:
    return "Windows";
  case Page::DefaultApps:
  case Page::Advanced:
  case Page::Backups:
    return "System";
  case Page::Count:
    break;
  }
  return {};
}

const std::array<SettingsWindow::Page, 17>& SettingsWindow::allPages() {
  static constexpr auto kPages = std::to_array<Page>({
      Page::Overview,
      Page::General,
      Page::Displays,
      Page::Autostart,
      Page::HotCorners,
      Page::Appearance,
      Page::Animations,
      Page::Icons,
      Page::Cursors,
      Page::Input,
      Page::Keybinds,
      Page::Layout,
      Page::WindowRules,
      Page::RulesDevices,
      Page::DefaultApps,
      Page::Advanced,
      Page::Backups,
  });
  static_assert(kPages.size() == static_cast<std::size_t>(Page::Count));
  return kPages;
}

SettingsWindow::Page SettingsWindow::pageFromId(std::string_view id) {
  const std::string normalized = normalizedPageId(id);
  for (const Page page : allPages()) {
    const PageInfo& info = pageInfo(page);
    const std::string_view pageId = info.id.empty() ? info.title : info.id;
    if (normalizedPageId(pageId) == normalized || normalizedPageId(info.title) == normalized) {
      return page;
    }
  }
  return Page::Overview;
}

bool SettingsWindow::isContentSearchPage(Page page) {
  switch (page) {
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
    return true;
  case Page::Overview:
  case Page::General:
  case Page::Animations:
  case Page::Displays:
  case Page::Autostart:
  case Page::Backups:
  case Page::Count:
    return false;
  }
  return false;
}

bool SettingsWindow::initialize(
    WaylandConnection& wayland, RenderContext& renderContext, float uiScale, umbriel::State state,
    app::AssetPaths assets, std::string initialPage
) {
  m_wayland = &wayland;
  m_renderContext = &renderContext;
  m_uiScale = std::max(0.5F, uiScale);
  m_state = std::move(state);
  m_assets = std::move(assets);
  m_activePage = pageFromId(initialPage);

  m_store.setPath(m_state.managedPath);
  if (!m_store.load(&m_storeError)) {
    m_applyNotice = m_storeError;
    m_applyNoticeError = true;
  }
  m_outputsStore.setPath(m_state.outputsPath);
  if (!m_outputsStore.load(&m_outputsStoreError) && m_applyNotice.empty()) {
    m_applyNotice = m_outputsStoreError;
    m_applyNoticeError = true;
  }
  reloadIconThemes();
  reloadCursorThemes();
  reloadAppCatalog();
  loadSchema();
  captureAnimationBaseline();
  captureAppearanceBaseline();
  captureInputBaseline();
  captureLayoutBaseline();
  captureOutputLayoutBaseline();
  refreshWorkspaces();
  refreshWorkspaceRules();
  refreshWindowRules();
  refreshTableRules();
  captureAdvancedBaseline();
  refreshHotCorners();
  captureHotCornersBaseline();
  refreshAutostart();
  captureAutostartBaseline();
  adoptPendingTrial();
  restoreDraft();

  if (!m_wayland->hasXdgShell()) {
    kLog.error("the compositor does not expose xdg-shell");
    return false;
  }

  wl_output* output = m_wayland->lastPointerOutput();
  if (output == nullptr) {
    const auto& outputs = m_wayland->outputs();
    if (!outputs.empty()) {
      output = outputs.front().output;
    }
  }
  if (output == nullptr) {
    kLog.error("no Wayland output is available");
    return false;
  }

  const float scale = m_uiScale;
  float desiredWidth = kWindowWidth * scale;
  float desiredHeight = kWindowHeight * scale;
  float minWidth = kWindowMinWidth * scale;
  float minHeight = kWindowMinHeight * scale;
  if (const WaylandOutput* info = m_wayland->findOutputByWl(output); info != nullptr && info->hasUsableGeometry()) {
    const float outputWidth = static_cast<float>(info->effectiveLogicalWidth());
    const float outputHeight = static_cast<float>(info->effectiveLogicalHeight());
    desiredWidth = std::min(desiredWidth, outputWidth);
    desiredHeight = std::min(desiredHeight, outputHeight);
    minWidth = std::min(minWidth, outputWidth);
    minHeight = std::min(minHeight, outputHeight);
  }

  m_surface = std::make_unique<ToplevelSurface>(*m_wayland);
  m_surface->setRenderContext(m_renderContext);
  m_surface->setAnimationManager(&m_animations);
  m_surface->setClosedCallback([this]() {
    if (m_onClose) {
      m_onClose();
    }
  });
  m_surface->setConfigureCallback([this](std::uint32_t /*width*/, std::uint32_t /*height*/) {
    if (m_surface != nullptr) {
      m_surface->requestLayout();
    }
  });
  m_surface->setPrepareFrameCallback([this](bool needsUpdate, bool needsLayout) {
    prepareFrame(needsUpdate, needsLayout);
  });
  m_surface->setScaleChangedCallback([this](float /*scale*/) { requestRebuild(); });

  const ToplevelSurfaceConfig config{
      .width = std::max<std::uint32_t>(1, static_cast<std::uint32_t>(std::round(desiredWidth))),
      .height = std::max<std::uint32_t>(1, static_cast<std::uint32_t>(std::round(desiredHeight))),
      .minWidth = static_cast<std::uint32_t>(std::round(minWidth)),
      .minHeight = static_cast<std::uint32_t>(std::round(minHeight)),
      .title = "Umbriel Settings",
      .appId = "dev.noctalia.UmbrielSettings",
      .decorated = true,
  };

  if (!m_surface->initialize(output, config)) {
    kLog.error("failed to create the settings toplevel");
    m_surface.reset();
    return false;
  }

  m_selectPopup = std::make_unique<SelectDropdownPopup>(*m_wayland, *m_renderContext);
  m_selectPopup->setParent(m_surface->xdgSurface(), m_surface->wlSurface(), output);

  m_inputDispatcher.setCursorShapeCallback([this](std::uint32_t serial, std::uint32_t shape) {
    if (m_wayland != nullptr) {
      m_wayland->setCursorShape(serial, shape);
    }
  });

  m_rebuildRequested = true;
  m_focusSearchOnRebuild = true;
  m_surface->requestLayout();
  m_wayland->activateSurface(m_surface->wlSurface());
  m_liveTimer.startRepeating(std::chrono::milliseconds(1500), [this]() { refreshLiveState(); });
  return true;
}

void SettingsWindow::setOnClose(std::function<void()> callback) { m_onClose = std::move(callback); }

void SettingsWindow::close() {
  saveDraft();
  if (m_onClose) {
    m_onClose();
  }
}

wl_surface* SettingsWindow::wlSurface() const noexcept {
  return m_surface != nullptr ? m_surface->wlSurface() : nullptr;
}

bool SettingsWindow::ownsKeyboardSurface(wl_surface* surface) const noexcept {
  if (m_surface == nullptr || surface == nullptr) {
    return false;
  }
  if (surface == m_surface->wlSurface()) {
    return true;
  }
  return m_selectPopup != nullptr && m_selectPopup->isSelectDropdownOpen()
      && surface == m_selectPopup->wlSurface();
}

void SettingsWindow::destroyWindow() {
  m_inputDispatcher.setSceneRoot(nullptr);
  if (m_surface != nullptr) {
    m_surface->setSceneRoot(nullptr);
  }
  if (m_selectPopup != nullptr) {
    m_selectPopup->closeSelectDropdown();
  }
  m_sceneRoot.reset();
  m_selectPopup.reset();
  m_surface.reset();
  m_background = nullptr;
  m_mainContainer = nullptr;
  m_searchInput = nullptr;
  m_pointerInside = false;
  m_rebuildRequested = false;
}

void SettingsWindow::requestRebuild() {
  if (m_surface == nullptr) {
    return;
  }
  scheduleDraftSave();
  m_rebuildRequested = true;
  m_surface->requestLayout();
}

void SettingsWindow::prepareFrame(bool /*needsUpdate*/, bool needsLayout) {
  if (m_renderContext == nullptr || m_surface == nullptr) {
    return;
  }
  const std::uint32_t width = m_surface->width();
  const std::uint32_t height = m_surface->height();
  if (width == 0 || height == 0) {
    return;
  }

  (void)m_renderContext->makeCurrent(m_surface->renderTarget());
  Renderer& renderer = m_surface->renderTarget().renderer();
  const float floatWidth = static_cast<float>(width);
  const float floatHeight = static_cast<float>(height);
  const bool firstBuild = m_sceneRoot == nullptr;
  const bool sizeChanged = !firstBuild && (m_lastWidth != floatWidth || m_lastHeight != floatHeight);

  if (firstBuild || m_rebuildRequested
      || (sizeChanged && (m_activePage == Page::HotCorners || m_activePage == Page::Displays))) {
    buildScene(floatWidth, floatHeight);
    m_lastWidth = floatWidth;
    m_lastHeight = floatHeight;
    m_rebuildRequested = false;
  } else if (sizeChanged || needsLayout) {
    m_sceneRoot->setSize(floatWidth, floatHeight);
    resizeSceneChrome(floatWidth, floatHeight);
    m_sceneRoot->layout(renderer);
    m_lastWidth = floatWidth;
    m_lastHeight = floatHeight;
  }
}

void SettingsWindow::resizeSceneChrome(float width, float height) {
  if (m_background != nullptr) {
    m_background->setSize(width, height);
  }
  if (m_mainContainer != nullptr) {
    m_mainContainer->setSize(width, height);
  }
}

void SettingsWindow::buildScene(float width, float height) {
  const float scale = m_uiScale;
  m_sceneWidth = width;
  m_inputDispatcher.setSceneRoot(nullptr);
  if (m_surface != nullptr) {
    m_surface->setSceneRoot(nullptr);
  }
  if (m_selectPopup != nullptr) {
    m_selectPopup->closeSelectDropdown();
  }
  m_sceneRoot.reset();
  m_background = nullptr;
  m_mainContainer = nullptr;
  m_searchInput = nullptr;

  Renderer& renderer = m_surface->renderTarget().renderer();

  m_sceneRoot = ui::node({.width = width, .height = height});
  if (m_selectPopup != nullptr) {
    m_sceneRoot->setPopupContext(m_selectPopup.get());
  }
  m_sceneRoot->setAnimationManager(&m_animations);
  m_sceneRoot->setSize(width, height);

  m_sceneRoot->addChild(ui::box({
      .width = width,
      .height = height,
      .configure = [this](Box& box) {
        m_background = &box;
        box.setPanelStyle();
        box.setRadius(0.0F);
        box.setBorder(clearColor(), 0.0F);
        box.setPosition(0.0F, 0.0F);
        box.setFill(colorSpecFromRole(ColorRole::Surface));
      },
  }));

  auto main = ui::column({
      .align = FlexAlign::Stretch,
      .justify = FlexJustify::Start,
      .gap = Style::spaceMd * scale,
      .padding = Style::spaceLg * scale,
      .width = width,
      .height = height,
  });
  main->addChild(buildHeader(scale));
  main->addChild(buildFilterRow(scale));

  auto body = ui::row({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
      .flexGrow = 1.0F,
  });
  body->addChild(buildSidebar(scale));
  body->addChild(ui::separator({.orientation = SeparatorOrientation::VerticalRule}));
  body->addChild(buildContent(renderer, scale));
  main->addChild(std::move(body));

  main->layout(renderer);
  m_mainContainer = static_cast<Flex*>(m_sceneRoot->addChild(std::move(main)));

  m_inputDispatcher.setSceneRoot(m_sceneRoot.get());
  m_inputDispatcher.setTextInputContext(m_surface->wlSurface(), m_wayland->textInputService());
  m_surface->setSceneRoot(m_sceneRoot.get());

  if (m_searchInput != nullptr && (m_focusSearchOnRebuild || m_lastWidth == 0.0F)) {
    m_inputDispatcher.setFocus(m_searchInput->inputArea());
    if (m_restoreSearchCaret && m_focusSearchOnRebuild) {
      // IME preedit is not part of surroundingText; restore the caret only.
      const std::size_t caret = std::min(m_searchCaret, m_searchQuery.size());
      m_searchInput->selectRange(caret, caret);
    }
  }
  m_restoreSearchCaret = false;
  m_focusSearchOnRebuild = false;
}

umbriel::General SettingsWindow::generalValues() const {
  return m_state.general.value_or(umbriel::General{});
}

bool SettingsWindow::effectiveGeneralBool(std::string_view path, bool fallback) const {
  if (const toml::node* node = m_store.get(path); node != nullptr && node->is_boolean()) {
    return node->value<bool>().value_or(fallback);
  }

  const umbriel::General general = generalValues();
  if (path == "general.xwayland") {
    return general.xwayland;
  }
  if (path == "general.xwayland_native_resolution") {
    return general.xwaylandNativeResolution;
  }
  if (path == "general.xwayland_xsettings") {
    return general.xwaylandXsettings;
  }
  if (path == "general.nvidia_sync_workaround") {
    return general.nvidiaSyncWorkaround;
  }
  if (path == "general.show_cheatsheet") {
    return general.showCheatsheet;
  }
  if (path == "general.focus_on_activate") {
    return general.focusOnActivate;
  }
  if (path == "general.attach_modal_dialogs") {
    return general.attachModalDialogs;
  }
  if (path == "general.honor_restored_maximize") {
    return general.honorRestoredMaximize;
  }
  return fallback;
}

std::optional<std::string> SettingsWindow::effectiveModKey() const {
  if (const toml::node* node = m_store.get("general.mod_key"); node != nullptr) {
    if (node->is_string()) {
      return node->value<std::string>();
    }
    return std::nullopt;
  }

  const umbriel::General general = generalValues();
  return general.modKey;
}

void SettingsWindow::setGeneralBool(std::string_view path, bool value) {
  if (!m_store.loaded()) {
    return;
  }
  m_store.setBool(path, value);
  m_applyNotice.clear();
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::setModKey(std::string_view value) {
  if (!m_store.loaded()) {
    return;
  }
  if (value.empty()) {
    (void)m_store.remove("general.mod_key");
  } else {
    m_store.setString("general.mod_key", value);
  }
  m_applyNotice.clear();
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::resetGeneralPage() {
  if (!m_store.loaded()) {
    return;
  }
  static constexpr std::string_view kPaths[] = {
      "general.mod_key",
      "general.xwayland",
      "general.xwayland_primary_output",
      "general.xwayland_native_resolution",
      "general.xwayland_xsettings",
      "general.nvidia_sync_workaround",
      "general.show_cheatsheet",
      "general.focus_on_activate",
      "general.attach_modal_dialogs",
      "general.honor_restored_maximize",
      "events.lid_open",
      "events.lid_close",
      "screencast.disable_dynamic_confirmation",
  };
  for (const std::string_view path : kPaths) {
    (void)m_store.remove(path);
  }
  m_applyNotice = "General overrides are staged for removal. Review and press Apply.";
  m_applyNoticeError = false;
  requestRebuild();
}

bool SettingsWindow::hasPendingChanges() const {
  if (!m_store.loaded() && !m_outputsStore.loaded()) {
    return false;
  }
  return m_store.dirty() || m_outputsStore.dirty() || m_icons.dirty() || m_cursorDraft.dirty()
      || m_defaultApps.dirty();
}

std::filesystem::path SettingsWindow::draftPath() { return files::stateDirectory() / "draft.json"; }

void SettingsWindow::scheduleDraftSave() {
  if (m_draftRestoring) {
    return;
  }
  m_draftTimer.start(std::chrono::milliseconds(250), [this]() { saveDraft(); });
}

void SettingsWindow::saveDraft() {
  if (m_draftRestoring) {
    return;
  }
  const bool hasDraft = m_store.dirty() || m_outputsStore.dirty() || m_icons.dirty() || m_cursorDraft.dirty()
      || m_defaultApps.dirty() || m_windowRuleDraft.has_value() || m_workspaceRuleDraft.has_value()
      || m_tableDraft.has_value();
  const auto path = draftPath();
  if (!hasDraft) {
    std::error_code ec;
    std::filesystem::remove(path, ec);
    return;
  }

  nlohmann::json draft{
      {"version", 1},
      {"config", m_state.configPath.string()},
  };
  if (m_store.dirty() && m_store.loaded()) {
    draft["managed"] = m_store.serialize();
  }
  if (m_outputsStore.dirty() && m_outputsStore.loaded()) {
    draft["outputs"] = m_outputsStore.serialize();
  }
  if (m_icons.dirty()) {
    draft["icons"] = {
        {"theme", m_icons.theme},
        {"loadedTheme", m_icons.loadedTheme},
        {"resetRequested", m_icons.resetRequested},
    };
  }
  if (m_cursorDraft.dirty()) {
    draft["cursors"] = {
        {"theme", m_cursorDraft.theme},
        {"size", m_cursorDraft.size},
        {"loadedTheme", m_cursorDraft.loadedTheme},
        {"loadedSize", m_cursorDraft.loadedSize},
        {"resetTheme", m_cursorDraft.resetTheme},
        {"resetAll", m_cursorDraft.resetAll},
        {"effect", m_cursorDraft.effect},
        {"loadedEffect", m_cursorDraft.loadedEffect},
    };
  }
  if (m_defaultApps.dirty()) {
    nlohmann::json choices = nlohmann::json::object();
    for (const auto& [id, value] : m_defaultApps.choices) {
      choices[id] = optionalStringJson(value);
    }
    nlohmann::json loadedChoices = nlohmann::json::object();
    for (const auto& [id, value] : m_defaultApps.loadedChoices) {
      loadedChoices[id] = optionalStringJson(value);
    }
    draft["defaultApps"] = {
        {"choices", std::move(choices)},
        {"loadedChoices", std::move(loadedChoices)},
        {"resetRequested", m_defaultApps.resetRequested},
    };
  }
  if (m_windowRuleDraft.has_value()) {
    draft["windowRuleDraft"] = *m_windowRuleDraft;
    draft["windowRuleEditIndex"] = m_windowRuleEditIndex.has_value()
        ? nlohmann::json(static_cast<std::int64_t>(*m_windowRuleEditIndex))
        : nlohmann::json(nullptr);
    draft["windowRuleEditFingerprint"] = m_windowRuleEditFingerprint;
  }
  if (m_workspaceRuleDraft.has_value()) {
    draft["workspaceRuleDraft"] = *m_workspaceRuleDraft;
    draft["workspaceRuleEditKey"] = m_workspaceRuleEditKey;
  }
  if (m_tableDraft.has_value()) {
    draft["tableTab"] = m_tableTab;
    draft["tableDraft"] = *m_tableDraft;
    draft["tableEditIndex"] = m_tableEditIndex.has_value()
        ? nlohmann::json(static_cast<std::int64_t>(*m_tableEditIndex))
        : nlohmann::json(nullptr);
  }

  std::error_code ec;
  std::filesystem::create_directories(files::stateDirectory(), ec);
  std::string error;
  if (!files::writeTextAtomic(path, draft.dump(), &error)) {
    kLog.warn("could not save draft: {}", error);
    return;
  }
  std::filesystem::permissions(
      path, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
      std::filesystem::perm_options::replace, ec
  );
}

void SettingsWindow::clearDraft() {
  std::error_code ec;
  std::filesystem::remove(draftPath(), ec);
}

void SettingsWindow::restoreDraft() {
  std::string text;
  if (!files::readText(draftPath(), text, nullptr)) {
    return;
  }
  nlohmann::json draft;
  try {
    draft = nlohmann::json::parse(text);
  } catch (const nlohmann::json::exception&) {
    clearDraft();
    return;
  }
  if (!draft.is_object() || draft.value("config", std::string{}) != m_state.configPath.string()) {
    return;
  }

  m_draftRestoring = true;
  bool restored = false;
  if (draft.contains("managed") && draft["managed"].is_string()) {
    std::string error;
    if (m_store.loadText(draft["managed"].get<std::string>(), &error)) {
      m_store.setPath(m_state.managedPath);
      restored = true;
    }
  }
  if (draft.contains("outputs") && draft["outputs"].is_string()) {
    std::string error;
    if (m_outputsStore.loadText(draft["outputs"].get<std::string>(), &error)) {
      m_outputsStore.setPath(m_state.outputsPath);
      restored = true;
    }
  }
  if (draft.contains("icons") && draft["icons"].is_object()) {
    const auto& value = draft["icons"];
    m_icons.theme = value.value("theme", m_icons.theme);
    m_icons.loadedTheme = value.value("loadedTheme", m_icons.loadedTheme);
    m_icons.resetRequested = value.value("resetRequested", m_icons.resetRequested);
    restored = restored || m_icons.dirty();
  }
  if (draft.contains("cursors") && draft["cursors"].is_object()) {
    const auto& value = draft["cursors"];
    m_cursorDraft.theme = value.value("theme", m_cursorDraft.theme);
    m_cursorDraft.size = value.value("size", m_cursorDraft.size);
    m_cursorDraft.loadedTheme = value.value("loadedTheme", m_cursorDraft.loadedTheme);
    m_cursorDraft.loadedSize = value.value("loadedSize", m_cursorDraft.loadedSize);
    m_cursorDraft.resetTheme = value.value("resetTheme", m_cursorDraft.resetTheme);
    m_cursorDraft.resetAll = value.value("resetAll", m_cursorDraft.resetAll);
    m_cursorDraft.effect = value.value("effect", m_cursorDraft.effect);
    m_cursorDraft.loadedEffect = value.value("loadedEffect", m_cursorDraft.loadedEffect);
    restored = restored || m_cursorDraft.dirty();
  }
  if (draft.contains("defaultApps") && draft["defaultApps"].is_object()) {
    const auto& value = draft["defaultApps"];
    const auto restoreMap = [](const nlohmann::json& node,
                               std::unordered_map<std::string, std::optional<std::string>>& map) {
      if (!node.is_object()) {
        return;
      }
      for (const auto& [key, entry] : node.items()) {
        if (entry.is_string()) {
          map[key] = entry.get<std::string>();
        } else if (entry.is_null()) {
          map[key] = std::nullopt;
        }
      }
    };
    restoreMap(value.value("choices", nlohmann::json::object()), m_defaultApps.choices);
    restoreMap(value.value("loadedChoices", nlohmann::json::object()), m_defaultApps.loadedChoices);
    m_defaultApps.resetRequested = value.value("resetRequested", m_defaultApps.resetRequested);
    restored = restored || m_defaultApps.dirty();
  }
  if (draft.contains("windowRuleDraft") && draft["windowRuleDraft"].is_object()) {
    m_windowRuleDraft = draft["windowRuleDraft"];
    if (draft.contains("windowRuleEditIndex") && draft["windowRuleEditIndex"].is_number_integer()) {
      m_windowRuleEditIndex = static_cast<std::size_t>(draft["windowRuleEditIndex"].get<std::int64_t>());
    } else {
      m_windowRuleEditIndex.reset();
    }
    m_windowRuleEditFingerprint = draft.value("windowRuleEditFingerprint", std::string{});
    restored = true;
  }
  if (draft.contains("workspaceRuleDraft") && draft["workspaceRuleDraft"].is_object()) {
    m_workspaceRuleDraft = draft["workspaceRuleDraft"];
    m_workspaceRuleEditKey = draft.value("workspaceRuleEditKey", std::string{});
    restored = true;
  }
  if (draft.contains("tableDraft") && draft["tableDraft"].is_object()) {
    m_tableTab = draft.value("tableTab", m_tableTab);
    m_tableDraft = draft["tableDraft"];
    if (draft.contains("tableEditIndex") && draft["tableEditIndex"].is_number_integer()) {
      m_tableEditIndex = static_cast<std::size_t>(draft["tableEditIndex"].get<std::int64_t>());
    } else {
      m_tableEditIndex.reset();
    }
    refreshTableRules();
    restored = true;
  }
  m_draftRestoring = false;
  if (restored) {
    clearDraft();
    m_applyNotice = "Restored unsaved changes from the previous session.";
    m_applyNoticeError = false;
    scheduleDraftSave();
    requestRebuild();
  }
}

std::vector<std::string> SettingsWindow::pendingChangeSummary() const {
  std::vector<std::string> lines;
  const auto addFileDiff = [&lines](std::string_view title, const std::filesystem::path& path, std::string_view next) {
    std::string previous;
    (void)files::readText(path, previous, nullptr);
    const std::vector<std::string> diff = lineDiff(previous, next);
    lines.push_back(std::string(title));
    constexpr std::size_t kLimit = 80;
    for (std::size_t index = 0; index < diff.size() && index < kLimit; ++index) {
      lines.push_back(diff[index]);
    }
    if (diff.size() > kLimit) {
      lines.push_back(std::format("… {} more changed lines", diff.size() - kLimit));
    }
    if (diff.empty()) {
      lines.push_back("(no text differences)");
    }
  };
  if (m_store.dirty()) {
    addFileDiff("Managed settings · umbriel-settings.toml", m_state.managedPath, m_store.serialize());
  }
  if (m_outputsStore.dirty()) {
    addFileDiff("Display overrides · umbriel-outputs.toml", m_state.outputsPath, m_outputsStore.serialize());
  }
  if (m_icons.dirty()) {
    lines.push_back(m_icons.resetRequested ? "Icon theme · reset to system default"
                                           : std::format("Icon theme · {} → {}", m_icons.loadedTheme, m_icons.theme));
  }
  if (m_cursorDraft.dirty()) {
    lines.push_back(m_cursorDraft.resetAll ? "Cursor theme, size and effect · reset"
        : m_cursorDraft.resetTheme            ? "Cursor theme · reset"
                                              : "Cursor theme/size/effect changed");
  }
  if (m_defaultApps.dirty()) {
    lines.push_back(std::format(
        "Default apps · {} categor{} changed", default_apps::changedCategoryCount(m_defaultApps),
        default_apps::changedCategoryCount(m_defaultApps) == 1 ? "y" : "ies"
    ));
  }
  if (m_windowRuleDraft.has_value()) {
    lines.push_back(std::format(
        "Window rule editor · {}",
        window_rules::ruleTitle(*m_windowRuleDraft)
    ));
  }
  if (m_workspaceRuleDraft.has_value()) {
    lines.push_back("Workspace rule editor has unsaved edits");
  }
  if (m_tableDraft.has_value()) {
    lines.push_back(std::format("{} editor has unsaved edits", m_tableTab));
  }
  return lines;
}

void SettingsWindow::openReview() {
  if (!hasPendingChanges()) {
    return;
  }
  m_reviewOpen = true;
  m_contentScrollState.offset = 0.0F;
  requestRebuild();
}

std::unique_ptr<Node> SettingsWindow::buildReviewPage(float scale) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
      .padding = Style::spaceMd * scale,
  });
  page->addChild(makeLabel(
      "Review changes", Style::fontSizeTitle * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  page->addChild(makeLabel(
      "Nothing has been written yet. Review the pending changes below before confirming.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  const std::vector<std::string> lines = pendingChangeSummary();
  auto card = ui::column({
      .align = FlexAlign::Stretch,
      .gap = 2.0F * scale,
      .padding = Style::spaceMd * scale,
      .fill = colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.30F),
      .radius = Style::scaledRadiusMd(scale),
      .border = colorSpecFromRole(ColorRole::OutlineVariant, 0.45F),
      .borderWidth = Style::borderWidth,
  });
  for (const std::string& line : lines) {
    const bool header = !line.empty() && line[0] != '+' && line[0] != '-' && line[0] != ' ' && line != "(no text differences)"
        && line.find("more changed lines") == std::string::npos;
    card->addChild(makeLabel(
        line, (header ? Style::fontSizeBody : Style::fontSizeCaption) * scale,
        colorSpecFromRole(line.starts_with("+") ? ColorRole::Primary
                            : line.starts_with("-") ? ColorRole::Error
                                                    : header ? ColorRole::OnSurface : ColorRole::OnSurfaceVariant),
        header ? FontWeight::Bold : FontWeight::Normal
    ));
  }
  page->addChild(std::move(card));
  const bool blocked = m_windowRuleDraft.has_value() || m_workspaceRuleDraft.has_value()
      || m_tableDraft.has_value();
  if (blocked) {
    page->addChild(makeLabel(
        "Save or cancel the open rule editor before applying.", Style::fontSizeCaption * scale,
        colorSpecFromRole(ColorRole::Error)
    ));
  }
  auto actions = ui::row({
      .align = FlexAlign::Center,
      .justify = FlexJustify::End,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  actions->addChild(ui::button({
      .text = "Back",
      .fontSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Ghost,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick =
          [this]() {
            m_reviewOpen = false;
            requestRebuild();
          },
  }));
  actions->addChild(ui::button({
      .text = "Confirm Apply",
      .fontSize = Style::fontSizeCaption * scale,
      .enabled = !blocked,
      .variant = ButtonVariant::Primary,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick =
          [this]() {
            m_reviewOpen = false;
            applyChanges();
          },
  }));
  page->addChild(std::move(actions));
  return page;
}

bool SettingsWindow::canTryDisplays() const {
  return m_activePage == Page::Displays && m_outputsStore.dirty() && m_outputsStore.loaded()
      && !m_store.dirty() && !m_icons.dirty() && !m_cursorDraft.dirty() && !m_defaultApps.dirty()
      && !m_windowRuleDraft.has_value() && !m_workspaceRuleDraft.has_value() && !m_tableDraft.has_value()
      && m_trialId.empty();
}

void SettingsWindow::resetTrialState() {
  m_trialTimer.stop();
  m_trialId.clear();
  m_trialTokenPath.clear();
  m_trialDeadlineMs = 0;
  m_trialShownSeconds = -1;
}

void SettingsWindow::adoptPendingTrial() {
  const trial::Pending pending = trial::pending(m_state.configPath);
  if (!pending.active) {
    return;
  }
  m_trialId = pending.id;
  m_trialTokenPath = pending.tokenPath;
  m_trialDeadlineMs = pending.deadlineEpochMs;
  m_trialShownSeconds = -1;
  updateTrialState();
  m_trialTimer.startRepeating(std::chrono::milliseconds(500), [this]() { updateTrialState(); });
}

void SettingsWindow::reloadAfterTrial(std::string_view notice) {
  resetTrialState();
  reloadConfiguration();
  m_applyNotice = std::string(notice);
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::updateTrialState() {
  if (m_trialId.empty()) {
    m_trialTimer.stop();
    return;
  }
  std::error_code ec;
  if (std::filesystem::exists(m_trialTokenPath, ec) && !ec) {
    const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::system_clock::now().time_since_epoch()
    )
                         .count();
    const long long remainingMs = std::max(0LL, m_trialDeadlineMs - now);
    const int seconds = static_cast<int>((remainingMs + 999) / 1000);
    if (seconds != m_trialShownSeconds) {
      m_trialShownSeconds = seconds;
      m_applyNotice = std::format(
          "Trying display changes. Press Keep to keep them; otherwise the previous settings will be restored "
          "automatically in {} second{}.",
          seconds, seconds == 1 ? "" : "s"
      );
      m_applyNoticeError = false;
      requestRebuild();
    }
    return;
  }

  const trial::Outcome result = trial::outcome(m_trialId);
  if (result.ended) {
    if (result.restored) {
      reloadAfterTrial("The display trial ended and the previous settings were restored automatically.");
    } else if (result.kept) {
      resetTrialState();
      m_applyNotice = "Kept the display changes.";
      m_applyNoticeError = false;
      requestRebuild();
    } else {
      resetTrialState();
      m_applyNotice = "The display trial ended. Check the display overrides before continuing.";
      m_applyNoticeError = true;
      requestRebuild();
    }
  }
}

void SettingsWindow::keepTrial() {
  if (m_trialId.empty()) {
    return;
  }
  std::string error;
  if (!trial::keep(m_trialId, &error)) {
    m_applyNotice = error.empty() ? "Could not keep the display trial." : error;
    m_applyNoticeError = true;
    requestRebuild();
    return;
  }
  resetTrialState();
  m_applyNotice = "Kept the display changes.";
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::revertTrial() {
  if (m_trialId.empty()) {
    return;
  }
  std::string error;
  if (!trial::restoreNow(m_trialId, &error)) {
    m_applyNotice = error.empty() ? "Could not restore the previous display settings." : error;
    m_applyNoticeError = true;
    requestRebuild();
    return;
  }
  reloadAfterTrial("Restored the previous display settings.");
}

void SettingsWindow::tryChanges() {
  applyChanges(true);
}

void SettingsWindow::reloadIconThemes() {
  m_iconThemes = icon_theme::discover(xdg::iconBaseDirs());
  m_iconThemesLoaded = true;
  m_iconsError = m_iconThemes.empty() ? "No icon themes were found in the XDG icon directories." : "";
  syncIconDraft();
}

void SettingsWindow::syncIconDraft() {
  if (m_icons.dirty()) {
    return;
  }
  const icons::EffectiveTheme effective = icons::effectiveTheme(m_iconThemes);
  m_icons.theme = effective.theme;
  m_icons.loadedTheme = effective.theme;
  m_icons.resetRequested = false;
}

void SettingsWindow::resetIconsPage() {
  m_icons.reset();
  m_applyNotice = "Icon overrides are staged for removal. Review and press Apply.";
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::reloadCursorThemes() {
  m_cursorThemes = cursor_theme::discover(xdg::cursorSearchDirs());
  m_cursorThemesLoaded = true;
  m_cursorError = m_cursorThemes.empty() ? "No cursor themes were found in the Xcursor directories." : "";
  syncCursorDraft();
}

void SettingsWindow::syncCursorDraft() {
  if (m_cursorDraft.dirty()) {
    return;
  }
  const cursors::Effective effective = cursors::effective(m_store, m_state);
  m_cursorDraft.theme = effective.theme;
  m_cursorDraft.size = std::clamp(effective.size, 1, 512);
  m_cursorDraft.loadedTheme = effective.theme;
  m_cursorDraft.loadedSize = m_cursorDraft.size;
  m_cursorDraft.effect = effective.effect;
  m_cursorDraft.loadedEffect = effective.effect;
  m_cursorDraft.resetTheme = false;
  m_cursorDraft.resetAll = false;
}

void SettingsWindow::resetCursorsPage() {
  m_cursorDraft.resetAllValues();
  m_applyNotice = "Cursor overrides are staged for removal. Review and press Apply.";
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::reloadAppCatalog() {
  m_appCatalog = desktop_entry::discover(applicationDirs());
  m_appsLoaded = true;
  m_appsError = m_appCatalog.apps.empty() ? "No desktop entries were found in the XDG application directories." : "";
  syncDefaultAppsDraft();
}

void SettingsWindow::syncDefaultAppsDraft() {
  if (m_defaultApps.dirty()) {
    return;
  }
  m_defaultApps = default_apps::load();
}

void SettingsWindow::resetDefaultAppsPage() {
  m_defaultApps.reset();
  m_applyNotice = "Default application overrides are staged for removal. Review and press Apply.";
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::loadSchema() {
  m_schema = {};
  m_schemaError.clear();
  m_animationError.clear();
  m_animationSnapshot = {};
  m_appearanceError.clear();
  m_appearanceSnapshot = {};
  m_inputError.clear();
  m_inputSnapshot = {};
  m_layoutError.clear();
  m_layoutSnapshot = {};
  m_outputError.clear();
  m_outputSnapshot = {};
  clearAdvancedCaches();

  schema::Result result = schema::load();
  if (!result.ok()) {
    m_schemaError = result.error;
    return;
  }
  m_schema = std::move(result.catalog);
  refreshAnimation();
  refreshAppearance();
  refreshInput();
  refreshLayout();
  refreshOutputLayout();
}

void SettingsWindow::refreshAppearance() {
  schema_values::Snapshot snapshot = schema_values::loadSection("appearance");
  if (!snapshot.ok()) {
    m_appearanceError = snapshot.error;
    m_appearanceSnapshot = {};
    return;
  }
  m_appearanceError.clear();
  m_appearanceSnapshot = std::move(snapshot);
}

void SettingsWindow::captureAppearanceBaseline() {
  m_appearanceBaseline = schema_values::captureManagedValues(m_store, m_schema, "appearance");
}

void SettingsWindow::refreshAnimation() {
  schema_values::Snapshot snapshot = schema_values::loadSection("animation");
  if (!snapshot.ok()) {
    m_animationError = snapshot.error;
    m_animationSnapshot = {};
    return;
  }
  m_animationError.clear();
  m_animationSnapshot = std::move(snapshot);
}

void SettingsWindow::captureAnimationBaseline() {
  m_animationBaseline = schema_values::captureManagedValues(m_store, m_schema, "animation");
}

void SettingsWindow::resetAnimationPage() {
  const std::size_t removed = schema_values::resetAnimation(m_store, m_schema);
  m_applyNotice = removed > 0
      ? "Animation overrides are staged for removal. Review and press Apply."
      : "No managed Animation keys were present to remove.";
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::resetAppearancePage() {
  const std::size_t removed = schema_values::resetAppearance(m_store, m_schema);
  m_applyNotice = removed > 0
      ? "Appearance overrides are staged for removal. Review and press Apply."
      : "No managed Appearance keys were present to remove.";
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::refreshInput() {
  schema_values::Snapshot snapshot = schema_values::loadSection("input");
  if (!snapshot.ok()) {
    m_inputError = snapshot.error;
    m_inputSnapshot = {};
    return;
  }
  m_inputError.clear();
  m_inputSnapshot = std::move(snapshot);
}

void SettingsWindow::captureInputBaseline() {
  m_inputBaseline = schema_values::captureManagedValues(m_store, m_schema, "input");
}

void SettingsWindow::resetInputPage() {
  const std::size_t removed = schema_values::resetInput(m_store, m_schema);
  m_applyNotice = removed > 0
      ? "Input overrides are staged for removal. Review and press Apply."
      : "No managed Input keys were present to remove.";
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::refreshLayout() {
  schema_values::Snapshot merged;
  merged.section = "layout";
  std::string errors;
  for (const std::string_view section : {"layout", "workspaces", "overview"}) {
    schema_values::Snapshot snapshot = schema_values::loadSection(section);
    if (!snapshot.ok()) {
      if (!errors.empty()) {
        errors += '\n';
      }
      errors += snapshot.error;
      continue;
    }
    for (auto& [path, value] : snapshot.values) {
      merged.values.emplace(std::move(path), std::move(value));
    }
  }
  if (errors.empty()) {
    m_layoutError.clear();
  } else {
    m_layoutError = std::move(errors);
  }
  m_layoutSnapshot = std::move(merged);
}

void SettingsWindow::captureLayoutBaseline() {
  m_layoutBaseline.clear();
  for (const std::string_view section : {"layout", "workspaces", "overview"}) {
    const auto values = schema_values::captureManagedValues(m_store, m_schema, section);
    m_layoutBaseline.insert(values.begin(), values.end());
  }
}

void SettingsWindow::refreshOutputLayout() {
  schema_values::Snapshot snapshot = schema_values::loadOptionalSection("output");
  if (!snapshot.ok()) {
    m_outputError = snapshot.error;
    m_outputSnapshot = {};
    return;
  }
  m_outputError.clear();
  m_outputSnapshot = std::move(snapshot);
}

void SettingsWindow::captureOutputLayoutBaseline() {
  m_outputBaseline.clear();
  for (const umbriel::Output& output : m_state.outputs) {
    for (const std::string_view key :
         {"layout.mode", "layout.scrolling.default_extent_fraction", "workspace_axis", "cyclic_workspaces"}) {
      const std::string path = "output." + output.name + "." + std::string(key);
      if (const toml::node* node = m_outputsStore.get(path); node != nullptr) {
        m_outputBaseline.emplace(path, schema_values::tomlToJson(*node));
      }
    }
  }
}

void SettingsWindow::refreshWorkspaces() {
  m_workspaces = workspaces::query();
  m_workspacesError = m_workspaces.error;
}

void SettingsWindow::refreshWorkspaceRules() {
  m_workspaceRules = workspace_rules::load(m_store);
  m_workspaceRulesError = m_workspaceRules.error;
}

void SettingsWindow::refreshWindowRules() {
  m_windowRules = window_rules::load(m_store);
  m_windowRulesError = m_windowRules.error;
}

void SettingsWindow::refreshWindowRuleWindows() {
  window_rules::WindowList list = window_rules::listWindows();
  m_windowRuleWindows = std::move(list.windows);
  m_windowRuleWindowsError = std::move(list.error);
  m_windowRuleUsableAreas = window_rules::listUsableAreas();
}

void SettingsWindow::loadAdvancedSection(std::string_view section) {
  const std::string key(section);
  if (m_advancedSnapshots.contains(key) || m_advancedErrors.contains(key)) {
    return;
  }
  schema_values::Snapshot snapshot = schema_values::loadSection(section);
  if (!snapshot.ok()) {
    m_advancedErrors.emplace(key, snapshot.error);
    return;
  }
  m_advancedSnapshots.emplace(key, std::move(snapshot));
}

void SettingsWindow::clearAdvancedCaches() {
  m_advancedSnapshots.clear();
  m_advancedErrors.clear();
}

void SettingsWindow::captureAdvancedBaseline() {
  m_advancedBaseline = schema_values::captureManagedValues(m_store, m_schema, "");
}

void SettingsWindow::resetLayoutPage() {
  std::vector<std::string> outputs;
  outputs.reserve(m_state.outputs.size());
  for (const umbriel::Output& output : m_state.outputs) {
    outputs.push_back(output.name);
  }
  std::size_t removed = schema_values::resetLayout(m_store, m_schema, outputs);
  removed += schema_values::resetLayout(m_outputsStore, m_schema, outputs);
  m_workspaceRuleDraft.reset();
  m_workspaceRuleEditKey.clear();
  m_workspaceRuleError.clear();
  m_workspaceRuleExpanded = false;
  refreshWorkspaceRules();
  m_applyNotice = removed > 0
      ? "Layout overrides and managed workspace rules are staged for removal. Review and press Apply."
      : "No managed Layout keys were present to remove.";
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::resetWindowRules() {
  window_rules::setManagedRules(m_store, {});
  m_windowRules.managed.clear();
  m_windowRuleDraft.reset();
  m_windowRuleEditIndex.reset();
  m_windowRuleEditFingerprint.clear();
  m_windowRuleError.clear();
  m_windowRuleFieldsExpanded = false;
  m_windowRuleCaptureAdvanced = false;
  m_windowRuleExpandedConfigs.clear();
  m_windowRulePickerOpen = false;
  m_windowRuleWindows.clear();
  m_windowRuleWindowsError.clear();
  m_windowRuleCaptureNotice.clear();
  refreshWindowRules();
  m_applyNotice = "Managed window rules are staged for removal. Review and press Apply.";
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::refreshHotCorners() {
  schema_values::Snapshot snapshot = schema_values::loadSection("hot_corners");
  if (!snapshot.ok()) {
    m_hotCornersError = snapshot.error;
    m_hotCornersSnapshot = {};
    return;
  }
  m_hotCornersError.clear();
  m_hotCornersSnapshot = std::move(snapshot);
}

void SettingsWindow::captureHotCornersBaseline() {
  m_hotCornersBaseline = schema_values::captureManagedValues(m_store, m_schema, "hot_corners");
}

void SettingsWindow::resetHotCornersPage() {
  const std::size_t removed = schema_values::resetHotCorners(m_store, m_schema);
  m_applyNotice = removed > 0
      ? "Hot corner overrides are staged for removal. Review and press Apply."
      : "No managed Hot Corner keys were present to remove.";
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::refreshAutostart() {
  schema_values::Snapshot snapshot = schema_values::loadSection("general");
  if (!snapshot.ok()) {
    m_autostartError = snapshot.error;
    m_autostartSnapshot = {};
    return;
  }
  m_autostartError.clear();
  m_autostartSnapshot = std::move(snapshot);
}

void SettingsWindow::captureAutostartBaseline() {
  m_autostartBaseline.reset();
  if (const toml::node* node = m_store.get("general.autostart"); node != nullptr) {
    nlohmann::json value = schema_values::tomlToJson(*node);
    if (!value.is_null()) {
      m_autostartBaseline = std::move(value);
    }
  }
}

void SettingsWindow::resetAutostartPage() {
  const std::size_t removed = schema_values::resetAutostart(m_store);
  m_applyNotice = removed > 0
      ? "Autostart is staged to return to the inherited list. Review and press Apply."
      : "No managed Autostart list was present to remove.";
  m_applyNoticeError = false;
  requestRebuild();
}

void SettingsWindow::refreshLiveState() {
  if (m_windowRulePickerOpen && m_activePage == Page::WindowRules) {
    window_rules::WindowList list = window_rules::listWindows();
    auto areas = window_rules::listUsableAreas();
    std::string signature;
    for (const window_rules::WindowInfo& window : list.windows) {
      signature += window.id + "|" + window.appId + "|" + window.title + "|" + window.output + "|"
          + std::to_string(window.x) + "," + std::to_string(window.y) + "," + std::to_string(window.w) + ","
          + std::to_string(window.h) + "|" + (window.visible ? "1" : "0") + (window.focused ? "F" : "")
          + (window.floating ? "L" : "") + "\n";
    }
    for (const auto& [name, area] : areas) {
      signature += name + ":" + std::to_string(area.width) + "x" + std::to_string(area.height) + "@"
          + std::to_string(area.x) + "," + std::to_string(area.y) + "\n";
    }
    signature += list.error;
    if (signature != m_liveWindowsSignature) {
      m_liveWindowsSignature = std::move(signature);
      m_windowRuleWindows = std::move(list.windows);
      m_windowRuleWindowsError = std::move(list.error);
      m_windowRuleUsableAreas = std::move(areas);
      requestRebuild();
    }
    return;
  }
  if (m_activePage == Page::RulesDevices && m_tableTab == "layer_rule") {
    std::string error;
    std::vector<umbriel::LayerSurface> layers = umbriel::listLayers(&error);
    std::string signature;
    for (const umbriel::LayerSurface& layer : layers) {
      signature += layer.namespaceName + "|" + layer.layer + "|" + layer.output + "\n";
    }
    signature += error;
    std::string current;
    for (const umbriel::LayerSurface& layer : m_tableLayers) {
      current += layer.namespaceName + "|" + layer.layer + "|" + layer.output + "\n";
    }
    current += m_tableLayersError;
    if (signature != current) {
      m_tableLayers = std::move(layers);
      m_tableLayersError = std::move(error);
      requestRebuild();
    }
    return;
  }
  if (m_activePage == Page::Displays) {
    std::string error;
    std::vector<umbriel::Output> outputs = umbriel::listOutputs(&error);
    if (!error.empty() && outputs.empty()) {
      return;
    }
    std::string signature;
    for (const umbriel::Output& output : outputs) {
      signature += output.name + "|" + output.description + "|" + output.mode + "|"
          + std::to_string(output.width) + "x" + std::to_string(output.height) + "@"
          + std::to_string(output.x) + "," + std::to_string(output.y) + "|"
          + std::format("{:.4F}", output.scale) + "|" + output.transform + "|"
          + (output.enabled ? "1" : "0") + "\n";
    }
    if (signature != m_liveOutputsSignature) {
      m_liveOutputsSignature = std::move(signature);
      m_state.outputs = std::move(outputs);
      m_state.compositorRunning = m_state.compositorRunning || !m_state.outputs.empty();
      requestRebuild();
    }
  }
}

void SettingsWindow::discardChanges() {
  m_pendingResetPage = false;
  m_reviewOpen = false;
  m_store.discard();
  m_outputsStore.discard();
  m_icons.discard();
  m_cursorDraft.discard();
  m_defaultApps.discard();
  m_workspaceRuleDraft.reset();
  m_workspaceRuleEditKey.clear();
  m_workspaceRuleError.clear();
  m_workspaceRuleExpanded = false;
  m_windowRuleDraft.reset();
  m_windowRuleEditIndex.reset();
  m_windowRuleEditFingerprint.clear();
  m_windowRuleError.clear();
  m_windowRuleFieldsExpanded = false;
  m_windowRuleCaptureAdvanced = false;
  m_windowRuleExpandedConfigs.clear();
  m_windowRulePickerOpen = false;
  m_windowRuleWindows.clear();
  m_windowRuleWindowsError.clear();
  m_windowRuleCaptureNotice.clear();
  m_tableDraft.reset();
  m_tableEditIndex.reset();
  m_tableNotice.clear();
  m_tableNoticeError = false;
  refreshWorkspaceRules();
  refreshWindowRules();
  refreshTableRules();
  m_applyNotice.clear();
  m_applyNoticeError = false;
  if (!m_store.loadError().empty()) {
    m_applyNotice = m_store.loadError();
    m_applyNoticeError = true;
  } else if (!m_outputsStore.loadError().empty()) {
    m_applyNotice = m_outputsStore.loadError();
    m_applyNoticeError = true;
  }
  requestRebuild();
}

void SettingsWindow::reloadManagedStore() {
  m_pendingResetPage = false;
  m_store.setPath(m_state.managedPath);
  m_outputsStore.setPath(m_state.outputsPath);
  std::string error;
  if (!m_store.load(&error)) {
    m_storeError = error.empty() ? m_store.loadError() : error;
    m_applyNotice = m_storeError.empty() ? "Could not load the managed settings file." : m_storeError;
    m_applyNoticeError = true;
    requestRebuild();
    return;
  }
  m_storeError.clear();
  if (!m_outputsStore.load(&error)) {
    m_outputsStoreError = error.empty() ? m_outputsStore.loadError() : error;
    m_applyNotice = m_outputsStoreError.empty() ? "Could not load the display overrides file." : m_outputsStoreError;
    m_applyNoticeError = true;
    requestRebuild();
    return;
  }
  m_outputsStoreError.clear();
  m_applyNotice = "Reloaded the managed settings files.";
  m_applyNoticeError = false;

  loadSchema();
  captureAnimationBaseline();
  captureAppearanceBaseline();
  captureInputBaseline();
  captureLayoutBaseline();
  captureOutputLayoutBaseline();
  refreshOutputLayout();
  refreshWorkspaceRules();
  refreshWindowRules();
  refreshTableRules();
  syncCursorDraft();
  captureAdvancedBaseline();
  refreshHotCorners();
  captureHotCornersBaseline();
  refreshAutostart();
  captureAutostartBaseline();
  requestRebuild();
}

void SettingsWindow::reloadConfiguration() {
  m_pendingResetPage = false;
  if (m_windowRuleDraft.has_value()) {
    m_applyNotice = "Save or cancel the window rule editor before reloading the configuration.";
    m_applyNoticeError = false;
    requestRebuild();
    return;
  }
  if (m_workspaceRuleDraft.has_value()) {
    m_applyNotice = "Save or cancel the workspace rule editor before reloading the configuration.";
    m_applyNoticeError = false;
    requestRebuild();
    return;
  }
  if (m_tableDraft.has_value()) {
    m_applyNotice = "Save or cancel the rules editor before reloading the configuration.";
    m_applyNoticeError = false;
    requestRebuild();
    return;
  }
  if (hasPendingChanges()) {
    m_applyNotice = "Apply or discard unapplied edits before reloading the configuration.";
    m_applyNoticeError = false;
    requestRebuild();
    return;
  }

  m_state = umbriel::query(m_state.configPath);
  app::installPalette(m_state);
  reloadManagedStore();
  // reloadManagedStore() reports its own error when the managed file fails.
  if (m_store.loaded() && m_outputsStore.loaded()) {
    m_applyNotice = m_state.umbrielFound
        ? "Reloaded config.toml and the managed settings files from disk."
        : "Reloaded config.toml, but the umbriel command was not found.";
    m_applyNoticeError = false;
  }
  reloadIconThemes();
  reloadCursorThemes();
  reloadAppCatalog();
  refreshWorkspaces();
  requestRebuild();
}

void SettingsWindow::applyChanges(bool trialMode) {
  m_pendingResetPage = false;
  if (trialMode) {
    if (m_store.dirty() || m_icons.dirty() || m_cursorDraft.dirty() || m_defaultApps.dirty()) {
      m_applyNotice = "Try applies display changes only. Apply or discard the other pending edits first.";
      m_applyNoticeError = true;
      requestRebuild();
      return;
    }
    if (!canTryDisplays()) {
      return;
    }
  }
  if (m_windowRuleDraft.has_value()) {
    m_applyNotice = "Save or cancel the window rule editor before applying.";
    m_applyNoticeError = true;
    requestRebuild();
    return;
  }
  if (m_workspaceRuleDraft.has_value()) {
    m_applyNotice = "Save or cancel the workspace rule editor before applying.";
    m_applyNoticeError = true;
    requestRebuild();
    return;
  }
  if (m_tableDraft.has_value()) {
    m_applyNotice = "Save or cancel the rules editor before applying.";
    m_applyNoticeError = true;
    requestRebuild();
    return;
  }
  if (!hasPendingChanges()) {
    return;
  }
  if ((m_store.dirty() && !m_store.loaded()) || (m_outputsStore.dirty() && !m_outputsStore.loaded())) {
    m_applyNotice = m_store.dirty()
        ? (m_storeError.empty() ? "The managed settings file is not loaded." : m_storeError)
        : (m_outputsStoreError.empty() ? "The display overrides file is not loaded." : m_outputsStoreError);
    m_applyNoticeError = true;
    requestRebuild();
    return;
  }

  const bool hadIcons = m_icons.dirty();
  const bool hadCursors = m_cursorDraft.dirty();
  const bool hadDefaults = m_defaultApps.dirty();
  const std::size_t defaultChanges = hadDefaults ? default_apps::changedCategoryCount(m_defaultApps) : 0;
  m_applyNotice.clear();
  m_applyNoticeError = false;

  if (hadIcons) {
    if (const std::optional<std::string> error = icons::validate(m_icons, m_iconThemes); error.has_value()) {
      m_applyNotice = *error;
      m_applyNoticeError = true;
      requestRebuild();
      return;
    }
  }
  if (hadCursors) {
    if (const std::optional<std::string> error = cursors::validate(m_cursorDraft, m_cursorThemes);
        error.has_value()) {
      m_applyNotice = *error;
      m_applyNoticeError = true;
      requestRebuild();
      return;
    }
  }
  if (hadDefaults) {
    if (const std::optional<std::string> error = default_apps::validate(m_defaultApps, m_appCatalog);
        error.has_value()) {
      m_applyNotice = *error;
      m_applyNoticeError = true;
      requestRebuild();
      return;
    }
  }
  if (hadCursors) {
    cursors::applyToStore(m_store, m_cursorDraft);
  }

  std::vector<settings::ManagedFileContent> managedFiles;
  if (m_store.dirty()) {
    managedFiles.push_back(settings::ManagedFileContent{
        .path = m_state.managedPath,
        .content = m_store.serialize(),
    });
  }
  if (m_outputsStore.dirty()) {
    managedFiles.push_back(settings::ManagedFileContent{
        .path = m_state.outputsPath,
        .content = m_outputsStore.serialize(),
    });
  }
  if (!managedFiles.empty()) {
    const settings::ApplyResult validation = settings::validateManagedFiles(m_state.configPath, managedFiles);
    if (!validation.ok) {
      m_applyNotice = validation.error;
      m_applyNoticeError = true;
      kLog.warn("validation failed: {}", validation.error);
      requestRebuild();
      return;
    }
  }

  std::vector<settings::FileEdit> externalEdits;
  if (hadIcons) {
    const std::vector<settings::FileEdit> edits = icons::fileEdits(m_icons);
    externalEdits.insert(externalEdits.end(), edits.begin(), edits.end());
  }
  if (hadCursors) {
    const std::vector<settings::FileEdit> edits = cursors::fileEdits(m_cursorDraft);
    externalEdits.insert(externalEdits.end(), edits.begin(), edits.end());
  }
  if (hadDefaults) {
    const std::vector<settings::FileEdit> edits = default_apps::fileEdits(m_defaultApps, m_appCatalog);
    externalEdits.insert(externalEdits.end(), edits.begin(), edits.end());
  }

  std::vector<std::filesystem::path> written;
  if (!externalEdits.empty()) {
    const settings::FileEditResult fileEdits = settings::applyFileEdits(externalEdits);
    if (!fileEdits.ok) {
      std::string message = fileEdits.error;
      if (!fileEdits.written.empty()) {
        message += "\nExternal writes already completed:";
        for (const std::filesystem::path& path : fileEdits.written) {
          message += "\n  " + path.string();
        }
      }
      message += "\nManaged TOML was not published.";
      m_applyNotice = std::move(message);
      m_applyNoticeError = true;
      kLog.warn("external theme edits failed: {}", fileEdits.error);
      requestRebuild();
      return;
    }
    written = fileEdits.written;
  }

  std::string warnings;
  const auto applyGsettings = [&warnings](const std::vector<gsettings::Edit>& edits) {
    for (const gsettings::Edit& edit : edits) {
      const gsettings::Result result = edit.isInt
          ? gsettings::applyInt(edit.schema, edit.key, edit.intValue)
          : gsettings::applyString(edit.schema, edit.key, edit.value);
      if (!result.ok) {
        if (!warnings.empty()) {
          warnings += '\n';
        }
        warnings += result.error;
      }
    }
  };
  if (hadIcons) {
    applyGsettings(icons::gsettingsEdits(m_icons));
  }
  if (hadCursors) {
    applyGsettings(cursors::gsettingsEdits(m_cursorDraft));
  }

  bool published = false;
  bool includeChanged = false;
  bool reloadFailed = false;
  bool storeReloadFailed = false;
  std::string publishError;
  std::string storeReloadError;
  trial::ArmResult trialArm;
  if (trialMode) {
    trialArm = trial::arm(m_state.configPath, managedFiles, 30);
    if (!trialArm.ok) {
      m_applyNotice = trialArm.error.empty() ? "Could not start the display trial." : trialArm.error;
      m_applyNoticeError = true;
      requestRebuild();
      return;
    }
  }
  if (!managedFiles.empty()) {
    const settings::ApplyResult result = settings::publishManagedFiles(m_state.configPath, managedFiles);
    if (trialMode && !result.ok) {
      std::string rollbackError;
      const bool restored = trial::restoreNow(trialArm.id, &rollbackError);
      resetTrialState();
      if (restored) {
        m_state = umbriel::query(m_state.configPath);
        reloadManagedStore();
      }
      std::string message = "Could not apply display changes: " + result.error;
      message += restored ? "\nThe previous display settings were restored."
                          : "\nRollback failed: " + rollbackError;
      m_applyNotice = std::move(message);
      m_applyNoticeError = true;
      kLog.warn("display trial failed: {}", result.error);
      requestRebuild();
      return;
    }
    published = result.managedWritten;
    includeChanged = result.includeChanged;
    reloadFailed = result.reloadFailed;
    if (!result.ok) {
      publishError = result.error;
    }
    if (!published) {
      std::string message = result.error;
      if (!written.empty()) {
        message += "\nExternal writes already completed:";
        for (const std::filesystem::path& path : written) {
          message += "\n  " + path.string();
        }
      }
      if (!warnings.empty()) {
        message += "\nGSettings warnings:\n" + warnings;
      }
      message += "\nManaged TOML remains staged; external writes already happened.";
      m_applyNotice = std::move(message);
      m_applyNoticeError = true;
      kLog.warn("apply failed: {}", result.error);
      requestRebuild();
      return;
    }

    m_store.markSaved();
    m_outputsStore.markSaved();
    m_state = umbriel::query(m_state.configPath);
    m_store.setPath(m_state.managedPath);
    m_outputsStore.setPath(m_state.outputsPath);
    if (!m_store.load(&m_storeError)) {
      storeReloadFailed = true;
      storeReloadError = m_storeError.empty() ? m_store.loadError() : m_storeError;
    } else if (!m_outputsStore.load(&m_outputsStoreError)) {
      storeReloadFailed = true;
      storeReloadError = m_outputsStoreError.empty() ? m_outputsStore.loadError() : m_outputsStoreError;
    } else {
      refreshAnimation();
      captureAnimationBaseline();
      refreshAppearance();
      captureAppearanceBaseline();
      refreshInput();
      captureInputBaseline();
      refreshLayout();
      captureLayoutBaseline();
      refreshOutputLayout();
      captureOutputLayoutBaseline();
      refreshWorkspaces();
      refreshWorkspaceRules();
      refreshWindowRules();
      refreshTableRules();
      clearAdvancedCaches();
      captureAdvancedBaseline();
      refreshHotCorners();
      captureHotCornersBaseline();
      refreshAutostart();
      captureAutostartBaseline();
    }
  }

  if (hadIcons) {
    m_icons.markApplied();
  }
  if (hadCursors) {
    m_cursorDraft.markApplied();
  }
  if (hadDefaults) {
    m_defaultApps.markApplied();
  }

  if (!publishError.empty() || storeReloadFailed) {
    std::string message;
    if (storeReloadFailed) {
      message = "Managed TOML was published, but the managed settings file could not be reloaded: "
          + storeReloadError;
      if (!publishError.empty()) {
        message += "\n" + publishError;
      }
    } else {
      message = publishError;
      message += reloadFailed
          ? "\nManaged TOML was published, but Umbriel reload failed."
          : "\nManaged TOML was published, but the optional include or another apply step failed.";
    }
    if (!written.empty()) {
      message += "\nExternal writes already completed:";
      for (const std::filesystem::path& path : written) {
        message += "\n  " + path.string();
      }
    }
    if (!warnings.empty()) {
      message += "\nGSettings warnings:\n" + warnings;
    }
    message += "\nNo rollback was attempted.";
    m_applyNotice = std::move(message);
    m_applyNoticeError = true;
    kLog.warn("apply completed partially: {}", m_applyNotice);
    requestRebuild();
    return;
  }

  std::string message;
  if (published) {
    message = includeChanged ? "Applied. The optional include was added to config.toml." : "Applied and reloaded.";
  } else if (hadDefaults && !hadIcons && !hadCursors) {
    message = "Applied default application changes.";
  } else if (hadDefaults) {
    message = "Applied theme and default application changes.";
  } else if (hadIcons && hadCursors) {
    message = "Applied icon and cursor theme changes.";
  } else if (hadCursors) {
    message = "Applied cursor theme changes.";
  } else {
    message = "Applied icon theme changes.";
  }
  if (hadDefaults) {
    message += "\nDefault apps: " + std::to_string(defaultChanges) + " categories updated.";
  }
  if (!written.empty()) {
    message += "\nWrote:";
    for (const std::filesystem::path& path : written) {
      message += "\n  " + path.string();
    }
  }
  if (!warnings.empty()) {
    message += "\nWarnings:\n" + warnings;
  }
  m_applyNotice = std::move(message);
  m_applyNoticeError = false;
  m_reviewOpen = false;
  saveDraft();
  if (trialMode) {
    m_trialId = trialArm.id;
    m_trialTokenPath = trialArm.tokenPath;
    m_trialDeadlineMs = trialArm.deadlineEpochMs;
    m_trialShownSeconds = -1;
    m_trialTimer.startRepeating(std::chrono::milliseconds(500), [this]() { updateTrialState(); });
    updateTrialState();
  }
  kLog.info("settings applied (includeChanged={}, trial={})", includeChanged, trialMode);
  requestRebuild();
}

bool SettingsWindow::onPointerEvent(const PointerEvent& event) {
  if (m_surface == nullptr) {
    return false;
  }
  if (m_selectPopup != nullptr && m_selectPopup->isSelectDropdownOpen()) {
    if (m_selectPopup->onPointerEvent(event)) {
      return true;
    }
    if (event.type == PointerEvent::Type::Button && event.pressed) {
      m_selectPopup->closeSelectDropdown();
      return true;
    }
  }

  const wl_surface* const surface = m_surface->wlSurface();
  const bool onThis = event.surface != nullptr && event.surface == surface;

  switch (event.type) {
  case PointerEvent::Type::Enter:
    if (onThis) {
      m_pointerInside = true;
      m_inputDispatcher.pointerEnter(static_cast<float>(event.sx), static_cast<float>(event.sy), event.serial);
    }
    break;
  case PointerEvent::Type::Leave:
    if (onThis) {
      m_pointerInside = false;
      m_inputDispatcher.pointerLeave();
    }
    break;
  case PointerEvent::Type::Motion:
    if (onThis || m_pointerInside) {
      m_pointerInside = true;
      m_inputDispatcher.pointerMotion(static_cast<float>(event.sx), static_cast<float>(event.sy), event.serial);
    }
    break;
  case PointerEvent::Type::Button:
    if (onThis || m_pointerInside) {
      m_pointerInside = true;
      m_inputDispatcher.pointerMotion(static_cast<float>(event.sx), static_cast<float>(event.sy), event.serial);
      (void)m_inputDispatcher.pointerButton(
          static_cast<float>(event.sx), static_cast<float>(event.sy), event.button, event.pressed, event.serial,
          event.time, event.touch
      );
    }
    break;
  case PointerEvent::Type::Axis:
    if (m_pointerInside) {
      (void)m_inputDispatcher.pointerAxis(
          static_cast<float>(event.sx), static_cast<float>(event.sy), event.axis, event.axisSource, event.axisValue,
          event.axisDiscrete, event.axisValue120, event.axisLines
      );
    }
    break;
  }

  return onThis || m_pointerInside;
}

void SettingsWindow::onKeyboardEvent(const KeyboardEvent& event) {
  if (m_surface == nullptr) {
    return;
  }
  if (m_selectPopup != nullptr && m_selectPopup->isSelectDropdownOpen()) {
    m_selectPopup->onKeyboardEvent(event);
    return;
  }
  if (event.pressed && !event.preedit && event.sym == XKB_KEY_Escape) {
    close();
    return;
  }
  if (event.pressed && !event.preedit
      && (event.modifiers & KeyMod::Ctrl) != 0 && (event.sym == XKB_KEY_r || event.sym == XKB_KEY_R)) {
    reloadConfiguration();
    return;
  }
  if (event.pressed && !event.preedit
      && (event.modifiers & KeyMod::Ctrl) != 0 && (event.sym == XKB_KEY_s || event.sym == XKB_KEY_S)) {
    if (m_reviewOpen) {
      m_reviewOpen = false;
      applyChanges();
    } else if (hasPendingChanges()) {
      openReview();
    }
    return;
  }
  if (event.pressed && !event.preedit
      && (event.modifiers & KeyMod::Ctrl) != 0 && (event.sym == XKB_KEY_f || event.sym == XKB_KEY_F)) {
    if (m_searchInput != nullptr) {
      m_inputDispatcher.setFocus(m_searchInput->inputArea());
    }
    return;
  }
  m_inputDispatcher.keyEvent(event.sym, event.utf32, event.modifiers, event.pressed, event.preedit);
}
