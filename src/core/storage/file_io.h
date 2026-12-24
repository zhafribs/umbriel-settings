#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace files {

  [[nodiscard]] bool readText(const std::filesystem::path& path, std::string& out, std::string* error = nullptr);
  [[nodiscard]] bool writeTextAtomic(
      const std::filesystem::path& path, std::string_view content, std::string* error = nullptr
  );

  [[nodiscard]] std::filesystem::path stateDirectory();
  [[nodiscard]] std::filesystem::path backupDirectory();
  // Copies an existing file into the state backup directory. Returns the
  // backup path, or an empty path when the source does not exist. Best effort:
  // an unwritable backup directory must not block a settings write.
  [[nodiscard]] std::filesystem::path backupFile(const std::filesystem::path& path);

  struct BackupInfo {
    std::filesystem::path path;
    std::filesystem::path target;
    std::uintmax_t size = 0;
  };

  [[nodiscard]] std::vector<BackupInfo> listBackups();
  [[nodiscard]] bool restoreBackup(const std::filesystem::path& backup, std::string* error = nullptr);
  [[nodiscard]] bool deleteBackup(const std::filesystem::path& backup, std::string* error = nullptr);

} // namespace files
