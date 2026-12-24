#pragma once

#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace animation_curve {

  struct Spring {
    double damping = 1.0;
    double stiffness = 500.0;
  };

  struct Bezier {
    std::array<double, 4> points{0.1, 0.9, 0.2, 1.0};
  };

  inline std::string_view trim(std::string_view text) {
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t' || text.front() == '\n'
                             || text.front() == '\r')) {
      text.remove_prefix(1);
    }
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t' || text.back() == '\n'
                             || text.back() == '\r')) {
      text.remove_suffix(1);
    }
    return text;
  }

  inline bool parseNumber(std::string_view text, double& value) {
    const std::string_view token = trim(text);
    if (token.empty()) {
      return false;
    }
    double parsed = 0.0;
    const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), parsed);
    if (error != std::errc{} || end != token.data() + token.size() || !std::isfinite(parsed)) {
      return false;
    }
    value = parsed;
    return true;
  }

  inline bool parseNumbers(std::string_view text, double* values, std::size_t expected) {
    std::size_t index = 0;
    for (std::size_t count = 0; count < expected; ++count) {
      const std::size_t comma = text.find(',', index);
      const bool last = count + 1 == expected;
      if (last != (comma == std::string_view::npos)) {
        return false;
      }
      if (!parseNumber(text.substr(index, comma == std::string_view::npos ? text.size() - index
                                                                          : comma - index),
                       values[count])) {
        return false;
      }
      if (last) {
        return true;
      }
      index = comma + 1;
    }
    return false;
  }

  inline std::string springError(const Spring& spring) {
    if (!std::isfinite(spring.damping) || spring.damping < 0.01 || spring.damping > 5.0) {
      return "Damping must be between 0.01 and 5.";
    }
    if (!std::isfinite(spring.stiffness) || spring.stiffness < 1.0 || spring.stiffness > 10000.0) {
      return "Stiffness must be between 1 and 10000.";
    }
    return {};
  }

  inline std::string bezierError(const Bezier& bezier) {
    for (const double value : bezier.points) {
      if (!std::isfinite(value)) {
        return "Bezier values must be finite.";
      }
    }
    if (bezier.points[0] < 0.0 || bezier.points[0] > 1.0 || bezier.points[2] < 0.0
        || bezier.points[2] > 1.0) {
      return "x1 and x2 must be between 0 and 1.";
    }
    return {};
  }

  inline std::string formatNumber(double value) {
    if (!std::isfinite(value)) {
      return "0";
    }
    if (std::abs(value - std::round(value)) < 1e-9) {
      return std::format("{}", static_cast<long long>(std::llround(value)));
    }
    std::string text = std::format("{:.6f}", value);
    while (!text.empty() && text.back() == '0') {
      text.pop_back();
    }
    if (!text.empty() && text.back() == '.') {
      text.pop_back();
    }
    if (text == "-0") {
      text = "0";
    }
    return text;
  }

  inline std::string formatSpring(const Spring& spring) {
    return std::format(
        "spring:{},{}", formatNumber(spring.damping), formatNumber(spring.stiffness)
    );
  }

  inline std::string formatBezier(const Bezier& bezier) {
    return std::format(
        "{},{},{},{}", formatNumber(bezier.points[0]), formatNumber(bezier.points[1]),
        formatNumber(bezier.points[2]), formatNumber(bezier.points[3])
    );
  }

  inline std::optional<Spring> parseSpring(std::string_view curve) {
    constexpr std::string_view prefix = "spring:";
    const std::string_view text = trim(curve);
    if (!text.starts_with(prefix)) {
      return std::nullopt;
    }
    double values[2]{};
    if (!parseNumbers(text.substr(prefix.size()), values, 2)) {
      return std::nullopt;
    }
    const Spring spring{.damping = values[0], .stiffness = values[1]};
    if (!springError(spring).empty()) {
      return std::nullopt;
    }
    return spring;
  }

  inline std::optional<Bezier> parseBezier(std::string_view curve) {
    Bezier bezier;
    if (!parseNumbers(trim(curve), bezier.points.data(), bezier.points.size())) {
      return std::nullopt;
    }
    if (!bezierError(bezier).empty()) {
      return std::nullopt;
    }
    return bezier;
  }

} // namespace animation_curve
