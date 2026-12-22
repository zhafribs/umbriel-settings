#include "app/window_internal.h"

#include <charconv>
#include <cmath>
#include <cctype>
#include <format>
#include <string>
#include <string_view>
#include <vector>

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildLayoutPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "layout", "Layout & Workspaces",
      "Layout modes, gaps, scrolling, master, tabs, struts, the overview, and per-workspace rules. "
      "Workspace counts live on Displays.",
      scale
  ));

  const bool controlsEnabled = m_schemaError.empty() && m_layoutError.empty() && m_outputError.empty()
      && m_store.loaded();
  const auto storeValueFor = [this](std::string_view path) -> std::optional<nlohmann::json> {
    if (const toml::node* node = m_store.get(path); node != nullptr) {
      nlohmann::json value = schema_values::tomlToJson(*node);
      if (!value.is_null()) {
        return value;
      }
    }
    return std::nullopt;
  };
  const auto resolveLayout = [&](const schema::Option& option) {
    const auto baseline = m_layoutBaseline.find(option.path);
    return schema_values::resolveOrigin(
        option, storeValueFor(option.path),
        baseline == m_layoutBaseline.end() ? std::nullopt
                                           : std::optional<nlohmann::json>(baseline->second),
        m_layoutSnapshot.values
    );
  };
  const auto resolveOutput = [&](const schema::Option& option) {
    const auto baseline = m_outputBaseline.find(option.path);
    return schema_values::resolveOrigin(
        option, storeValueFor(option.path),
        baseline == m_outputBaseline.end() ? std::nullopt
                                           : std::optional<nlohmann::json>(baseline->second),
        m_outputSnapshot.values
    );
  };

  std::vector<const schema::Option*> layoutLeaves;
  for (const std::string_view prefix : {"layout", "workspaces", "overview"}) {
    const std::vector<const schema::Option*> leaves = m_schema.leaves(prefix);
    layoutLeaves.insert(layoutLeaves.end(), leaves.begin(), leaves.end());
  }

  const std::string query = m_searchQuery;
  const bool searching = !query.empty();
  const bool simple = m_schemaError.empty() && !searching && !m_showOverriddenOnly && !m_showAdvanced;
  std::set<std::string> curated;
  for (const schema_meta::Section& section : schema_meta::layoutSections()) {
    for (const std::string& path : section.paths) {
      curated.insert(path);
    }
  }
  std::vector<const schema::Option*> additionalLeaves;
  for (const schema::Option* option : layoutLeaves) {
    if (!curated.contains(option->path)) {
      additionalLeaves.push_back(option);
    }
  }

  const auto& layoutSections = schema_meta::layoutSections();
  std::unordered_set<std::string>& expanded = expandedSections(
      Page::Layout, layoutSections.empty() ? std::string_view{} : layoutSections.front().id
  );
  Flex* pillRow = nullptr;
  if (!searching) {
    pillRow = addPillRow(header, scale);
  }

  if (!m_schemaError.empty() || !m_layoutError.empty() || !m_outputError.empty()) {
    std::string error = !m_schemaError.empty() ? m_schemaError : m_layoutError;
    if (error.empty()) {
      error = m_outputError;
    } else if (!m_outputError.empty()) {
      error += '\n';
      error += m_outputError;
    }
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
        !m_schemaError.empty() ? "Layout schema unavailable"
            : (!m_layoutError.empty() && !m_outputError.empty()) ? "Layout values unavailable"
                                                                  : "Part of Layout is unavailable",
        Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnErrorContainer), FontWeight::Bold
    ));
    notice->addChild(makeLabel(
        error, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnErrorContainer)
    ));
    page->addChild(std::move(notice));
  }

  if (m_showAdvanced && !searching && !m_showOverriddenOnly) {
    auto advancedBar = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    advancedBar->addChild(makeLabel(
        "Showing all advanced layout settings", Style::fontSizeCaption * scale,
        colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    advancedBar->addChild(ui::spacer());
    advancedBar->addChild(ui::button({
        .text = "Simple controls",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [this]() {
          m_showAdvanced = false;
          m_contentScrollState.offset = 0.0F;
          requestRebuild();
        },
    }));
    page->addChild(std::move(advancedBar));
  }

  if (!searching && !simple) {
  Flex* runtime = addPageSection(
      *page, pillRow, "Runtime workspaces", "runtime-workspaces", expanded, scale, true
  );
  if (!m_workspacesError.empty()) {
    runtime->addChild(makeLabel(
        m_workspacesError, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Error)
    ));
  } else if (m_workspaces.workspaces.empty()) {
    runtime->addChild(makeLabel(
        "No runtime workspaces were reported.", Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  } else {
    struct WorkspaceGroup {
      std::string output;
      std::vector<const workspaces::Workspace*> items;
    };
    std::vector<WorkspaceGroup> groups;
    for (const workspaces::Workspace& workspace : m_workspaces.workspaces) {
      auto group = std::ranges::find_if(groups, [&workspace](const WorkspaceGroup& candidate) {
        return candidate.output == workspace.output;
      });
      if (group == groups.end()) {
        groups.push_back({.output = workspace.output, .items = {}});
        group = groups.end() - 1;
      }
      group->items.push_back(&workspace);
    }

    for (const WorkspaceGroup& group : groups) {
      auto outputRow = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceSm * scale,
          .fillWidth = true,
      });
      outputRow->addChild(makeLabel(
          group.output.empty() ? "Unassigned" : group.output, Style::fontSizeBody * scale,
          colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      outputRow->addChild(makeBadge(
          std::format("{} workspace{}", group.items.size(), group.items.size() == 1 ? "" : "s"),
          colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
          colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
      ));
      runtime->addChild(std::move(outputRow));

      for (const workspaces::Workspace* workspace : group.items) {
        auto row = ui::row({
            .align = FlexAlign::Center,
            .wrap = true,
            .gap = Style::spaceXs * scale,
            .paddingV = Style::spaceXs * scale,
            .fillWidth = true,
        });
        std::string title = std::format("#{}", workspace->index);
        if (workspace->named && !workspace->name.empty()) {
          title += " · " + workspace->name;
        }
        auto titleLabel = makeLabel(
            title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface)
        );
        titleLabel->setMinWidth(92.0F * scale);
        row->addChild(std::move(titleLabel));
        if (workspace->active) {
          row->addChild(makeBadge(
              "Active", colorSpecFromRole(ColorRole::Primary, 0.16F),
              colorSpecFromRole(ColorRole::Primary), scale
          ));
        }
        if (workspace->focused) {
          row->addChild(makeBadge(
              "Focused", colorSpecFromRole(ColorRole::Secondary, 0.16F),
              colorSpecFromRole(ColorRole::Secondary), scale
          ));
        }
        if (workspace->layoutOverride) {
          row->addChild(makeBadge(
              "Override", colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.65F),
              colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
          ));
        }
        row->addChild(ui::spacer());
        row->addChild(makeLabel(
            workspace->layout.empty() ? "global layout" : workspace->layout,
            Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
        ));
        row->addChild(makeLabel(
            workspace->occupied
                ? std::format("{} window{}", workspace->windowCount, workspace->windowCount == 1 ? "" : "s")
                : std::string("empty"),
            Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
        ));
        runtime->addChild(std::move(row));
      }
      runtime->addChild(ui::separator({}));
    }
  }
  auto runtimeActions = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  runtimeActions->addChild(ui::spacer());
  runtimeActions->addChild(ui::button({
      .text = "Open Displays",
      .fontSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Outline,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() { selectPage(Page::Displays, true); },
  }));
  runtime->addChild(std::move(runtimeActions));
  runtime->addChild(makeLabel(
      "This runtime list is read-only. Workspace rules are edited in the section below.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  }

  const auto matches = [this, &query](const schema_meta::FieldMeta& meta, const schema::Option& option) {
    if (m_showOverriddenOnly) {
      const bool stored = m_store.contains(option.path)
          || (option.path.starts_with("output.") && m_outputsStore.contains(option.path));
      if (!stored) {
        return false;
      }
    }
    if (query.empty()) {
      return true;
    }
    return StringUtils::containsInsensitive(meta.label, query)
        || StringUtils::containsInsensitive(option.path, query)
        || StringUtils::containsInsensitive(meta.description, query);
  };
  const auto formatNumber = [](double value) {
    std::string text = std::format("{:.3F}", value);
    while (!text.empty() && text.back() == '0') {
      text.pop_back();
    }
    if (!text.empty() && text.back() == '.') {
      text.pop_back();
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
    } else if (value.is_array()) {
      if (std::ranges::all_of(value, [](const nlohmann::json& item) { return item.is_string(); })) {
        std::vector<std::string> items;
        for (const nlohmann::json& item : value) {
          items.push_back(item.get<std::string>());
        }
        m_store.setStringArray(path, items);
      } else if (std::ranges::all_of(value, [](const nlohmann::json& item) { return item.is_number(); })) {
        std::vector<double> items;
        for (const nlohmann::json& item : value) {
          items.push_back(item.get<double>());
        }
        m_store.setDoubleArray(path, items);
      }
    }
    clearNotice();
    requestRebuild();
  };

  const auto addRow = [&](Flex& body, const schema::Option& option, const schema_meta::FieldMeta& meta,
                          const schema_values::Resolution& resolution, std::string_view defaultLabel) {
    const bool canReset = resolution.origin == schema_values::Origin::Managed
        || resolution.origin == schema_values::Origin::PendingReset
        || resolution.origin == schema_values::Origin::NotActive;
    OptionRowSpec spec{
        .option = option,
        .meta = meta,
        .resolution = resolution,
        .controlsEnabled = controlsEnabled,
        .managed = m_store.contains(option.path),
        .canReset = canReset,
        .advancedDetails = m_showAdvanced,
        .defaultLabel = std::string(defaultLabel),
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

  std::size_t visibleRows = 0;

  if (!simple) {
    for (const schema_meta::Section& section : schema_meta::layoutSections()) {
      Flex* body = nullptr;
      for (const std::string& path : section.paths) {
        const schema::Option* option = m_schema.find(path);
        if (option == nullptr) {
          continue;
        }
        const schema_meta::FieldMeta meta = schema_meta::fieldMeta(path);
        if (!matches(meta, *option)) {
          continue;
        }
        if (body == nullptr) {
          body = addPageSection(*page, pillRow, section.title, section.id, expanded, scale, !searching);
        }
        addRow(*body, *option, meta, resolveLayout(*option), "Default");
        ++visibleRows;
      }
    }
  }

  const auto ruleOutputLabel = [](const nlohmann::json& rule) {
    const nlohmann::json* output = jsonField(rule, "output");
    if (output != nullptr && output->is_string()) {
      const std::string value = output->get<std::string>();
      if (!value.empty() && value != "*") {
        return value;
      }
    }
    return std::string("All outputs");
  };
  const auto ruleSelectorLabel = [&](const nlohmann::json& rule) {
    std::string selector;
    const nlohmann::json* index = jsonField(rule, "index");
    if (index != nullptr && index->is_number_integer()) {
      selector = "Workspace " + std::to_string(index->get<std::int64_t>());
    } else {
      const nlohmann::json* name = jsonField(rule, "name");
      if (name != nullptr && name->is_string() && !name->get<std::string>().empty()) {
        selector = "Workspace \"" + name->get<std::string>() + "\"";
      } else {
        selector = "Workspace";
      }
    }
    return selector + " · " + ruleOutputLabel(rule);
  };
  const auto ruleLayoutSummary = [&](const nlohmann::json& rule) {
    std::vector<std::string> parts;
    const nlohmann::json* layout = jsonField(rule, "layout");
    if (layout != nullptr && layout->is_object()) {
      if (const nlohmann::json* mode = jsonField(*layout, "mode");
          mode != nullptr && mode->is_string()) {
        parts.push_back("Mode: " + mode->get<std::string>());
      }
      if (const nlohmann::json* gap = jsonField(*layout, "gap");
          gap != nullptr && gap->is_number_integer()) {
        parts.push_back("Gap: " + std::to_string(gap->get<int>()) + " px");
      }
      const nlohmann::json* struts = jsonField(*layout, "struts");
      if (struts != nullptr && struts->is_object()) {
        std::string summary = "Struts:";
        const auto appendStrut = [&](std::string_view key, std::string_view label) {
          const nlohmann::json* value = jsonField(*struts, key);
          if (value != nullptr && value->is_number_integer()) {
            summary += " ";
            summary += label;
            summary += " " + std::to_string(value->get<int>());
          }
        };
        appendStrut("left", "L");
        appendStrut("right", "R");
        appendStrut("top", "T");
        appendStrut("bottom", "B");
        if (summary != "Struts:") {
          parts.push_back(summary);
        }
      }
    }
    if (parts.empty()) {
      return std::string("No layout overrides");
    }
    std::string summary;
    for (const std::string& part : parts) {
      if (!summary.empty()) {
        summary += "  ·  ";
      }
      summary += part;
    }
    return summary;
  };

  const auto populateWorkspaceRules = [&](Flex* rulesSection) {
  if (!m_workspaceRulesError.empty()) {
    rulesSection->addChild(makeLabel(
        m_workspaceRulesError, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Error)
    ));
  }
  rulesSection->addChild(makeLabel(
      "Managed rules are written as [[workspace]] entries. Inherited rules stay in the file that owns "
      "them and are read-only here; duplicate selectors are rejected.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  const auto ruleMatchesSearch = [&](const nlohmann::json& rule) {
    if (query.empty()) {
      return true;
    }
    return StringUtils::containsInsensitive(ruleSelectorLabel(rule), query)
        || StringUtils::containsInsensitive(ruleLayoutSummary(rule), query);
  };

  std::size_t visibleRuleCards = 0;
  const auto addRuleCard = [&](const nlohmann::json& rule, bool managed) {
    if (!ruleMatchesSearch(rule)) {
      return;
    }
    const std::string key = workspace_rules::selectorKey(rule);
    auto card = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .paddingV = Style::spaceSm * scale,
        .fillWidth = true,
    });
    auto titleRow = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceXs * scale,
        .fillWidth = true,
    });
    titleRow->addChild(makeLabel(
        ruleSelectorLabel(rule), Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface),
        FontWeight::Bold
    ));
    titleRow->addChild(makeBadge(
        managed ? "Managed" : "Inherited",
        managed ? colorSpecFromRole(ColorRole::Primary, 0.16F)
                : colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.65F),
        managed ? colorSpecFromRole(ColorRole::Primary) : colorSpecFromRole(ColorRole::OnSurfaceVariant),
        scale
    ));
    titleRow->addChild(ui::spacer());
    if (managed && !key.empty()) {
      titleRow->addChild(ui::button({
          .text = "Edit",
          .fontSize = Style::fontSizeMini * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick =
              [this, rule, key]() {
                m_workspaceRuleDraft = rule;
                m_workspaceRuleEditKey = key;
                m_workspaceRuleError.clear();
                m_workspaceRuleExpanded = false;
                requestRebuild();
              },
      }));
      titleRow->addChild(ui::button({
          .text = "Delete",
          .fontSize = Style::fontSizeMini * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick =
              [this, key]() {
                std::vector<nlohmann::json> updated;
                for (const nlohmann::json& existing : m_workspaceRules.managed) {
                  if (workspace_rules::selectorKey(existing) != key) {
                    updated.push_back(existing);
                  }
                }
                workspace_rules::setManagedRules(m_store, updated);
                m_workspaceRules.managed = std::move(updated);
                if (m_workspaceRuleEditKey == key) {
                  m_workspaceRuleDraft.reset();
                  m_workspaceRuleEditKey.clear();
                }
                m_workspaceRuleError.clear();
                m_applyNotice.clear();
                m_applyNoticeError = false;
                requestRebuild();
              },
      }));
    }
    card->addChild(std::move(titleRow));
    card->addChild(makeLabel(
        ruleLayoutSummary(rule), Style::fontSizeCaption * scale,
        colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    if (!managed) {
      card->addChild(makeLabel(
          "Edit this rule in the file that owns it.", Style::fontSizeMini * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
    rulesSection->addChild(std::move(card));
    rulesSection->addChild(ui::separator({}));
    ++visibleRuleCards;
    ++visibleRows;
  };

  for (const nlohmann::json& rule : m_workspaceRules.effective) {
    if (!workspace_rules::isManaged(m_workspaceRules, rule)
        && !workspace_rules::isSavedManaged(m_workspaceRules, rule)) {
      addRuleCard(rule, false);
    }
  }
  for (const nlohmann::json& rule : m_workspaceRules.managed) {
    addRuleCard(rule, true);
  }
  if (visibleRuleCards == 0) {
    rulesSection->addChild(makeLabel(
        query.empty() ? "No workspace rules are defined."
                      : "No workspace rules match \"" + query + "\".",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }

  auto ruleActions = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  ruleActions->addChild(ui::button({
      .text = "Add Rule",
      .fontSize = Style::fontSizeCaption * scale,
      .enabled = !m_schema.options.empty() && m_store.loaded(),
      .variant = ButtonVariant::Primary,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick =
          [this]() {
            nlohmann::json draft = nlohmann::json::object();
            draft["index"] = 1;
            m_workspaceRuleDraft = std::move(draft);
            m_workspaceRuleEditKey.clear();
            m_workspaceRuleError.clear();
            m_workspaceRuleExpanded = false;
            requestRebuild();
          },
  }));
  ruleActions->addChild(ui::spacer());
  if (m_workspaceRuleDraft.has_value()) {
    ruleActions->addChild(makeLabel(
        m_workspaceRuleEditKey.empty() ? "Adding a rule" : "Editing a rule",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }
  rulesSection->addChild(std::move(ruleActions));

  if (m_workspaceRuleDraft.has_value()) {
    nlohmann::json& draft = *m_workspaceRuleDraft;
    const nlohmann::json* draftIndex = jsonField(draft, "index");
    const bool indexMode = draftIndex != nullptr && draftIndex->is_number_integer();
    auto form = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceSm * scale,
        .padding = Style::spaceSm * scale,
        .fill = colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.35F),
        .radius = Style::scaledRadiusMd(scale),
        .border = colorSpecFromRole(ColorRole::OutlineVariant, 0.55F),
        .borderWidth = Style::borderWidth,
    });
    form->addChild(makeLabel(
        m_workspaceRuleEditKey.empty() ? "New workspace rule" : "Edit workspace rule",
        Style::fontSizeTitle * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    form->addChild(makeLabel(
        "Choose the workspace by index or name, and optionally limit the rule to one output. "
        "Fields left unset inherit the global layout.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));

    std::vector<ui::SegmentedOption> selectorModes;
    selectorModes.push_back({.label = "Index"});
    selectorModes.push_back({.label = "Name"});
    form->addChild(ui::segmented({
        .options = std::move(selectorModes),
        .selectedIndex = indexMode ? 0U : 1U,
        .fontSize = Style::fontSizeCaption * scale,
        .scale = scale,
        .compact = true,
        .width = 220.0F * scale,
        .onChange =
            [this](std::size_t index) {
              if (!m_workspaceRuleDraft.has_value()) {
                return;
              }
              nlohmann::json& current = *m_workspaceRuleDraft;
              if (index == 0) {
                int value = 1;
                if (const nlohmann::json* old = jsonField(current, "index");
                    old != nullptr && old->is_number_integer()) {
                  value = old->get<int>();
                }
                current.erase("name");
                current["index"] = value;
              } else {
                std::string name;
                if (const nlohmann::json* old = jsonField(current, "name");
                    old != nullptr && old->is_string()) {
                  name = old->get<std::string>();
                }
                current.erase("index");
                current["name"] = std::move(name);
              }
              m_workspaceRuleError.clear();
              requestRebuild();
            },
    }));

    auto selectorRow = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    Input* ruleNameInput = nullptr;
    Input* ruleOutputInput = nullptr;
    if (indexMode) {
      selectorRow->addChild(ui::stepper({
          .minValue = 1,
          .maxValue = 64,
          .step = 1,
          .value = static_cast<int>(std::clamp<std::int64_t>(
              jsonField(draft, "index")->get<std::int64_t>(), 1, 64
          )),
          .scale = scale,
          .width = 170.0F * scale,
          .onValueCommitted =
              [this](int value) {
                if (!m_workspaceRuleDraft.has_value()) {
                  return;
                }
                m_workspaceRuleDraft->erase("name");
                (*m_workspaceRuleDraft)["index"] = value;
                m_workspaceRuleError.clear();
                requestRebuild();
              },
      }));
    } else {
      std::string name;
      if (const nlohmann::json* current = jsonField(draft, "name");
          current != nullptr && current->is_string()) {
        name = current->get<std::string>();
      }
      selectorRow->addChild(ui::input({
          .out = &ruleNameInput,
          .value = name,
          .placeholder = std::string("Workspace name"),
          .fontSize = Style::fontSizeBody * scale,
          .controlHeight = Style::controlHeight * scale,
          .horizontalPadding = Style::spaceSm * scale,
          .clearButtonEnabled = true,
          .height = Style::controlHeight * scale,
          .flexGrow = 1.0F,
          .onSubmit =
              [this](const std::string& value) {
                if (!m_workspaceRuleDraft.has_value()) {
                  return;
                }
                const std::string trimmed = StringUtils::trim(value);
                m_workspaceRuleDraft->erase("index");
                if (trimmed.empty()) {
                  m_workspaceRuleDraft->erase("name");
                } else {
                  (*m_workspaceRuleDraft)["name"] = trimmed;
                }
                m_workspaceRuleError.clear();
                requestRebuild();
              },
          .submitOnFocusLoss = false,
      }));
    }
    std::string output;
    if (const nlohmann::json* current = jsonField(draft, "output");
        current != nullptr && current->is_string()) {
      output = current->get<std::string>();
    }
    selectorRow->addChild(ui::input({
        .out = &ruleOutputInput,
        .value = output,
        .placeholder = std::string("All outputs"),
        .fontSize = Style::fontSizeBody * scale,
        .controlHeight = Style::controlHeight * scale,
        .horizontalPadding = Style::spaceSm * scale,
        .clearButtonEnabled = true,
        .width = 180.0F * scale,
        .height = Style::controlHeight * scale,
        .onSubmit =
            [this](const std::string& value) {
              if (!m_workspaceRuleDraft.has_value()) {
                return;
              }
              const std::string trimmed = StringUtils::trim(value);
              if (trimmed.empty()) {
                m_workspaceRuleDraft->erase("output");
              } else {
                (*m_workspaceRuleDraft)["output"] = trimmed;
              }
              m_workspaceRuleError.clear();
              requestRebuild();
            },
        .submitOnFocusLoss = false,
    }));
    form->addChild(std::move(selectorRow));

    struct RuleFieldSpec {
      std::string_view path;
      std::string_view key;
    };
    static constexpr std::array<RuleFieldSpec, 11> kRuleFields{{
        {.path = "workspace[].layout.mode", .key = "layout.mode"},
        {.path = "workspace[].layout.gap", .key = "layout.gap"},
        {.path = "workspace[].layout.struts.left", .key = "layout.struts.left"},
        {.path = "workspace[].layout.struts.right", .key = "layout.struts.right"},
        {.path = "workspace[].layout.struts.top", .key = "layout.struts.top"},
        {.path = "workspace[].layout.struts.bottom", .key = "layout.struts.bottom"},
        {.path = "workspace[].layout.scrolling.default_extent_fraction",
         .key = "layout.scrolling.default_extent_fraction"},
        {.path = "workspace[].layout.master.position", .key = "layout.master.position"},
        {.path = "workspace[].layout.master.default_width_fraction",
         .key = "layout.master.default_width_fraction"},
        {.path = "workspace[].layout.dwindle.preserve_split", .key = "layout.dwindle.preserve_split"},
        {.path = "workspace[].layout.new_exits_fullscreen", .key = "layout.new_exits_fullscreen"},
    }};

    for (std::size_t fieldIndex = 0; fieldIndex < kRuleFields.size(); ++fieldIndex) {
      if (fieldIndex >= 2 && !m_showAdvanced && !m_workspaceRuleExpanded) {
        continue;
      }
      const RuleFieldSpec& spec = kRuleFields[fieldIndex];
      const schema::Option* base = m_schema.find(spec.path);
      if (base == nullptr) {
        continue;
      }
      schema::Option option = *base;
      const schema_meta::FieldMeta meta = schema_meta::fieldMeta(spec.path);
      const nlohmann::json* value = jsonField(draft, spec.key);
      auto field = ui::column({
          .align = FlexAlign::Stretch,
          .gap = Style::spaceXs * scale,
          .paddingV = Style::spaceSm * scale,
          .fillWidth = true,
      });
      auto fieldTitle = ui::row({
          .align = FlexAlign::Center,
          .wrap = true,
          .gap = Style::spaceXs * scale,
          .fillWidth = true,
      });
      fieldTitle->addChild(makeLabel(
          meta.label.empty() ? std::string(spec.path) : meta.label, Style::fontSizeBody * scale,
          colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      fieldTitle->addChild(makeBadge(
          value != nullptr ? "Set" : "Inherit",
          value != nullptr ? colorSpecFromRole(ColorRole::Primary, 0.16F)
                           : colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
          value != nullptr ? colorSpecFromRole(ColorRole::Primary)
                           : colorSpecFromRole(ColorRole::OnSurfaceVariant),
          scale
      ));
      field->addChild(std::move(fieldTitle));

      std::string caption = std::string(spec.path) + "  ·  " + std::string(schema::kindName(option.kind));
      if (option.min.has_value() && option.max.has_value()) {
        caption += "  ·  range " + formatNumber(*option.min) + ".." + formatNumber(*option.max);
      }
      if (!meta.unit.empty()) {
        caption += "  ·  " + meta.unit;
      }
      if (m_showAdvanced) {
        field->addChild(makeLabel(
            caption, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
        ));
      }
      if (!meta.description.empty()) {
        field->addChild(makeLabel(
            meta.description, Style::fontSizeCaption * scale,
            colorSpecFromRole(ColorRole::OnSurfaceVariant)
        ));
      }

      schema_form::Context context{
          .option = option,
          .value = value,
          .hasValue = value != nullptr,
          .managed = true,
          .enabled = true,
          .scale = scale,
          .unit = meta.unit,
          .defaultLabel = "Inherit",
          .stage =
              [this, key = std::string(spec.key)](const nlohmann::json& next) {
                if (!m_workspaceRuleDraft.has_value()) {
                  return;
                }
                jsonSetField(*m_workspaceRuleDraft, key, next);
                m_workspaceRuleError.clear();
                requestRebuild();
              },
          .clear =
              [this, key = std::string(spec.key)]() {
                if (!m_workspaceRuleDraft.has_value()) {
                  return;
                }
                jsonEraseField(*m_workspaceRuleDraft, key);
                m_workspaceRuleError.clear();
                requestRebuild();
              },
      };
      auto control = schema_form::buildControl(context);
      control->setFlexGrow(1.0F);
      auto controlRow = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceSm * scale,
          .fillWidth = true,
      });
      controlRow->addChild(std::move(control));
      if (value != nullptr
          && (option.kind == schema::Kind::EnumOrArray || option.kind == schema::Kind::FloatArray)) {
        controlRow->addChild(ui::button({
            .text = "Clear",
            .fontSize = Style::fontSizeMini * scale,
            .variant = ButtonVariant::Ghost,
            .minHeight = Style::controlHeightSm * scale,
            .paddingV = Style::spaceXs * scale,
            .paddingH = Style::spaceSm * scale,
            .radius = Style::scaledRadiusMd(scale),
            .onClick =
                [this, key = std::string(spec.key)]() {
                  if (!m_workspaceRuleDraft.has_value()) {
                    return;
                  }
                  jsonEraseField(*m_workspaceRuleDraft, key);
                  m_workspaceRuleError.clear();
                  requestRebuild();
                },
        }));
      }
      field->addChild(std::move(controlRow));
      form->addChild(std::move(field));
    }

    if (!m_showAdvanced) {
      auto moreRow = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceSm * scale,
          .fillWidth = true,
      });
      moreRow->addChild(ui::button({
          .text = m_workspaceRuleExpanded ? "Fewer options" : "More options",
          .glyph = m_workspaceRuleExpanded ? "chevron-up" : "chevron-down",
          .fontSize = Style::fontSizeCaption * scale,
          .glyphSize = Style::fontSizeCaption * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick =
              [this]() {
                m_workspaceRuleExpanded = !m_workspaceRuleExpanded;
                requestRebuild();
              },
      }));
      moreRow->addChild(makeLabel(
          m_workspaceRuleExpanded ? "Hiding extra rule fields" : "Struts, master width, dwindle and fullscreen exit",
          Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      form->addChild(std::move(moreRow));
    }

    if (!m_workspaceRuleError.empty()) {
      form->addChild(makeLabel(
          m_workspaceRuleError, Style::fontSizeCaption * scale,
          colorSpecFromRole(ColorRole::Error)
      ));
    }

    auto formActions = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    formActions->addChild(ui::spacer());
    formActions->addChild(ui::button({
        .text = "Cancel",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Ghost,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this]() {
              m_workspaceRuleDraft.reset();
              m_workspaceRuleEditKey.clear();
              m_workspaceRuleError.clear();
              m_workspaceRuleExpanded = false;
              requestRebuild();
            },
    }));
    formActions->addChild(ui::button({
        .text = "Save Rule",
        .fontSize = Style::fontSizeCaption * scale,
        .enabled = m_store.loaded(),
        .variant = ButtonVariant::Primary,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceMd * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this, ruleNameInput, ruleOutputInput]() {
              if (!m_workspaceRuleDraft.has_value()) {
                return;
              }
              if (ruleNameInput != nullptr) {
                const std::string trimmed = StringUtils::trim(ruleNameInput->value());
                m_workspaceRuleDraft->erase("index");
                if (trimmed.empty()) {
                  m_workspaceRuleDraft->erase("name");
                } else {
                  (*m_workspaceRuleDraft)["name"] = trimmed;
                }
              }
              if (ruleOutputInput != nullptr) {
                const std::string trimmed = StringUtils::trim(ruleOutputInput->value());
                if (trimmed.empty()) {
                  m_workspaceRuleDraft->erase("output");
                } else {
                  (*m_workspaceRuleDraft)["output"] = trimmed;
                }
              }
              const std::vector<std::string> existingKeys =
                  workspace_rules::validationSelectorKeys(m_workspaceRules);
              if (const std::optional<std::string> error = workspace_rules::validateSelector(
                      *m_workspaceRuleDraft, existingKeys, m_workspaceRuleEditKey
                  );
                  error.has_value()) {
                m_workspaceRuleError = *error;
                requestRebuild();
                return;
              }

              std::vector<nlohmann::json> updated = m_workspaceRules.managed;
              bool replaced = false;
              if (!m_workspaceRuleEditKey.empty()) {
                for (nlohmann::json& rule : updated) {
                  if (workspace_rules::selectorKey(rule) == m_workspaceRuleEditKey) {
                    rule = *m_workspaceRuleDraft;
                    replaced = true;
                    break;
                  }
                }
              }
              if (!replaced) {
                updated.push_back(*m_workspaceRuleDraft);
              }
              workspace_rules::setManagedRules(m_store, updated);
              m_workspaceRules.managed = std::move(updated);
              m_workspaceRuleDraft.reset();
              m_workspaceRuleEditKey.clear();
              m_workspaceRuleError.clear();
              m_workspaceRuleExpanded = false;
              m_applyNotice.clear();
              m_applyNoticeError = false;
              requestRebuild();
            },
    }));
    form->addChild(std::move(formActions));

    rulesSection->addChild(std::move(form));
    rulesSection->addChild(ui::separator({}));
  }
  };

  struct OutputRowSpec {
    std::string_view placeholder;
    std::string_view key;
  };
  static constexpr std::array<OutputRowSpec, 4> kOutputRows{{
      {.placeholder = "output.<name>.layout.mode", .key = "layout.mode"},
      {.placeholder = "output.<name>.layout.scrolling.default_extent_fraction",
       .key = "layout.scrolling.default_extent_fraction"},
      {.placeholder = "output.<name>.workspace_axis", .key = "workspace_axis"},
      {.placeholder = "output.<name>.cyclic_workspaces", .key = "cyclic_workspaces"},
  }};
  const auto addOutputLayoutRows = [&](Flex& body, const umbriel::Output& output) -> std::size_t {
    std::size_t added = 0;
    for (const OutputRowSpec& spec : kOutputRows) {
      schema::Option option;
      if (const schema::Option* base = m_schema.find(spec.placeholder); base != nullptr) {
        option = *base;
      }
      option.path = "output." + output.name + "." + std::string(spec.key);
      const schema_meta::FieldMeta meta = schema_meta::fieldMeta(spec.placeholder);
      if (!matches(meta, option)) {
        continue;
      }
      addRow(body, option, meta, resolveOutput(option), "Inherit");
      ++added;
    }
    return added;
  };

  if (simple) {
    const auto effectiveValue = [&](std::string_view path) -> std::optional<nlohmann::json> {
      const schema::Option* option = m_schema.find(path);
      if (option == nullptr) {
        return std::nullopt;
      }
      const schema_values::Resolution resolution = resolveLayout(*option);
      return resolution.hasValue ? std::optional<nlohmann::json>(resolution.value) : std::nullopt;
    };
    const auto buildControl = [&](const schema::Option& option, std::string_view defaultLabel = "Default") {
      const schema_values::Resolution resolution = resolveLayout(option);
      const schema_meta::FieldMeta meta = schema_meta::fieldMeta(option.path);
      schema_form::Context context{
          .option = option,
          .value = resolution.hasValue ? &resolution.value : nullptr,
          .hasValue = resolution.hasValue,
          .managed = m_store.contains(option.path),
          .enabled = controlsEnabled,
          .scale = scale,
          .unit = meta.unit,
          .defaultLabel = std::string(defaultLabel),
          .stage = [stageValue, path = option.path](const nlohmann::json& value) { stageValue(path, value); },
          .clear =
              [this, clearNotice, path = option.path]() {
                (void)m_store.remove(path);
                clearNotice();
                requestRebuild();
              },
      };
      return schema_form::buildControl(context);
    };
    const auto optionControl = [&](std::string_view path, std::string_view defaultLabel = "Default") {
      const schema::Option* option = m_schema.find(path);
      return option == nullptr ? std::unique_ptr<Node>{} : buildControl(*option, defaultLabel);
    };
    const auto addSimpleRow = [&](Flex& parent, std::string_view title, std::string_view description,
                                  auto&&... controls) {
      auto actions = ui::row({
          .align = FlexAlign::Center,
          .wrap = true,
          .gap = Style::spaceSm * scale,
      });
      const auto addControl = [&](auto&& control) {
        if (control != nullptr) {
          actions->addChild(std::move(control));
        }
      };
      (addControl(std::move(controls)), ...);
      if (actions->children().empty()) {
        return;
      }
      auto copy = ui::column({
          .align = FlexAlign::Stretch,
          .gap = 2.0F * scale,
          .minWidth = 220.0F * scale,
          .flexGrow = 1.0F,
      });
      copy->addChild(makeLabel(
          title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      copy->addChild(ui::label({
          .text = std::string(description),
          .fontSize = Style::fontSizeCaption * scale,
          .color = colorSpecFromRole(ColorRole::OnSurfaceVariant),
          .maxLines = 3,
      }));
      auto row = ui::row({
          .align = FlexAlign::Center,
          .justify = FlexJustify::SpaceBetween,
          .wrap = true,
          .gap = Style::spaceSm * scale,
          .paddingV = Style::spaceXs * scale,
          .fillWidth = true,
      });
      row->addChild(std::move(copy));
      row->addChild(std::move(actions));
      parent.addChild(std::move(row));
    };
    const auto addOptionSimpleRow = [&](Flex& parent, std::string_view path, std::string_view title,
                                        std::string_view description, std::string_view defaultLabel = "Default") {
      if (const schema::Option* option = m_schema.find(path)) {
        addSimpleRow(parent, title, description, buildControl(*option, defaultLabel));
      }
    };

    const auto layoutModeHint = [](std::string_view mode) -> std::string_view {
      if (mode == "dwindle") {
        return "Each new window splits the focused area in half.";
      }
      if (mode == "master") {
        return "One main area with the remaining windows stacked beside it.";
      }
      if (mode == "stacking") {
        return "Windows overlap freely like a regular desktop.";
      }
      return "Columns in a horizontal strip; windows stack vertically inside each column.";
    };
    std::string currentMode = "scrolling";
    if (const schema::Option* modeOption = m_schema.find("layout.mode");
        modeOption != nullptr && modeOption->hasDefault && modeOption->defaultValue.is_string()) {
      currentMode = modeOption->defaultValue.get<std::string>();
    }
    if (const std::optional<nlohmann::json> value = effectiveValue("layout.mode");
        value.has_value() && value->is_string()) {
      currentMode = value->get<std::string>();
    }

    const auto formatExtentPresets = [](const std::vector<double>& fractions) {
      const auto trimNumber = [](std::string text) {
        while (!text.empty() && text.back() == '0') {
          text.pop_back();
        }
        if (!text.empty() && text.back() == '.') {
          text.pop_back();
        }
        return text;
      };
      std::string text;
      for (const double fraction : fractions) {
        if (!text.empty()) {
          text += ", ";
        }
        double percent = fraction * 100.0;
        const double rounded = std::round(percent);
        if (std::abs(percent - rounded) < 0.5) {
          percent = rounded;
        }
        text += trimNumber(std::format("{:.2F}", percent)) + "%";
      }
      return text;
    };
    std::vector<double> extentFractions;
    if (const std::optional<nlohmann::json> value = effectiveValue("layout.extent_presets");
        value.has_value() && value->is_array()) {
      for (const nlohmann::json& item : *value) {
        if (item.is_number()) {
          extentFractions.push_back(item.get<double>());
        }
      }
    }
    if (extentFractions.empty()) {
      if (const schema::Option* option = m_schema.find("layout.extent_presets");
          option != nullptr && option->hasDefault && option->defaultValue.is_array()) {
        for (const nlohmann::json& item : option->defaultValue) {
          if (item.is_number()) {
            extentFractions.push_back(item.get<double>());
          }
        }
      }
    }
    const auto parseExtentPresets = [](std::string_view text, std::vector<double>& fractions) {
      fractions.clear();
      std::size_t index = 0;
      while (index < text.size()) {
        while (index < text.size()
               && (std::isspace(static_cast<unsigned char>(text[index])) || text[index] == ','
                   || text[index] == ';')) {
          ++index;
        }
        if (index >= text.size()) {
          break;
        }
        const std::size_t start = index;
        while (index < text.size() && !std::isspace(static_cast<unsigned char>(text[index]))
               && text[index] != ',' && text[index] != ';') {
          ++index;
        }
        std::string token(text.substr(start, index - start));
        if (token.ends_with('%')) {
          token.pop_back();
        }
        double percent = 0.0;
        const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), percent);
        if (error != std::errc{} || end != token.data() + token.size() || !std::isfinite(percent)) {
          return false;
        }
        const double fraction = percent / 100.0;
        if (fraction < 0.1 - 1e-9 || fraction > 4.0 + 1e-9) {
          return false;
        }
        fractions.push_back(fraction);
      }
      return !fractions.empty();
    };

    Node* layoutCardNode = nullptr;
    Flex* layoutCard = addSection(*page, "Layout", scale, &layoutCardNode);
    addJumpPill(pillRow, "Layout", layoutCardNode, scale);
    if (const schema::Option* modeOption = m_schema.find("layout.mode")) {
      addSimpleRow(*layoutCard, "Layout mode", layoutModeHint(currentMode), buildControl(*modeOption));
    }
    addOptionSimpleRow(*layoutCard, "layout.gap", "Gap", "Space between tiled windows.");
    addOptionSimpleRow(
        *layoutCard, "layout.client_maximize", "Client maximize",
        "How windows that request maximize are arranged."
    );
    auto extentInput = ui::input({
        .value = formatExtentPresets(extentFractions),
        .placeholder = std::string("33%, 50%, 67%"),
        .fontSize = Style::fontSizeBody * scale,
        .controlHeight = Style::controlHeight * scale,
        .horizontalPadding = Style::spaceSm * scale,
        .clearButtonEnabled = false,
        .invalid = false,
        .enabled = controlsEnabled,
        .width = 220.0F * scale,
        .height = Style::controlHeight * scale,
        .onSubmit =
            [this, parseExtentPresets, stageValue](const std::string& text) {
              std::vector<double> parsed;
              if (!parseExtentPresets(text, parsed)) {
                m_applyNotice = "Extent presets must be percentages between 10% and 400%, e.g. 33%, 50%, 67%.";
                m_applyNoticeError = true;
                requestRebuild();
                return;
              }
              nlohmann::json array = nlohmann::json::array();
              for (const double fraction : parsed) {
                array.push_back(fraction);
              }
              stageValue("layout.extent_presets", array);
            },
        .submitOnFocusLoss = true,
    });
    addSimpleRow(
        *layoutCard, "Extent presets", "Column width presets offered while resizing, in percent.",
        std::move(extentInput)
    );
    addOptionSimpleRow(
        *layoutCard, "layout.new_exits_fullscreen", "New windows exit fullscreen",
        "Where newly opened windows exit fullscreen."
    );

    const std::string modeSectionId =
        currentMode == "dwindle" || currentMode == "master" || currentMode == "stacking" ? currentMode : "scrolling";
    const schema_meta::Section* modeSection = nullptr;
    for (const schema_meta::Section& section : layoutSections) {
      if (section.id == modeSectionId) {
        modeSection = &section;
        break;
      }
    }
    if (modeSection != nullptr) {
      Node* modeNode = nullptr;
      Flex* modeCard = addSection(*page, modeSection->title, scale, &modeNode);
      addJumpPill(pillRow, modeSection->title, modeNode, scale);
      modeCard->addChild(makeLabel(
          "Only the active layout mode is shown here. Change Layout mode above to edit another mode.",
          Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      for (const std::string& path : modeSection->paths) {
        const schema::Option* option = m_schema.find(path);
        if (option == nullptr) {
          continue;
        }
        const schema_meta::FieldMeta meta = schema_meta::fieldMeta(path);
        addRow(*modeCard, *option, meta, resolveLayout(*option), "Default");
        ++visibleRows;
      }
    }

    Node* workspacesNode = nullptr;
    Flex* workspacesCard = addSection(*page, "Workspaces", scale, &workspacesNode);
    addJumpPill(pillRow, "Workspaces", workspacesNode, scale);
    workspacesCard->addChild(makeLabel(
        "Current workspaces", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    workspacesCard->addChild(makeLabel(
        "Read-only runtime state from Umbriel.", Style::fontSizeCaption * scale,
        colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    if (!m_workspacesError.empty()) {
      workspacesCard->addChild(makeLabel(
          m_workspacesError, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Error)
      ));
    } else if (m_workspaces.workspaces.empty()) {
      workspacesCard->addChild(makeLabel(
          "No runtime workspaces were reported.", Style::fontSizeBody * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    } else {
      struct WorkspaceGroup {
        std::string output;
        std::vector<const workspaces::Workspace*> items;
      };
      std::vector<WorkspaceGroup> groups;
      for (const workspaces::Workspace& workspace : m_workspaces.workspaces) {
        auto group = std::ranges::find_if(groups, [&workspace](const WorkspaceGroup& candidate) {
          return candidate.output == workspace.output;
        });
        if (group == groups.end()) {
          groups.push_back({.output = workspace.output, .items = {}});
          group = groups.end() - 1;
        }
        group->items.push_back(&workspace);
      }
      for (const WorkspaceGroup& group : groups) {
        auto outputRow = ui::row({
            .align = FlexAlign::Center,
            .gap = Style::spaceSm * scale,
            .fillWidth = true,
        });
        outputRow->addChild(makeLabel(
            group.output.empty() ? "Unassigned" : group.output, Style::fontSizeBody * scale,
            colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
        ));
        outputRow->addChild(makeBadge(
            std::format("{} workspace{}", group.items.size(), group.items.size() == 1 ? "" : "s"),
            colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
            colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
        ));
        workspacesCard->addChild(std::move(outputRow));

        auto chips = ui::row({
            .align = FlexAlign::Center,
            .wrap = true,
            .gap = Style::spaceXs * scale,
            .fillWidth = true,
        });
        for (const workspaces::Workspace* workspace : group.items) {
          auto chip = ui::column({
              .align = FlexAlign::Stretch,
              .gap = 2.0F * scale,
              .paddingV = Style::spaceXs * scale,
              .paddingH = Style::spaceSm * scale,
              .fill = colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.28F),
              .radius = Style::scaledRadiusSm(scale),
              .border = colorSpecFromRole(ColorRole::OutlineVariant, 0.24F),
              .borderWidth = Style::borderWidth,
          });
          auto titleRow = ui::row({
              .align = FlexAlign::Center,
              .wrap = true,
              .gap = Style::spaceXs * scale,
          });
          std::string title = std::format("#{}", workspace->index);
          if (workspace->named && !workspace->name.empty()) {
            title += " · " + workspace->name;
          }
          titleRow->addChild(makeLabel(
              title, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
          ));
          if (workspace->active) {
            titleRow->addChild(makeBadge(
                "Active", colorSpecFromRole(ColorRole::Primary, 0.16F),
                colorSpecFromRole(ColorRole::Primary), scale
            ));
          }
          if (workspace->focused) {
            titleRow->addChild(makeBadge(
                "Focused", colorSpecFromRole(ColorRole::Secondary, 0.16F),
                colorSpecFromRole(ColorRole::Secondary), scale
            ));
          }
          if (workspace->layoutOverride) {
            titleRow->addChild(makeBadge(
                "Override", colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.65F),
                colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
            ));
          }
          chip->addChild(std::move(titleRow));
          std::string detail = workspace->layout.empty() ? "global layout" : workspace->layout;
          detail += " · ";
          detail += workspace->occupied
              ? std::format("{} window{}", workspace->windowCount, workspace->windowCount == 1 ? "" : "s")
              : std::string("empty");
          chip->addChild(makeLabel(
              detail, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
          ));
          chips->addChild(std::move(chip));
        }
        workspacesCard->addChild(std::move(chips));
      }
    }
    auto workspaceActions = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    workspaceActions->addChild(ui::spacer());
    workspaceActions->addChild(ui::button({
        .text = "Open Displays",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [this]() { selectPage(Page::Displays, true); },
    }));
    workspacesCard->addChild(std::move(workspaceActions));
    workspacesCard->addChild(ui::separator({}));
    workspacesCard->addChild(makeLabel(
        "Switching behavior", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    for (const schema_meta::Section& section : layoutSections) {
      if (section.id != "workspaces") {
        continue;
      }
      for (const std::string& path : section.paths) {
        const schema::Option* option = m_schema.find(path);
        if (option == nullptr) {
          continue;
        }
        const schema_meta::FieldMeta meta = schema_meta::fieldMeta(path);
        addRow(*workspacesCard, *option, meta, resolveLayout(*option), "Default");
        ++visibleRows;
      }
    }

    Node* rulesNode = nullptr;
    Flex* rulesCard = addSection(*page, "Workspace rules", scale, &rulesNode);
    addJumpPill(pillRow, "Workspace rules", rulesNode, scale);
    populateWorkspaceRules(rulesCard);

    Node* overviewNode = nullptr;
    Flex* overviewCard = addSection(*page, "Overview", scale, &overviewNode);
    addJumpPill(pillRow, "Overview", overviewNode, scale);
    for (const schema_meta::Section& section : layoutSections) {
      if (section.id != "overview") {
        continue;
      }
      bool switcherHeaderAdded = false;
      for (const std::string& path : section.paths) {
        const schema::Option* option = m_schema.find(path);
        if (option == nullptr) {
          continue;
        }
        if (!switcherHeaderAdded && path.starts_with("overview.switcher.")) {
          overviewCard->addChild(ui::separator({}));
          overviewCard->addChild(makeLabel(
              "Window switcher", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface),
              FontWeight::Bold
          ));
          switcherHeaderAdded = true;
        }
        const schema_meta::FieldMeta meta = schema_meta::fieldMeta(path);
        addRow(*overviewCard, *option, meta, resolveLayout(*option), "Default");
        ++visibleRows;
      }
    }

    Node* outputsNode = nullptr;
    Flex* outputsCard = addSection(*page, "Per-output overrides", scale, &outputsNode);
    addJumpPill(pillRow, "Per-output", outputsNode, scale);
    if (m_state.outputs.empty()) {
      outputsCard->addChild(makeLabel(
          "No outputs are available. Connect or enable an output on Displays to add per-output overrides.",
          Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    } else {
      outputsCard->addChild(makeLabel(
          "Unset fields inherit the global layout values.", Style::fontSizeCaption * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      for (std::size_t index = 0; index < m_state.outputs.size(); ++index) {
        if (index > 0) {
          outputsCard->addChild(ui::separator({}));
        }
        const umbriel::Output& output = m_state.outputs[index];
        auto outputRow = ui::row({
            .align = FlexAlign::Center,
            .wrap = true,
            .gap = Style::spaceXs * scale,
            .fillWidth = true,
        });
        outputRow->addChild(ui::glyph({
            .glyph = "device-desktop",
            .glyphSize = Style::fontSizeBody * scale,
            .color = colorSpecFromRole(ColorRole::Primary),
        }));
        outputRow->addChild(makeLabel(
            output.name, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
        ));
        if (!output.mode.empty()) {
          outputRow->addChild(makeBadge(
              output.mode, colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
              colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
          ));
        }
        outputsCard->addChild(std::move(outputRow));
        if (!output.description.empty()) {
          outputsCard->addChild(makeLabel(
              output.description, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
          ));
        }
        visibleRows += addOutputLayoutRows(*outputsCard, output);
      }
    }

    auto footer = ui::row({
        .align = FlexAlign::Center,
        .justify = FlexJustify::Center,
        .fillWidth = true,
    });
    footer->addChild(ui::button({
        .text = "Show all advanced layout settings",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceMd * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick = [this]() {
          m_showAdvanced = true;
          m_contentScrollState.offset = 0.0F;
          requestRebuild();
        },
    }));
    page->addChild(std::move(footer));

    hideEmptyPillRow(pillRow);
    (void)renderer;
    return page;
  }

  {
    Flex* rulesSection = addPageSection(
        *page, pillRow, "Workspace rules", "workspace-rules", expanded, scale, !searching
    );
    populateWorkspaceRules(rulesSection);
  }

  if (m_state.outputs.empty()) {
    Flex* outputs = addSection(*page, "Per-output layout", scale);
    outputs->addChild(makeLabel(
        "No outputs are available. Connect or enable an output on Displays to add per-output overrides.",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  } else {
    struct OutputRowSpec {
      std::string_view placeholder;
      std::string_view key;
    };
    static constexpr std::array<OutputRowSpec, 4> kOutputRows{{
        {.placeholder = "output.<name>.layout.mode", .key = "layout.mode"},
        {.placeholder = "output.<name>.layout.scrolling.default_extent_fraction",
         .key = "layout.scrolling.default_extent_fraction"},
        {.placeholder = "output.<name>.workspace_axis", .key = "workspace_axis"},
        {.placeholder = "output.<name>.cyclic_workspaces", .key = "cyclic_workspaces"},
    }};

    for (std::size_t index = 0; index < m_state.outputs.size(); ++index) {
      const umbriel::Output& output = m_state.outputs[index];
      std::vector<std::pair<schema::Option, schema_meta::FieldMeta>> rows;
      for (const OutputRowSpec& spec : kOutputRows) {
        schema::Option option;
        if (const schema::Option* base = m_schema.find(spec.placeholder); base != nullptr) {
          option = *base;
        }
        option.path = "output." + output.name + "." + std::string(spec.key);
        const schema_meta::FieldMeta meta = schema_meta::fieldMeta(spec.placeholder);
        if (matches(meta, option)) {
          rows.emplace_back(std::move(option), meta);
        }
      }
      if (rows.empty()) {
        continue;
      }

      const std::string key = "output:" + std::to_string(index) + ":" + output.name;
      Flex* card = addPageSection(*page, pillRow, output.name, key, expanded, scale, !searching);
      std::string outputCaption = output.description.empty() ? output.name : output.description;
      if (!output.mode.empty()) {
        outputCaption += "  ·  " + output.mode;
      }
      outputCaption += "  ·  per-output overrides inherit global values";
      card->addChild(makeLabel(
          outputCaption, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      for (const auto& [option, meta] : rows) {
        addRow(*card, option, meta, resolveOutput(option), "Inherit");
        ++visibleRows;
      }
    }
  }

  {
    Flex* additional = nullptr;
    for (const schema::Option* option : additionalLeaves) {
      const schema_meta::FieldMeta meta = schema_meta::autoMeta(option->path);
      if (!matches(meta, *option)) {
        continue;
      }
      if (additional == nullptr) {
        additional = addPageSection(*page, pillRow, "Additional", "additional", expanded, scale, !searching);
      }
      addRow(*additional, *option, meta, resolveLayout(*option), "Default");
      ++visibleRows;
    }
  }
  hideEmptyPillRow(pillRow);

  if (visibleRows == 0 && m_schemaError.empty()) {
    Flex* empty = addSection(*page, "No layout settings", scale);
    const std::string message = !query.empty()
        ? "No Layout settings match \"" + query + "\"."
        : m_showOverriddenOnly ? "No overridden Layout settings."
                               : "No Layout settings were found in the Umbriel schema.";
    empty->addChild(makeLabel(message, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)));
  }

  (void)renderer;
  return page;
}

