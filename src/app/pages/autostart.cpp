#include "app/window_internal.h"

#include "ui/controls/list_drag.h"

#include <memory>

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildAutostartPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "rocket", "Autostart",
      "Programs started when Umbriel launches. Editing creates an override list that replaces the list from "
      "your base config; changes apply after Umbriel restarts.",
      scale
  ));

  Flex* pillRow = addPillRow(header, scale);
  auto& expanded = expandedSections(Page::Autostart, "startup-commands");
  std::vector<std::string> effectiveItems;
  bool effectivePresent = false;
  if (m_autostartError.empty()) {
    const auto found = m_autostartSnapshot.values.find("general.autostart");
    if (found != m_autostartSnapshot.values.end() && found->second.is_array()) {
      effectivePresent = true;
      for (const nlohmann::json& item : found->second) {
        if (item.is_string()) {
          effectiveItems.push_back(item.get<std::string>());
        }
      }
    }
  }

  const bool managedPresent = m_store.contains("general.autostart");
  std::vector<std::string> managedItems;
  if (managedPresent) {
    if (const toml::node* node = m_store.get("general.autostart"); node != nullptr) {
      const nlohmann::json value = schema_values::tomlToJson(*node);
      if (value.is_array()) {
        for (const nlohmann::json& item : value) {
          if (item.is_string()) {
            managedItems.push_back(item.get<std::string>());
          }
        }
      }
    }
  }
  std::vector<std::string> displayItems = managedPresent ? managedItems : effectiveItems;

  const auto toJsonArray = [](const std::vector<std::string>& items) {
    nlohmann::json array = nlohmann::json::array();
    for (const std::string& item : items) {
      array.push_back(item);
    }
    return array;
  };
  const nlohmann::json managedJson = toJsonArray(managedItems);
  const nlohmann::json effectiveJson = toJsonArray(effectiveItems);
  const bool savedShadowed = m_autostartBaseline.has_value() && effectivePresent
      && *m_autostartBaseline != effectiveJson;
  const bool staged = managedPresent
      && (!m_autostartBaseline.has_value() || managedJson != *m_autostartBaseline);

  std::string source = "Unset";
  if (savedShadowed) {
    source = managedPresent ? "Not active" : "Pending reset";
  } else if (managedPresent) {
    source = "Managed";
  } else if (m_autostartBaseline.has_value()) {
    source = "Pending reset";
  } else if (!m_autostartError.empty()) {
    source = "Unavailable";
  } else if (effectivePresent && !effectiveItems.empty()) {
    source = "Inherited";
  } else if (effectivePresent) {
    source = "Default";
  }
  if (!m_autostartError.empty()) {
    auto notice = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .padding = Style::spaceMd * scale,
        .fill = colorSpecFromRole(ColorRole::ErrorContainer, 0.55F),
        .radius = Style::scaledRadiusMd(scale),
        .border = colorSpecFromRole(ColorRole::Error, 0.55F),
        .borderWidth = Style::borderWidth,
    });
    notice->addChild(makeLabel(
        "Autostart configuration unavailable", Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnErrorContainer), FontWeight::Bold
    ));
    notice->addChild(makeLabel(
        m_autostartError, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnErrorContainer)
    ));
    page->addChild(std::move(notice));
  }

  Flex* card = addPageSection(*page, pillRow, "Startup commands", "startup-commands", expanded, scale, true);
  auto sourceRow = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  const std::string sourceTitle = source == "Managed" ? "Managed list"
      : source == "Not active"                       ? "Managed list · not active"
      : source == "Pending reset"                    ? "Inherited list · pending reset"
      : source == "Inherited"                        ? "Inherited list"
      : source == "Default"                          ? "Default list"
      : source == "Unavailable"                      ? "Autostart unavailable"
                                                     : "No autostart list";
  sourceRow->addChild(makeLabel(
      sourceTitle, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  if (source == "Managed") {
    sourceRow->addChild(makeBadge(
        "Managed", colorSpecFromRole(ColorRole::Primary, 0.16F), colorSpecFromRole(ColorRole::Primary), scale
    ));
  } else if (source == "Not active") {
    sourceRow->addChild(makeBadge(
        "Not active", colorSpecFromRole(ColorRole::ErrorContainer, 0.3F),
        colorSpecFromRole(ColorRole::Error), scale
    ));
  } else if (source == "Pending reset") {
    sourceRow->addChild(makeBadge(
        "Pending reset", colorSpecFromRole(ColorRole::Secondary, 0.16F),
        colorSpecFromRole(ColorRole::Secondary), scale
    ));
  } else {
    sourceRow->addChild(makeBadge(
        source, colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
        colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
    ));
  }
  if (staged) {
    sourceRow->addChild(makeBadge(
        "Staged", colorSpecFromRole(ColorRole::Secondary, 0.16F),
        colorSpecFromRole(ColorRole::Secondary), scale
    ));
  }
  sourceRow->addChild(ui::spacer());
  sourceRow->addChild(makeBadge(
      std::format("{} command{}", displayItems.size(), displayItems.size() == 1 ? "" : "s"),
      colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.65F),
      colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
  ));
  sourceRow->addChild(makeBadge(
      "Restart required", colorSpecFromRole(ColorRole::Secondary, 0.16F),
      colorSpecFromRole(ColorRole::Secondary), scale
  ));
  card->addChild(std::move(sourceRow));
  if (source == "Not active") {
    card->addChild(makeLabel(
        "Your base config also defines general.autostart, so this list is ignored. Edit the owning file or "
        "remove its autostart list.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Error)
    ));
  }
  card->addChild(makeLabel(
      "Commands run once when Umbriel starts. Editing creates a managed list that replaces the base list; "
      "Reset Page restores the base list. Restart Umbriel to apply changes.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  if (!m_store.loaded()) {
    card->addChild(makeLabel(
        "The managed settings file is not loaded; autostart editing is disabled.",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::Error)
    ));
  } else if (!managedPresent && !m_autostartError.empty()) {
    card->addChild(makeLabel(
        "The effective autostart list is unavailable. Refresh before creating a managed replacement.",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::Error)
    ));
  } else {
    const auto commitItems = [this](std::vector<std::string> items) {
      if (!m_store.loaded()) {
        return;
      }
      m_store.setStringArray("general.autostart", std::move(items));
      m_applyNotice.clear();
      m_applyNoticeError = false;
      requestRebuild();
    };

    if (displayItems.empty()) {
      auto empty = ui::column({
          .align = FlexAlign::Center,
          .justify = FlexJustify::Center,
          .gap = Style::spaceXs * scale,
          .padding = Style::spaceMd * scale,
          .fill = colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.18F),
          .radius = Style::scaledRadiusMd(scale),
          .border = colorSpecFromRole(ColorRole::OutlineVariant, 0.26F),
          .borderWidth = Style::borderWidth,
          .fillWidth = true,
      });
      empty->addChild(ui::glyph({
          .glyph = "terminal-2",
          .glyphSize = Style::fontSizeTitle * scale,
          .color = colorSpecFromRole(ColorRole::Primary),
      }));
      empty->addChild(makeLabel(
          "No startup commands", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface),
          FontWeight::Bold
      ));
      empty->addChild(makeLabel(
          "Add a command below. It will run once when Umbriel starts.",
          Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      card->addChild(std::move(empty));
    } else {
      auto list = ui::column({
          .align = FlexAlign::Stretch,
          .gap = Style::spaceSm * scale,
          .fillWidth = true,
      });
      Box* dropIndicator = nullptr;
      list->addChild(makeListDropIndicator(scale, &dropIndicator));
      auto itemNodes = std::make_shared<std::vector<Flex*>>();
      itemNodes->reserve(displayItems.size());

      for (std::size_t i = 0; i < displayItems.size(); ++i) {
        auto row = ui::row({
            .align = FlexAlign::Center,
            .gap = Style::spaceSm * scale,
            .paddingV = Style::spaceSm * scale,
            .paddingH = Style::spaceSm * scale,
            .fill = colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.24F),
            .radius = Style::scaledRadiusMd(scale),
            .border = colorSpecFromRole(ColorRole::OutlineVariant, 0.24F),
            .borderWidth = Style::borderWidth,
            .minHeight = 52.0F * scale,
            .fillWidth = true,
        });
        Flex* rowPtr = row.get();
        row->addChild(makeListDragHandle(
            *rowPtr, *list, *dropIndicator, itemNodes, i, scale, "Drag to reorder",
            [this, items = displayItems](std::size_t from, std::size_t to) {
              std::vector<std::string> next = items;
              if (!moveListItem(next, from, to) || !m_store.loaded()) {
                return;
              }
              m_store.setStringArray("general.autostart", next);
              m_applyNotice.clear();
              m_applyNoticeError = false;
              requestRebuild();
            }
        ));
        row->addChild(ui::glyph({
            .glyph = "terminal-2",
            .glyphSize = Style::fontSizeBody * scale,
            .color = colorSpecFromRole(ColorRole::Primary),
        }));
        auto command = makeLabel(
            displayItems[i], Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface)
        );
        command->setMaxLines(2);
        command->setEllipsize(TextEllipsize::End);
        command->setTooltip(displayItems[i]);
        command->setFlexGrow(1.0F);
        row->addChild(std::move(command));
        row->addChild(ui::button({
            .glyph = "trash",
            .glyphSize = Style::fontSizeBody * scale,
            .variant = ButtonVariant::Ghost,
            .tooltip = "Remove command",
            .minWidth = Style::controlHeightSm * scale,
            .minHeight = Style::controlHeightSm * scale,
            .padding = Style::spaceXs * scale,
            .styleRadius = Style::radiusMd,
            .styleRadiusScale = scale,
            .onClick = [this, items = displayItems, i]() {
              std::vector<std::string> next = items;
              if (i >= next.size() || !m_store.loaded()) {
                return;
              }
              next.erase(next.begin() + static_cast<std::ptrdiff_t>(i));
              m_store.setStringArray("general.autostart", next);
              m_applyNotice.clear();
              m_applyNoticeError = false;
              requestRebuild();
            },
        }));
        itemNodes->push_back(rowPtr);
        list->addChild(std::move(row));
      }
      card->addChild(std::move(list));
    }

    auto appendCommand = [this, commitItems, items = displayItems](std::string text) {
      const std::string command = StringUtils::trim(text);
      if (command.empty()) {
        return;
      }
      if (std::ranges::contains(items, command)) {
        m_applyNotice = "That command is already in the startup list.";
        m_applyNoticeError = true;
        requestRebuild();
        return;
      }
      std::vector<std::string> next = items;
      next.push_back(command);
      commitItems(std::move(next));
    };

    Input* addInput = nullptr;
    auto addRow = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    addRow->addChild(ui::input({
        .out = &addInput,
        .placeholder = "Command, for example kitty or noctalia",
        .fontSize = Style::fontSizeBody * scale,
        .controlHeight = Style::controlHeight * scale,
        .horizontalPadding = Style::spaceSm * scale,
        .clearButtonEnabled = true,
        .height = Style::controlHeight * scale,
        .flexGrow = 1.0F,
        .onSubmit = [appendCommand](const std::string& text) { appendCommand(text); },
    }));
    addRow->addChild(ui::button({
        .text = "Add command",
        .glyph = "plus",
        .fontSize = Style::fontSizeCaption * scale,
        .glyphSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Primary,
        .minHeight = Style::controlHeight * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceMd * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [appendCommand, addInput]() {
          if (addInput != nullptr) {
            appendCommand(addInput->value());
          }
        },
    }));
    card->addChild(std::move(addRow));
    card->addChild(makeLabel(
        "Use plain shell commands. An empty managed list suppresses the base autostart list.",
        Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }

  (void)renderer;
  return page;
}

