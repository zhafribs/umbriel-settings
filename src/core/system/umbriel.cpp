#include "core/system/umbriel.h"

#include "core/system/command.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <toml++/toml.hpp>
#include <unordered_map>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

namespace {

  std::string trim(std::string value) {
    const auto isSpace = [](unsigned char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; };
    const auto begin = std::find_if_not(value.begin(), value.end(), isSpace);
    const auto end = std::find_if_not(value.rbegin(), value.rend(), isSpace).base();
    if (begin >= end) {
      return {};
    }
    return std::string(begin, end);
  }

  std::string jsonString(const nlohmann::json& value, std::string_view key, std::string fallback = {}) {
    const auto it = value.find(std::string(key));
    if (it == value.end() || !it->is_string()) {
      return fallback;
    }
    return it->get<std::string>();
  }

  const nlohmann::json* jsonValue(const nlohmann::json& value, std::string_view key) {
    const auto it = value.find(std::string(key));
    return it == value.end() ? nullptr : &*it;
  }

  void parseColors(const nlohmann::json& value, umbriel::Colors& colors) {
    colors.background = jsonString(value, "background", colors.background);
    colors.textPrimary = jsonString(value, "text_primary", colors.textPrimary);
    colors.textMuted = jsonString(value, "text_muted", colors.textMuted);
    colors.accentPrimary = jsonString(value, "accent_primary", colors.accentPrimary);
    colors.accentSecondary = jsonString(value, "accent_secondary", colors.accentSecondary);
    colors.warning = jsonString(value, "warning", colors.warning);
    colors.error = jsonString(value, "error", colors.error);
    colors.backdrop = jsonString(value, "backdrop", colors.backdrop);

    if (const nlohmann::json* border = jsonValue(value, "border"); border != nullptr && border->is_object()) {
      colors.borderFocused = jsonString(*border, "focused", colors.borderFocused);
      colors.borderUnfocused = jsonString(*border, "unfocused", colors.borderUnfocused);
    }
  }

  bool jsonBool(const nlohmann::json& value, std::string_view key, bool fallback) {
    const auto it = value.find(std::string(key));
    return it == value.end() || !it->is_boolean() ? fallback : it->get<bool>();
  }

  void parseGeneral(const nlohmann::json& value, umbriel::General& general) {
    if (const auto modKey = value.find("mod_key"); modKey != value.end() && modKey->is_string()) {
      general.modKey = modKey->get<std::string>();
    }
    general.xwayland = jsonBool(value, "xwayland", general.xwayland);
    general.xwaylandNativeResolution =
        jsonBool(value, "xwayland_native_resolution", general.xwaylandNativeResolution);
    general.xwaylandXsettings = jsonBool(value, "xwayland_xsettings", general.xwaylandXsettings);
    general.nvidiaSyncWorkaround = jsonBool(value, "nvidia_sync_workaround", general.nvidiaSyncWorkaround);
    general.showCheatsheet = jsonBool(value, "show_cheatsheet", general.showCheatsheet);
    general.focusOnActivate = jsonBool(value, "focus_on_activate", general.focusOnActivate);
    general.attachModalDialogs = jsonBool(value, "attach_modal_dialogs", general.attachModalDialogs);
    general.honorRestoredMaximize = jsonBool(value, "honor_restored_maximize", general.honorRestoredMaximize);
    general.xwaylandPrimaryOutput =
        jsonString(value, "xwayland_primary_output", general.xwaylandPrimaryOutput);

    if (const nlohmann::json* autostart = jsonValue(value, "autostart"); autostart != nullptr && autostart->is_array()) {
      general.autostart.clear();
      for (const nlohmann::json& entry : *autostart) {
        if (entry.is_string()) {
          general.autostart.push_back(entry.get<std::string>());
        }
      }
    }
  }

  void parseCursor(const nlohmann::json& value, umbriel::Cursor& cursor) {
    cursor.theme = jsonString(value, "theme", cursor.theme);
    if (const auto size = value.find("size"); size != value.end() && size->is_number_integer()) {
      cursor.size = size->get<int>();
    }
  }

  std::string jsonScalarText(const nlohmann::json& value) {
    if (value.is_string()) {
      return value.get<std::string>();
    }
    return value.dump();
  }

  std::string formatRefresh(int refreshMhz) {
    if (refreshMhz <= 0) {
      return {};
    }
    std::string value = std::format("{:.3F}", static_cast<double>(refreshMhz) / 1000.0);
    while (!value.empty() && value.back() == '0') {
      value.pop_back();
    }
    if (!value.empty() && value.back() == '.') {
      value.pop_back();
    }
    return value;
  }

  std::string formatModeText(int width, int height, int refreshMhz) {
    if (width <= 0 || height <= 0) {
      return {};
    }
    const std::string refresh = formatRefresh(refreshMhz);
    return refresh.empty() ? std::format("{}x{}", width, height)
                           : std::format("{}x{}@{}", width, height, refresh);
  }

  void parseOutputs(const nlohmann::json& value, std::vector<umbriel::Output>& outputs) {
    if (!value.is_array()) {
      return;
    }
    for (const nlohmann::json& item : value) {
      if (!item.is_object()) {
        continue;
      }
      umbriel::Output output;
      output.name = jsonString(item, "name");
      output.description = jsonString(item, "description", output.name);
      output.enabled = item.value("enabled", true);
      output.scale = item.value("scale", 1.0);
      output.transform = jsonString(item, "transform", "normal");

      if (const nlohmann::json* size = jsonValue(item, "logical_size"); size != nullptr && size->is_object()) {
        output.width = size->value("width", 0);
        output.height = size->value("height", 0);
      }
      if (const nlohmann::json* position = jsonValue(item, "position"); position != nullptr && position->is_object()) {
        output.x = position->value("x", 0);
        output.y = position->value("y", 0);
      }

      if (const nlohmann::json* modes = jsonValue(item, "modes"); modes != nullptr && modes->is_array()) {
        for (const nlohmann::json& mode : *modes) {
          if (!mode.is_object()) {
            continue;
          }
          umbriel::OutputMode parsed;
          parsed.width = mode.value("width", 0);
          parsed.height = mode.value("height", 0);
          parsed.refreshMhz = mode.value("refresh_mhz", 0);
          parsed.current = mode.value("current", false);
          parsed.preferred = mode.value("preferred", false);
          if (parsed.width > 0 && parsed.height > 0) {
            output.modes.push_back(parsed);
          }
        }
        const auto current = std::ranges::find_if(output.modes, [](const umbriel::OutputMode& mode) {
          return mode.current;
        });
        if (current != output.modes.end()) {
          output.mode = formatModeText(current->width, current->height, current->refreshMhz);
          output.width = current->width;
          output.height = current->height;
        }
      }
      if (output.mode.empty() && output.width > 0 && output.height > 0) {
        output.mode = formatModeText(output.width, output.height, 0);
      }
      outputs.push_back(std::move(output));
    }
  }

} // namespace

namespace umbriel {

  std::filesystem::path configDirectory() {
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg != nullptr && xdg[0] != '\0') {
      return std::filesystem::path(xdg) / "umbriel";
    }
    if (const char* home = std::getenv("HOME"); home != nullptr && home[0] != '\0') {
      return std::filesystem::path(home) / ".config" / "umbriel";
    }
    return std::filesystem::path(".") / ".config" / "umbriel";
  }

  std::filesystem::path defaultConfigPath() {
    return configDirectory() / "config.toml";
  }

  std::string formatOutputMode(int width, int height, int refreshMhz) {
    return formatModeText(width, height, refreshMhz);
  }

  std::filesystem::path managedConfigPath() {
    return configDirectory() / managedFileName();
  }

  std::filesystem::path managedOutputsConfigPath() {
    return configDirectory() / managedOutputsFileName();
  }

  bool includePresent(const std::filesystem::path& configPath, std::string_view fileName) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(configPath, ec) || ec) {
      return false;
    }
    try {
      const toml::table document = toml::parse_file(configPath.string());
      const toml::node* include = document.get("include");
      if (include == nullptr || !include->is_table()) {
        return false;
      }
      const toml::node* optional = include->as_table()->get("optional");
      if (optional == nullptr || !optional->is_table()) {
        return false;
      }
      const toml::node* files = optional->as_table()->get("files");
      if (files == nullptr || !files->is_array()) {
        return false;
      }
      for (const toml::node& entry : *files->as_array()) {
        const auto value = entry.value<std::string>();
        if (value.has_value() && *value == fileName) {
          return true;
        }
      }
    } catch (const toml::parse_error&) {
      return false;
    }
    return false;
  }

  State query(const std::filesystem::path& configPath) {
    State state;
    state.configPath = configPath;
    state.managedPath = configPath.parent_path() / managedFileName();
    state.outputsPath = configPath.parent_path() / managedOutputsFileName();
    std::error_code ec;
    state.managedExists = std::filesystem::is_regular_file(state.managedPath, ec) && !ec;
    state.outputsExists = std::filesystem::is_regular_file(state.outputsPath, ec) && !ec;
    state.includePresent = includePresent(state.configPath, managedFileName());

    const command::Result versionResult = command::run({"umbriel", "--version"});
    if (versionResult.ok()) {
      state.umbrielFound = true;
      state.version = trim(versionResult.out);
    }

    const command::Result outputsResult = command::run({"umbriel", "outputs", "--json"});
    if (outputsResult.ok() && !outputsResult.out.empty()) {
      try {
        const nlohmann::json document = nlohmann::json::parse(outputsResult.out);
        if (document.is_array()) {
          parseOutputs(document, state.outputs);
          state.compositorRunning = true;
        }
      } catch (const nlohmann::json::exception&) {
        // Keep the app usable even if the compositor prints a partial response.
      }
    }

    const command::Result generalResult = command::run({"umbriel", "config", "get", "general", "--json"});
    if (generalResult.ok() && !generalResult.out.empty()) {
      try {
        const nlohmann::json document = nlohmann::json::parse(generalResult.out);
        if (const nlohmann::json* value = jsonValue(document, "value"); value != nullptr && value->is_object()) {
          General general;
          parseGeneral(*value, general);
          state.general = std::move(general);
        }
      } catch (const nlohmann::json::exception&) {
      }
    }

    const command::Result colorsResult = command::run({"umbriel", "config", "get", "colors", "--json"});
    if (colorsResult.ok() && !colorsResult.out.empty()) {
      try {
        const nlohmann::json document = nlohmann::json::parse(colorsResult.out);
        if (const nlohmann::json* value = jsonValue(document, "value"); value != nullptr && value->is_object()) {
          Colors colors;
          parseColors(*value, colors);
          state.colors = std::move(colors);
        }
      } catch (const nlohmann::json::exception&) {
        // The fallback palette covers a missing or malformed response.
      }
    }

    const command::Result cursorResult = command::run({"umbriel", "config", "get", "input.cursor", "--json"});
    if (cursorResult.ok() && !cursorResult.out.empty()) {
      try {
        const nlohmann::json document = nlohmann::json::parse(cursorResult.out);
        if (const nlohmann::json* value = jsonValue(document, "value"); value != nullptr && value->is_object()) {
          Cursor cursor;
          parseCursor(*value, cursor);
          state.cursor = std::move(cursor);
        }
      } catch (const nlohmann::json::exception&) {
      }
    }

    const command::Result cursorEffectResult =
        command::run({"umbriel", "config", "get", "effects.cursor", "--json"});
    if (cursorEffectResult.ok() && !cursorEffectResult.out.empty()) {
      try {
        const nlohmann::json document = nlohmann::json::parse(cursorEffectResult.out);
        if (const nlohmann::json* value = jsonValue(document, "value"); value != nullptr && value->is_string()) {
          state.cursorEffect = value->get<std::string>();
          state.cursorEffectKnown = true;
        }
      } catch (const nlohmann::json::exception&) {
      }
    }

    const command::Result effectsResult = command::run({"umbriel", "effects", "--json"});
    if (effectsResult.ok() && !effectsResult.out.empty()) {
      state.cursorEffectChoices = parseCursorEffectChoices(effectsResult.out);
    }

    if (state.compositorRunning) {
      const command::Result dumpResult = command::run({"umbriel", "config", "dump"});
      if (dumpResult.ok() && !dumpResult.out.empty()) {
        state.keybinds = parseKeybindsJson(dumpResult.out);
        state.keybindsLoaded = true;
      }
    }

    return state;
  }

  std::vector<Output> listOutputs(std::string* error) {
    std::vector<Output> outputs;
    const command::Result result = command::run({"umbriel", "outputs", "--json"});
    if (!result.ok() || result.out.empty()) {
      if (error != nullptr) {
        *error = trim(result.err);
        if (error->empty()) {
          *error = trim(result.out);
        }
        if (error->empty()) {
          *error = "umbriel outputs --json failed";
        }
      }
      return outputs;
    }
    try {
      const nlohmann::json document = nlohmann::json::parse(result.out);
      if (document.is_array()) {
        parseOutputs(document, outputs);
      }
    } catch (const nlohmann::json::exception& parseError) {
      if (error != nullptr) {
        *error = std::string("could not parse outputs: ") + parseError.what();
      }
      outputs.clear();
    }
    return outputs;
  }

  std::vector<LayerSurface> listLayers(std::string* error) {
    std::vector<LayerSurface> layers;
    const command::Result result = command::run({"umbriel", "layers", "--json"});
    if (!result.ok() || result.out.empty()) {
      if (error != nullptr) {
        *error = trim(result.err);
        if (error->empty()) {
          *error = "umbriel layers --json failed";
        }
      }
      return layers;
    }
    try {
      const nlohmann::json document = nlohmann::json::parse(result.out);
      const nlohmann::json* value = &document;
      if (document.is_object()) {
        const auto found = document.find("value");
        if (found == document.end() || !found->is_array()) {
          if (error != nullptr) {
            *error = "layer list has no value array";
          }
          return layers;
        }
        value = &*found;
      }
      if (!value->is_array()) {
        return layers;
      }
      for (const nlohmann::json& entry : *value) {
        if (!entry.is_object()) {
          continue;
        }
        const std::string name = jsonString(entry, "namespace");
        if (name.empty()) {
          continue;
        }
        layers.push_back(LayerSurface{
            .namespaceName = name,
            .layer = jsonString(entry, "layer"),
            .output = jsonString(entry, "output"),
        });
      }
    } catch (const nlohmann::json::exception& parseError) {
      if (error != nullptr) {
        *error = std::string("could not parse layers: ") + parseError.what();
      }
      layers.clear();
    }
    return layers;
  }

  FocusedWindowInfo focusedWindow(std::string* error) {
    FocusedWindowInfo info;
    const command::Result result = command::run({"umbriel", "focused-window", "--json"});
    if (!result.ok() || result.out.empty()) {
      if (error != nullptr) {
        *error = trim(result.err);
        if (error->empty()) {
          *error = "umbriel focused-window --json failed";
        }
      }
      return info;
    }
    try {
      const nlohmann::json document = nlohmann::json::parse(result.out);
      const nlohmann::json* value = &document;
      if (document.is_object()) {
        const auto found = document.find("value");
        if (found != document.end() && found->is_object()) {
          value = &*found;
        }
      }
      if (!value->is_object()) {
        return info;
      }
      info.appId = jsonString(*value, "app_id");
      info.title = jsonString(*value, "title");
      info.id = jsonString(*value, "id");
      info.found = !info.appId.empty() || !info.title.empty();
      if (!info.found && error != nullptr) {
        *error = "no focused window";
      }
    } catch (const nlohmann::json::exception& parseError) {
      if (error != nullptr) {
        *error = std::string("could not parse focused window: ") + parseError.what();
      }
    }
    return info;
  }

  std::vector<std::string> parseCursorEffectChoices(std::string_view json) {
    std::vector<std::string> choices;
    try {
      const nlohmann::json document = nlohmann::json::parse(json);
      if (!document.is_object()) {
        return choices;
      }
      for (const char* section : {"presets", "pools"}) {
        const auto it = document.find(section);
        if (it == document.end() || !it->is_array()) {
          continue;
        }
        for (const nlohmann::json& entry : *it) {
          if (!entry.is_object() || jsonString(entry, "kind") != "cursor") {
            continue;
          }
          const std::string name = jsonString(entry, "name");
          if (!name.empty() && std::ranges::find(choices, name) == choices.end()) {
            choices.push_back(name);
          }
        }
      }
    } catch (const nlohmann::json::exception&) {
      choices.clear();
    }
    return choices;
  }

  std::vector<Keybind> parseKeybindsJson(std::string_view json) {
    std::vector<Keybind> keybinds;
    try {
      const nlohmann::json document = nlohmann::json::parse(json);
      const auto effective = document.find("effective");
      if (effective == document.end() || !effective->is_object()) {
        return keybinds;
      }
      const auto table = effective->find("keybinds");
      if (table == effective->end() || !table->is_object()) {
        return keybinds;
      }
      keybinds.reserve(table->size());
      for (const auto& [chord, value] : table->items()) {
        Keybind entry;
        entry.chord = chord;
        if (value.is_string()) {
          entry.action = value.get<std::string>();
        } else if (value.is_object()) {
          if (const auto action = value.find("action"); action != value.end()) {
            entry.action = jsonScalarText(*action);
          } else {
            entry.action = value.dump();
          }
          for (const auto& [key, option] : value.items()) {
            if (key == "action" || option.is_null()) {
              continue;
            }
            if (!entry.options.empty()) {
              entry.options += "  ·  ";
            }
            entry.options += key + " = " + jsonScalarText(option);
          }
        } else {
          entry.action = jsonScalarText(value);
        }
        keybinds.push_back(std::move(entry));
      }
    } catch (const nlohmann::json::exception&) {
      keybinds.clear();
    }
    return keybinds;
  }

  namespace {

    std::string humanizeIdentifier(std::string_view value) {
      std::string out;
      bool capitalize = true;
      for (const char raw : value) {
        const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(raw)));
        if (c == '-' || c == '_') {
          if (!out.empty() && out.back() != ' ') {
            out += ' ';
          }
          capitalize = true;
          continue;
        }
        out += capitalize ? static_cast<char>(std::toupper(static_cast<unsigned char>(c))) : c;
        capitalize = false;
      }
      return trim(out);
    }

    std::string humanizeSpawn(std::string_view action) {
      constexpr std::string_view kPrefix = "spawn ";
      if (!action.starts_with(kPrefix)) {
        return {};
      }
      const std::string_view command = action.substr(kPrefix.size());
      static const std::unordered_map<std::string_view, std::string_view> kCommands{
          {"firefox", "Open Firefox"},
          {"discord", "Open Discord"},
          {"steam", "Open Steam"},
          {"kitty", "Open Kitty"},
          {"kitty -e btop", "Open btop"},
          {"luciole", "Open Luciole"},
          {"bijiben", "Open Bijiben"},
          {"gnome-calculator", "Open Calculator"},
          {"gnome-text-editor --new-window", "Open Text Editor"},
          {"umbriel-settings", "Open Umbriel Settings"},
          {"mic-toggle", "Toggle microphone"},
          {"color-pick", "Pick color from screen"},
          {"qr-scan", "Scan QR code"},
          {"songrec-grab", "Identify song"},
          {"ocr-grab", "Copy text from screen"},
          {"systemctl hibernate", "Hibernate"},
      };
      if (const auto found = kCommands.find(command); found != kCommands.end()) {
        return std::string(found->second);
      }
      constexpr std::string_view kNoctaliaPrefix = "noctalia msg ";
      if (command.starts_with(kNoctaliaPrefix)) {
        const std::string_view msg = command.substr(kNoctaliaPrefix.size());
        static const std::unordered_map<std::string_view, std::string_view> kNoctalia{
            {"panel-toggle launcher", "Open app launcher"},
            {"panel-toggle launcher /emo", "Open emoji picker"},
            {"panel-toggle clipboard", "Open clipboard history"},
            {"panel-toggle control-center", "Open control center"},
            {"panel-toggle control-center notifications", "Open notifications"},
            {"panel-toggle session", "Open power menu"},
            {"panel-toggle wallpaper", "Open wallpaper picker"},
            {"panel-toggle kenn/keybind-cheatsheet:cheatsheet", "Open keybind cheatsheet"},
            {"panel-toggle soul/umbriel-keybinds:panel", "Open keybind cheatsheet"},
            {"settings-toggle", "Open Noctalia Settings"},
            {"window-switcher hold", "Window switcher"},
            {"window-switcher hold reverse", "Window switcher (reverse)"},
            {"session lock", "Lock session"},
            {"session lock-and-suspend", "Lock and suspend"},
            {"screenshot-region", "Screenshot region"},
            {"screenshot-fullscreen", "Screenshot fullscreen"},
            {"screenshot-window", "Screenshot window"},
            {"volume-down", "Volume down"},
            {"volume-up", "Volume up"},
            {"volume-mute", "Mute audio"},
            {"brightness-down", "Brightness down"},
            {"brightness-up", "Brightness up"},
        };
        if (const auto found = kNoctalia.find(msg); found != kNoctalia.end()) {
          return std::string(found->second);
        }
        return "Noctalia: " + humanizeIdentifier(msg);
      }
      return "Run " + std::string(command);
    }

    int modifierRank(std::string_view token) {
      if (token == "Mod" || token == "Super") {
        return 0;
      }
      if (token == "Ctrl" || token == "Control") {
        return 1;
      }
      if (token == "Alt") {
        return 2;
      }
      if (token == "Shift") {
        return 3;
      }
      return -1;
    }

    std::vector<std::string_view> splitChord(std::string_view chord) {
      std::vector<std::string_view> tokens;
      std::size_t start = 0;
      while (start <= chord.size()) {
        const std::size_t plus = chord.find('+', start);
        const std::size_t end = plus == std::string_view::npos ? chord.size() : plus;
        if (end > start) {
          tokens.push_back(chord.substr(start, end - start));
        }
        if (plus == std::string_view::npos) {
          break;
        }
        start = plus + 1;
      }
      return tokens;
    }

    struct ParsedChord {
      std::vector<std::pair<int, std::string>> modifiers;
      std::string key;
    };

    ParsedChord parseChord(std::string_view chord) {
      ParsedChord parsed;
      for (const std::string_view token : splitChord(chord)) {
        if (const int rank = modifierRank(token); rank >= 0) {
          std::string lower(token);
          std::ranges::transform(lower, lower.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
          });
          parsed.modifiers.emplace_back(rank, std::move(lower));
        } else {
          parsed.key = std::string(token);
        }
      }
      std::ranges::sort(parsed.modifiers, [](const auto& lhs, const auto& rhs) {
        return lhs.first != rhs.first ? lhs.first < rhs.first : lhs.second < rhs.second;
      });
      return parsed;
    }

    bool naturalKeyLess(std::string_view lhs, std::string_view rhs) {
      std::size_t i = 0;
      std::size_t j = 0;
      while (i < lhs.size() && j < rhs.size()) {
        const auto lowerAt = [](std::string_view value, std::size_t index) {
          return static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(value[index])));
        };
        const bool leftDigit = std::isdigit(lowerAt(lhs, i)) != 0;
        const bool rightDigit = std::isdigit(lowerAt(rhs, j)) != 0;
        if (leftDigit && rightDigit) {
          std::size_t iEnd = i;
          std::size_t jEnd = j;
          while (iEnd < lhs.size() && std::isdigit(static_cast<unsigned char>(lhs[iEnd]))) {
            ++iEnd;
          }
          while (jEnd < rhs.size() && std::isdigit(static_cast<unsigned char>(rhs[jEnd]))) {
            ++jEnd;
          }
          std::size_t iStart = i;
          std::size_t jStart = j;
          while (iStart + 1 < iEnd && lhs[iStart] == '0') {
            ++iStart;
          }
          while (jStart + 1 < jEnd && rhs[jStart] == '0') {
            ++jStart;
          }
          const std::size_t leftLength = iEnd - iStart;
          const std::size_t rightLength = jEnd - jStart;
          if (leftLength != rightLength) {
            return leftLength < rightLength;
          }
          for (std::size_t offset = 0; offset < leftLength; ++offset) {
            if (lhs[iStart + offset] != rhs[jStart + offset]) {
              return lhs[iStart + offset] < rhs[jStart + offset];
            }
          }
          i = iEnd;
          j = jEnd;
          continue;
        }
        const unsigned char leftChar = lowerAt(lhs, i);
        const unsigned char rightChar = lowerAt(rhs, j);
        if (leftChar != rightChar) {
          return leftChar < rightChar;
        }
        ++i;
        ++j;
      }
      return lhs.size() < rhs.size();
    }

  } // namespace

  const std::vector<KeybindCategoryInfo>& keybindCategories() {
    static const std::vector<KeybindCategoryInfo> kCategories{
        {.category = KeybindCategory::Applications, .title = "Applications", .glyph = "apps"},
        {.category = KeybindCategory::Noctalia, .title = "Noctalia", .glyph = "sparkles"},
        {.category = KeybindCategory::Windows, .title = "Windows", .glyph = "window"},
        {.category = KeybindCategory::ColumnsAndTabs, .title = "Columns & tabs", .glyph = "layout"},
        {.category = KeybindCategory::Workspaces, .title = "Workspaces", .glyph = "device-desktop"},
        {.category = KeybindCategory::Tools, .title = "Tools & screenshots", .glyph = "terminal-2"},
        {.category = KeybindCategory::System, .title = "System & hardware", .glyph = "settings"},
        {.category = KeybindCategory::Other, .title = "Other", .glyph = "command"},
    };
    return kCategories;
  }

  KeybindCategory keybindCategory(const Keybind& keybind) {
    const std::string& action = keybind.action;
    if (keybind.chord.starts_with("XF86") || action == "session-quit"
        || action.starts_with("spawn systemctl ")
        || action == "spawn noctalia msg session lock"
        || action == "spawn noctalia msg session lock-and-suspend") {
      return KeybindCategory::System;
    }
    if (action.find("screenshot") != std::string::npos || action == "spawn ocr-grab"
        || action == "spawn qr-scan" || action == "spawn color-pick"
        || action == "spawn songrec-grab" || action == "spawn mic-toggle") {
      return KeybindCategory::Tools;
    }
    if (action.starts_with("spawn noctalia msg ")) {
      return KeybindCategory::Noctalia;
    }
    if (action.starts_with("spawn ")) {
      return KeybindCategory::Applications;
    }
    if (action.starts_with("column-") || action.starts_with("window-consume")
        || action.find("primary-extent") != std::string::npos) {
      return KeybindCategory::ColumnsAndTabs;
    }
    if (action.starts_with("workspace-") || action.starts_with("overview-")
        || action.find("scratchpad") != std::string::npos) {
      return KeybindCategory::Workspaces;
    }
    if (action.starts_with("window-")) {
      return KeybindCategory::Windows;
    }
    return KeybindCategory::Other;
  }

  std::string humanizeKeybindAction(std::string_view action) {
    if (const std::string spawn = humanizeSpawn(action); !spawn.empty()) {
      return spawn;
    }
    static const std::unordered_map<std::string_view, std::string_view> kActions{
        {"window-close", "Close window"},
        {"window-kill", "Force close window"},
        {"window-center", "Center floating window"},
        {"window-toggle-maximize", "Toggle maximize"},
        {"window-toggle-fullscreen", "Toggle fullscreen"},
        {"window-toggle-floating", "Toggle floating"},
        {"window-toggle-pinned", "Keep window on top"},
        {"window-toggle-scratchpad", "Toggle window scratchpad"},
        {"window-focus-left", "Focus window left"},
        {"window-focus-right", "Focus window right"},
        {"window-focus-up", "Focus window up"},
        {"window-focus-down", "Focus window down"},
        {"window-focus-last", "Focus previous window"},
        {"window-focus-switch-floating", "Switch to floating window"},
        {"window-move-left", "Move window left"},
        {"window-move-right", "Move window right"},
        {"window-move-up", "Move window up"},
        {"window-move-down", "Move window down"},
        {"window-move-to-workspace-next", "Move window to next workspace"},
        {"window-move-to-workspace-previous", "Move window to previous workspace"},
        {"column-move-to-workspace-next", "Move column to next workspace"},
        {"column-move-to-workspace-previous", "Move column to previous workspace"},
        {"config-reload", "Reload config"},
        {"cheatsheet-toggle", "Toggle keybind cheatsheet"},
        {"window-swap-left", "Swap window left"},
        {"window-swap-right", "Swap window right"},
        {"window-consume-left", "Move window into column left"},
        {"window-consume-right", "Move window into column right"},
        {"window-consume-or-expel-left", "Consume or expel window left"},
        {"window-consume-or-expel-right", "Consume or expel window right"},
        {"window-cycle-primary-extent", "Cycle column width"},
        {"window-cycle-primary-extent-back", "Cycle column width backward"},
        {"column-focus-first", "Focus first column"},
        {"column-focus-last", "Focus last column"},
        {"column-focus-tab-next", "Next tab"},
        {"column-focus-tab-previous", "Previous tab"},
        {"column-move-left", "Move column left"},
        {"column-move-right", "Move column right"},
        {"column-move-to-first", "Move column to first"},
        {"column-move-to-last", "Move column to last"},
        {"column-move-tab-next", "Move tab next"},
        {"column-move-tab-previous", "Move tab previous"},
        {"column-move-to-workspace-next", "Move column to next workspace"},
        {"column-move-to-workspace-previous", "Move column to previous workspace"},
        {"column-toggle-tabbed", "Toggle tab group"},
        {"workspace-next", "Next workspace"},
        {"workspace-previous", "Previous workspace"},
        {"workspace-focus-last", "Focus previous workspace"},
        {"workspace-move-up", "Reorder workspace up"},
        {"workspace-move-down", "Reorder workspace down"},
        {"scratchpad-toggle", "Toggle scratchpad"},
        {"overview-toggle", "Toggle overview"},
        {"overview-open", "Open overview"},
        {"session-quit", "Quit session"},
    };
    if (const auto found = kActions.find(action); found != kActions.end()) {
      return std::string(found->second);
    }
    const auto suffixAfter = [&](std::string_view prefix) -> std::string_view {
      return action.starts_with(prefix) ? action.substr(prefix.size()) : std::string_view{};
    };
    if (const std::string_view number = suffixAfter("workspace-switch "); !number.empty()) {
      return std::string("Switch to workspace ") + std::string(number);
    }
    if (const std::string_view number = suffixAfter("window-move-to-workspace "); !number.empty()) {
      return std::string("Move window to workspace ") + std::string(number);
    }
    if (const std::string_view number = suffixAfter("column-move-to-workspace "); !number.empty()) {
      return std::string("Move column to workspace ") + std::string(number);
    }
    if (const std::string_view number = suffixAfter("column-focus-tab "); !number.empty()) {
      return std::string("Focus tab ") + std::string(number);
    }
    if (action == "workspace-set-layout toggle scrolling dwindle master stacking") {
      return "Cycle workspace layout";
    }
    if (const std::string_view layout = suffixAfter("workspace-set-layout "); !layout.empty()) {
      return std::string("Use ") + std::string(layout) + " layout";
    }
    if (action.starts_with("window-modify-primary-extent ")) {
      return action.find(" +") != std::string_view::npos ? "Widen column" : "Narrow column";
    }
    return humanizeIdentifier(action);
  }

  std::vector<std::string> humanizeKeybindOptions(std::string_view options) {
    std::vector<std::string> result;
    std::size_t start = 0;
    while (start < options.size()) {
      const std::size_t dot = options.find("·", start);
      const std::size_t end = dot == std::string_view::npos ? options.size() : dot;
      const std::string part = trim(std::string(options.substr(start, end - start)));
      if (!part.empty()) {
        const std::size_t equals = part.find('=');
        if (equals == std::string::npos) {
          result.push_back(part);
        } else {
          const std::string key = trim(part.substr(0, equals));
          const std::string value = trim(part.substr(equals + 1));
          if (key == "repeat") {
            result.push_back(value == "false" ? "No repeat" : "Repeats");
          } else if (key == "allow_when_locked") {
            result.push_back(value == "true" ? "Works when locked" : "Blocked when locked");
          } else if (key == "allow_when_inhibited") {
            result.push_back(value == "true" ? "Works when inhibited" : "Blocked when inhibited");
          } else if (key == "release") {
            result.push_back(value == "true" ? "Triggers on release" : "Triggers on press");
          } else if (key == "cooldown_ms") {
            result.push_back("Cooldown " + value + " ms");
          } else if (key == "submap") {
            result.push_back("Submap: " + value);
          } else {
            result.push_back(humanizeIdentifier(key) + ": " + value);
          }
        }
      }
      if (dot == std::string_view::npos) {
        break;
      }
      start = dot + 2;
    }
    return result;
  }

  bool keybindChordLess(std::string_view lhs, std::string_view rhs) {
    const ParsedChord left = parseChord(lhs);
    const ParsedChord right = parseChord(rhs);
    if (left.modifiers.size() != right.modifiers.size()) {
      return left.modifiers.size() < right.modifiers.size();
    }
    if (left.modifiers != right.modifiers) {
      return left.modifiers < right.modifiers;
    }
    if (left.key != right.key) {
      return naturalKeyLess(left.key, right.key);
    }
    return lhs < rhs;
  }

} // namespace umbriel
