#pragma once

#include "core/storage/apply.h"

#include <filesystem>
#include <string>
#include <vector>

namespace trial {

  struct ArmResult {
    bool ok = false;
    std::string error;
    std::filesystem::path tokenPath;
    long long deadlineEpochMs = 0;
    std::string id;
  };

  struct Pending {
    bool active = false;
    std::string id;
    std::filesystem::path tokenPath;
    long long deadlineEpochMs = 0;
  };

  struct Outcome {
    bool ended = false;
    bool restored = false;
    bool kept = false;
    std::string reason;
  };

  [[nodiscard]] std::filesystem::path tokenPath();
  [[nodiscard]] std::filesystem::path resultPath();

  // Snapshots the current files (and config path), writes the trial token and
  // starts the detached watcher unless spawnWatcher is false.
  [[nodiscard]] ArmResult arm(
      const std::filesystem::path& configPath,
      const std::vector<settings::ManagedFileContent>& files,
      int seconds,
      bool spawnWatcher = true
  );

  // Stop the pending countdown without restoring, keeping the tried files.
  [[nodiscard]] bool keep(std::string_view id, std::string* error = nullptr);

  // Claim the token and restore all snapshotted files immediately.
  [[nodiscard]] bool restoreNow(std::string_view id, std::string* error = nullptr);

  // Restore after a failed publish (only if the token is still this trial).
  [[nodiscard]] bool abandon(std::string_view id);

  [[nodiscard]] Pending pending(const std::filesystem::path& configPath);
  [[nodiscard]] Outcome outcome(std::string_view id);

  // Entry point for the detached `--watch-trial <token>` child.
  [[nodiscard]] int watch(const std::filesystem::path& tokenFile);

} // namespace trial
