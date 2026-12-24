#pragma once

#include "app/window.h"

#include "app/palette.h"
#include "app/schema_form.h"
#include "core/storage/apply.h"
#include "core/storage/file_io.h"
#include "core/system/external_edits.h"
#include "core/system/gsettings.h"
#include "core/log.h"
#include "core/desktop/mime_apps.h"
#include "core/schema/schema_meta.h"
#include "core/system/xdg.h"
#include "render/core/renderer.h"
#include "render/core/texture_manager.h"
#include "render/render_context.h"
#include "ui/builders.h"
#include "ui/controls/box.h"
#include "ui/controls/button.h"
#include "ui/controls/checkbox.h"
#include "ui/controls/collapsible.h"
#include "ui/controls/flex.h"
#include "ui/controls/glyph.h"
#include "ui/controls/image.h"
#include "ui/controls/input.h"
#include "ui/controls/label.h"
#include "ui/controls/list_editor.h"
#include "ui/controls/segmented.h"
#include "ui/controls/separator.h"
#include "ui/controls/toggle.h"
#include "ui/palette.h"
#include "ui/scroll_into_view.h"
#include "ui/style.h"
#include "core/input/key_modifiers.h"
#include "util/string_utils.h"
#include "wayland/toplevel_surface.h"
#include "wayland/wayland_connection.h"
#include "wayland/wayland_seat.h"

#include <xkbcommon/xkbcommon-keysyms.h>
#include <linux/input-event-codes.h>
#include <unistd.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <limits>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>


namespace settings_ui {

  namespace {
    [[nodiscard]] nlohmann::json optionalStringJson(const std::optional<std::string>& value) {
      return value.has_value() ? nlohmann::json(*value) : nlohmann::json(nullptr);
    }

    [[nodiscard]] std::vector<std::string> lineDiff(std::string_view before, std::string_view after) {
      std::vector<std::string> oldLines;
      std::vector<std::string> newLines;
      const auto split = [](std::string_view text, std::vector<std::string>& lines) {
        std::size_t start = 0;
        while (start <= text.size()) {
          const std::size_t end = text.find('\n', start);
          lines.emplace_back(text.substr(start, end == std::string_view::npos ? text.size() - start : end - start));
          if (end == std::string_view::npos) {
            break;
          }
          start = end + 1;
        }
      };
      split(before, oldLines);
      split(after, newLines);
      const std::size_t n = oldLines.size();
      const std::size_t m = newLines.size();
      std::vector<std::vector<int>> lcs(n + 1, std::vector<int>(m + 1, 0));
      for (std::size_t i = n; i-- > 0;) {
        for (std::size_t j = m; j-- > 0;) {
          lcs[i][j] = oldLines[i] == newLines[j] ? lcs[i + 1][j + 1] + 1
                                                 : std::max(lcs[i + 1][j], lcs[i][j + 1]);
        }
      }
      std::vector<std::string> out;
      std::size_t i = 0;
      std::size_t j = 0;
      while (i < n && j < m) {
        if (oldLines[i] == newLines[j]) {
          ++i;
          ++j;
        } else if (lcs[i + 1][j] >= lcs[i][j + 1]) {
          out.push_back("- " + oldLines[i++]);
        } else {
          out.push_back("+ " + newLines[j++]);
        }
      }
      while (i < n) {
        out.push_back("- " + oldLines[i++]);
      }
      while (j < m) {
        out.push_back("+ " + newLines[j++]);
      }
      return out;
    }
  } // namespace

  constexpr Logger kLog("window");

  constexpr float kWindowWidth = 1100.0F;
  constexpr float kWindowHeight = 700.0F;
  constexpr float kWindowMinWidth = 860.0F;
  constexpr float kWindowMinHeight = 520.0F;
  constexpr float kSidebarWidth = 200.0F;
  constexpr float kCanvasPadding = 28.0F;

  [[nodiscard]] inline float responsiveContentWidth(float sceneWidth, float scale) {
    return std::max(420.0F * scale, sceneWidth - 300.0F * scale);
  }
  constexpr float kSnapDistance = 16.0F;
  constexpr std::string_view kInputScrollFactor = "input.touchpad.scroll_factor";
  constexpr std::string_view kInputScrollHorizontal = "input.touchpad.scroll_factor.horizontal";
  constexpr std::string_view kInputScrollVertical = "input.touchpad.scroll_factor.vertical";

  [[nodiscard]] inline std::pair<int, int> modeDimensions(std::string_view mode) {
    const std::size_t xPos = mode.find('x');
    if (xPos == std::string_view::npos) {
      return {0, 0};
    }
    int width = 0;
    int height = 0;
    const auto [widthEnd, widthError] =
        std::from_chars(mode.data(), mode.data() + xPos, width);
    const std::size_t heightStart = xPos + 1;
    const std::size_t heightEnd = mode.find('@', heightStart);
    const auto [heightEndPtr, heightError] = std::from_chars(
        mode.data() + heightStart,
        mode.data() + (heightEnd == std::string_view::npos ? mode.size() : heightEnd),
        height
    );
    (void)heightEndPtr;
    if (widthError != std::errc{} || heightError != std::errc{} || widthEnd != mode.data() + xPos || width <= 0
        || height <= 0) {
      return {0, 0};
    }
    return {width, height};
  }

  [[nodiscard]] inline bool rotatedTransform(std::string_view transform) {
    return transform == "90" || transform == "270" || transform == "flipped-90" || transform == "flipped-270";
  }

  inline std::vector<std::filesystem::path> applicationDirs() {
    std::vector<std::filesystem::path> directories;
    directories.push_back(xdg::dataHome() / "applications");
    for (const std::filesystem::path& directory : xdg::dataDirs()) {
      directories.push_back(directory / "applications");
    }
    return directories;
  }

  inline std::string normalizedPageId(std::string_view id) {
    std::string normalized;
    for (const char c : id) {
      if (c == ' ' || c == '-' || c == '_') {
        continue;
      }
      normalized.push_back(c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c);
    }
    return normalized;
  }

  [[nodiscard]] inline bool isInlineBoolOption(const schema::Option& option) {
    return option.kind == schema::Kind::Bool && option.hasDefault;
  }

  inline std::string schemaSectionName(std::string_view path) {
    const std::size_t dot = path.find('.');
    std::string section(path.substr(0, dot));
    if (section.ends_with("[]")) {
      section.resize(section.size() - 2);
    }
    return section;
  }

  inline std::vector<std::string> splitDottedPath(std::string_view path) {
    std::vector<std::string> parts;
    std::size_t start = 0;
    while (start <= path.size()) {
      const std::size_t dot = path.find('.', start);
      const std::size_t end = dot == std::string_view::npos ? path.size() : dot;
      if (end > start) {
        parts.emplace_back(path.substr(start, end - start));
      }
      if (dot == std::string_view::npos) {
        break;
      }
      start = dot + 1;
    }
    return parts;
  }

  inline const nlohmann::json* jsonField(const nlohmann::json& root, std::string_view path) {
    const nlohmann::json* current = &root;
    for (const std::string& part : splitDottedPath(path)) {
      if (!current->is_object()) {
        return nullptr;
      }
      const auto found = current->find(part);
      if (found == current->end()) {
        return nullptr;
      }
      current = &*found;
    }
    return current;
  }

  inline void jsonSetField(nlohmann::json& root, std::string_view path, const nlohmann::json& value) {
    const std::vector<std::string> parts = splitDottedPath(path);
    if (parts.empty()) {
      return;
    }
    nlohmann::json* current = &root;
    for (std::size_t i = 0; i + 1 < parts.size(); ++i) {
      if (!current->is_object()) {
        *current = nlohmann::json::object();
      }
      nlohmann::json& child = (*current)[parts[i]];
      if (!child.is_object()) {
        child = nlohmann::json::object();
      }
      current = &child;
    }
    (*current)[parts.back()] = value;
  }

  inline void jsonEraseField(nlohmann::json& root, std::string_view path) {
    const std::vector<std::string> parts = splitDottedPath(path);
    if (parts.empty()) {
      return;
    }
    const auto erase = [&](auto&& self, nlohmann::json& node, std::size_t index) -> bool {
      if (!node.is_object()) {
        return false;
      }
      const auto found = node.find(parts[index]);
      if (found == node.end()) {
        return false;
      }
      if (index + 1 == parts.size()) {
        node.erase(found);
      } else {
        if (!found->is_object()) {
          return false;
        }
        self(self, *found, index + 1);
        if (found->is_object() && found->empty()) {
          node.erase(found);
        }
      }
      return node.empty();
    };
    (void)erase(erase, root, 0);
  }

  [[nodiscard]] inline std::unique_ptr<Label>
  makeLabel(std::string_view text, float size, const ColorSpec& color, FontWeight weight = FontWeight::Normal) {
    return ui::label({
        .text = std::string(text),
        .fontSize = size,
        .fontWeight = weight,
        .color = color,
    });
  }

  [[nodiscard]] inline std::unique_ptr<Flex>
  makeBadge(std::string_view text, const ColorSpec& fill, const ColorSpec& color, float scale) {
    return ui::row(
        {
            .align = FlexAlign::Center,
            .justify = FlexJustify::Center,
            .gap = 0.0F,
            .paddingV = 2.0F * scale,
            .paddingH = 7.0F * scale,
            .fill = fill,
            .radius = Style::scaledRadiusSm(scale),
        },
        makeLabel(text, Style::fontSizeMini * scale, color, FontWeight::Bold)
    );
  }

  inline std::unique_ptr<Flex> buildPageHero(
      std::string_view glyph, std::string_view title, std::string_view /*description*/, float scale
  ) {
    return ui::row(
        {
            .align = FlexAlign::Center,
            .gap = Style::spaceSm * scale,
            .fillWidth = true,
        },
        ui::glyph({
            .glyph = std::string(glyph),
            .glyphSize = Style::fontSizeHeader * scale,
            .color = colorSpecFromRole(ColorRole::Primary),
        }),
        makeLabel(title, Style::fontSizeHeader * scale, colorSpecFromRole(ColorRole::Primary), FontWeight::Bold)
    );
  }

  struct TabDefinition {
    std::string id;
    std::string label;
  };

  inline std::unique_ptr<Flex> buildPillRow(
      const std::vector<TabDefinition>& tabs, std::string_view selectedId, float scale,
      std::function<void(std::string)> onSelect
  ) {
    auto row = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceXs * scale,
        .fillWidth = true,
    });
    for (const TabDefinition& tab : tabs) {
      const bool active = tab.id == selectedId;
      row->addChild(ui::button({
          .text = tab.label,
          .fontSize = Style::fontSizeCaption * scale,
          .variant = active ? ButtonVariant::Primary : ButtonVariant::Default,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick =
              [id = tab.id, onSelect]() {
                if (onSelect != nullptr) {
                  onSelect(id);
                }
              },
      }));
    }
    return row;
  }

  inline std::string formatOptionNumber(double value) {
    std::string text = std::format("{:.3F}", value);
    while (!text.empty() && text.back() == '0') {
      text.pop_back();
    }
    if (!text.empty() && text.back() == '.') {
      text.pop_back();
    }
    return text;
  }

  inline std::string optionTechnicalDetails(const schema::Option& option) {
    std::string caption = option.path + "  ·  " + std::string(schema::kindName(option.kind));
    if (option.min.has_value() && option.max.has_value()) {
      caption += "  ·  range " + formatOptionNumber(*option.min) + ".." + formatOptionNumber(*option.max);
    }
    if (option.hasDefault) {
      caption += "  ·  default " + option.defaultValue.dump();
    }
    if (!option.format.empty()) {
      caption += "  ·  format " + option.format;
    }
    if (!option.values.empty()
        && (option.kind == schema::Kind::String || option.kind == schema::Kind::Enum
            || option.kind == schema::Kind::EnumOrArray)) {
      caption += "  ·  values";
      for (const std::string& value : option.values) {
        caption += " " + value;
      }
    }
    return caption;
  }

  // Only show UI states the user can act on, matching Noctalia's Override badge.
  // Inherited, Default, and Unset are the normal baseline and stay badge-free.
  inline void addEffectiveBadges(Flex& actions, const schema_values::Resolution& resolution, float scale) {
    switch (resolution.origin) {
    case schema_values::Origin::Managed:
      actions.addChild(makeBadge(
          "Override", colorSpecFromRole(ColorRole::PrimaryContainer),
          colorSpecFromRole(ColorRole::OnPrimaryContainer), scale
      ));
      break;
    case schema_values::Origin::PendingReset:
      actions.addChild(makeBadge(
          "Pending reset", colorSpecFromRole(ColorRole::Secondary, 0.16F),
          colorSpecFromRole(ColorRole::Secondary), scale
      ));
      break;
    case schema_values::Origin::NotActive:
      actions.addChild(makeBadge(
          "Not active", colorSpecFromRole(ColorRole::ErrorContainer, 0.3F),
          colorSpecFromRole(ColorRole::Error), scale
      ));
      break;
    case schema_values::Origin::Inherited:
    case schema_values::Origin::Default:
    case schema_values::Origin::Unset:
      break;
    }
    if (resolution.staged) {
      actions.addChild(makeBadge(
          "Staged", colorSpecFromRole(ColorRole::Secondary, 0.16F),
          colorSpecFromRole(ColorRole::Secondary), scale
      ));
    }
  }

  struct OptionRowSpec {
    const schema::Option& option;
    const schema_meta::FieldMeta& meta;
    const schema_values::Resolution& resolution;
    bool controlsEnabled = true;
    bool managed = false;
    bool canReset = false;
    bool advancedDetails = false;
    std::string defaultLabel = "Default";
    std::string placeholder;
    std::string extraHint;
    std::string readOnlyValue;
    std::optional<std::string> readOnlyReason;
    std::function<void(const nlohmann::json&)> stage;
    std::function<void()> clear;
    std::function<void()> reset;
    float scale = 1.0F;
    std::vector<std::string> namedCurves;
  };

  // Compact Noctalia-style setting row: title and explanation on the left,
  // override state, reset, and the control on the right.
  inline void addOptionRow(Flex& parent, OptionRowSpec spec) {
    const float scale = spec.scale;
    const schema::Option& option = spec.option;
    const schema_meta::FieldMeta& meta = spec.meta;

    auto copy = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .flexGrow = 1.0F,
    });
    auto titleRow = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceXs * scale,
        .fillWidth = true,
    });
    titleRow->addChild(makeLabel(
        meta.label.empty() ? option.path : meta.label, Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    copy->addChild(std::move(titleRow));
    if (!meta.description.empty()) {
      copy->addChild(ui::label({
          .text = meta.description,
          .fontSize = Style::fontSizeCaption * scale,
          .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
          .maxLines = 5,
      }));
    }
    if (!spec.extraHint.empty()) {
      copy->addChild(makeLabel(spec.extraHint, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
    }
    if (spec.advancedDetails) {
      copy->addChild(makeLabel(
          optionTechnicalDetails(option), Style::fontSizeMini * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    if (spec.readOnlyReason.has_value()) {
      copy->addChild(makeLabel(
          *spec.readOnlyReason, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }

    auto actions = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
    });
    addEffectiveBadges(*actions, spec.resolution, scale);
    if (spec.canReset && spec.reset != nullptr) {
      actions->addChild(ui::button({
          .text = "Reset",
          .fontSize = Style::fontSizeCaption * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .styleRadius = Style::radiusMd,
          .styleRadiusScale = scale,
          .onClick = spec.reset,
      }));
    }

    std::unique_ptr<Node> control;
    if (spec.readOnlyReason.has_value()) {
      control = ui::label({
          .text = spec.readOnlyValue.empty() ? std::string("Unset") : spec.readOnlyValue,
          .fontSize = Style::fontSizeBody * scale,
          .color = colorSpecFromRole(ColorRole::OnSurface),
      });
    } else {
      schema_form::Context context{
          .option = option,
          .value = spec.resolution.hasValue ? &spec.resolution.value : nullptr,
          .hasValue = spec.resolution.hasValue,
          .managed = spec.managed,
          .enabled = spec.controlsEnabled,
          .scale = scale,
          .unit = meta.unit,
          .defaultLabel = spec.defaultLabel,
          .placeholder = spec.placeholder,
          .stage = spec.stage,
          .clear = spec.clear,
          .namedCurves = spec.namedCurves,
      };
      control = schema_form::buildControl(context);
    }

    const bool blockLayout = option.kind == schema::Kind::StringArray
        || option.kind == schema::Kind::Map || option.kind == schema::Kind::ArrayOfTables;
    if (!blockLayout && control != nullptr) {
      actions->addChild(std::move(control));
    }

    if (blockLayout) {
      auto header = ui::row(
          {
              .align = FlexAlign::Center,
              .justify = FlexJustify::SpaceBetween,
              .gap = Style::spaceSm * scale,
              .paddingV = 2.0F * scale,
              .minHeight = Style::controlHeight * scale,
              .fillWidth = true,
          },
          std::move(copy), std::move(actions)
      );
      parent.addChild(std::move(header));
      if (control != nullptr) {
        control->setFlexGrow(1.0F);
        auto controlRow = ui::row({
            .align = FlexAlign::Stretch,
            .paddingV = Style::spaceXs * scale,
            .fillWidth = true,
        });
        controlRow->addChild(std::move(control));
        parent.addChild(std::move(controlRow));
      }
    } else {
      auto row = ui::row(
          {
              .align = FlexAlign::Center,
              .justify = FlexJustify::SpaceBetween,
              .gap = Style::spaceSm * scale,
              .paddingV = 2.0F * scale,
              .minHeight = Style::controlHeight * scale,
              .fillWidth = true,
          },
          std::move(copy), std::move(actions)
      );
      parent.addChild(std::move(row));
    }
  }

  inline void addStatusRow(
      Flex& parent, std::string_view key, std::string_view value, float scale, bool ellipsize = false
  ) {
    auto row = ui::row({
        .align = FlexAlign::Center,
        .justify = FlexJustify::Start,
        .gap = Style::spaceMd * scale,
        .fillWidth = true,
    });

    auto keyLabel = makeLabel(key, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant));
    keyLabel->setMinWidth(132.0F * scale);
    row->addChild(std::move(keyLabel));

    auto valueLabel = makeLabel(value, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface));
    valueLabel->setMaxLines(1);
    if (ellipsize) {
      valueLabel->setEllipsize(TextEllipsize::Middle);
    }
    valueLabel->setFlexGrow(1.0F);
    row->addChild(std::move(valueLabel));
    parent.addChild(std::move(row));
  }

  inline Flex* addSectionWithHeader(
      Flex& parent, std::unique_ptr<Node> header, float scale, Node** cardOut = nullptr
  ) {
    auto card = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceSm * scale,
        .configure =
            [scale](Flex& flex) {
              flex.setCardStyle(scale, 0.4F);
              flex.setPadding(Style::spaceSm * scale, Style::spaceMd * scale);
            },
    });
    card->addChild(std::move(header));
    Flex* body = card.get();
    if (cardOut != nullptr) {
      *cardOut = card.get();
    }
    parent.addChild(std::move(card));
    return body;
  }

  inline Flex* addSection(Flex& parent, std::string_view title, float scale, Node** cardOut = nullptr) {
    return addSectionWithHeader(
        parent,
        makeLabel(title, Style::fontSizeTitle * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold),
        scale, cardOut
    );
  }

  inline Flex* addPillRow(Flex& parent, float scale) {
    auto row = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceXs * scale,
        .fillWidth = true,
    });
    Flex* raw = row.get();
    parent.addChild(std::move(row));
    return raw;
  }

  inline void hideEmptyPillRow(Flex* row) {
    if (row == nullptr || !row->children().empty()) {
      return;
    }
    row->setVisible(false);
    row->setParticipatesInLayout(false);
  }

  inline Flex* addCollapsibleSectionWithHeader(
      Flex& parent, Flex* pillRow, std::unique_ptr<Node> header, std::string_view pillTitle,
      std::string_view key, std::unordered_set<std::string>& expandedSet, float scale
  ) {
    const std::string sectionKey(key);
    auto* expandedSetPtr = &expandedSet;

    auto card = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceSm * scale,
        .configure =
            [scale](Flex& flex) {
              flex.setCardStyle(scale, 0.4F);
              flex.setPadding(Style::spaceSm * scale, Style::spaceMd * scale);
            },
    });

    auto body = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceSm * scale,
        .configure =
            [scale](Flex& flex) { flex.setPadding(Style::spaceSm * scale, 0.0F, 0.0F, 0.0F); },
    });
    Flex* bodyRaw = body.get();

    auto collapsible = std::make_unique<Collapsible>();
    collapsible->setScale(scale);
    collapsible->setHeaderPadding(Style::spaceXs, 0.0F);
    collapsible->setHeader(std::move(header));
    collapsible->setBody(std::move(body));
    collapsible->setExpandedImmediate(expandedSetPtr->contains(sectionKey));

    Button* pill = nullptr;
    if (pillRow != nullptr) {
      pillRow->addChild(ui::button({
          .out = &pill,
          .text = std::string(pillTitle),
          .fontSize = Style::fontSizeCaption * scale,
          .variant = expandedSetPtr->contains(sectionKey) ? ButtonVariant::Primary
                                                         : ButtonVariant::Default,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
      }));
    }

    Collapsible* collapsibleRaw = collapsible.get();
    if (pill != nullptr) {
      pill->setOnClick(
          [expandedSetPtr, sectionKey, pill, collapsibleRaw, scale]() {
            if (expandedSetPtr->contains(sectionKey)) {
              expandedSetPtr->erase(sectionKey);
              pill->setVariant(ButtonVariant::Default);
              collapsibleRaw->setExpanded(false);
              return;
            }
            expandedSetPtr->insert(sectionKey);
            pill->setVariant(ButtonVariant::Primary);
            collapsibleRaw->setExpandedImmediate(true);
            if (ScrollView* scrollView = findEnclosingScrollView(collapsibleRaw)) {
              scrollNodeToScrollViewTop(*scrollView, *collapsibleRaw, Style::spaceMd * scale);
            }
          }
      );
    }
    collapsible->setOnToggle([expandedSetPtr, sectionKey, pill](bool expanded) {
      if (expanded) {
        expandedSetPtr->insert(sectionKey);
      } else {
        expandedSetPtr->erase(sectionKey);
      }
      if (pill != nullptr) {
        pill->setVariant(expanded ? ButtonVariant::Primary : ButtonVariant::Default);
      }
    });

    card->addChild(std::move(collapsible));
    parent.addChild(std::move(card));
    return bodyRaw;
  }

  inline Flex* addCollapsibleSection(
      Flex& parent, Flex* pillRow, std::string_view title, std::string_view key,
      std::unordered_set<std::string>& expandedSet, float scale
  ) {
    return addCollapsibleSectionWithHeader(
        parent, pillRow,
        makeLabel(title, Style::fontSizeTitle * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold),
        title, key, expandedSet, scale
    );
  }

  inline Flex* addPageSection(
      Flex& parent, Flex* pillRow, std::string_view title, std::string_view key,
      std::unordered_set<std::string>& expandedSet, float scale, bool collapsible
  ) {
    if (!collapsible) {
      return addSection(parent, title, scale);
    }
    return addCollapsibleSection(parent, pillRow, title, key, expandedSet, scale);
  }

  inline void addJumpPill(Flex* pillRow, std::string_view title, Node* target, float scale) {
    if (pillRow == nullptr || target == nullptr) {
      return;
    }
    pillRow->addChild(ui::button({
        .text = std::string(title),
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Default,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [target, scale]() {
          if (ScrollView* scrollView = findEnclosingScrollView(target)) {
            scrollNodeToScrollViewTop(*scrollView, *target, Style::spaceMd * scale);
          }
        },
    }));
  }


} // namespace settings_ui
