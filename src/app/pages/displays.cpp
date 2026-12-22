#include "app/window_internal.h"

using namespace settings_ui;

namespace {

  std::string humanizeChoice(std::string_view value) {
    std::string label(value);
    std::ranges::replace(label, '_', ' ');
    if (!label.empty()) {
      label[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(label[0])));
    }
    return label;
  }

  std::string humanizeOutputMode(std::string_view mode, double scale) {
    const auto [width, height] = settings_ui::modeDimensions(mode);
    if (width <= 0 || height <= 0) {
      return std::string(mode);
    }
    std::string text = std::format("{} × {}", width, height);
    const std::size_t at = mode.find('@');
    if (at != std::string_view::npos) {
      try {
        const double hz = std::stod(std::string(mode.substr(at + 1)));
        std::string refresh = std::format("{:.2f}", hz);
        while (!refresh.empty() && refresh.back() == '0') {
          refresh.pop_back();
        }
        if (!refresh.empty() && refresh.back() == '.') {
          refresh.pop_back();
        }
        text += " · " + refresh + " Hz";
      } catch (const std::exception&) {
      }
    }
    if (std::abs(scale - 1.0) > 0.001) {
      std::string scaleText = std::format("{:.2f}", scale);
      while (!scaleText.empty() && scaleText.back() == '0') {
        scaleText.pop_back();
      }
      if (!scaleText.empty() && scaleText.back() == '.') {
        scaleText.pop_back();
      }
      text += " · " + scaleText + "×";
    }
    return text;
  }

} // namespace

std::string SettingsWindow::outputPath(std::string_view output, std::string_view key) const {
  return std::format("output.{}.{}", output, key);
}


bool SettingsWindow::outputOverridden(std::string_view output, std::string_view key) const {
  return m_outputsStore.contains(outputPath(output, key));
}


bool SettingsWindow::outputBool(std::string_view output, std::string_view key, bool fallback) const {
  if (const toml::node* node = m_outputsStore.get(outputPath(output, key)); node != nullptr) {
    return node->value<bool>().value_or(fallback);
  }
  return fallback;
}


double SettingsWindow::outputDouble(std::string_view output, std::string_view key, double fallback) const {
  if (const toml::node* node = m_outputsStore.get(outputPath(output, key)); node != nullptr) {
    if (const auto value = node->value<double>(); value.has_value()) {
      return *value;
    }
    if (const auto value = node->value<int>(); value.has_value()) {
      return static_cast<double>(*value);
    }
  }
  return fallback;
}


std::optional<std::string> SettingsWindow::outputString(std::string_view output, std::string_view key) const {
  if (const toml::node* node = m_outputsStore.get(outputPath(output, key)); node != nullptr) {
    return node->value<std::string>();
  }
  return std::nullopt;
}


std::optional<int> SettingsWindow::outputInt(std::string_view output, std::string_view key) const {
  if (const toml::node* node = m_outputsStore.get(outputPath(output, key)); node != nullptr) {
    return node->value<int>();
  }
  return std::nullopt;
}


std::pair<int, int> SettingsWindow::outputPosition(const umbriel::Output& output) const {
  if (const toml::node* node = m_outputsStore.get(outputPath(output.name, "position")); node != nullptr) {
    if (const toml::array* array = node->as_array(); array != nullptr && array->size() >= 2) {
      const auto x = array->get(0)->value<int>();
      const auto y = array->get(1)->value<int>();
      if (x.has_value() && y.has_value()) {
        return {*x, *y};
      }
    }
  }
  return {output.x, output.y};
}


void SettingsWindow::setOutputBool(std::string_view output, std::string_view key, bool value) {
  m_outputsStore.setBool(outputPath(output, key), value);
  m_applyNotice.clear();
  m_applyNoticeError = false;
  requestRebuild();
}


void SettingsWindow::setOutputDouble(std::string_view output, std::string_view key, double value) {
  m_outputsStore.setDouble(outputPath(output, key), value);
  m_applyNotice.clear();
  m_applyNoticeError = false;
  requestRebuild();
}


void SettingsWindow::setOutputString(std::string_view output, std::string_view key, std::string_view value) {
  if (value.empty()) {
    (void)m_outputsStore.remove(outputPath(output, key));
  } else {
    m_outputsStore.setString(outputPath(output, key), value);
  }
  m_applyNotice.clear();
  m_applyNoticeError = false;
  requestRebuild();
}


void SettingsWindow::setOutputInt(std::string_view output, std::string_view key, int value) {
  m_outputsStore.setInt(outputPath(output, key), value);
  m_applyNotice.clear();
  m_applyNoticeError = false;
  requestRebuild();
}


void SettingsWindow::setOutputPosition(std::string_view output, int x, int y) {
  m_outputsStore.setIntArray(outputPath(output, "position"), {x, y});
  m_applyNotice.clear();
  m_applyNoticeError = false;
  requestRebuild();
}


void SettingsWindow::resetOutput(std::string_view output) {
  static constexpr std::string_view kKeys[] = {
      "enabled",
      "mode",
      "position",
      "scale",
      "transform",
      "workspaces",
      "min_workspaces",
      "vrr",
      "hdr",
      "sdr_white",
      "sdr_transfer",
      "sdr_gamut",
      "color_profile",
      "cyclic_workspaces",
      "layout.mode",
      "layout.scrolling.default_extent_fraction",
      "workspace_axis",
      "screen_effect",
      "screen_cast_effect",
      "bit_depth",
      "direct_scanout",
      "tearing",
      "focus_at_startup",
  };
  for (const std::string_view key : kKeys) {
    (void)m_outputsStore.remove(outputPath(output, key));
  }
  m_applyNotice.clear();
  m_applyNoticeError = false;
  requestRebuild();
}


void SettingsWindow::resetDisplaysPage() {
  if (const toml::table* outputs = m_outputsStore.getTable("output"); outputs != nullptr) {
    std::vector<std::string> names;
    names.reserve(outputs->size());
    for (const auto& [key, node] : *outputs) {
      (void)node;
      names.emplace_back(key.str());
    }
    for (const std::string& name : names) {
      resetOutput(name);
    }
  }
  m_applyNotice = "Display overrides are staged for removal. Review and press Apply.";
  m_applyNoticeError = false;
  requestRebuild();
}


void SettingsWindow::refreshEnvironment() {
  m_state = umbriel::query(m_state.configPath);
  requestRebuild();
}


std::unique_ptr<Node> SettingsWindow::buildDisplayArrangement(float scale, float canvasWidth) {
  struct CanvasItem {
    std::string name;
    std::string description;
    std::string mode;
    int x = 0;
    int y = 0;
    float width = 0.0F;
    float height = 0.0F;
    bool enabled = true;
  };

  struct DragState {
    bool active = false;
    bool moved = false;
    std::string name;
    float pressSceneX = 0.0F;
    float pressSceneY = 0.0F;
    int startX = 0;
    int startY = 0;
    int previewX = 0;
    int previewY = 0;
  };

  std::vector<CanvasItem> items;
  items.reserve(m_state.outputs.size());
  for (const umbriel::Output& output : m_state.outputs) {
    const std::string mode = outputString(output.name, "mode").value_or(output.mode);
    auto [modeWidth, modeHeight] = modeDimensions(mode);
    if (modeWidth <= 0 || modeHeight <= 0) {
      modeWidth = output.width;
      modeHeight = output.height;
    }
    const double outputScale = std::max(0.01, outputDouble(output.name, "scale", output.scale));
    const std::string transform = outputString(output.name, "transform").value_or(output.transform);
    float logicalWidth = static_cast<float>(modeWidth) / static_cast<float>(outputScale);
    float logicalHeight = static_cast<float>(modeHeight) / static_cast<float>(outputScale);
    if (rotatedTransform(transform)) {
      std::swap(logicalWidth, logicalHeight);
    }
    const auto [x, y] = outputPosition(output);
    items.push_back(CanvasItem{
        .name = output.name,
        .description = output.description,
        .mode = mode,
        .x = x,
        .y = y,
        .width = std::max(1.0F, logicalWidth),
        .height = std::max(1.0F, logicalHeight),
        .enabled = outputBool(output.name, "enabled", output.enabled),
    });
  }

  float minX = std::numeric_limits<float>::max();
  float minY = std::numeric_limits<float>::max();
  float maxX = std::numeric_limits<float>::lowest();
  float maxY = std::numeric_limits<float>::lowest();
  for (const CanvasItem& item : items) {
    minX = std::min(minX, static_cast<float>(item.x));
    minY = std::min(minY, static_cast<float>(item.y));
    maxX = std::max(maxX, static_cast<float>(item.x) + item.width);
    maxY = std::max(maxY, static_cast<float>(item.y) + item.height);
  }
  const float modelWidth = items.empty() ? 1920.0F : std::max(1.0F, maxX - minX);
  const float modelHeight = items.empty() ? 1080.0F : std::max(1.0F, maxY - minY);
  const float baseWidth = canvasWidth / scale;
  const float canvasHeight = std::clamp(baseWidth * modelHeight / modelWidth, 240.0F, 800.0F) * scale;

  auto canvas = ui::box({
      .fill = colorSpecFromRole(ColorRole::SurfaceContainer, 0.26F),
      .border = colorSpecFromRole(ColorRole::OutlineVariant, 0.35F),
      .borderWidth = 1.0F * scale,
      .radius = Style::scaledRadiusLg(scale),
      .width = canvasWidth,
      .height = canvasHeight,
  });
  canvas->setClipChildren(true);

  for (float gx = 64.0F * scale; gx < canvasWidth; gx += 64.0F * scale) {
    auto line = ui::box({
        .fill = colorSpecFromRole(ColorRole::OutlineVariant, 0.10F),
        .width = 1.0F * scale,
        .height = canvasHeight,
    });
    line->setPosition(gx, 0.0F);
    canvas->addChild(std::move(line));
  }
  for (float gy = 64.0F * scale; gy < canvasHeight; gy += 64.0F * scale) {
    auto line = ui::box({
        .fill = colorSpecFromRole(ColorRole::OutlineVariant, 0.10F),
        .width = canvasWidth,
        .height = 1.0F * scale,
    });
    line->setPosition(0.0F, gy);
    canvas->addChild(std::move(line));
  }

  if (items.empty()) {
    auto empty = ui::column({
        .align = FlexAlign::Center,
        .justify = FlexJustify::Center,
        .width = canvasWidth,
        .height = canvasHeight,
    });
    empty->addChild(makeLabel(
        "No displays detected", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    canvas->addChild(std::move(empty));
    return canvas;
  }

  const float availableWidth = std::max(1.0F, canvasWidth - 2.0F * kCanvasPadding * scale);
  const float availableHeight = std::max(1.0F, canvasHeight - 2.0F * kCanvasPadding * scale);
  const float canvasScale = std::clamp(
      std::min(availableWidth / modelWidth, availableHeight / modelHeight), 0.02F * scale, 0.65F * scale
  );
  const float contentWidth = modelWidth * canvasScale;
  const float contentHeight = modelHeight * canvasScale;
  const float originX = (canvasWidth - contentWidth) / 2.0F;
  const float originY = (canvasHeight - contentHeight) / 2.0F;

  const auto snapPosition = [items, canvasScale](std::string_view name, int x, int y, float width, float height) {
    const float threshold = kSnapDistance / std::max(0.01F, canvasScale);
    for (const CanvasItem& other : items) {
      if (other.name == name || !other.enabled) {
        continue;
      }
      const float otherX = static_cast<float>(other.x);
      const float otherY = static_cast<float>(other.y);
      const float otherRight = otherX + other.width;
      const float otherBottom = otherY + other.height;
      const float right = static_cast<float>(x) + width;
      const float bottom = static_cast<float>(y) + height;
      const bool verticalOverlap = bottom > otherY && static_cast<float>(y) < otherBottom;
      const bool horizontalOverlap = right > otherX && static_cast<float>(x) < otherRight;
      if (verticalOverlap && std::abs(right - otherX) <= threshold) {
        x = static_cast<int>(std::lround(otherX - width));
      } else if (verticalOverlap && std::abs(static_cast<float>(x) - otherRight) <= threshold) {
        x = static_cast<int>(std::lround(otherRight));
      }
      if (horizontalOverlap && std::abs(bottom - otherY) <= threshold) {
        y = static_cast<int>(std::lround(otherY - height));
      } else if (horizontalOverlap && std::abs(static_cast<float>(y) - otherBottom) <= threshold) {
        y = static_cast<int>(std::lround(otherBottom));
      }
    }
    return std::pair{x, y};
  };

  for (const CanvasItem& item : items) {
    const float width = std::max(72.0F * scale, item.width * canvasScale);
    const float height = std::max(48.0F * scale, item.height * canvasScale);
    const float x = originX + (static_cast<float>(item.x) - minX) * canvasScale;
    const float y = originY + (static_cast<float>(item.y) - minY) * canvasScale;
    const bool selected = m_selectedOutput == item.name;

    auto area = ui::inputArea({});
    area->setPosition(x, y);
    area->setSize(width, height);
    area->setZIndex(10);
    area->setAcceptedButtons(InputArea::buttonMask(BTN_LEFT));
    auto* areaPtr = area.get();

    area->addChild(ui::box({
        .fill = selected
            ? colorSpecFromRole(ColorRole::PrimaryContainer, 0.42F)
            : colorSpecFromRole(item.enabled ? ColorRole::SurfaceContainerHighest : ColorRole::Surface, 0.92F),
        .border = colorSpecFromRole(selected ? ColorRole::Primary : ColorRole::OutlineVariant, selected ? 0.95F : 0.55F),
        .borderWidth = (selected ? 2.0F : 1.0F) * scale,
        .radius = Style::scaledRadiusLg(scale),
        .width = width,
        .height = height,
    }));

    auto labels = ui::column({
        .align = FlexAlign::Center,
        .justify = FlexJustify::Center,
        .gap = 3.0F * scale,
        .width = width,
        .height = height,
    });
    auto nameLabel = makeLabel(
        item.name, Style::fontSizeBody * scale,
        colorSpecFromRole(selected ? ColorRole::OnPrimaryContainer : ColorRole::OnSurface), FontWeight::Bold
    );
    nameLabel->setMaxLines(1);
    nameLabel->setEllipsize(TextEllipsize::End);
    labels->addChild(std::move(nameLabel));
    const double itemScale = std::max(0.01, outputDouble(item.name, "scale", 1.0));
    const std::string detail = humanizeOutputMode(item.mode, itemScale);
    if (!detail.empty()) {
      auto detailLabel = makeLabel(
          detail, Style::fontSizeMini * scale,
          colorSpecFromRole(selected ? ColorRole::OnPrimaryContainer : ColorRole::OnSurfaceVariant)
      );
      detailLabel->setMaxLines(1);
      detailLabel->setEllipsize(TextEllipsize::End);
      labels->addChild(std::move(detailLabel));
    }
    if (!item.enabled) {
      labels->addChild(makeLabel(
          "Disabled", Style::fontSizeMini * scale,
          colorSpecFromRole(selected ? ColorRole::OnPrimaryContainer : ColorRole::Error)
      ));
    }
    area->addChild(std::move(labels));

    const auto state = std::make_shared<DragState>();
    area->setOnPress(
        [this, item, state, areaPtr, minX, minY, canvasScale, originX, originY](const InputArea::PointerData& data) {
          if (data.button != BTN_LEFT) {
            return;
          }
          if (data.pressed) {
            state->active = true;
            state->moved = false;
            state->name = item.name;
            state->pressSceneX = data.sceneX;
            state->pressSceneY = data.sceneY;
            state->startX = item.x;
            state->startY = item.y;
            state->previewX = item.x;
            state->previewY = item.y;
            return;
          }
          if (!state->active) {
            return;
          }
          state->active = false;
          m_selectedOutput = item.name;
          if (state->moved) {
            setOutputPosition(item.name, state->previewX, state->previewY);
          } else {
            requestRebuild();
          }
          (void)areaPtr;
          (void)minX;
          (void)minY;
          (void)canvasScale;
          (void)originX;
          (void)originY;
        }
    );
    area->setOnMotion(
        [state, areaPtr, item, canvasScale, originX, originY, minX, minY, snapPosition](const InputArea::PointerData& data) {
          if (!state->active || !areaPtr->pressed()) {
            return;
          }
          float absoluteX = 0.0F;
          float absoluteY = 0.0F;
          Node::absolutePosition(areaPtr, absoluteX, absoluteY);
          const float sceneX = absoluteX + data.localX;
          const float sceneY = absoluteY + data.localY;
          const float deltaX = sceneX - state->pressSceneX;
          const float deltaY = sceneY - state->pressSceneY;
          if (std::max(std::abs(deltaX), std::abs(deltaY)) >= 3.0F) {
            state->moved = true;
          }
          if (!state->moved) {
            return;
          }
          int nextX = static_cast<int>(
              std::lround(static_cast<float>(state->startX) + deltaX / std::max(0.01F, canvasScale))
          );
          int nextY = static_cast<int>(
              std::lround(static_cast<float>(state->startY) + deltaY / std::max(0.01F, canvasScale))
          );
          nextX = std::clamp(nextX, -20000, 20000);
          nextY = std::clamp(nextY, -20000, 20000);
          const auto [snappedX, snappedY] = snapPosition(item.name, nextX, nextY, item.width, item.height);
          state->previewX = std::clamp(snappedX, -20000, 20000);
          state->previewY = std::clamp(snappedY, -20000, 20000);
          areaPtr->setPosition(
              originX + (static_cast<float>(state->previewX) - minX) * canvasScale,
              originY + (static_cast<float>(state->previewY) - minY) * canvasScale
          );
        }
    );
    area->setOnCancel([state]() { state->active = false; });
    canvas->addChild(std::move(area));
  }
  return canvas;
}


std::unique_ptr<Node> SettingsWindow::buildDisplaysPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "device-desktop", "Displays",
      "Arrange your monitors, choose resolution and scale, and tune workspaces, refresh, and HDR. Changes are "
      "saved as per-machine display overrides.",
      scale
  ));

  Flex* pillRow = addPillRow(header, scale);
  auto& expanded = expandedSections(Page::Displays, "arrangement");
  Flex* arrangement = addPageSection(*page, pillRow, "Arrangement", "arrangement", expanded, scale, true);
  auto arrangementSummary = ui::row({
      .align = FlexAlign::Center,
      .wrap = true,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  const std::size_t enabledOutputs = static_cast<std::size_t>(std::ranges::count_if(
      m_state.outputs, [this](const umbriel::Output& output) {
        return outputBool(output.name, "enabled", output.enabled);
      }
  ));
  arrangementSummary->addChild(makeBadge(
      std::format("{} of {} enabled", enabledOutputs, m_state.outputs.size()),
      colorSpecFromRole(ColorRole::PrimaryContainer, 0.55F),
      colorSpecFromRole(ColorRole::OnPrimaryContainer), scale
  ));
  arrangementSummary->addChild(makeLabel(
      "Drag a display to move it. Edges snap when they align.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  arrangement->addChild(std::move(arrangementSummary));
  arrangement->addChild(buildDisplayArrangement(scale, responsiveContentWidth(m_sceneWidth, scale)));

  if (m_state.outputs.empty()) {
    Flex* empty = addSection(*page, "No outputs", scale);
    empty->addChild(makeLabel(
        "Umbriel did not report any outputs. Start the settings app inside an active Umbriel session, or "
        "press Refresh after connecting a display.",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    return page;
  }

  const auto formatScale = [](double value) {
    std::string text = std::format("{:.3F}", value);
    while (!text.empty() && text.back() == '0') {
      text.pop_back();
    }
    if (!text.empty() && text.back() == '.') {
      text.pop_back();
    }
    return text + "×";
  };

  for (const umbriel::Output& output : m_state.outputs) {
    const bool anyOverride = [&]() {
      static constexpr std::string_view kKeys[] = {
          "enabled", "mode", "position", "scale", "transform", "workspaces", "min_workspaces",
          "vrr", "hdr", "sdr_white", "sdr_transfer", "sdr_gamut", "color_profile", "bit_depth",
          "cyclic_workspaces", "layout.mode", "layout.scrolling.default_extent_fraction", "workspace_axis",
          "screen_effect", "screen_cast_effect", "direct_scanout", "tearing", "focus_at_startup",
      };
      for (const std::string_view key : kKeys) {
        if (outputOverridden(output.name, key)) {
          return true;
        }
      }
      return false;
    }();

    const std::string outputKey = "output-" + output.name;
    Flex* card = addPageSection(*page, pillRow, output.name, outputKey, expanded, scale, true);
    auto heading = ui::row({
        .align = FlexAlign::Center,
        .justify = FlexJustify::Start,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    auto headingText = ui::column({
        .align = FlexAlign::Stretch,
        .gap = 1.0F * scale,
        .flexGrow = 1.0F,
    });
    auto headingTitle = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceXs * scale,
    });
    headingTitle->addChild(ui::glyph({
        .glyph = "device-desktop",
        .glyphSize = Style::fontSizeTitle * scale,
        .color = colorSpecFromRole(ColorRole::Primary),
    }));
    headingTitle->addChild(makeLabel(
        output.name, Style::fontSizeTitle * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    if (anyOverride) {
      headingTitle->addChild(makeBadge(
          "Managed", colorSpecFromRole(ColorRole::Primary, 0.16F), colorSpecFromRole(ColorRole::Primary), scale
      ));
    }
    const std::string headingMode = outputString(output.name, "mode").value_or(output.mode);
    if (!headingMode.empty()) {
      headingTitle->addChild(makeBadge(
          headingMode, colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.7F),
          colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
      ));
    }
    headingText->addChild(std::move(headingTitle));
    headingText->addChild(makeLabel(
        output.description, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    heading->addChild(std::move(headingText));

    heading->addChild(makeLabel(
        "Enabled", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    heading->addChild(ui::toggle({
        .checked = outputBool(output.name, "enabled", output.enabled),
        .scale = scale,
        .onChange = [this, name = output.name](bool value) { setOutputBool(name, "enabled", value); },
    }));
    if (anyOverride) {
      heading->addChild(ui::button({
          .text = "Reset",
          .fontSize = Style::fontSizeMini * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick = [this, name = output.name]() { resetOutput(name); },
      }));
    }
    card->addChild(std::move(heading));

    Flex* rowsTarget = nullptr;
    const auto addOutputGroup = [&](std::string_view title, std::string_view description) -> Flex* {
      auto group = ui::column({
          .align = FlexAlign::Stretch,
          .gap = Style::spaceSm * scale,
          .padding = Style::spaceSm * scale,
          .fill = colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.18F),
          .radius = Style::scaledRadiusMd(scale),
          .border = colorSpecFromRole(ColorRole::OutlineVariant, 0.26F),
          .borderWidth = Style::borderWidth,
      });
      group->addChild(makeLabel(
          title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      if (!description.empty()) {
        group->addChild(makeLabel(
            description, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
        ));
      }
      Flex* body = group.get();
      card->addChild(std::move(group));
      return body;
    };
    rowsTarget = addOutputGroup(
        "Picture and position", "Resolution, scale, orientation, and placement on the desktop."
    );

    const auto addRow = [&](std::string_view title, std::string_view description, std::unique_ptr<Node> control) {
      auto row = ui::row({
          .align = FlexAlign::Center,
          .justify = FlexJustify::Start,
          .gap = Style::spaceMd * scale,
          .paddingV = Style::spaceXs * scale,
          .fillWidth = true,
      });
      auto copy = ui::column({
          .align = FlexAlign::Stretch,
          .gap = 2.0F * scale,
          .minWidth = 220.0F * scale,
          .maxWidth = 300.0F * scale,
          .flexGrow = 1.0F,
      });
      copy->addChild(makeLabel(
          title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      if (!description.empty()) {
        copy->addChild(ui::label({
            .text = std::string(description),
            .fontSize = Style::fontSizeCaption * scale,
            .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
            .maxLines = 3,
        }));
      }
      row->addChild(std::move(copy));
      control->setFlexGrow(1.0F);
      row->addChild(std::move(control));
      rowsTarget->addChild(std::move(row));
    };

    // Mode choices. Include the effective managed mode when it is a custom
    // value that the connector did not advertise.
    std::vector<std::string> modes;
    for (const umbriel::OutputMode& mode : output.modes) {
      const std::string label = umbriel::formatOutputMode(mode.width, mode.height, mode.refreshMhz);
      if (!label.empty() && std::ranges::find(modes, label) == modes.end()) {
        modes.push_back(label);
      }
    }
    const std::optional<std::string> managedMode = outputString(output.name, "mode");
    const std::string effectiveMode = managedMode.value_or(output.mode);
    if (!effectiveMode.empty() && std::ranges::find(modes, effectiveMode) == modes.end()) {
      modes.push_back(effectiveMode);
    }
    auto modeRow = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceSm * scale,
    });
    std::optional<std::string> autoMaxMode;
    {
      const auto [width, height] = modeDimensions(effectiveMode);
      if (width > 0 && height > 0) {
        const umbriel::OutputMode* best = nullptr;
        for (const umbriel::OutputMode& candidate : output.modes) {
          if (candidate.width != width || candidate.height != height || candidate.refreshMhz <= 0) {
            continue;
          }
          if (best == nullptr || candidate.refreshMhz > best->refreshMhz) {
            best = &candidate;
          }
        }
        if (best != nullptr) {
          autoMaxMode = umbriel::formatOutputMode(best->width, best->height, best->refreshMhz);
        }
      }
    }
    std::size_t selectedMode = 0;
    for (std::size_t i = 0; i < modes.size(); ++i) {
      if (modes[i] == effectiveMode) {
        selectedMode = i;
        break;
      }
    }
    modeRow->addChild(ui::select({
        .options = modes,
        .selectedIndex = selectedMode,
        .fontSize = Style::fontSizeBody * scale,
        .controlHeight = Style::controlHeight * scale,
        .glyphSize = Style::fontSizeBody * scale,
        .width = 230.0F * scale,
        .height = Style::controlHeight * scale,
        .onSelectionChanged = [this, name = output.name, modes](std::size_t index, std::string_view) {
          if (index < modes.size()) {
            setOutputString(name, "mode", modes[index]);
          }
        },
    }));
    if (autoMaxMode.has_value()) {
      modeRow->addChild(ui::button({
          .text = "Auto max (" + *autoMaxMode + ")",
          .fontSize = Style::fontSizeMini * scale,
          .variant = effectiveMode == *autoMaxMode ? ButtonVariant::Primary : ButtonVariant::Secondary,
          .tooltip = "Highest refresh rate at the current resolution",
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick = [this, name = output.name, mode = *autoMaxMode]() { setOutputString(name, "mode", mode); },
      }));
    }
    addRow("Mode", "Resolution and refresh rate for this display.", std::move(modeRow));

    // Scale choices.
    const double effectiveScale = outputDouble(output.name, "scale", output.scale);
    std::vector<double> scales{0.75, 1.0, 1.25, 1.5, 1.75, 2.0, 2.5, 3.0};
    if (std::ranges::none_of(scales, [effectiveScale](double value) {
          return std::abs(value - effectiveScale) < 0.001;
        })) {
      scales.push_back(effectiveScale);
      std::ranges::sort(scales);
    }
    std::vector<std::string> scaleOptions;
    std::size_t selectedScale = 0;
    for (std::size_t i = 0; i < scales.size(); ++i) {
      scaleOptions.push_back(formatScale(scales[i]));
      if (std::abs(scales[i] - effectiveScale) < 0.001) {
        selectedScale = i;
      }
    }
    addRow("Scale", "Desktop scale factor; higher values make windows larger.", ui::select({
        .options = scaleOptions,
        .selectedIndex = selectedScale,
        .fontSize = Style::fontSizeBody * scale,
        .controlHeight = Style::controlHeight * scale,
        .glyphSize = Style::fontSizeBody * scale,
        .width = 150.0F * scale,
        .height = Style::controlHeight * scale,
        .onSelectionChanged = [this, name = output.name, scales](std::size_t index, std::string_view) {
          if (index < scales.size()) {
            setOutputDouble(name, "scale", scales[index]);
          }
        },
    }));

    // Transform choices.
    struct TransformChoice {
      std::string_view value;
      std::string_view label;
    };
    static constexpr TransformChoice kTransforms[] = {
        {"normal", "Normal"}, {"90", "90°"},       {"180", "180°"},   {"270", "270°"},
        {"flipped", "Flip"},  {"flipped-90", "F 90°"}, {"flipped-180", "F 180°"}, {"flipped-270", "F 270°"},
    };
    const std::string effectiveTransform = outputString(output.name, "transform").value_or(output.transform);
    std::vector<std::string> transformOptions;
    std::vector<std::string> transformValues;
    std::size_t selectedTransform = 0;
    for (const TransformChoice& choice : kTransforms) {
      transformValues.push_back(std::string(choice.value));
      transformOptions.push_back(std::string(choice.label));
      if (choice.value == effectiveTransform) {
        selectedTransform = transformOptions.size() - 1;
      }
    }
    addRow("Rotation", "Rotate or flip the display output.", ui::select({
        .options = transformOptions,
        .selectedIndex = selectedTransform,
        .fontSize = Style::fontSizeBody * scale,
        .controlHeight = Style::controlHeight * scale,
        .glyphSize = Style::fontSizeBody * scale,
        .width = 150.0F * scale,
        .height = Style::controlHeight * scale,
        .onSelectionChanged = [this, name = output.name, transformValues](std::size_t index, std::string_view) {
          if (index < transformValues.size()) {
            setOutputString(name, "transform", transformValues[index]);
          }
        },
    }));

    // Position.
    const auto [positionX, positionY] = outputPosition(output);
    auto positionRow = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceXs * scale,
    });
    positionRow->addChild(makeLabel(
        "X", Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    positionRow->addChild(ui::stepper({
        .minValue = -20000,
        .maxValue = 20000,
        .step = 10,
        .value = positionX,
        .scale = scale,
        .valueSuffix = " px",
        .width = 170.0F * scale,
        .onValueCommitted = [this, name = output.name, y = positionY](int value) {
          setOutputPosition(name, value, y);
        },
    }));
    positionRow->addChild(makeLabel(
        "Y", Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    positionRow->addChild(ui::stepper({
        .minValue = -20000,
        .maxValue = 20000,
        .step = 10,
        .value = positionY,
        .scale = scale,
        .valueSuffix = " px",
        .width = 170.0F * scale,
        .onValueCommitted = [this, name = output.name, x = positionX](int value) {
          setOutputPosition(name, x, value);
        },
    }));
    addRow("Position", "Location in the desktop layout, in pixels.", std::move(positionRow));

    // Workspaces. Named lists are schema-valid but left for file management.
    rowsTarget = addOutputGroup(
        "Workspaces", "Choose how this display manages its workspaces and how many stay available."
    );
    const toml::node* workspacesNode = m_outputsStore.get(outputPath(output.name, "workspaces"));
    const toml::array* namedWorkspaces = workspacesNode != nullptr ? workspacesNode->as_array() : nullptr;
    const std::optional<int> fixedWorkspaceCount = outputInt(output.name, "workspaces");
    const std::string workspaceMode = namedWorkspaces != nullptr
        ? "named"
        : fixedWorkspaceCount.has_value()
        ? "fixed"
        : outputString(output.name, "workspaces").value_or("dynamic");

    auto workspacesControl = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
    });
    if (namedWorkspaces != nullptr) {
      auto namedRow = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceXs * scale,
      });
      namedRow->addChild(makeBadge(
          std::format("Named list · {}", namedWorkspaces->size()), colorSpecFromRole(ColorRole::Primary, 0.16F),
          colorSpecFromRole(ColorRole::Primary), scale
      ));
      workspacesControl->addChild(std::move(namedRow));
      workspacesControl->addChild(makeLabel(
          "Named workspace lists are preserved and can be edited in the managed file or cleared with Reset.",
          Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    } else {
      auto workspaceRow = ui::row({
          .align = FlexAlign::Center,
          .wrap = true,
          .gap = Style::spaceSm * scale,
      });
      const std::size_t workspaceIndex = workspaceMode == "global" ? 1U
          : workspaceMode == "fixed"                              ? 2U
                                                                  : 0U;
      workspaceRow->addChild(ui::segmented({
          .options = std::vector<ui::SegmentedOption>{
              {.label = "Dynamic"},
              {.label = "Global"},
              {.label = "Fixed"},
          },
          .selectedIndex = workspaceIndex,
          .fontSize = Style::fontSizeCaption * scale,
          .scale = scale,
          .compact = true,
          .onChange = [this, name = output.name, fixedWorkspaceCount](std::size_t index) {
            if (index == 2) {
              // Fixed counts cannot coexist with min_workspaces.
              (void)m_outputsStore.remove(outputPath(name, "min_workspaces"));
              setOutputInt(name, "workspaces", fixedWorkspaceCount.value_or(1));
            } else if (index == 1) {
              (void)m_outputsStore.remove(outputPath(name, "min_workspaces"));
              setOutputString(name, "workspaces", "global");
            } else {
              (void)m_outputsStore.remove(outputPath(name, "min_workspaces"));
              setOutputString(name, "workspaces", "dynamic");
            }
          },
      }));
      if (fixedWorkspaceCount.has_value()) {
        workspaceRow->addChild(ui::stepper({
            .minValue = 1,
            .maxValue = 64,
            .step = 1,
            .value = *fixedWorkspaceCount,
            .scale = scale,
            .width = 170.0F * scale,
            .onValueCommitted = [this, name = output.name](int value) {
              setOutputInt(name, "workspaces", value);
            },
        }));
      }
      workspacesControl->addChild(std::move(workspaceRow));
      if (workspaceMode == "global") {
        workspacesControl->addChild(makeLabel(
            "Global uses one shared set of workspace names across outputs.",
            Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
        ));
      }
    }
    addRow("Workspaces", "Choose how workspaces are managed on this display.", std::move(workspacesControl));

    if (namedWorkspaces == nullptr && workspaceMode == "dynamic") {
      auto minWorkspacesRow = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceXs * scale,
      });
      minWorkspacesRow->addChild(ui::stepper({
          .minValue = 1,
          .maxValue = 64,
          .step = 1,
          .value = std::clamp(outputInt(output.name, "min_workspaces").value_or(1), 1, 64),
          .scale = scale,
          .width = 170.0F * scale,
          .onValueCommitted = [this, name = output.name](int value) {
            if (value <= 1) {
              (void)m_outputsStore.remove(outputPath(name, "min_workspaces"));
              m_applyNotice.clear();
              m_applyNoticeError = false;
              requestRebuild();
            } else {
              setOutputInt(name, "min_workspaces", value);
            }
          },
      }));
      addRow("Min workspaces", "Keep at least this many dynamic workspaces available.", std::move(minWorkspacesRow));
    }

    // Refresh and advanced options.
    rowsTarget = addOutputGroup(
        m_showAdvanced ? "Refresh and advanced" : "Refresh",
        m_showAdvanced
            ? "Variable refresh, HDR, bit depth, direct scanout, tearing, and startup focus."
            : "Variable refresh rate for this display."
    );

    // VRR policy.
    std::vector<std::string> vrrValues = {"disabled", "always", "fullscreen", "fullscreen_any"};
    if (const schema::Option* option = m_schema.find("output.<name>.vrr");
        option != nullptr && !option->values.empty()) {
      vrrValues = option->values;
    }
    const std::string effectiveVrr = outputString(output.name, "vrr").value_or("");
    std::vector<std::string> vrrOptions = {"Default"};
    std::size_t vrrIndex = 0;
    for (std::size_t i = 0; i < vrrValues.size(); ++i) {
      vrrOptions.push_back(humanizeChoice(vrrValues[i]));
      if (effectiveVrr == vrrValues[i]) {
        vrrIndex = i + 1;
      }
    }
    auto vrr = ui::select({
        .options = vrrOptions,
        .selectedIndex = vrrIndex,
        .fontSize = Style::fontSizeBody * scale,
        .controlHeight = Style::controlHeight * scale,
        .glyphSize = Style::fontSizeBody * scale,
        .width = 190.0F * scale,
        .height = Style::controlHeight * scale,
        .onSelectionChanged = [this, name = output.name, vrrValues](std::size_t index, std::string_view) {
          if (index == 0 || index > vrrValues.size()) {
            (void)m_outputsStore.remove(outputPath(name, "vrr"));
            m_applyNotice.clear();
            m_applyNoticeError = false;
            requestRebuild();
          } else {
            setOutputString(name, "vrr", vrrValues[index - 1]);
          }
        },
    });
    addRow("VRR", "Variable refresh rate policy for this display.", std::move(vrr));

    if (m_showAdvanced) {
      std::vector<std::string> hdrValues = {"off", "on", "auto", "fullscreen"};
      if (const schema::Option* option = m_schema.find("output.<name>.hdr");
          option != nullptr && !option->values.empty()) {
        hdrValues = option->values;
      }
      const std::string effectiveHdr = outputString(output.name, "hdr").value_or("");
      std::vector<std::string> hdrOptions = {"Default"};
      std::size_t hdrIndex = 0;
      for (std::size_t i = 0; i < hdrValues.size(); ++i) {
        hdrOptions.push_back(humanizeChoice(hdrValues[i]));
        if (effectiveHdr == hdrValues[i]) {
          hdrIndex = i + 1;
        }
      }
      auto hdr = ui::select({
          .options = hdrOptions,
          .selectedIndex = hdrIndex,
          .fontSize = Style::fontSizeBody * scale,
          .controlHeight = Style::controlHeight * scale,
          .glyphSize = Style::fontSizeBody * scale,
          .width = 190.0F * scale,
          .height = Style::controlHeight * scale,
          .onSelectionChanged = [this, name = output.name, hdrValues](std::size_t index, std::string_view) {
            if (index == 0 || index > hdrValues.size()) {
              (void)m_outputsStore.remove(outputPath(name, "hdr"));
              m_applyNotice.clear();
              m_applyNoticeError = false;
              requestRebuild();
            } else {
              setOutputString(name, "hdr", hdrValues[index - 1]);
            }
          },
      });
      addRow("HDR", "HDR mode; requires a compatible display and connection.", std::move(hdr));

      const int effectiveBitDepth = outputInt(output.name, "bit_depth").value_or(0);
      auto bitDepth = ui::segmented({
          .options = std::vector<ui::SegmentedOption>{
              {.label = "Default"},
              {.label = "8-bit"},
              {.label = "10-bit"},
          },
          .selectedIndex = effectiveBitDepth == 8 ? 1 : effectiveBitDepth == 10 ? 2 : 0,
          .fontSize = Style::fontSizeCaption * scale,
          .scale = scale,
          .compact = true,
          .width = 260.0F * scale,
          .onChange = [this, name = output.name](std::size_t index) {
            if (index == 0) {
              (void)m_outputsStore.remove(outputPath(name, "bit_depth"));
              requestRebuild();
            } else {
              setOutputInt(name, "bit_depth", index == 1 ? 8 : 10);
            }
          },
      });
      addRow("Bit depth", "Color bit depth sent to the display.", std::move(bitDepth));

      auto advancedToggles = ui::row({
          .align = FlexAlign::Center,
          .wrap = true,
          .gap = Style::spaceMd * scale,
      });
      advancedToggles->addChild(makeLabel(
          "Direct scanout", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      advancedToggles->addChild(ui::toggle({
          .checked = outputBool(output.name, "direct_scanout", true),
          .scale = scale,
          .onChange = [this, name = output.name](bool value) { setOutputBool(name, "direct_scanout", value); },
      }));
      advancedToggles->addChild(makeLabel(
          "Tearing", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      advancedToggles->addChild(ui::toggle({
          .checked = outputBool(output.name, "tearing", false),
          .scale = scale,
          .onChange = [this, name = output.name](bool value) { setOutputBool(name, "tearing", value); },
      }));
      advancedToggles->addChild(makeLabel(
          "Focus at startup", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      advancedToggles->addChild(ui::toggle({
          .checked = outputBool(output.name, "focus_at_startup", false),
          .scale = scale,
          .onChange = [this, name = output.name](bool value) { setOutputBool(name, "focus_at_startup", value); },
      }));
      addRow("Options", "Direct scanout, tearing, and focus at startup.", std::move(advancedToggles));

      const auto addSchemaOutput = [&](std::string_view key) {
        const std::string placeholder = std::format("output.<name>.{}", key);
        const schema::Option* option = m_schema.find(placeholder);
        if (option == nullptr) {
          return;
        }
        const schema_meta::FieldMeta meta = schema_meta::fieldMeta(placeholder);
        const std::string path = outputPath(output.name, key);
        nlohmann::json storedValue;
        bool hasValue = false;
        if (const toml::node* node = m_outputsStore.get(path); node != nullptr) {
          storedValue = schema_values::tomlToJson(*node);
          hasValue = !storedValue.is_null();
        }
        schema_form::Context context{
            .option = *option,
            .value = hasValue ? &storedValue : nullptr,
            .hasValue = hasValue,
            .managed = true,
            .enabled = true,
            .scale = scale,
            .unit = meta.unit,
            .defaultLabel = "Inherited",
            .placeholder = "Inherited",
            .stage =
                [this, name = std::string(output.name), key = std::string(key)](
                    const nlohmann::json& next
                ) {
                  const std::string target = outputPath(name, key);
                  if (next.is_boolean()) {
                    m_outputsStore.setBool(target, next.get<bool>());
                  } else if (next.is_number_integer()) {
                    m_outputsStore.setInt(target, next.get<int>());
                  } else if (next.is_number()) {
                    m_outputsStore.setDouble(target, next.get<double>());
                  } else if (next.is_string()) {
                    const std::string value = next.get<std::string>();
                    if (value.empty()) {
                      (void)m_outputsStore.remove(target);
                    } else {
                      m_outputsStore.setString(target, value);
                    }
                  } else {
                    return;
                  }
                  m_applyNotice.clear();
                  m_applyNoticeError = false;
                  requestRebuild();
                },
            .clear =
                [this, name = std::string(output.name), key = std::string(key)]() {
                  (void)m_outputsStore.remove(outputPath(name, key));
                  m_applyNotice.clear();
                  m_applyNoticeError = false;
                  requestRebuild();
                },
        };
        auto control = schema_form::buildControl(context);
        control->setFlexGrow(1.0F);
        addRow(meta.label.empty() ? std::string(key) : meta.label, meta.description, std::move(control));
      };
      for (const std::string_view key : {
               "cyclic_workspaces",
               "layout.mode",
               "layout.scrolling.default_extent_fraction",
               "workspace_axis",
               "color_profile",
               "sdr_gamut",
               "sdr_transfer",
               "sdr_white",
               "screen_effect",
               "screen_cast_effect",
           }) {
        addSchemaOutput(key);
      }
    }

  }

  (void)renderer;
  return page;
}

