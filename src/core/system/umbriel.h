#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace umbriel {

  struct Colors {
    std::string background;
    std::string textPrimary;
    std::string textMuted;
    std::string accentPrimary;
    std::string accentSecondary;
    std::string warning;
    std::string error;
    std::string borderFocused;
    std::string borderUnfocused;
    std::string backdrop;
  };

  struct OutputMode {
    int width = 0;
    int height = 0;
    int refreshMhz = 0;
    bool current = false;
    bool preferred = false;
  };

  struct Output {
    std::string name;
    std::string description;
    std::string mode;
    int width = 0;
    int height = 0;
    int x = 0;
    int y = 0;
    double scale = 1.0;
    std::string transform = "normal";
    bool enabled = true;
    std::vector<OutputMode> modes;
  };

  struct Cursor {
    std::string theme;
    int size = 24;
  };

  struct Keybind {
    std::string chord;
    std::string action;
    std::string options;
  };

  struct LayerSurface {
    std::string namespaceName;
    std::string layer;
    std::string output;
  };

  struct FocusedWindowInfo {
    bool found = false;
    std::string id;
    std::string appId;
    std::string title;
  };

  enum class KeybindCategory {
    Applications,
    Noctalia,
    Windows,
    ColumnsAndTabs,
    Workspaces,
    Tools,
    System,
    Other,
  };

  struct KeybindCategoryInfo {
    KeybindCategory category;
    std::string_view title;
    std::string_view glyph;
  };

  [[nodiscard]] const std::vector<KeybindCategoryInfo>& keybindCategories();
  [[nodiscard]] KeybindCategory keybindCategory(const Keybind& keybind);
  [[nodiscard]] std::string humanizeKeybindAction(std::string_view action);
  [[nodiscard]] std::vector<std::string> humanizeKeybindOptions(std::string_view options);
  [[nodiscard]] bool keybindChordLess(std::string_view lhs, std::string_view rhs);

  struct General {
    std::optional<std::string> modKey;
    bool xwayland = true;
    bool xwaylandNativeResolution = false;
    bool xwaylandXsettings = true;
    bool nvidiaSyncWorkaround = true;
    bool showCheatsheet = true;
    bool focusOnActivate = false;
    bool attachModalDialogs = true;
    bool honorRestoredMaximize = false;
    std::string xwaylandPrimaryOutput;
    std::vector<std::string> autostart;
  };

  struct State {
    bool umbrielFound = false;
    bool compositorRunning = false;
    std::string version;
    std::filesystem::path configPath;
    std::filesystem::path managedPath;
    std::filesystem::path outputsPath;
    bool managedExists = false;
    bool outputsExists = false;
    bool includePresent = false;
    std::vector<Output> outputs;
    std::optional<Colors> colors;
    std::optional<General> general;
    std::optional<Cursor> cursor;
    std::string cursorEffect;
    bool cursorEffectKnown = false;
    std::vector<std::string> cursorEffectChoices;
    std::vector<Keybind> keybinds;
    bool keybindsLoaded = false;
  };

  [[nodiscard]] std::filesystem::path configDirectory();
  [[nodiscard]] std::filesystem::path defaultConfigPath();
  [[nodiscard]] std::filesystem::path managedConfigPath();
  [[nodiscard]] std::filesystem::path managedOutputsConfigPath();
  [[nodiscard]] constexpr std::string_view managedFileName() { return "umbriel-settings.toml"; }
  [[nodiscard]] constexpr std::string_view managedOutputsFileName() { return "umbriel-outputs.toml"; }

  [[nodiscard]] State query(const std::filesystem::path& configPath);
  [[nodiscard]] std::vector<Output> listOutputs(std::string* error = nullptr);
  [[nodiscard]] std::vector<LayerSurface> listLayers(std::string* error = nullptr);
  [[nodiscard]] FocusedWindowInfo focusedWindow(std::string* error = nullptr);
  [[nodiscard]] std::vector<Keybind> parseKeybindsJson(std::string_view json);
  [[nodiscard]] std::vector<std::string> parseCursorEffectChoices(std::string_view json);
  [[nodiscard]] bool includePresent(const std::filesystem::path& configPath, std::string_view fileName);
  [[nodiscard]] std::string formatOutputMode(int width, int height, int refreshMhz);

} // namespace umbriel
