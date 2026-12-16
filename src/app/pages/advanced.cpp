#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildAdvancedPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "sparkles", "Advanced",
      "Browse the installed Umbriel schema. Safe scalar options are editable and staged through the managed "
      "file; keys owned by dedicated pages, file-managed lists, and unsupported types stay read-only with a "
      "reason. Sections load effective values only when expanded.",
      scale
  ));

  const std::string query = m_searchQuery;
  const bool searchActive = !query.empty();

  struct AdvancedSection {
    std::string name;
    std::vector<const schema::Option*> leaves;
    std::vector<const schema::Option*> placeholders;
    std::size_t placeholderCount = 0;
    std::string placeholderReason;
  };

  std::vector<AdvancedSection> sections;
  std::unordered_map<std::string, std::size_t> sectionIndex;
  for (const schema::Option& option : m_schema.options) {
    const std::string name = schemaSectionName(option.path);
    if (name.empty()) {
      continue;
    }
    const auto [position, inserted] = sectionIndex.try_emplace(name, sections.size());
    if (inserted) {
      sections.push_back({.name = name});
    }
    if (schema::isContainer(option.kind)) {
      continue;
    }
    AdvancedSection& section = sections[position->second];
    if (schema::isPlaceholderPath(option.path)) {
      section.placeholders.push_back(&option);
      ++section.placeholderCount;
      section.placeholderReason = schema_meta::readOnlyReason(option.path, option.kind).value_or("File-managed");
    } else {
      section.leaves.push_back(&option);
    }
  }
  const auto modified = [this](std::string_view path) {
    return m_store.contains(path) || m_advancedBaseline.contains(std::string(path));
  };

  struct SectionView {
    const AdvancedSection* section = nullptr;
    std::vector<const schema::Option*> candidates;
    std::vector<const schema::Option*> matchingPlaceholders;
    std::size_t managed = 0;
    bool allReadOnly = true;
    bool visible = false;
    bool expanded = false;
  };

  std::vector<SectionView> views;
  for (const AdvancedSection& section : sections) {
    SectionView view{.section = &section};
    for (const schema::Option* option : section.leaves) {
      if (m_store.contains(option->path)) {
        ++view.managed;
      }
      if (m_advancedModifiedOnly && !modified(option->path)) {
        continue;
      }
      if (searchActive) {
        if (!schema_meta::matchesAdvancedQuery(query, section.name, *option)) {
          continue;
        }
      } else if (!m_advancedModifiedOnly && !m_advancedShowAll
                 && !schema_meta::ownerPage(option->path).empty()) {
        continue;
      }
      view.candidates.push_back(option);
      if (!schema_meta::readOnlyReason(option->path, option->kind).has_value()) {
        view.allReadOnly = false;
      }
    }

    if (searchActive) {
      if (!m_advancedModifiedOnly) {
        for (const schema::Option* placeholder : section.placeholders) {
          if (schema_meta::matchesAdvancedQuery(query, section.name, *placeholder)) {
            view.matchingPlaceholders.push_back(placeholder);
          }
        }
      }
      view.visible = !view.candidates.empty() || !view.matchingPlaceholders.empty();
    } else if (!m_advancedModifiedOnly) {
      view.matchingPlaceholders = section.placeholders;
      if (view.candidates.empty()) {
        const bool ownedSection = !schema_meta::ownerPage(section.name).empty();
        view.visible = section.placeholderCount > 0 && (m_advancedShowAll || !ownedSection);
      } else {
        view.visible = true;
      }
    } else {
      view.visible = !view.candidates.empty();
    }

    if (!view.visible) {
      continue;
    }
    views.push_back(std::move(view));
  }

  auto advancedFilters = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  advancedFilters->addChild(makeLabel(
      "Show dedicated-page keys", Style::fontSizeCaption * scale,
      colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  advancedFilters->addChild(ui::toggle({
      .checked = m_advancedShowAll,
      .scale = scale,
      .onChange =
          [this](bool value) {
            m_advancedShowAll = value;
            requestRebuild();
          },
  }));
  advancedFilters->addChild(ui::spacer());
  advancedFilters->addChild(makeLabel(
      "Modified only", Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  advancedFilters->addChild(ui::toggle({
      .checked = m_advancedModifiedOnly,
      .scale = scale,
      .onChange =
          [this](bool value) {
            m_advancedModifiedOnly = value;
            requestRebuild();
          },
  }));
  page->addChild(std::move(advancedFilters));

  std::vector<TabDefinition> advancedTabs{
      {.id = "all", .label = "All"},
      {.id = "animation", .label = "Animation"},
      {.id = "effects", .label = "Effects & theme"},
      {.id = "rules", .label = "Rules"},
      {.id = "system", .label = "System"},
      {.id = "other", .label = "Other"},
  };
  std::vector<std::string> advancedPillIds;
  advancedPillIds.reserve(advancedTabs.size());
  for (const TabDefinition& tab : advancedTabs) {
    advancedPillIds.push_back(tab.id);
  }
  const std::size_t advancedPillIndex = selectedTabIndex(Page::Advanced, advancedPillIds);
  const std::string advancedTab = advancedPillIds[advancedPillIndex];
  const bool advancedTabFilter = !searchActive && advancedTab != "all";
  if (!searchActive) {
    header.addChild(buildPillRow(advancedTabs, advancedTab, scale, [this](std::string id) {
      selectTab(Page::Advanced, std::move(id));
    }));
  }

  if (!m_schemaError.empty()) {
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
        "Schema unavailable", Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnErrorContainer), FontWeight::Bold
    ));
    notice->addChild(makeLabel(
        m_schemaError, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnErrorContainer)
    ));
    page->addChild(std::move(notice));
  }

  const auto storeValueFor = [this](std::string_view path) -> std::optional<nlohmann::json> {
    if (const toml::node* node = m_store.get(path); node != nullptr) {
      nlohmann::json value = schema_values::tomlToJson(*node);
      if (!value.is_null()) {
        return value;
      }
    }
    return std::nullopt;
  };
  const auto baselineValueFor = [this](std::string_view path) -> std::optional<nlohmann::json> {
    const auto found = m_advancedBaseline.find(std::string(path));
    return found == m_advancedBaseline.end() ? std::nullopt : std::optional<nlohmann::json>(found->second);
  };
  const auto formatResolution = [](const schema_values::Resolution& resolution, bool effectiveOk,
                                   std::string_view unit) {
    if (!resolution.hasValue) {
      return effectiveOk ? std::string("Unset") : std::string("Unavailable");
    }
    const nlohmann::json& value = resolution.value;
    if (value.is_string()) {
      return value.get<std::string>();
    }
    if (value.is_boolean()) {
      return value.get<bool>() ? std::string("On") : std::string("Off");
    }
    if (value.is_array()) {
      std::string text;
      for (const nlohmann::json& item : value) {
        if (!text.empty()) {
          text += ", ";
        }
        text += item.is_string() ? item.get<std::string>() : item.dump();
      }
      return text.empty() ? std::string("Empty") : text;
    }
    std::string text = value.dump();
    if (!unit.empty()) {
      text += " ";
      text += unit;
    }
    return text;
  };


  const auto clearNotice = [this]() {
    m_applyNotice.clear();
    m_applyNoticeError = false;
  };
  const auto stageValue = [this, clearNotice](std::string_view path, const nlohmann::json& value) {
    if (!m_store.loaded()) {
      return;
    }
    if (value.is_boolean()) {
      m_store.setBool(path, value.get<bool>());
    } else if (value.is_number_integer()) {
      m_store.setInt(path, value.get<int>());
    } else if (value.is_number()) {
      m_store.setDouble(path, value.get<double>());
    } else if (value.is_string()) {
      m_store.setString(path, value.get<std::string>());
    }
    clearNotice();
    requestRebuild();
  };
  const std::unordered_map<std::string, nlohmann::json> emptyEffective;
  const auto addAdvancedRow = [&](Flex& body, const schema::Option& option,
                                  const std::unordered_map<std::string, nlohmann::json>& effective,
                                  bool effectiveOk) {
    const schema_meta::FieldMeta meta = schema_meta::fieldMeta(option.path);
    const schema_values::Resolution resolution = schema_values::resolveOrigin(
        option, storeValueFor(option.path), baselineValueFor(option.path), effective
    );
    const std::optional<std::string> reason = schema_meta::readOnlyReason(option.path, option.kind);
    const bool canReset = m_store.contains(option.path);
    OptionRowSpec spec{
        .option = option,
        .meta = meta,
        .resolution = resolution,
        .controlsEnabled = effectiveOk && m_store.loaded(),
        .managed = m_store.contains(option.path),
        .canReset = canReset,
        .advancedDetails = true,
        .defaultLabel = "Default",
        .extraHint = effectiveOk ? std::string{} : std::string("Effective values unavailable; editing is disabled."),
        .readOnlyValue = reason.has_value() ? formatResolution(resolution, effectiveOk, meta.unit) : std::string{},
        .readOnlyReason = reason,
        .stage = [stageValue, path = option.path](const nlohmann::json& value) { stageValue(path, value); },
        .clear =
            [this, clearNotice, path = option.path]() {
              (void)m_store.remove(path);
              clearNotice();
              requestRebuild();
            },
        .reset =
            [this, clearNotice, path = option.path]() {
              (void)m_store.remove(path);
              clearNotice();
              requestRebuild();
            },
        .scale = scale,
    };
    addOptionRow(body, std::move(spec));
  };

  std::vector<const SectionView*> tabViews;
  tabViews.reserve(views.size());
  for (const SectionView& view : views) {
    if (advancedTabFilter && schema_meta::advancedTabId(view.section->name) != advancedTab) {
      continue;
    }
    tabViews.push_back(&view);
  }

  if (!m_advancedExpandedSeeded && !searchActive && !m_advancedModifiedOnly) {
    m_advancedExpandedSeeded = true;
    if (!tabViews.empty()) {
      m_advancedExpanded.insert(tabViews.front()->section->name);
    }
  }

  for (const SectionView* viewPtr : tabViews) {
    const SectionView& view = *viewPtr;
    const AdvancedSection& section = *view.section;
    const bool expanded = m_advancedExpanded.contains(section.name) || searchActive || m_advancedModifiedOnly;

    auto card = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceSm * scale,
        .configure =
            [scale](Flex& flex) {
              flex.setCardStyle(scale, 0.4F);
              flex.setPadding(Style::spaceSm * scale, Style::spaceMd * scale);
            },
    });

    auto collapsible = std::make_unique<Collapsible>();
    collapsible->setScale(scale);
    collapsible->setHeaderPadding(Style::spaceXs, 0.0F);
    collapsible->setOnToggle(
        [this, name = section.name](bool expanded) {
          if (expanded) {
            m_advancedExpanded.insert(name);
          } else {
            m_advancedExpanded.erase(name);
          }
          requestRebuild();
        }
    );

    auto header = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceXs * scale,
        .fillWidth = true,
    });
    header->addChild(makeLabel(
        schema_meta::sectionTitle(section.name), Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    if (!section.leaves.empty()) {
      std::string leafCount = std::to_string(section.leaves.size());
      if (view.candidates.size() != section.leaves.size()) {
        leafCount = std::format("{} / {}", view.candidates.size(), leafCount);
      }
      header->addChild(makeBadge(
          leafCount + (section.leaves.size() == 1 ? " leaf" : " leaves"),
          colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
          colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
      ));
    }
    if (view.managed > 0) {
      header->addChild(makeBadge(
          std::format("{} managed", view.managed), colorSpecFromRole(ColorRole::Primary, 0.16F),
          colorSpecFromRole(ColorRole::Primary), scale
      ));
    }
    if (view.allReadOnly && (!view.candidates.empty() || section.leaves.empty())) {
      header->addChild(makeBadge(
          "Read-only", colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
          colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
      ));
    }
    header->addChild(ui::spacer());
    if (section.placeholderCount > 0) {
      header->addChild(makeLabel(
          std::format("{} file-managed", section.placeholderCount), Style::fontSizeMini * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    collapsible->setHeader(std::move(header));

    if (!expanded) {
      collapsible->setBody(ui::column({}));
    } else {
      auto body = ui::column({
          .align = FlexAlign::Stretch,
          .gap = Style::spaceSm * scale,
          .configure =
              [scale](Flex& flex) { flex.setPadding(Style::spaceSm * scale, 0.0F, 0.0F, 0.0F); },
      });

      bool effectiveOk = true;
      const std::unordered_map<std::string, nlohmann::json>* effective = &emptyEffective;
      std::string sectionError;
      const bool fileOnlySection = section.name == "include";
      if (!view.candidates.empty() && !fileOnlySection) {
        loadAdvancedSection(section.name);
        if (const auto found = m_advancedSnapshots.find(section.name);
            found != m_advancedSnapshots.end()) {
          effective = &found->second.values;
        } else if (const auto error = m_advancedErrors.find(section.name);
                   error != m_advancedErrors.end()) {
          sectionError = error->second;
          effectiveOk = false;
        } else {
          effectiveOk = false;
        }
      } else if (fileOnlySection) {
        effectiveOk = false;
      }

      if (fileOnlySection) {
        body->addChild(makeLabel(
            "File-managed; values are not exposed by Umbriel.", Style::fontSizeCaption * scale,
            colorSpecFromRole(ColorRole::OnSurfaceVariant)
        ));
      } else if (!sectionError.empty()) {
        body->addChild(makeLabel(
            sectionError, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Error)
        ));
      }
      for (const schema::Option* option : view.candidates) {
        addAdvancedRow(*body, *option, *effective, effectiveOk);
      }
      if (searchActive) {
        if (!view.matchingPlaceholders.empty()) {
          constexpr std::size_t kMaxPlaceholderRows = 8;
          auto summary = ui::column({
              .align = FlexAlign::Stretch,
              .gap = Style::spaceXs * scale,
              .paddingV = Style::spaceXs * scale,
              .fillWidth = true,
          });
          summary->addChild(makeLabel(
              std::format("{} matching file-managed {}", view.matchingPlaceholders.size(),
                          view.matchingPlaceholders.size() == 1 ? "path" : "paths"),
              Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
          ));
          const std::size_t shown = std::min(view.matchingPlaceholders.size(), kMaxPlaceholderRows);
          for (std::size_t i = 0; i < shown; ++i) {
            summary->addChild(makeLabel(
                view.matchingPlaceholders[i]->path, Style::fontSizeMini * scale,
                colorSpecFromRole(ColorRole::OnSurfaceVariant)
            ));
          }
          if (view.matchingPlaceholders.size() > shown) {
            summary->addChild(makeLabel(
                std::format("{} more…", view.matchingPlaceholders.size() - shown),
                Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
            ));
          }
          body->addChild(std::move(summary));
        }
      } else if (section.placeholderCount > 0) {
        auto summary = ui::row({
            .align = FlexAlign::Center,
            .wrap = true,
            .gap = Style::spaceSm * scale,
            .paddingV = Style::spaceXs * scale,
            .fillWidth = true,
        });
        summary->addChild(makeLabel(
            std::format("{} file-managed {}", section.placeholderCount,
                        section.placeholderCount == 1 ? "entry" : "entries"),
            Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
        ));
        summary->addChild(ui::spacer());
        std::string placeholderReason = section.placeholderReason;
        if (placeholderReason == "Unsupported type") {
          placeholderReason = "File-managed";
        }
        if (!placeholderReason.empty()) {
          summary->addChild(makeLabel(
              placeholderReason, Style::fontSizeCaption * scale,
              colorSpecFromRole(ColorRole::OnSurfaceVariant)
          ));
        }
        body->addChild(std::move(summary));
      }
      collapsible->setBody(std::move(body));
    }

    collapsible->setExpandedImmediate(expanded);
    card->addChild(std::move(collapsible));
    page->addChild(std::move(card));
  }

  if (tabViews.empty()) {
    Flex* empty = addSection(*page, "No schema settings", scale);
    std::string emptyMessage;
    if (advancedTabFilter) {
      std::string tabLabel = advancedTab;
      for (const TabDefinition& tab : advancedTabs) {
        if (tab.id == advancedTab) {
          tabLabel = tab.label;
          break;
        }
      }
      emptyMessage = m_advancedModifiedOnly
          ? "No modified keys in the \"" + tabLabel + "\" tab."
          : "No \"" + tabLabel + "\" sections are visible with the current filters.";
    } else if (m_advancedModifiedOnly) {
      emptyMessage = query.empty() ? "No modified keys."
                                   : "No modified keys match \"" + query + "\".";
    } else if (!query.empty()) {
      emptyMessage = "No schema options match \"" + query + "\".";
    } else {
      emptyMessage = "No schema options are available for Advanced.";
    }
    empty->addChild(makeLabel(
        emptyMessage, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }

  (void)renderer;
  return page;
}

