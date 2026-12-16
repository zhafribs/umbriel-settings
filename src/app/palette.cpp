#include "app/palette.h"

#include "render/core/color.h"
#include "ui/palette.h"
#include "ui/style.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

namespace {

  Color parseOr(std::string_view text, Color fallback) {
    Color parsed;
    if (!text.empty() && tryParseHexColor(text, parsed)) {
      return parsed;
    }
    return fallback;
  }

  umbriel::Colors defaultColors() {
    return umbriel::Colors{
        .background = "#141419ff",
        .textPrimary = "#e8e8eaff",
        .textMuted = "#8a8a92ff",
        .accentPrimary = "#7aa3ffff",
        .accentSecondary = "#f5c96bff",
        .warning = "#f5c96bff",
        .error = "#ff6b6bff",
        .borderFocused = "#7aa3ffff",
        .borderUnfocused = "#292933ff",
        .backdrop = "#0000007f",
    };
  }

  Color containerColor(const Color& surface, const Color& onSurface, float amount) {
    Color tinted = lerpColor(surface, onSurface, amount);
    tinted.a = 1.0F;
    return tinted;
  }

  // Field order matches kColorRoleTokens so both tables pair by index.
  constexpr std::array<Color Palette::*, 28> kPaletteFields = {
      &Palette::primary,
      &Palette::onPrimary,
      &Palette::primaryContainer,
      &Palette::onPrimaryContainer,
      &Palette::secondary,
      &Palette::onSecondary,
      &Palette::secondaryContainer,
      &Palette::onSecondaryContainer,
      &Palette::tertiary,
      &Palette::onTertiary,
      &Palette::tertiaryContainer,
      &Palette::onTertiaryContainer,
      &Palette::error,
      &Palette::onError,
      &Palette::errorContainer,
      &Palette::onErrorContainer,
      &Palette::surface,
      &Palette::onSurface,
      &Palette::onSurfaceVariant,
      &Palette::surfaceContainerLow,
      &Palette::surfaceContainer,
      &Palette::surfaceContainerHigh,
      &Palette::surfaceContainerHighest,
      &Palette::outlineVariant,
      &Palette::shadow,
      &Palette::scrim,
      &Palette::hover,
      &Palette::onHover,
  };

  std::optional<Palette> loadNoctaliaPalette() {
    std::ifstream stream(umbriel::configDirectory() / "noctalia-palette.json");
    if (!stream) {
      return std::nullopt;
    }
    const std::string text((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
    return app::parseNoctaliaPalette(text);
  }

} // namespace

namespace app {

  std::optional<Palette> parseNoctaliaPalette(std::string_view json) {
    try {
      const nlohmann::json root = nlohmann::json::parse(json);
      if (!root.is_object()) {
        return std::nullopt;
      }
      Palette palette{};
      for (std::size_t i = 0; i < kColorRoleTokens.size(); ++i) {
        const auto it = root.find(std::string(kColorRoleTokens[i].token));
        Color parsed;
        if (it == root.end() || !it->is_string() || !tryParseHexColor(it->get<std::string>(), parsed)) {
          return std::nullopt;
        }
        palette.*kPaletteFields[i] = parsed;
      }
      return palette;
    } catch (const nlohmann::json::exception&) {
      return std::nullopt;
    }
  }

  bool hasNoctaliaPalette() { return loadNoctaliaPalette().has_value(); }

  void installPalette(const umbriel::State& state) {
    Palette palette;
    if (const auto noctalia = loadNoctaliaPalette(); noctalia.has_value()) {
      palette = *noctalia;
    } else {
      const umbriel::Colors colors = state.colors.value_or(defaultColors());
      const Color fallbackSurface = rgbaHex(0x141419ff);

      const Color surface = parseOr(colors.background, fallbackSurface);
      const Color onSurface = parseOr(colors.textPrimary, rgbaHex(0xe8e8eaff));
      const Color onSurfaceVariant = parseOr(colors.textMuted, rgbaHex(0x8a8a92ff));
      const Color primary = parseOr(colors.accentPrimary, rgbaHex(0x7aa3ffff));
      const Color secondary = parseOr(colors.accentSecondary, rgbaHex(0xf5c96bff));
      const Color tertiary = parseOr(colors.warning, rgbaHex(0xf5c96bff));
      const Color error = parseOr(colors.error, rgbaHex(0xff6b6bff));
      const Color outlineVariant = parseOr(colors.borderUnfocused, rgbaHex(0x292933ff));

      palette.surface = surface;
      palette.onSurface = onSurface;
      palette.onSurfaceVariant = onSurfaceVariant;
      palette.primary = primary;
      palette.onPrimary = surface;
      palette.primaryContainer = containerColor(surface, primary, 0.24F);
      palette.onPrimaryContainer = onSurface;
      palette.secondary = secondary;
      palette.onSecondary = surface;
      palette.secondaryContainer = containerColor(surface, secondary, 0.20F);
      palette.onSecondaryContainer = onSurface;
      palette.tertiary = tertiary;
      palette.onTertiary = surface;
      palette.tertiaryContainer = containerColor(surface, tertiary, 0.20F);
      palette.onTertiaryContainer = onSurface;
      palette.error = error;
      palette.onError = surface;
      palette.errorContainer = containerColor(surface, error, 0.22F);
      palette.onErrorContainer = onSurface;
      palette.surfaceContainerLow = containerColor(surface, onSurface, 0.035F);
      palette.surfaceContainer = containerColor(surface, onSurface, 0.065F);
      palette.surfaceContainerHigh = containerColor(surface, onSurface, 0.10F);
      palette.surfaceContainerHighest = containerColor(surface, onSurface, 0.14F);
      palette.outlineVariant = outlineVariant;
      palette.shadow = rgba(0.0F, 0.0F, 0.0F, 0.65F);
      palette.scrim = rgba(0.0F, 0.0F, 0.0F, 0.55F);
      palette.hover = withAlpha(primary, 0.14F);
      palette.onHover = onSurface;
    }
    setPalette(palette);
    setResolvedThemeLight(relativeLuminance(palette.surface) > 0.5F);

    Style::setCornerRadiusScale(1.0F);
    Style::setButtonBordersEnabled(true);
    Style::setInputBordersEnabled(true);
    Style::setCardBordersEnabled(true);
    Style::setPopupShadowsEnabled(true);
    Style::setCloseButtonsEnabled(true);
    Style::setRtl(false);
  }

} // namespace app
