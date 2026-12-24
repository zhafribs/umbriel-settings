#include "app/palette.h"
#include "core/storage/apply.h"
#include "core/system/command.h"
#include "core/storage/file_io.h"
#include "core/storage/include_manager.h"
#include "core/storage/settings_store.h"
#include "core/storage/trial.h"
#include "core/system/umbriel.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <toml++/toml.hpp>
#include <unistd.h>

#include "test_support.h"

namespace {

  using test_support::expect;

  bool includesFile(std::string_view text, std::string_view fileName) {
    try {
      const toml::table document = toml::parse(text);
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

  void testIncludeEditor() {
    std::string error;
    bool changed = false;

    {
      std::string text = "# user comment\n[include.optional]\nfiles = [\"noctalia.toml\"]\n";
      expect(config_edit::ensureOptionalIncludeText(text, "umbriel-settings.toml", changed, error), "inline include edit");
      expect(changed, "inline include changed");
      expect(text.find("# user comment") != std::string::npos, "inline include preserves comments");
      expect(includesFile(text, "umbriel-settings.toml"), "inline include contains new file");
      expect(includesFile(text, "noctalia.toml"), "inline include keeps old file");
    }

    {
      std::string text =
          "[include.optional]\nfiles = [\n  \"noctalia.toml\"\n]\n";
      expect(
          config_edit::ensureOptionalIncludeText(text, "umbriel-settings.toml", changed, error),
          "multiline include edit"
      );
      expect(includesFile(text, "umbriel-settings.toml"), "multiline include contains new file");
      expect(includesFile(text, "noctalia.toml"), "multiline include keeps old file");
    }

    {
      std::string text = "[include.optional]\nfiles = []\n";
      expect(config_edit::ensureOptionalIncludeText(text, "umbriel-settings.toml", changed, error), "empty include edit");
      expect(changed, "empty include changed");
      expect(includesFile(text, "umbriel-settings.toml"), "empty include contains new file");
    }

    {
      std::string text = "[include.optional]\nfiles = [\"umbriel-settings.toml\"]\n";
      expect(
          config_edit::ensureOptionalIncludeText(text, "umbriel-settings.toml", changed, error),
          "already-present include edit"
      );
      expect(!changed, "already-present include is unchanged");
    }

    {
      std::string text = "[general]\nshow_cheatsheet = true\n";
      expect(config_edit::ensureOptionalIncludeText(text, "umbriel-settings.toml", changed, error), "append include table");
      expect(changed, "append include changed");
      expect(includesFile(text, "umbriel-settings.toml"), "appended include contains new file");
    }
  }

  void testStore(const std::filesystem::path& directory) {
    const std::filesystem::path path = directory / "store.toml";
    {
      std::ofstream out(path);
      out << "[appearance]\ncorner_radius = 12\n";
    }

    settings::Store store(path);
    std::string error;
    expect(store.load(&error), "store loads");
    expect(store.get("appearance.corner_radius") != nullptr, "store reads existing key");
    store.setBool("general.xwayland", false);
    store.setString("general.mod_key", "Super");
    store.setStringArray("general.autostart", {"noctalia", "kitty"});
    store.setDouble("output.eDP-1.scale", 1.25);
    store.setIntArray("output.eDP-1.position", {100, -20});
    expect(store.dirty(), "store marks edits dirty");
    expect(store.save(&error), "store saves");

    settings::Store reloaded(path);
    expect(reloaded.load(&error), "reloaded store loads");
    const toml::node* xwayland = reloaded.get("general.xwayland");
    expect(xwayland != nullptr && xwayland->value<bool>().value_or(true) == false, "store round-trips booleans");
    const toml::node* modKey = reloaded.get("general.mod_key");
    expect(modKey != nullptr && modKey->value<std::string>().value_or("") == "Super", "store round-trips strings");
    const toml::node* autostart = reloaded.get("general.autostart");
    expect(autostart != nullptr && autostart->is_array() && autostart->as_array()->size() == 2, "store round-trips arrays");
    const toml::node* scale = reloaded.get("output.eDP-1.scale");
    expect(
        scale != nullptr && scale->value<double>().value_or(0.0) == 1.25,
        "store round-trips floating-point values"
    );
    const toml::node* position = reloaded.get("output.eDP-1.position");
    expect(
        position != nullptr && position->is_array() && position->as_array()->size() == 2,
        "store round-trips integer arrays"
    );

    expect(reloaded.remove("appearance.corner_radius"), "store removes a key");
    expect(reloaded.save(&error), "store saves after removal");
    expect(!reloaded.contains("appearance.corner_radius"), "store removal persists");

    settings::Store draftStore(path);
    expect(draftStore.loadText("[appearance]\ncorner_radius = 18\n", &error), "store loads draft text");
    expect(draftStore.dirty(), "draft text marks the store dirty");
    expect(
        draftStore.get("appearance.corner_radius") != nullptr
            && draftStore.get("appearance.corner_radius")->value<int>().value_or(0) == 18,
        "draft text populates the store"
    );
  }

  void testBackupCollision(const std::filesystem::path& directory) {
    const std::filesystem::path first = directory / "backup" / "gtk-3.0" / "settings.ini";
    const std::filesystem::path second = directory / "backup" / "gtk-4.0" / "settings.ini";
    std::filesystem::create_directories(first.parent_path());
    std::filesystem::create_directories(second.parent_path());
    {
      std::ofstream out(first);
      out << "first\n";
    }
    {
      std::ofstream out(second);
      out << "second\n";
    }

    const std::filesystem::path firstBackup = files::backupFile(first);
    const std::filesystem::path secondBackup = files::backupFile(second);
    expect(!firstBackup.empty() && !secondBackup.empty(), "same-basename files are backed up");
    expect(firstBackup != secondBackup, "same-basename backups have distinct paths");

    std::string firstText;
    std::string secondText;
    expect(files::readText(firstBackup, firstText, nullptr) && firstText == "first\n", "first backup content");
    expect(files::readText(secondBackup, secondText, nullptr) && secondText == "second\n", "second backup content");
  }

  void testApplySplit(const std::filesystem::path& directory) {
    if (!command::exists("umbriel")) {
      std::cerr << "SKIP: apply split test (umbriel is not on PATH)\n";
      return;
    }

    const std::filesystem::path config = directory / "split-config.toml";
    const std::filesystem::path managed = directory / "split-managed.toml";
    const std::string configText = "[include.optional]\nfiles = [\"split-managed.toml\"]\n";
    const std::string managedText = "[general]\nxwayland = true\n";
    {
      std::ofstream out(config);
      out << configText;
    }
    {
      std::ofstream out(managed);
      out << managedText;
    }

    const settings::ApplyResult invalid = settings::validateManagedSettings(
        config, managed, "[output.DP-1]\nworkspaces = 4\nmin_workspaces = 6\n"
    );
    expect(!invalid.ok, "invalid candidate is rejected by validation");
    expect(!invalid.error.empty(), "invalid candidate reports an error");
    std::string managedAfter;
    std::string configAfter;
    expect(
        files::readText(managed, managedAfter, nullptr) && managedAfter == managedText,
        "invalid candidate leaves managed file untouched"
    );
    expect(
        files::readText(config, configAfter, nullptr) && configAfter == configText,
        "invalid candidate leaves config untouched"
    );
    expect(!std::filesystem::exists(directory / ".umbriel-settings.validate.toml"), "validation wrapper is removed");
    expect(!std::filesystem::exists(directory / ".split-managed.toml.candidate"), "candidate file is removed");

    const settings::ApplyResult valid =
        settings::validateManagedSettings(config, managed, "[general]\nxwayland = false\n");
    expect(valid.ok, "valid candidate passes validation");
    expect(
        files::readText(managed, managedAfter, nullptr) && managedAfter == managedText,
        "validation leaves managed file untouched"
    );
    expect(
        files::readText(config, configAfter, nullptr) && configAfter == configText,
        "validation leaves config untouched"
    );
  }

  void testNoctaliaPalette() {
    std::string json = "{";
    bool first = true;
    for (const ColorRoleToken& entry : kColorRoleTokens) {
      json += first ? "" : ",";
      first = false;
      json += "\"" + std::string(entry.token) + "\":\"#112233\"";
    }
    json += "}";
    const auto parsed = app::parseNoctaliaPalette(json);
    expect(parsed.has_value(), "complete Noctalia palette parses");
    if (parsed.has_value()) {
      const Color expected = hex("#112233");
      for (const Color Palette::* field : {
               &Palette::primary,
               &Palette::onPrimary,
               &Palette::tertiaryContainer,
               &Palette::surface,
               &Palette::surfaceContainerHighest,
               &Palette::outlineVariant,
               &Palette::hover,
               &Palette::onHover,
           }) {
        expect((*parsed).*field == expected, "palette role matches JSON token");
      }
    }
    std::string missing = json;
    missing.erase(missing.find(",\"on_hover\""));
    expect(!app::parseNoctaliaPalette(missing).has_value(), "incomplete palette is rejected");
    expect(!app::parseNoctaliaPalette("not json").has_value(), "invalid palette JSON is rejected");
  }

  void testKeybindParsing() {
    const std::vector<umbriel::Keybind> parsed = umbriel::parseKeybindsJson(R"({
      "effective": {
        "keybinds": {
          "Mod+T": {"action": "spawn kitty", "repeat": false, "allow_when_inhibited": true},
          "Mod+Q": "window-close"
        }
      }
    })");
    expect(parsed.size() == 2, "keybind parser keeps both entries");
    if (parsed.size() == 2) {
      expect(parsed[0].chord == "Mod+Q" && parsed[0].action == "window-close", "string keybind parses");
      expect(parsed[1].chord == "Mod+T" && parsed[1].action == "spawn kitty", "object keybind action parses");
      expect(
          parsed[1].options == "allow_when_inhibited = true  ·  repeat = false",
          "object keybind options parse"
      );
    }
    expect(umbriel::parseKeybindsJson("not json").empty(), "invalid config dump is ignored");
    expect(umbriel::parseKeybindsJson(R"({"effective": {}})").empty(), "missing keybinds table is empty");
  }

  void testCursorEffectChoices() {
    const std::vector<std::string> choices = umbriel::parseCursorEffectChoices(
        R"({"cursor":{"name":"trail"},"presets":[{"name":"glow","kind":"cursor"},{"name":"pulse","kind":"border"},{"name":"trail","kind":"cursor"},{"name":"glow","kind":"cursor"}],"pools":[{"name":"tails","kind":"cursor"},{"name":"windows","kind":"window"}]})"
    );
    expect(
        choices == std::vector<std::string>{"glow", "trail", "tails"},
        "cursor effect choices keep cursor presets and pools"
    );
    expect(umbriel::parseCursorEffectChoices("not json").empty(), "bad effects JSON yields no choices");
    expect(umbriel::parseCursorEffectChoices(R"({"presets":[]})").empty(), "empty effects list has no choices");
  }

  void testKeybindDisplay() {
    using umbriel::KeybindCategory;

    expect(
        umbriel::keybindCategory({"Mod+B", "spawn firefox", ""}) == KeybindCategory::Applications,
        "app spawn is categorized under applications"
    );
    expect(
        umbriel::keybindCategory({"Mod+V", "spawn noctalia msg panel-toggle clipboard", ""})
            == KeybindCategory::Noctalia,
        "Noctalia panel command is categorized under Noctalia"
    );
    expect(
        umbriel::keybindCategory({"Mod+Shift+H", "spawn systemctl hibernate", ""}) == KeybindCategory::System,
        "system command is categorized under system"
    );
    expect(
        umbriel::keybindCategory({"Print", "spawn noctalia msg screenshot-region", ""}) == KeybindCategory::Tools,
        "screenshot command is categorized under tools"
    );
    expect(
        umbriel::keybindCategory({"Mod+Q", "window-close", ""}) == KeybindCategory::Windows,
        "window command is categorized under windows"
    );
    expect(
        umbriel::keybindCategory({"Mod+G", "column-toggle-tabbed", ""}) == KeybindCategory::ColumnsAndTabs,
        "column command is categorized under columns and tabs"
    );
    expect(
        umbriel::keybindCategory({"Mod+O", "overview-toggle", ""}) == KeybindCategory::Workspaces,
        "overview command is categorized under workspaces"
    );
    expect(
        umbriel::keybindCategory({"Mod+Alt+Space", "scratchpad-toggle", ""}) == KeybindCategory::Workspaces,
        "scratchpad command is categorized under workspaces"
    );
    expect(
        umbriel::keybindCategory({"XF86AudioMute", "spawn noctalia msg volume-mute", ""}) == KeybindCategory::System,
        "hardware media key is categorized under system and hardware"
    );

    expect(
        umbriel::humanizeKeybindAction("window-toggle-fullscreen") == "Toggle fullscreen",
        "window action is humanized"
    );
    expect(
        umbriel::humanizeKeybindAction("spawn noctalia msg panel-toggle launcher /emo")
            == "Open emoji picker",
        "Noctalia command is humanized"
    );
    expect(
        umbriel::humanizeKeybindAction("workspace-switch 3") == "Switch to workspace 3",
        "workspace number action is humanized"
    );
    expect(
        umbriel::humanizeKeybindAction("spawn custom-tool --flag") == "Run custom-tool --flag",
        "unknown spawn command falls back clearly"
    );
    expect(umbriel::humanizeKeybindAction("spawn steam") == "Open Steam", "Steam command is humanized");

    const std::vector<std::string> options =
        umbriel::humanizeKeybindOptions("allow_when_locked = true  ·  repeat = false");
    expect(
        options == std::vector<std::string>{"Works when locked", "No repeat"},
        "keybind options are humanized"
    );

    expect(umbriel::keybindChordLess("Mod+B", "Mod+T"), "same modifiers sort by key");
    expect(umbriel::keybindChordLess("Mod+Shift+1", "Mod+Shift+2"), "numbered chords sort naturally");
    expect(umbriel::keybindChordLess("Mod+Shift+1", "Mod+Shift+Alt+1"), "fewer modifiers sort first");
    expect(umbriel::keybindChordLess("Mod+T", "Mod+Ctrl+D"), "plain Mod chords sort before combos");
    expect(umbriel::keybindChordLess("Mod+Shift+2", "Mod+Shift+10"), "key numbers sort numerically");
  }

  void testBackupRestore(const std::filesystem::path& directory) {
    const std::filesystem::path target = directory / "backup-restore" / "sample.toml";
    std::filesystem::create_directories(target.parent_path());
    {
      std::ofstream out(target);
      out << "before = 1\n";
    }
    const std::filesystem::path backup = files::backupFile(target);
    expect(!backup.empty(), "backup created for restore test");
    {
      std::ofstream out(target);
      out << "after = 2\n";
    }
    bool found = false;
    for (const files::BackupInfo& info : files::listBackups()) {
      if (info.path == backup && info.target == target) {
        found = true;
      }
    }
    expect(found, "backup list reports target metadata");
    std::string error;
    expect(files::restoreBackup(backup, &error), "backup restores: " + error);
    std::string restored;
    expect(files::readText(target, restored), "restored target is readable");
    expect(restored == "before = 1\n", "backup restores previous content");
    expect(files::deleteBackup(backup, &error), "backup deletes: " + error);
    expect(!std::filesystem::exists(backup), "deleted backup is gone");
    expect(!files::restoreBackup(directory / "not-a-backup.bak", &error), "outside backups are refused");
  }

  void testTrial(const std::filesystem::path& directory) {
    const std::filesystem::path config = directory / "trial-config.toml";
    const std::filesystem::path managed = directory / "trial-outputs.toml";
    {
      std::ofstream out(config);
      out << "[include.optional]\nfiles = [\"trial-outputs.toml\"]\n";
    }
    {
      std::ofstream out(managed);
      out << "[output.eDP-1]\nscale = 1.0\n";
    }

    const trial::ArmResult armed = trial::arm(
        config, {{.path = managed, .content = "[output.eDP-1]\nscale = 1.5\n"}}, 60, false
    );
    expect(armed.ok, "trial arms snapshot without spawning watcher: " + armed.error);
    expect(std::filesystem::exists(trial::tokenPath()), "trial writes a token");

    {
      std::ofstream out(managed);
      out << "[output.eDP-1]\nscale = 1.5\n";
    }
    expect(trial::pending(config).active, "trial is reported pending for its config");

    std::string error;
    expect(trial::restoreNow(armed.id, &error), "trial restores immediately: " + error);
    std::string restored;
    expect(files::readText(managed, restored), "trial managed file is readable");
    expect(restored.find("scale = 1.0") != std::string::npos, "trial restores the previous content");
    expect(!std::filesystem::exists(trial::tokenPath()), "trial consumes its token");

    const trial::Outcome outcome = trial::outcome(armed.id);
    expect(outcome.ended && outcome.restored, "trial records a restored outcome");

    const trial::ArmResult kept = trial::arm(
        config, {{.path = managed, .content = "[output.eDP-1]\nscale = 2.0\n"}}, 60, false
    );
    expect(kept.ok, "second trial arms");
    expect(trial::keep(kept.id, &error), "trial can be kept");
    expect(!std::filesystem::exists(trial::tokenPath()), "keeping removes the token");
    expect(!trial::pending(config).active, "kept trial is no longer pending");
  }

  void testApply(const std::filesystem::path& directory) {
    if (!command::exists("umbriel")) {
      std::cerr << "SKIP: apply test (umbriel is not on PATH)\n";
      return;
    }

    const std::filesystem::path config = directory / "config.toml";
    const std::filesystem::path managed = directory / "umbriel-settings.toml";
    std::ofstream out(config);
    out << "[general]\nxwayland = true\n\n[include.optional]\nfiles = [\"noctalia.toml\"]\n";
    out.close();

    const std::string content = "# candidate\n[general]\nxwayland = false\n";
    const settings::ApplyResult result = settings::applyManagedSettings(config, managed, content, false);
    expect(result.ok, "apply validates and saves: " + result.error);
    expect(result.includeChanged, "apply reports the include change");

    std::string text;
    expect(files::readText(config, text), "apply leaves a readable config");
    expect(includesFile(text, "umbriel-settings.toml"), "apply adds the managed include");
    expect(std::filesystem::is_regular_file(managed), "apply writes the managed file");

    std::string settingsText;
    expect(files::readText(managed, settingsText), "apply output is readable");
    expect(settingsText.find("xwayland = false") != std::string::npos, "apply writes the candidate content");
  }

} // namespace

int main() {
  const std::filesystem::path root =
      std::filesystem::temp_directory_path() / ("umbriel-settings-test-" + std::to_string(::getpid()));
  std::filesystem::remove_all(root);
  std::filesystem::create_directories(root);
  const std::string state = (root / "state").string();
  (void)::setenv("XDG_STATE_HOME", state.c_str(), 1);

  testIncludeEditor();
  testStore(root);
  testBackupCollision(root);
  testNoctaliaPalette();
  testKeybindParsing();
  testCursorEffectChoices();
  testKeybindDisplay();
  testBackupRestore(root);
  testTrial(root);
  testApplySplit(root);
  testApply(root);

  std::filesystem::remove_all(root);
  const int rc = test_support::finish();
  if (rc == 0) {
    std::cout << "all core tests passed\n";
  }
  return rc;
}
