#include "app/window_internal.h"

using namespace settings_ui;

std::unique_ptr<Node> SettingsWindow::buildLayoutPage(Renderer& renderer, float scale, Flex& header) {
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });

  addGeneralNotice(header, scale);

  header.addChild(buildPageHero(
      "layout", "Layout & Workspaces",
      "Global layout, scrolling, master, tabs, struts, and overview settings come from Umbriel's runtime "
      "schema. Workspace inventory is managed on Displays; workspace rules are managed below. Colors are "
      "never edited here.",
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

  std::unordered_set<std::string>& expanded = m_pageExpandedSections[Page::Layout];
  Flex* pillRow = nullptr;
  if (!searching) {
    pillRow = addPillRow(header, scale);
  }

  std::size_t managedCount = 0;
  std::size_t pendingCount = 0;
  std::size_t inactiveCount = 0;
  for (const schema::Option* option : layoutLeaves) {
    if (m_store.contains(option->path)) {
      ++managedCount;
    }
    switch (resolveLayout(*option).origin) {
    case schema_values::Origin::PendingReset:
      ++pendingCount;
      break;
    case schema_values::Origin::NotActive:
      ++inactiveCount;
      break;
    default:
      break;
    }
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

  const std::string schemaLabel = m_schemaError.empty()
      ? (m_schema.version.empty() ? std::string("Loaded") : m_schema.version
            + (m_schema.revision.empty() ? std::string{} : " · " + m_schema.revision))
      : std::string("Unavailable");
  Flex* status = addStatusSection(*page, pillRow, "Status", scale);
  addStatusRow(*status, "Schema", schemaLabel, scale, true);
  addStatusRow(
      *status, "Effective source",
      m_layoutError.empty() && m_outputError.empty()
          ? "umbriel config get layout/workspaces/overview/output --json"
          : (m_layoutError.empty() ? m_outputError : m_layoutError),
      scale, true
  );
  addStatusRow(*status, "Layout leaves", std::to_string(layoutLeaves.size()), scale);
  addStatusRow(*status, "Managed", std::to_string(managedCount), scale);
  addStatusRow(*status, "Pending reset", std::to_string(pendingCount), scale);
  addStatusRow(*status, "Not active", std::to_string(inactiveCount), scale);
  addStatusRow(*status, "Outputs", std::to_string(m_state.outputs.size()), scale);
  addStatusRow(*status, "Runtime workspaces", std::to_string(m_workspaces.workspaces.size()), scale);
  auto statusActions = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  statusActions->addChild(ui::spacer());
  statusActions->addChild(ui::button({
      .text = "Refresh",
      .fontSize = Style::fontSizeCaption * scale,
      .variant = ButtonVariant::Outline,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() {
        loadSchema();
        refreshWorkspaces();
        refreshWorkspaceRules();
        requestRebuild();
      },
  }));
  status->addChild(std::move(statusActions));
  status->addChild(makeLabel(
      "Workspace inventory is managed on Displays. Per-output layout overrides are sparse; runtime "
      "workspace rows are read-only.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  if (!searching) {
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

  const auto matches = [&query](const schema_meta::FieldMeta& meta, const schema::Option& option) {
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

    auto row = ui::column({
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
        meta.label.empty() ? option.path : meta.label, Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    addOriginBadges(*titleRow, resolution, scale);
    titleRow->addChild(ui::spacer());
    if (canReset) {
      titleRow->addChild(ui::button({
          .text = "Reset",
          .fontSize = Style::fontSizeMini * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick =
              [this, clearNotice, path = option.path]() {
                (void)m_store.remove(path);
                clearNotice();
                requestRebuild();
              },
      }));
    }

    schema_form::Context context{
        .option = option,
        .value = resolution.hasValue ? &resolution.value : nullptr,
        .hasValue = resolution.hasValue,
        .managed = m_store.contains(option.path),
        .enabled = controlsEnabled,
        .scale = scale,
        .unit = meta.unit,
        .defaultLabel = std::string(defaultLabel),
        .stage = [stageValue, path = option.path](const nlohmann::json& value) {
          stageValue(path, value);
        },
        .clear =
            [this, clearNotice, path = option.path]() {
              (void)m_store.remove(path);
              clearNotice();
              requestRebuild();
            },
    };
    auto control = schema_form::buildControl(context);
    const bool inlineBool = isInlineBoolOption(option);
    if (inlineBool) {
      titleRow->addChild(std::move(control));
    }
    row->addChild(std::move(titleRow));

    std::string caption = option.path + "  ·  " + std::string(schema::kindName(option.kind));
    if (option.min.has_value() && option.max.has_value()) {
      caption += "  ·  range " + formatNumber(*option.min) + ".." + formatNumber(*option.max);
    }
    if (option.hasDefault) {
      caption += "  ·  default " + option.defaultValue.dump();
    }
    if (!option.format.empty()) {
      caption += "  ·  format " + option.format;
    }
    if (!option.values.empty()
        && (option.kind == schema::Kind::String || option.kind == schema::Kind::EnumOrArray)) {
      caption += "  ·  values";
      for (const std::string& value : option.values) {
        caption += " " + value;
      }
    }
    row->addChild(makeLabel(
        caption, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    if (!meta.description.empty()) {
      row->addChild(makeLabel(
          meta.description, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }

    if (!inlineBool) {
      control->setFlexGrow(1.0F);
      auto controlRow = ui::row({
          .align = FlexAlign::Center,
          .gap = Style::spaceSm * scale,
          .fillWidth = true,
      });
      controlRow->addChild(std::move(control));
      row->addChild(std::move(controlRow));
    }

    body.addChild(std::move(row));
    body.addChild(ui::separator({}));
  };

  std::size_t visibleRows = 0;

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
      selector = "Index " + std::to_string(index->get<std::int64_t>());
    } else {
      const nlohmann::json* name = jsonField(rule, "name");
      if (name != nullptr && name->is_string() && !name->get<std::string>().empty()) {
        selector = "Name \"" + name->get<std::string>() + "\"";
      } else {
        selector = "No selector";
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
        parts.push_back("mode " + mode->get<std::string>());
      }
      if (const nlohmann::json* gap = jsonField(*layout, "gap");
          gap != nullptr && gap->is_number_integer()) {
        parts.push_back("gap " + std::to_string(gap->get<int>()) + " px");
      }
      const nlohmann::json* struts = jsonField(*layout, "struts");
      if (struts != nullptr && struts->is_object()) {
        std::string summary = "struts";
        const auto appendStrut = [&](std::string_view key, std::string_view label) {
          const nlohmann::json* value = jsonField(*struts, key);
          if (value != nullptr && value->is_number_integer()) {
            summary += " ";
            summary += label;
            summary += std::to_string(value->get<int>());
          }
        };
        appendStrut("left", "L");
        appendStrut("right", "R");
        appendStrut("top", "T");
        appendStrut("bottom", "B");
        if (summary != "struts") {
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

  {
  Flex* rulesSection = addPageSection(
      *page, pillRow, "Workspace rules", "workspace-rules", expanded, scale, !searching
  );
  std::size_t inheritedRuleCount = 0;
  for (const nlohmann::json& rule : m_workspaceRules.effective) {
    if (!workspace_rules::isManaged(m_workspaceRules, rule)
        && !workspace_rules::isSavedManaged(m_workspaceRules, rule)) {
      ++inheritedRuleCount;
    }
  }
  addStatusRow(*rulesSection, "Managed rules", std::to_string(m_workspaceRules.managed.size()), scale);
  addStatusRow(*rulesSection, "Inherited rules", std::to_string(inheritedRuleCount), scale);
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

    for (const RuleFieldSpec& spec : kRuleFields) {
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
      field->addChild(makeLabel(
          caption, Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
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
              m_applyNotice.clear();
              m_applyNoticeError = false;
              requestRebuild();
            },
    }));
    form->addChild(std::move(formActions));

    rulesSection->addChild(std::move(form));
    rulesSection->addChild(ui::separator({}));
  }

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
    empty->addChild(makeLabel(
        query.empty() ? "No Layout settings were found in the Umbriel schema."
                      : "No Layout settings match \"" + query + "\".",
        Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }

  Flex* integration = addSection(*page, "Apply", scale);
  addStatusRow(*integration, "Unapplied edits", hasPendingChanges() ? "Yes" : "No", scale);
  integration->addChild(makeLabel(
      "Reset Page removes layout.*, workspaces.*, overview.*, managed [[workspace]] rules, and per-output "
      "layout overrides. Workspace inventory and other output keys are kept, and colors are never edited here.",
      Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  auto actions = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  actions->addChild(ui::button({
      .text = "Reset Page",
      .fontSize = Style::fontSizeCaption * scale,
      .enabled = !m_schema.options.empty() && m_store.loaded(),
      .variant = ButtonVariant::Outline,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() { resetLayoutPage(); },
  }));
  actions->addChild(ui::spacer());
  actions->addChild(ui::button({
      .text = "Discard",
      .fontSize = Style::fontSizeCaption * scale,
      .enabled = hasPendingChanges(),
      .variant = ButtonVariant::Ghost,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() { discardChanges(); },
  }));
  actions->addChild(ui::button({
      .text = "Apply",
      .fontSize = Style::fontSizeCaption * scale,
      .enabled = hasPendingChanges() && m_store.loaded(),
      .variant = ButtonVariant::Primary,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceMd * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick = [this]() { applyChanges(); },
  }));
  integration->addChild(std::move(actions));

  (void)renderer;
  return page;
}

