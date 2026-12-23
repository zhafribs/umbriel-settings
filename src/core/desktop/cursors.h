#pragma once

#include "core/desktop/cursor_theme.h"
#include "core/system/external_edits.h"
#include "core/system/gsettings.h"
#include "core/storage/settings_store.h"
#include "core/system/umbriel.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace cursors {

  struct Draft {
    std::string theme;
    int size = 24;
    std::string loadedTheme;
    int loadedSize = 24;
    bool resetTheme = false;
    bool resetAll = false;
    std::string effect;
    std::string loadedEffect;

    [[nodiscard]] bool themeSizeDirty() const noexcept {
      return resetAll || resetTheme || theme != loadedTheme || size != loadedSize;
    }

    [[nodiscard]] bool dirty() const noexcept {
      return themeSizeDirty() || effect != loadedEffect;
    }

    void setSize(int value);
    void resetThemeOnly();
    void resetAllValues();
    void discard();
    void markApplied();
  };

  struct Effective {
    std::string theme;
    int size = 24;
    std::string themeSource;
    std::string sizeSource;

    std::string liveTheme;
    std::string liveThemeSource;
    int liveSize = 24;
    std::string liveSizeSource;
    bool liveKnown = false;
    bool themeShadowed = false;
    bool sizeShadowed = false;

    std::string effect;
    std::string effectSource;
    std::string liveEffect;
    std::string liveEffectSource;
    bool effectKnown = false;
    bool effectShadowed = false;
  };

  struct Target {
    std::string label;
    std::filesystem::path path;
    bool exists = false;
  };

  [[nodiscard]] Effective effective(
      const settings::Store& store, const umbriel::State& state, const settings::Store* saved = nullptr
  );
  [[nodiscard]] std::optional<std::string>
  validate(const Draft& draft, const std::vector<cursor_theme::Theme>& themes);

  [[nodiscard]] std::vector<Target> targets();
  [[nodiscard]] std::vector<settings::FileEdit> fileEdits(const Draft& draft);
  [[nodiscard]] std::vector<gsettings::Edit> gsettingsEdits(const Draft& draft);

  // Writes only changed managed keys under input.cursor.* and effects.cursor.
  void applyToStore(settings::Store& store, const Draft& draft);

} // namespace cursors
