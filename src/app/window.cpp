#include "app/window_internal.h"
#include "ui/controls/select_dropdown_popup.h"

using namespace settings_ui;

SettingsWindow::SettingsWindow() = default;
SettingsWindow::~SettingsWindow() { destroyWindow(); }

const SettingsWindow::PageInfo& SettingsWindow::pageInfo(Page page) {
  static constexpr PageInfo kOverview{
      .title = "Overview",
      .glyph = "settings",
      .description = "Compositor state, configuration paths, outputs, and palette",
      .keywords = "overview status home start environment compositor configuration outputs palette build",
  };
  static constexpr PageInfo kGeneral{
      .title = "General",
      .glyph = "adjustments",
      .description = "Modifier key, Xwayland, startup and focus",
      .keywords = "general mod key modifier xwayland cheatsheet focus activate dialogs maximize startup",
  };
  static constexpr PageInfo kAppearance{
      .title = "Appearance",
      .glyph = "palette",
      .description = "Borders, blur, shadows, title bars, tabs",
      .keywords = "appearance look theme border radius blur shadow title bar tab",
  };
  static constexpr PageInfo kAnimations{
      .title = "Animations",
      .glyph = "sparkles",
      .description = "Window, workspace, overview, and dialog animations",
      .keywords = "animation animations motion duration curve spring bezier border dialogs windows overview scratchpad workspaces",
  };
  static constexpr PageInfo kDisplays{
      .title = "Displays",
      .glyph = "device-desktop",
      .description = "Modes, scaling, rotation, arrangement",
      .keywords = "display monitor output screen mode scale rotate position",
  };
  static constexpr PageInfo kInput{
      .title = "Input",
      .glyph = "keyboard",
      .description = "Keyboard, mouse, touchpad, cursor",
      .keywords = "input keyboard mouse touchpad trackpad cursor pointer",
  };
  static constexpr PageInfo kLayout{
      .title = "Layout & Workspaces",
      .glyph = "layout",
      .description = "Gaps, scrolling, master, tabs, and workspaces",
      .keywords = "layout workspace gap strut scrolling dwindle master stacking tabs overview",
      .id = "layout",
  };
  static constexpr PageInfo kWindowRules{
      .title = "Window Rules",
      .glyph = "window",
      .description = "Match windows and override opening and live properties",
      .keywords = "window rule rules app id title floating size position opacity blur border",
      .id = "windowrules",
  };
  static constexpr PageInfo kHotCorners{
      .title = "Hot Corners",
      .glyph = "corner-down-right",
      .description = "Corner actions and activation delays",
      .keywords = "hot corners corner action delay overview spawn shortcut",
      .id = "hotcorners",
  };
  static constexpr PageInfo kAutostart{
      .title = "Autostart",
      .glyph = "rocket",
      .description = "Commands launched when Umbriel starts",
      .keywords = "autostart startup launch command exec session",
      .id = "autostart",
  };
  static constexpr PageInfo kKeybinds{
      .title = "Keybinds",
      .glyph = "keyboard",
      .description = "Shortcuts, actions, and managed overrides",
      .keywords = "keybind shortcut chord keyboard binding action",
  };
  static constexpr PageInfo kIcons{
      .title = "Icons",
      .glyph = "apps",
      .description = "Icon themes for GTK, Qt, and Noctalia",
      .keywords = "icons icon theme apps gtk qt desktop",
  };
  static constexpr PageInfo kCursors{
      .title = "Cursors",
      .glyph = "mouse-2",
      .description = "Cursor theme, size, and previews",
      .keywords = "cursor pointer mouse theme size xcursor",
  };
  static constexpr PageInfo kDefaultApps{
      .title = "Default Apps",
      .glyph = "world",
      .description = "Browser, mail, media, documents, files",
      .keywords = "default apps mime browser mail media documents files xdg",
  };
  static constexpr PageInfo kAdvanced{
      .title = "Advanced",
      .glyph = "sparkles",
      .description = "Complete schema-generated configuration",
      .keywords = "advanced all schema expert raw settings",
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
  case Page::Layout:
    return kLayout;
  case Page::WindowRules:
    return kWindowRules;
  case Page::HotCorners:
    return kHotCorners;
  case Page::Autostart:
    return kAutostart;
  case Page::Keybinds:
    return kKeybinds;
  case Page::Icons:
    return kIcons;
  case Page::Cursors:
    return kCursors;
  case Page::DefaultApps:
    return kDefaultApps;
  case Page::Advanced:
    return kAdvanced;
  case Page::Count:
    break;
  }
  return kOverview;
}

const std::array<SettingsWindow::Page, 15>& SettingsWindow::allPages() {
  static constexpr auto kPages = std::to_array<Page>({
      Page::Overview,
      Page::General,
      Page::Appearance,
      Page::Animations,
      Page::Displays,
      Page::Input,
      Page::Layout,
      Page::WindowRules,
      Page::HotCorners,
      Page::Autostart,
      Page::Keybinds,
      Page::Icons,
      Page::Cursors,
      Page::DefaultApps,
      Page::Advanced,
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
  case Page::HotCorners:
  case Page::Keybinds:
  case Page::Icons:
  case Page::Cursors:
  case Page::DefaultApps:
  case Page::Advanced:
    return true;
  case Page::Overview:
  case Page::General:
  case Page::Animations:
  case Page::Displays:
  case Page::Autostart:
  case Page::Count:
    return false;
  }
  return false;
}

bool SettingsWindow::initialize(
    WaylandConnection& wayland, RenderContext& renderContext, float uiScale, umbriel::State state,
    app::AssetPaths assets, ShortcutsInhibit* shortcuts, std::string initialPage
) {
  m_wayland = &wayland;
  m_renderContext = &renderContext;
  m_shortcuts = shortcuts;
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
  m_keybindModKey = effectiveModKey().value_or("Super");
  reloadKeybinds();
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
  captureAdvancedBaseline();
  refreshHotCorners();
  captureHotCornersBaseline();
  refreshAutostart();
  captureAutostartBaseline();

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
  return true;
}

void SettingsWindow::setOnClose(std::function<void()> callback) { m_onClose = std::move(callback); }

void SettingsWindow::close() {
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
  setKeybindRecording(false);
  if (m_shortcutInhibitor != nullptr && m_shortcuts != nullptr) {
    ShortcutsInhibit::destroy(m_shortcutInhibitor);
    m_shortcutInhibitor = nullptr;
  }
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
  m_keybindActionInput = nullptr;
  m_keybindEditInput = nullptr;
  m_pointerInside = false;
  m_rebuildRequested = false;
}

void SettingsWindow::requestRebuild() {
  if (m_surface == nullptr) {
    return;
  }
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

  if (firstBuild || m_rebuildRequested) {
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
  // Recorders are destroyed with the old scene; do not leave an inhibitor or
  // a stale capture count behind when the page is rebuilt mid-recording.
  m_keybindRecordingCount = 0;
  if (m_shortcutInhibitor != nullptr && m_shortcuts != nullptr) {
    ShortcutsInhibit::destroy(m_shortcutInhibitor);
    m_shortcutInhibitor = nullptr;
  }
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
  m_keybindActionInput = nullptr;
  m_keybindEditInput = nullptr;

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
  m_keybindModKey = effectiveModKey().value_or("Super");
  reloadKeybinds();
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

void SettingsWindow::discardChanges() {
  m_pendingResetPage = false;
  m_store.discard();
  m_outputsStore.discard();
  m_icons.discard();
  m_cursorDraft.discard();
  m_defaultApps.discard();
  m_workspaceRuleDraft.reset();
  m_workspaceRuleEditKey.clear();
  m_workspaceRuleError.clear();
  m_windowRuleDraft.reset();
  m_windowRuleEditIndex.reset();
  m_windowRuleEditFingerprint.clear();
  m_windowRuleError.clear();
  m_windowRulePickerOpen = false;
  m_windowRuleWindows.clear();
  m_windowRuleWindowsError.clear();
  m_windowRuleCaptureNotice.clear();
  refreshWorkspaceRules();
  refreshWindowRules();
  m_applyNotice.clear();
  m_applyNoticeError = false;
  if (!m_store.loadError().empty()) {
    m_applyNotice = m_store.loadError();
    m_applyNoticeError = true;
  } else if (!m_outputsStore.loadError().empty()) {
    m_applyNotice = m_outputsStore.loadError();
    m_applyNoticeError = true;
  }
  reloadKeybinds();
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

  m_keybindModKey = effectiveModKey().value_or("Super");
  loadSchema();
  captureAnimationBaseline();
  captureAppearanceBaseline();
  captureInputBaseline();
  captureLayoutBaseline();
  captureOutputLayoutBaseline();
  refreshOutputLayout();
  reloadKeybinds();
  refreshWorkspaceRules();
  refreshWindowRules();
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

void SettingsWindow::applyChanges() {
  m_pendingResetPage = false;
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
  if (!managedFiles.empty()) {
    const settings::ApplyResult result = settings::publishManagedFiles(m_state.configPath, managedFiles);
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
      m_keybindModKey = effectiveModKey().value_or("Super");
      reloadKeybinds();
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
  kLog.info("settings applied (includeChanged={})", includeChanged);
  requestRebuild();
}

void SettingsWindow::reloadKeybinds() {
  m_keybindModKey = effectiveModKey().value_or("Super");
  m_keybinds = keybinds::load(m_store, m_keybindModKey);
  if (!m_keybinds.error.empty()) {
    m_keybindNotice = m_keybinds.error;
    m_keybindNoticeError = true;
  }
}

void SettingsWindow::setKeybindRecording(bool recording) {
  if (recording) {
    ++m_keybindRecordingCount;
  } else if (m_keybindRecordingCount > 0) {
    --m_keybindRecordingCount;
  }

  if (m_keybindRecordingCount > 0 && m_shortcutInhibitor == nullptr && m_shortcuts != nullptr && m_surface != nullptr) {
    m_shortcutInhibitor = m_shortcuts->inhibit(m_surface->wlSurface());
    if (m_shortcutInhibitor == nullptr) {
      kLog.warn("keybind recorder is active without a shortcuts inhibitor");
    }
  } else if (m_keybindRecordingCount == 0 && m_shortcutInhibitor != nullptr && m_shortcuts != nullptr) {
    ShortcutsInhibit::destroy(m_shortcutInhibitor);
    m_shortcutInhibitor = nullptr;
  }
}

void SettingsWindow::addKeybindNotice(Flex& parent, float scale) {
  if (m_keybindNotice.empty()) {
    return;
  }
  auto notice = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceXs * scale,
      .padding = Style::spaceMd * scale,
      .fill = m_keybindNoticeError ? colorSpecFromRole(ColorRole::ErrorContainer, 0.55F)
                                   : colorSpecFromRole(ColorRole::PrimaryContainer, 0.45F),
      .radius = Style::scaledRadiusMd(scale),
      .border = m_keybindNoticeError ? colorSpecFromRole(ColorRole::Error, 0.55F)
                                     : colorSpecFromRole(ColorRole::Primary, 0.35F),
      .borderWidth = Style::borderWidth,
  });
  notice->addChild(makeLabel(
      m_keybindNoticeError ? "Keybind issue" : "Keybind status", Style::fontSizeBody * scale,
      m_keybindNoticeError ? colorSpecFromRole(ColorRole::OnErrorContainer)
                           : colorSpecFromRole(ColorRole::OnPrimaryContainer),
      FontWeight::Bold
  ));
  notice->addChild(makeLabel(
      m_keybindNotice, Style::fontSizeCaption * scale,
      m_keybindNoticeError ? colorSpecFromRole(ColorRole::OnErrorContainer)
                           : colorSpecFromRole(ColorRole::OnPrimaryContainer)
  ));
  parent.addChild(std::move(notice));
}

void SettingsWindow::addKeybind() {
  if (!m_store.loaded()) {
    return;
  }
  const std::string action = m_keybindActionInput != nullptr ? StringUtils::trim(m_keybindActionInput->value()) : "";
  if (!m_newKeybindChord.has_value()) {
    m_keybindNotice = "Record a chord first, then enter the action or command.";
    m_keybindNoticeError = true;
    requestRebuild();
    return;
  }
  if (action.empty()) {
    m_keybindNotice = "Enter an Umbriel action or a `spawn <command>` string.";
    m_keybindNoticeError = true;
    requestRebuild();
    return;
  }

  const std::string chord = keybinds::formatChord(*m_newKeybindChord, m_keybindModKey);
  if (keybindChordInUse(chord, {})) {
    requestRebuild();
    return;
  }

  keybinds::Binding binding;
  binding.chord = chord;
  binding.action = action;
  binding.managed = true;
  keybinds::writeBinding(m_store, binding);
  m_newKeybindChord.reset();
  m_newKeybindAction.clear();
  m_keybindNotice = "Keybind staged. Press Apply to write it to the managed settings file.";
  m_keybindNoticeError = false;
  reloadKeybinds();
  requestRebuild();
}

bool SettingsWindow::keybindChordInUse(std::string_view chord, std::string_view skipChord) {
  const std::string canonical = keybinds::canonicalChord(chord, m_keybindModKey);
  for (const keybinds::Binding& binding : m_keybinds.bindings) {
    if (!skipChord.empty() && binding.chord == skipChord) {
      continue;
    }
    if (keybinds::canonicalChord(binding.chord, m_keybindModKey) == canonical) {
      m_keybindNotice = "That chord is already bound to " + keybinds::actionTitle(binding) + ".";
      m_keybindNoticeError = true;
      return true;
    }
  }
  return false;
}

void SettingsWindow::bindAvailableAction(std::string_view action, std::string_view chordSpec) {
  if (!m_store.loaded()) {
    return;
  }
  const std::string chord = StringUtils::trim(chordSpec);
  if (chord.empty() || action.empty()) {
    return;
  }
  if (keybindChordInUse(chord, {})) {
    requestRebuild();
    return;
  }

  keybinds::Binding binding;
  binding.chord = chord;
  binding.action = std::string(action);
  binding.managed = true;
  keybinds::writeBinding(m_store, binding);
  m_keybindNotice = "Keybind staged. Press Apply to write it to the managed settings file.";
  m_keybindNoticeError = false;
  reloadKeybinds();
  requestRebuild();
}

void SettingsWindow::commitKeybindAction(
    std::string_view chord, std::string_view action, std::string_view release, std::string_view submap
) {
  const std::string trimmed = StringUtils::trim(action);
  if (trimmed.empty()) {
    m_keybindNotice = "An action cannot be empty.";
    m_keybindNoticeError = true;
    requestRebuild();
    return;
  }

  const auto it = std::ranges::find_if(m_keybinds.bindings, [chord](const keybinds::Binding& binding) {
    return binding.chord == chord;
  });
  if (it == m_keybinds.bindings.end()) {
    return;
  }

  keybinds::Binding updated = *it;
  updated.action = trimmed;
  const std::string trimmedRelease = StringUtils::trim(release);
  updated.release = trimmedRelease.empty() ? std::nullopt : std::optional<std::string>(trimmedRelease);
  const std::string trimmedSubmap = StringUtils::trim(submap);
  updated.submap = trimmedSubmap.empty() ? std::nullopt : std::optional<std::string>(trimmedSubmap);
  updated.managed = true;
  updated.actionShadowed = false;
  updated.activeAction.clear();
  keybinds::writeBinding(m_store, updated);
  m_editingKeybindChord.clear();
  m_editingKeybindAction.clear();
  m_editingKeybindRelease.clear();
  m_editingKeybindSubmap.clear();
  m_keybindNotice = "Keybind staged. Press Apply to write it to the managed settings file.";
  m_keybindNoticeError = false;
  reloadKeybinds();
  requestRebuild();
}

void SettingsWindow::commitKeybindChord(const keybinds::Binding& binding, std::string_view newChord) {
  if (!binding.managed || !binding.keyboardEditable) {
    return;
  }
  const std::string formatted = StringUtils::trim(newChord);
  if (formatted.empty()) {
    return;
  }
  if (keybindChordInUse(formatted, binding.chord)) {
    requestRebuild();
    return;
  }

  keybinds::removeBinding(m_store, binding.chord);
  keybinds::Binding updated = binding;
  updated.chord = formatted;
  updated.managed = true;
  keybinds::writeBinding(m_store, updated);
  m_keybindNotice = "Chord staged. Press Apply to write it to the managed settings file.";
  m_keybindNoticeError = false;
  reloadKeybinds();
  requestRebuild();
}

void SettingsWindow::deleteKeybind(std::string_view chord) {
  const auto it = std::ranges::find_if(m_keybinds.bindings, [chord](const keybinds::Binding& binding) {
    return binding.chord == chord;
  });
  if (it == m_keybinds.bindings.end() || !it->managed) {
    return;
  }
  keybinds::removeBinding(m_store, chord);
  m_keybindNotice = "Managed override removed. Press Apply to update the compositor.";
  m_keybindNoticeError = false;
  reloadKeybinds();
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
  if (m_keybindRecordingCount == 0 && event.pressed && !event.preedit && event.sym == XKB_KEY_Escape) {
    close();
    return;
  }
  if (m_keybindRecordingCount == 0 && event.pressed && !event.preedit
      && (event.modifiers & KeyMod::Ctrl) != 0 && (event.sym == XKB_KEY_r || event.sym == XKB_KEY_R)) {
    reloadConfiguration();
    return;
  }
  if (m_keybindRecordingCount == 0 && event.pressed && !event.preedit
      && (event.modifiers & KeyMod::Ctrl) != 0 && (event.sym == XKB_KEY_f || event.sym == XKB_KEY_F)) {
    if (m_searchInput != nullptr) {
      m_inputDispatcher.setFocus(m_searchInput->inputArea());
    }
    return;
  }
  m_inputDispatcher.keyEvent(event.sym, event.utf32, event.modifiers, event.pressed, event.preedit);
}
