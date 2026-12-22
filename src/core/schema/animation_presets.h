#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace animation_presets {

  // Nullopt fields mean the managed override should be removed.
  struct CurveOverride {
    std::optional<std::string> curve;
    std::optional<int> durationMs;
  };

  enum class MotionFeel {
    Balanced,
    Gentle,
    Snappy,
    Playful,
    Custom,
  };

  enum class Speed {
    Inherit,
    Slow,
    Normal,
    Fast,
    Custom,
  };

  inline MotionFeel motionFeelFor(
      std::optional<std::string_view> curve, std::optional<int> durationMs, bool durationManaged = false
  ) {
    if (!curve.has_value() || curve->empty()) {
      return durationManaged ? MotionFeel::Custom : MotionFeel::Balanced;
    }
    if (*curve == "easeout" && durationMs.has_value() && *durationMs == 320) {
      return MotionFeel::Gentle;
    }
    if (*curve == "snappy" && durationMs.has_value() && *durationMs == 150) {
      return MotionFeel::Snappy;
    }
    if (*curve == "bouncy") {
      return MotionFeel::Playful;
    }
    return MotionFeel::Custom;
  }

  inline CurveOverride motionFeelValues(MotionFeel feel) {
    switch (feel) {
    case MotionFeel::Gentle:
      return CurveOverride{.curve = std::string("easeout"), .durationMs = 320};
    case MotionFeel::Snappy:
      return CurveOverride{.curve = std::string("snappy"), .durationMs = 150};
    case MotionFeel::Playful:
      return CurveOverride{.curve = std::string("bouncy"), .durationMs = std::nullopt};
    case MotionFeel::Balanced:
    case MotionFeel::Custom:
      return CurveOverride{};
    }
    return CurveOverride{};
  }

  inline Speed speedFor(
      std::optional<std::string_view> curve, std::optional<int> durationMs, bool durationManaged = false
  ) {
    if (!curve.has_value() || curve->empty()) {
      return durationManaged ? Speed::Custom : Speed::Inherit;
    }
    if (!durationMs.has_value()) {
      return Speed::Custom;
    }
    if (*curve == "easeout" && *durationMs == 350) {
      return Speed::Slow;
    }
    if (*curve == "easeout" && *durationMs == 250) {
      return Speed::Normal;
    }
    if (*curve == "snappy" && *durationMs == 150) {
      return Speed::Fast;
    }
    return Speed::Custom;
  }

  inline CurveOverride speedValues(Speed speed) {
    switch (speed) {
    case Speed::Slow:
      return CurveOverride{.curve = std::string("easeout"), .durationMs = 350};
    case Speed::Normal:
      return CurveOverride{.curve = std::string("easeout"), .durationMs = 250};
    case Speed::Fast:
      return CurveOverride{.curve = std::string("snappy"), .durationMs = 150};
    case Speed::Inherit:
    case Speed::Custom:
      return CurveOverride{};
    }
    return CurveOverride{};
  }

} // namespace animation_presets
