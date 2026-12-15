#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace settings {

  struct ManagedFileContent {
    std::filesystem::path path;
    std::string content;
  };

  struct ApplyResult {
    bool ok = false;
    std::string error;
    bool includeChanged = false;
    bool managedWritten = false;
    bool reloadFailed = false;
  };

  // Validates candidate content against a temporary wrapper that includes all
  // candidate files. Live config and managed files are never touched.
  [[nodiscard]] ApplyResult validateManagedFiles(
      const std::filesystem::path& configPath, const std::vector<ManagedFileContent>& files
  );

  // Validates `content` against a temporary candidate and wrapper. Live config
  // and managed files are never touched.
  [[nodiscard]] ApplyResult validateManagedSettings(
      const std::filesystem::path& configPath, const std::filesystem::path& managedPath, const std::string& content
  );

  // Publishes already-validated files: backups, managed files, optional
  // includes, and an optional single Umbriel reload.
  [[nodiscard]] ApplyResult publishManagedFiles(
      const std::filesystem::path& configPath, const std::vector<ManagedFileContent>& files, bool reload = true
  );

  // Publishes already-validated content: backups, managed file, optional
  // include, and an optional Umbriel reload.
  [[nodiscard]] ApplyResult publishManagedSettings(
      const std::filesystem::path& configPath, const std::filesystem::path& managedPath, const std::string& content,
      bool reload = true
  );

  // Convenience wrapper: validate first, then publish.
  [[nodiscard]] ApplyResult applyManagedSettings(
      const std::filesystem::path& configPath, const std::filesystem::path& managedPath, const std::string& content,
      bool reload = true
  );

} // namespace settings
