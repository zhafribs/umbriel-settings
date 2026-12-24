#include "app/window_internal.h"
#include "app/schema_form.h"

#include "core/rules/window_rules.h"
#include "core/schema/schema_values.h"
#include "core/system/command.h"

#include <algorithm>
#include <array>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace settings_ui;

namespace {

  struct TableDef {
    std::string_view id;
    std::string_view title;
    std::string_view path;
    std::string_view glyph;
    std::string_view description;
  };

  constexpr std::array<TableDef, 5> kTables{{
      {"layer_rule", "Layer Rules", "layer_rule", "stack-2",
       "Match layer-shell surfaces such as the Noctalia bar, panels, notifications and OSD."},
      {"scratchpad", "Scratchpads", "scratchpad", "notes",
       "Named temporary window groups and their launch commands."},
      {"input.device", "Input Devices", "input.device", "mouse",
       "Per-device overrides for keyboards, mice, touchpads and tablets."},
      {"security_context_rule", "Security Rules", "security_context_rule", "shield-lock",
       "Allow selected sandboxed applications to access protocol globals."},
      {"environment", "Environment", "environment", "variable",
       "Environment variables passed to the Umbriel session and launched programs."},
  }};

  const TableDef& currentTable(std::string_view id) {
    for (const TableDef& table : kTables) {
      if (table.id == id) {
        return table;
      }
    }
    return kTables.front();
  }

  nlohmann::json parseRuleList(std::string_view text) {
    nlohmann::json parsed = nlohmann::json::parse(text);
    if (parsed.is_object()) {
      const auto found = parsed.find("value");
      if (found != parsed.end() && found->is_array()) {
        parsed = *found;
      }
    }
    nlohmann::json rules = nlohmann::json::array();
    if (parsed.is_array()) {
      for (const nlohmann::json& entry : parsed) {
        if (entry.is_object()) {
          rules.push_back(entry);
        }
      }
    }
    return rules;
  }

  std::string ruleSummary(const TableDef& table, const nlohmann::json& rule) {
    const auto stringField = [&rule](std::string_view key) -> std::string {
      const auto found = rule.find(std::string(key));
      return found != rule.end() && found->is_string() ? found->get<std::string>() : std::string{};
    };
    if (table.id == "layer_rule") {
      std::string summary;
      if (const auto match = rule.find("match"); match != rule.end() && match->is_object()) {
        if (const auto ns = match->find("namespace"); ns != match->end()) {
          if (ns->is_string()) {
            summary = ns->get<std::string>();
          } else if (ns->is_array()) {
            for (const nlohmann::json& item : *ns) {
              if (!summary.empty()) {
                summary += ", ";
              }
              summary += item.is_string() ? item.get<std::string>() : item.dump();
            }
          }
        }
      }
      if (summary.empty()) {
        summary = "Matches every layer surface";
      }
      if (rule.value("blur", false)) {
        summary += "  ·  blur";
      }
      if (rule.contains("blur_optimized")) {
        summary += rule.value("blur_optimized", false) ? "  ·  optimized" : "  ·  not optimized";
      }
      return summary;
    }
    if (table.id == "scratchpad") {
      const std::string name = stringField("name");
      const std::string command = stringField("spawn_when_empty");
      if (!name.empty() && !command.empty()) {
        return name + "  ·  " + command;
      }
      return !name.empty() ? name : (!command.empty() ? command : "Unnamed scratchpad");
    }
    if (table.id == "input.device") {
      const std::string name = stringField("name");
      return name.empty() ? "Unnamed device override" : name;
    }
    if (table.id == "security_context_rule") {
      std::string summary;
      if (const auto match = rule.find("match"); match != rule.end() && match->is_object()) {
        for (const char* key : {"app_id", "sandbox_engine"}) {
          if (const auto value = match->find(key); value != match->end() && value->is_string()) {
            if (!summary.empty()) {
              summary += "  ·  ";
            }
            summary += value->get<std::string>();
          }
        }
      }
      if (rule.contains("allow_globals") && rule["allow_globals"].is_array()) {
        if (!summary.empty()) {
          summary += "  ·  ";
        }
        summary += std::to_string(rule["allow_globals"].size()) + " global(s)";
      }
      return summary.empty() ? "Security context rule" : summary;
    }
    if (table.id == "environment") {
      const std::string name = stringField("name");
      const std::string value = stringField("value");
      return name.empty() ? "Unnamed variable" : name + " = " + value;
    }
    return rule.dump();
  }

  void insertJson(toml::table& table, const std::string& key, const nlohmann::json& value);

  toml::table jsonToTomlTable(const nlohmann::json& value) {
    toml::table table;
    if (!value.is_object()) {
      return table;
    }
    for (auto it = value.begin(); it != value.end(); ++it) {
      insertJson(table, it.key(), it.value());
    }
    return table;
  }

  void insertJson(toml::table& table, const std::string& key, const nlohmann::json& value) {
    if (value.is_object()) {
      table.insert(key, jsonToTomlTable(value));
    } else if (value.is_array()) {
      toml::array array;
      for (const nlohmann::json& item : value) {
        if (item.is_object()) {
          array.push_back(jsonToTomlTable(item));
        } else if (item.is_array()) {
          toml::array nested;
          for (const nlohmann::json& nestedItem : item) {
            if (nestedItem.is_string()) {
              nested.push_back(nestedItem.get<std::string>());
            } else if (nestedItem.is_boolean()) {
              nested.push_back(nestedItem.get<bool>());
            } else if (nestedItem.is_number_integer()) {
              nested.push_back(static_cast<std::int64_t>(nestedItem.get<std::int64_t>()));
            } else if (nestedItem.is_number()) {
              nested.push_back(nestedItem.get<double>());
            }
          }
          array.push_back(std::move(nested));
        } else if (item.is_boolean()) {
          array.push_back(item.get<bool>());
        } else if (item.is_number_integer()) {
          array.push_back(static_cast<std::int64_t>(item.get<std::int64_t>()));
        } else if (item.is_number()) {
          array.push_back(item.get<double>());
        } else if (item.is_string()) {
          array.push_back(item.get<std::string>());
        }
      }
      table.insert(key, std::move(array));
    } else if (value.is_boolean()) {
      table.insert(key, value.get<bool>());
    } else if (value.is_number_integer()) {
      table.insert(key, static_cast<std::int64_t>(value.get<std::int64_t>()));
    } else if (value.is_number()) {
      table.insert(key, value.get<double>());
    } else if (value.is_string()) {
      table.insert(key, value.get<std::string>());
    }
  }

  std::string joinedStringOrArray(const nlohmann::json* value) {
    if (value == nullptr) {
      return {};
    }
    if (value->is_string()) {
      return value->get<std::string>();
    }
    if (value->is_array()) {
      std::string text;
      for (const nlohmann::json& item : *value) {
        if (!text.empty()) {
          text += "; ";
        }
        text += item.is_string() ? item.get<std::string>() : item.dump();
      }
      return text;
    }
    return value->dump();
  }

  bool editableKind(schema::Kind kind) {
    switch (kind) {
    case schema::Kind::Bool:
    case schema::Kind::Int:
    case schema::Kind::Float:
    case schema::Kind::String:
    case schema::Kind::Enum:
    case schema::Kind::Color:
    case schema::Kind::StringArray:
    case schema::Kind::FloatArray:
    case schema::Kind::EnumOrArray:
    case schema::Kind::StringOrStringArray:
    case schema::Kind::IntOrString:
      return true;
    default:
      return false;
    }
  }

} // namespace

void SettingsWindow::refreshTableRules() {
  const TableDef& table = currentTable(m_tableTab);
  m_tableManaged.clear();
  m_tableEffective.clear();
  m_tableError.clear();
  if (table.id == "environment") {
    if (const toml::table* environment = m_store.getTable("environment")) {
      for (const auto& [key, node] : *environment) {
        if (node.is_string()) {
          m_tableManaged.push_back({
              {"name", key.str()},
              {"value", node.value<std::string>().value_or("")},
          });
        }
      }
    }
    const command::Result result = command::run(
        {"umbriel", "config", "get", "environment", "--json"}, std::chrono::seconds(10)
    );
    if (result.ok() && !result.out.empty()) {
      try {
        nlohmann::json parsed = nlohmann::json::parse(result.out);
        if (parsed.is_object() && parsed.contains("value")) {
          parsed = parsed["value"];
        }
        if (parsed.is_object()) {
          for (const auto& [name, value] : parsed.items()) {
            if (value.is_string()) {
              m_tableEffective.push_back({
                  {"name", name},
                  {"value", value.get<std::string>()},
              });
            }
          }
        }
      } catch (const nlohmann::json::exception& error) {
        m_tableError = std::string("could not parse Environment: ") + error.what();
      }
    } else if (!result.ok()) {
      std::string error = StringUtils::trim(result.err);
      if (!error.contains("unknown config key")) {
        m_tableError = error.empty() ? "could not read the effective Environment" : error;
      }
    }
    m_tableLayers.clear();
    m_tableLayersError.clear();
    return;
  }
  if (const toml::array* array = m_store.getArray(table.path)) {
    for (const toml::node& node : *array) {
      if (node.is_table()) {
        m_tableManaged.push_back(schema_values::tomlToJson(node));
      }
    }
  }
  const command::Result result = command::run(
      {"umbriel", "config", "get", std::string(table.path), "--json"}, std::chrono::seconds(10)
  );
  if (!result.ok()) {
    std::string error = StringUtils::trim(result.err);
    if (error.empty()) {
      error = StringUtils::trim(result.out);
    }
    if (!error.contains("unknown config key")) {
      m_tableError = error.empty() ? "could not read the effective " + std::string(table.title) : error;
    }
  } else if (!result.out.empty()) {
    try {
      const nlohmann::json parsed = parseRuleList(result.out);
      if (parsed.is_array()) {
        for (const nlohmann::json& entry : parsed) {
          m_tableEffective.push_back(entry);
        }
      }
    } catch (const nlohmann::json::exception& error) {
      m_tableError = std::string("could not parse ") + std::string(table.title) + ": " + error.what();
    }
  }
  if (table.id == "layer_rule") {
    m_tableLayersError.clear();
    m_tableLayers = umbriel::listLayers(&m_tableLayersError);
  } else {
    m_tableLayers.clear();
    m_tableLayersError.clear();
  }
}

void SettingsWindow::setManagedTableRules(const std::vector<nlohmann::json>& rules) {
  const TableDef& table = currentTable(m_tableTab);
  if (table.id == "environment") {
    (void)m_store.remove("environment");
    for (const nlohmann::json& rule : rules) {
      if (!rule.is_object() || !rule.contains("name") || !rule["name"].is_string()) {
        continue;
      }
      const std::string name = rule["name"].get<std::string>();
      if (name.empty()) {
        continue;
      }
      m_store.setString("environment." + name, rule.value("value", std::string{}));
    }
    m_tableManaged = rules;
    return;
  }
  if (rules.empty()) {
    (void)m_store.remove(table.path);
  } else {
    std::vector<toml::table> tables;
    tables.reserve(rules.size());
    for (const nlohmann::json& rule : rules) {
      if (rule.is_object()) {
        tables.push_back(jsonToTomlTable(rule));
      }
    }
    m_store.setTableArray(table.path, tables);
  }
  m_tableManaged = rules;
}

void SettingsWindow::selectTableTab(std::string id) {
  m_tableTab = std::move(id);
  m_tableDraft.reset();
  m_tableEditIndex.reset();
  m_tableNotice.clear();
  m_tableNoticeError = false;
  refreshTableRules();
  m_contentScrollState.offset = 0.0F;
  requestRebuild();
}

void SettingsWindow::resetTableRules() {
  setManagedTableRules({});
  m_tableDraft.reset();
  m_tableEditIndex.reset();
  m_tableNotice = "Managed " + std::string(currentTable(m_tableTab).title) + " are staged for removal.";
  m_tableNoticeError = false;
  requestRebuild();
}

void SettingsWindow::addTableRuleField(
    Flex& parent, const schema::Option& option, std::string_view suffix, nlohmann::json& draft, float scale
) {
  const nlohmann::json* value = jsonField(draft, suffix);
  const schema_meta::FieldMeta meta = schema_meta::fieldMeta(option.path);
  auto block = ui::column({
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
      meta.label.empty() ? std::string(suffix) : meta.label, Style::fontSizeBody * scale,
      colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  titleRow->addChild(makeBadge(
      value != nullptr ? "Set" : "Inherit",
      value != nullptr ? colorSpecFromRole(ColorRole::Primary, 0.16F)
                       : colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
      value != nullptr ? colorSpecFromRole(ColorRole::Primary)
                       : colorSpecFromRole(ColorRole::OnSurfaceVariant),
      scale
  ));
  titleRow->addChild(ui::spacer());
  titleRow->addChild(ui::button({
      .text = "Clear",
      .fontSize = Style::fontSizeMini * scale,
      .enabled = value != nullptr,
      .variant = ButtonVariant::Ghost,
      .minHeight = Style::controlHeightSm * scale,
      .paddingV = Style::spaceXs * scale,
      .paddingH = Style::spaceSm * scale,
      .radius = Style::scaledRadiusMd(scale),
      .onClick =
          [this, suffix = std::string(suffix)]() {
            if (!m_tableDraft.has_value()) {
              return;
            }
            jsonEraseField(*m_tableDraft, suffix);
            m_tableError.clear();
            requestRebuild();
          },
  }));
  block->addChild(std::move(titleRow));
  if (!meta.description.empty()) {
    block->addChild(makeLabel(
        meta.description, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }

  const bool textListKind = option.kind == schema::Kind::StringOrStringArray
      || option.kind == schema::Kind::IntOrString || option.format == "regex";
  if (textListKind) {
    const std::string initial = joinedStringOrArray(value);
    block->addChild(ui::input({
        .value = initial,
        .placeholder = "Value; use ; for multiple",
        .fontSize = Style::fontSizeBody * scale,
        .controlHeight = Style::controlHeight * scale,
        .horizontalPadding = Style::spaceSm * scale,
        .clearButtonEnabled = true,
        .height = Style::controlHeight * scale,
        .onChange =
            [this, suffix = std::string(suffix)](const std::string& text) {
              if (!m_tableDraft.has_value()) {
                return;
              }
              const std::string trimmed = StringUtils::trim(text);
              if (trimmed.empty()) {
                jsonEraseField(*m_tableDraft, suffix);
              } else {
                jsonSetField(*m_tableDraft, suffix, trimmed);
              }
              m_tableError.clear();
            },
    }));
  } else {
    schema_form::Context context{
        .option = option,
        .value = value,
        .hasValue = value != nullptr,
        .managed = true,
        .enabled = true,
        .scale = scale,
        .unit = meta.unit,
        .defaultLabel = "Inherit",
        .placeholder = {},
        .stage =
            [this, suffix = std::string(suffix)](const nlohmann::json& next) {
              if (m_tableDraft.has_value()) {
                jsonSetField(*m_tableDraft, suffix, next);
                m_tableError.clear();
                requestRebuild();
              }
            },
        .clear =
            [this, suffix = std::string(suffix)]() {
              if (m_tableDraft.has_value()) {
                jsonEraseField(*m_tableDraft, suffix);
                m_tableError.clear();
                requestRebuild();
              }
            },
    };
    auto row = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    row->addChild(schema_form::buildControl(context));
    block->addChild(std::move(row));
  }
  parent.addChild(std::move(block));
  parent.addChild(ui::separator({}));
}

std::unique_ptr<Node> SettingsWindow::buildRulesDevicesPage(Renderer& renderer, float scale, Flex& header) {
  (void)renderer;
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });
  addGeneralNotice(header, scale);
  header.addChild(buildPageHero(
      "stack-2", "Rules & Devices",
      "Edit managed layer rules, scratchpads, input devices and security rules. Inherited entries come "
      "from base includes and are shown read-only.",
      scale
  ));

  std::vector<TabDefinition> tabs;
  tabs.reserve(kTables.size());
  for (const TableDef& table : kTables) {
    tabs.push_back(TabDefinition{.id = std::string(table.id), .label = std::string(table.title)});
  }
  header.addChild(buildPillRow(tabs, m_tableTab, scale, [this](std::string id) {
    selectTableTab(std::move(id));
  }));

  const TableDef& table = currentTable(m_tableTab);
  page->addChild(makeLabel(
      table.description, Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));

  if (!m_tableError.empty()) {
    auto error = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .padding = Style::spaceMd * scale,
        .fill = colorSpecFromRole(ColorRole::ErrorContainer, 0.55F),
        .radius = Style::scaledRadiusMd(scale),
        .border = colorSpecFromRole(ColorRole::Error, 0.55F),
        .borderWidth = Style::borderWidth,
    });
    error->addChild(makeLabel(
        m_tableError, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnErrorContainer)
    ));
    page->addChild(std::move(error));
  }
  if (!m_tableNotice.empty()) {
    auto notice = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .padding = Style::spaceMd * scale,
        .fill = m_tableNoticeError ? colorSpecFromRole(ColorRole::ErrorContainer, 0.55F)
                                   : colorSpecFromRole(ColorRole::PrimaryContainer, 0.45F),
        .radius = Style::scaledRadiusMd(scale),
        .border = m_tableNoticeError ? colorSpecFromRole(ColorRole::Error, 0.55F)
                                     : colorSpecFromRole(ColorRole::Primary, 0.35F),
        .borderWidth = Style::borderWidth,
    });
    notice->addChild(makeLabel(
        m_tableNotice, Style::fontSizeCaption * scale,
        m_tableNoticeError ? colorSpecFromRole(ColorRole::OnErrorContainer)
                           : colorSpecFromRole(ColorRole::OnPrimaryContainer)
    ));
    page->addChild(std::move(notice));
  }

  const std::string query = m_searchQuery;
  const auto matchesQuery = [&query](const TableDef& def, const nlohmann::json& rule) {
    if (query.empty()) {
      return true;
    }
    return StringUtils::containsInsensitive(ruleSummary(def, rule), query)
        || StringUtils::containsInsensitive(rule.dump(), query);
  };

  if (table.id == "layer_rule") {
    Flex* layerCard = addSection(*page, "Open layer surfaces", scale, nullptr);
    if (!m_tableLayersError.empty()) {
      layerCard->addChild(makeLabel(
          m_tableLayersError, Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Error)
      ));
    } else if (m_tableLayers.empty()) {
      layerCard->addChild(makeLabel(
          "No layer-shell surfaces were reported by Umbriel.", Style::fontSizeCaption * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    } else {
      layerCard->addChild(makeLabel(
          "Click a surface to use its exact namespace in the rule editor.",
          Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
      auto rows = ui::column({
          .align = FlexAlign::Stretch,
          .gap = Style::spaceXs * scale,
      });
      for (const umbriel::LayerSurface& layer : m_tableLayers) {
        auto row = ui::row({
            .align = FlexAlign::Center,
            .gap = Style::spaceSm * scale,
            .fillWidth = true,
        });
        row->addChild(makeLabel(
            layer.namespaceName, Style::fontSizeCaption * scale,
            colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
        ));
        if (!layer.layer.empty() || !layer.output.empty()) {
          row->addChild(makeLabel(
              (layer.layer.empty() ? "" : layer.layer) + (layer.layer.empty() || layer.output.empty() ? "" : " · ")
                  + layer.output,
              Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
          ));
        }
        row->addChild(ui::spacer());
        row->addChild(ui::button({
            .text = "Use",
            .fontSize = Style::fontSizeMini * scale,
            .variant = ButtonVariant::Outline,
            .minHeight = Style::controlHeightSm * scale,
            .paddingV = Style::spaceXs * scale,
            .paddingH = Style::spaceSm * scale,
            .radius = Style::scaledRadiusMd(scale),
            .onClick =
                [this, namespaceName = layer.namespaceName]() {
                  if (!m_tableDraft.has_value()) {
                    m_tableDraft = nlohmann::json::object();
                  }
                  jsonSetField(*m_tableDraft, "match.namespace", window_rules::exactRegex(namespaceName));
                  m_tableError.clear();
                  m_tableNotice = "Filled the rule namespace from " + namespaceName + ".";
                  m_tableNoticeError = false;
                  requestRebuild();
                },
        }));
        rows->addChild(std::move(row));
      }
      layerCard->addChild(std::move(rows));
    }
  }

  if (m_tableDraft.has_value()) {
    nlohmann::json& draft = *m_tableDraft;
    Flex* editor = addSection(
        *page, m_tableEditIndex.has_value() ? "Edit " + std::string(table.title) : "Add " + std::string(table.title),
        scale, nullptr
    );
    if (table.id == "environment") {
      const std::string name = draft.value("name", std::string{});
      const std::string value = draft.value("value", std::string{});
      editor->addChild(makeLabel(
          "Variable name", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface),
          FontWeight::Bold
      ));
      editor->addChild(ui::input({
          .value = name,
          .placeholder = "e.g. MOZ_ENABLE_WAYLAND",
          .fontSize = Style::fontSizeBody * scale,
          .controlHeight = Style::controlHeight * scale,
          .horizontalPadding = Style::spaceSm * scale,
          .clearButtonEnabled = true,
          .height = Style::controlHeight * scale,
          .onChange =
              [this](const std::string& text) {
                if (m_tableDraft.has_value()) {
                  jsonSetField(*m_tableDraft, "name", StringUtils::trim(text));
                }
              },
      }));
      editor->addChild(makeLabel(
          "Value", Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
      ));
      editor->addChild(ui::input({
          .value = value,
          .placeholder = "Value",
          .fontSize = Style::fontSizeBody * scale,
          .controlHeight = Style::controlHeight * scale,
          .horizontalPadding = Style::spaceSm * scale,
          .clearButtonEnabled = true,
          .height = Style::controlHeight * scale,
          .onChange =
              [this](const std::string& text) {
                if (m_tableDraft.has_value()) {
                  jsonSetField(*m_tableDraft, "value", text);
                }
              },
      }));
    } else {
      const std::string prefix = std::string(table.path) + "[].";
      int shownFields = 0;
      for (const schema::Option& option : m_schema.options) {
        if (!option.path.starts_with(prefix) || schema::isContainer(option.kind)
            || schema::isPlaceholderPath(option.path) || !editableKind(option.kind)) {
          continue;
        }
        const std::string suffix = option.path.substr(prefix.size());
        if (!query.empty() && !StringUtils::containsInsensitive(option.path, query)
            && !StringUtils::containsInsensitive(schema_meta::fieldMeta(option.path).label, query)) {
          continue;
        }
        addTableRuleField(*editor, option, suffix, draft, scale);
        ++shownFields;
      }
      if (shownFields == 0) {
        editor->addChild(makeLabel(
            m_schemaError.empty() ? "This Umbriel schema does not expose editable fields for this table."
                                  : m_schemaError,
            Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::Error)
        ));
      }
    }
    auto actions = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    actions->addChild(ui::button({
        .text = "Save rule",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Primary,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this, tableId = std::string(table.id)]() {
              if (!m_tableDraft.has_value()) {
                return;
              }
              if (tableId == "environment") {
                const std::string name = m_tableDraft->value("name", std::string{});
                if (name.empty() || !(std::isalpha(static_cast<unsigned char>(name[0])) || name[0] == '_')
                    || !std::all_of(name.begin(), name.end(), [](unsigned char c) {
                         return std::isalnum(c) != 0 || c == '_';
                       })) {
                  m_tableError = "Set a valid variable name (letters, digits and underscore).";
                  requestRebuild();
                  return;
                }
              }
              if (tableId == "layer_rule" && !window_rules::hasSelectors(*m_tableDraft)) {
                m_tableError = "Set a namespace pattern before saving the layer rule.";
                requestRebuild();
                return;
              }
              if (tableId == "input.device"
                  && (!m_tableDraft->contains("name") || !(*m_tableDraft)["name"].is_string()
                      || (*m_tableDraft)["name"].get<std::string>().empty())) {
                m_tableError = "Set the device name before saving the input override.";
                requestRebuild();
                return;
              }
              std::vector<nlohmann::json> updated = m_tableManaged;
              if (m_tableEditIndex.has_value() && *m_tableEditIndex < updated.size()) {
                updated[*m_tableEditIndex] = *m_tableDraft;
              } else {
                updated.push_back(*m_tableDraft);
              }
              m_tableDraft.reset();
              m_tableEditIndex.reset();
              setManagedTableRules(updated);
              refreshTableRules();
              m_tableNotice = "Staged the " + std::string(currentTable(m_tableTab).title)
                  + " change. Press Apply to validate and publish.";
              m_tableNoticeError = false;
              requestRebuild();
            },
    }));
    actions->addChild(ui::button({
        .text = "Cancel",
        .fontSize = Style::fontSizeCaption * scale,
        .variant = ButtonVariant::Ghost,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this]() {
              m_tableDraft.reset();
              m_tableEditIndex.reset();
              m_tableError.clear();
              requestRebuild();
            },
    }));
    editor->addChild(std::move(actions));
  } else {
    auto addRow = ui::row({
        .align = FlexAlign::Center,
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    addRow->addChild(ui::button({
        .text = "Add " + std::string(table.title),
        .fontSize = Style::fontSizeCaption * scale,
        .enabled = m_store.loaded() && !m_schema.options.empty(),
        .variant = ButtonVariant::Primary,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this]() {
              m_tableDraft = nlohmann::json::object();
              m_tableEditIndex.reset();
              m_tableNotice.clear();
              m_tableError.clear();
              requestRebuild();
            },
    }));
    addRow->addChild(ui::spacer());
    addRow->addChild(makeLabel(
        m_tableManaged.empty() ? "No managed entries" : std::format("{} managed", m_tableManaged.size()),
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    page->addChild(std::move(addRow));
  }

  const auto renderRuleCard = [&](Flex& section, const nlohmann::json& rule, bool managed, std::optional<std::size_t> index) {
    if (!matchesQuery(table, rule)) {
      return;
    }
    auto card = ui::column({
        .align = FlexAlign::Stretch,
        .gap = Style::spaceXs * scale,
        .padding = Style::spaceSm * scale,
        .fill = colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.26F),
        .radius = Style::scaledRadiusMd(scale),
        .border = colorSpecFromRole(ColorRole::OutlineVariant, 0.35F),
        .borderWidth = Style::borderWidth,
    });
    auto titleRow = ui::row({
        .align = FlexAlign::Center,
        .wrap = true,
        .gap = Style::spaceXs * scale,
        .fillWidth = true,
    });
    titleRow->addChild(makeLabel(
        ruleSummary(table, rule), Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    titleRow->addChild(makeBadge(
        managed ? "Managed" : "Inherited",
        managed ? colorSpecFromRole(ColorRole::Primary, 0.16F)
                : colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
        managed ? colorSpecFromRole(ColorRole::Primary)
                : colorSpecFromRole(ColorRole::OnSurfaceVariant),
        scale
    ));
    titleRow->addChild(ui::spacer());
    if (managed && index.has_value()) {
      titleRow->addChild(ui::button({
          .text = "Edit",
          .fontSize = Style::fontSizeMini * scale,
          .variant = ButtonVariant::Ghost,
          .minHeight = Style::controlHeightSm * scale,
          .paddingV = Style::spaceXs * scale,
          .paddingH = Style::spaceSm * scale,
          .radius = Style::scaledRadiusMd(scale),
          .onClick =
              [this, position = *index, rule]() {
                m_tableDraft = rule;
                m_tableEditIndex = position;
                m_tableNotice.clear();
                m_tableError.clear();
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
              [this, position = *index]() {
                std::vector<nlohmann::json> updated = m_tableManaged;
                if (position < updated.size()) {
                  updated.erase(updated.begin() + static_cast<std::ptrdiff_t>(position));
                }
                setManagedTableRules(updated);
                if (m_tableEditIndex.has_value() && *m_tableEditIndex == position) {
                  m_tableDraft.reset();
                  m_tableEditIndex.reset();
                }
                refreshTableRules();
                m_tableNotice = "Removed the managed entry. Press Apply to publish.";
                m_tableNoticeError = false;
                requestRebuild();
              },
      }));
    }
    card->addChild(std::move(titleRow));
    const std::string raw = rule.dump();
    card->addChild(makeLabel(
        raw.size() > 220 ? raw.substr(0, 217) + "…" : raw,
        Style::fontSizeMini * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    section.addChild(std::move(card));
  };

  Flex* managedSection = addSection(*page, "Managed " + std::string(table.title), scale, nullptr);
  if (m_tableManaged.empty()) {
    managedSection->addChild(makeLabel(
        "No managed entries are staged for this table.", Style::fontSizeCaption * scale,
        colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  } else {
    std::size_t shown = 0;
    for (std::size_t index = 0; index < m_tableManaged.size(); ++index) {
      const std::size_t before = managedSection->children().size();
      renderRuleCard(*managedSection, m_tableManaged[index], true, index);
      if (managedSection->children().size() != before) {
        ++shown;
      }
    }
    if (shown == 0) {
      managedSection->addChild(makeLabel(
          "No managed entries match the search.", Style::fontSizeCaption * scale,
          colorSpecFromRole(ColorRole::OnSurfaceVariant)
      ));
    }
  }

  Flex* inheritedSection = addSection(*page, "Inherited " + std::string(table.title), scale, nullptr);
  std::size_t inheritedShown = 0;
  for (const nlohmann::json& rule : m_tableEffective) {
    bool isManaged = false;
    for (const nlohmann::json& managedRule : m_tableManaged) {
      if (managedRule == rule) {
        isManaged = true;
        break;
      }
    }
    if (isManaged) {
      continue;
    }
    const std::size_t before = inheritedSection->children().size();
    renderRuleCard(*inheritedSection, rule, false, std::nullopt);
    if (inheritedSection->children().size() != before) {
      ++inheritedShown;
    }
  }
  if (inheritedShown == 0) {
    inheritedSection->addChild(makeLabel(
        query.empty() ? "No inherited entries were reported." : "No inherited entries match the search.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
  }
  return page;
}
