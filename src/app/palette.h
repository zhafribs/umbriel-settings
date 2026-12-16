#pragma once

#include "core/system/umbriel.h"
#include "ui/palette.h"

#include <optional>
#include <string_view>

namespace app {

  // Parses the full Noctalia palette JSON (all 28 roles) written by the
  // umbriel_settings user template. Returns nullopt when incomplete or invalid.
  std::optional<Palette> parseNoctaliaPalette(std::string_view json);

  // True when the generated Noctalia palette JSON is present and valid.
  [[nodiscard]] bool hasNoctaliaPalette();

  // Installs the runtime palette and the shared Noctalia style defaults.
  // The Noctalia palette JSON is preferred; the Umbriel color table is the
  // fallback when the generated file is missing or invalid.
  void installPalette(const umbriel::State& state);

} // namespace app
