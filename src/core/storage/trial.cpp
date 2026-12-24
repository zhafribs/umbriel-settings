#include "core/storage/trial.h"

#include "core/log.h"
#include "core/storage/apply.h"
#include "core/storage/file_io.h"
#include "core/system/command.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <format>
#include <fstream>
#include <string>
#include <string_view>
#include <sys/wait.h>
#include <system_error>
#include <thread>
#include <unistd.h>

namespace {

  constexpr Logger kLog("trial");

  long long nowEpochMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch()
    )
        .count();
  }

  bool readJsonFile(const std::filesystem::path& path, nlohmann::json& output) {
    std::string text;
    if (!files::readText(path, text, nullptr)) {
      return false;
    }
    try {
      output = nlohmann::json::parse(text);
    } catch (const nlohmann::json::exception&) {
      return false;
    }
    return output.is_object();
  }

  bool writeJsonFile(const std::filesystem::path& path, const nlohmann::json& value, std::string& error) {
    if (!files::writeTextAtomic(path, value.dump(), &error)) {
      return false;
    }
    std::error_code ec;
    std::filesystem::permissions(
        path, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
        std::filesystem::perm_options::replace, ec
    );
    return true;
  }

  bool readToken(const std::filesystem::path& tokenFile, nlohmann::json& token) {
    if (!readJsonFile(tokenFile, token)) {
      return false;
    }
    return token.contains("id") && token["id"].is_string() && token.contains("deadline_ms");
  }

  bool restoreFiles(const nlohmann::json& token, std::string& error) {
    if (!token.contains("files") || !token["files"].is_array()) {
      error = "trial token has no file snapshot";
      return false;
    }
    for (const nlohmann::json& entry : token["files"]) {
      if (!entry.is_object() || !entry.contains("path") || !entry["path"].is_string()) {
        continue;
      }
      const std::filesystem::path path(entry["path"].get<std::string>());
      const bool existed = entry.value("existed", false);
      if (existed) {
        const std::string content = entry.value("content", std::string{});
        if (!files::writeTextAtomic(path, content, &error)) {
          return false;
        }
      } else {
        std::error_code ec;
        std::filesystem::remove(path, ec);
      }
    }
    return true;
  }

  void writeOutcome(const nlohmann::json& token, bool restored, const std::string& reason) {
    if (!token.contains("result") || !token["result"].is_string()) {
      return;
    }
    nlohmann::json result{
        {"id", token.value("id", std::string{})},
        {"restored", restored},
        {"reason", reason},
        {"at_ms", nowEpochMs()},
    };
    std::string error;
    (void)writeJsonFile(std::filesystem::path(token["result"].get<std::string>()), result, error);
  }

  bool claimToken(const std::filesystem::path& path, std::string_view id, nlohmann::json& token, std::string& error) {
    if (!readToken(path, token)) {
      error = "no active trial";
      return false;
    }
    if (token.value("id", std::string{}) != id) {
      error = "trial was replaced by another attempt";
      return false;
    }
    std::error_code ec;
    std::filesystem::remove(path, ec);
    if (ec) {
      error = "could not claim trial token: " + ec.message();
      return false;
    }
    return true;
  }

  void notifyReload() {
    const command::Result result = command::run({"umbriel", "msg", "config-reload"}, std::chrono::seconds(10));
    if (!result.ok()) {
      kLog.warn("trial restored files, but config-reload failed");
    }
  }

  bool spawnWatcher(const std::filesystem::path& tokenFile, std::string& error) {
    std::error_code ec;
    const std::filesystem::path self = std::filesystem::read_symlink("/proc/self/exe", ec);
    if (ec || self.empty()) {
      error = "could not locate the running executable: " + ec.message();
      return false;
    }
    const pid_t first = ::fork();
    if (first < 0) {
      error = std::string("fork failed: ") + std::strerror(errno);
      return false;
    }
    if (first == 0) {
      if (::setsid() < 0) {
        _exit(1);
      }
      const pid_t second = ::fork();
      if (second != 0) {
        _exit(second < 0 ? 1 : 0);
      }
      const int devNull = ::open("/dev/null", O_RDWR);
      if (devNull >= 0) {
        (void)::dup2(devNull, STDIN_FILENO);
        (void)::dup2(devNull, STDOUT_FILENO);
        (void)::dup2(devNull, STDERR_FILENO);
        if (devNull > STDERR_FILENO) {
          (void)::close(devNull);
        }
      }
      const std::string selfText = self.string();
      const std::string tokenText = tokenFile.string();
      ::execl(selfText.c_str(), selfText.c_str(), "--watch-trial", tokenText.c_str(), static_cast<char*>(nullptr));
      _exit(127);
    }
    int status = 0;
    while (::waitpid(first, &status, 0) < 0 && errno == EINTR) {
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
      error = "watcher process failed to detach";
      return false;
    }
    return true;
  }

} // namespace

namespace trial {

  std::filesystem::path tokenPath() { return files::stateDirectory() / "trial.json"; }
  std::filesystem::path resultPath() { return files::stateDirectory() / "trial.result.json"; }

  ArmResult arm(
      const std::filesystem::path& configPath, const std::vector<settings::ManagedFileContent>& files, int seconds,
      bool spawnWatcherFlag
  ) {
    ArmResult outcome;
    const auto path = tokenPath();
    nlohmann::json existing;
    if (readToken(path, existing) && existing.value("id", std::string{}) != "") {
      const long long deadline = existing.value("deadline_ms", 0LL);
      if (nowEpochMs() < deadline) {
        outcome.error = "another trial is already waiting for an answer";
        return outcome;
      }
      std::error_code ec;
      std::filesystem::remove(path, ec);
    }

    std::vector<std::filesystem::path> targets;
    targets.push_back(configPath);
    for (const settings::ManagedFileContent& file : files) {
      if (std::ranges::find(targets, file.path) == targets.end()) {
        targets.push_back(file.path);
      }
    }

    nlohmann::json snapshots = nlohmann::json::array();
    for (const std::filesystem::path& target : targets) {
      std::error_code ec;
      const bool existed = std::filesystem::is_regular_file(target, ec) && !ec;
      nlohmann::json entry{
          {"path", target.string()},
          {"existed", existed},
      };
      if (existed) {
        std::string content;
        if (!files::readText(target, content, &outcome.error)) {
          return outcome;
        }
        entry["content"] = std::move(content);
      }
      snapshots.push_back(std::move(entry));
    }

    const long long deadline = nowEpochMs() + static_cast<long long>(std::max(1, seconds)) * 1000LL;
    std::string id = std::format("{}-{}", ::getpid(), nowEpochMs());
    nlohmann::json token{
        {"id", id},
        {"config", configPath.string()},
        {"deadline_ms", deadline},
        {"result", resultPath().string()},
        {"files", snapshots},
    };

    std::string error;
    std::error_code ec;
    std::filesystem::create_directories(files::stateDirectory(), ec);
    if (ec) {
      outcome.error = "could not create trial directory: " + ec.message();
      return outcome;
    }
    if (!writeJsonFile(path, token, error)) {
      outcome.error = error;
      return outcome;
    }
    std::filesystem::remove(resultPath(), ec);

    if (spawnWatcherFlag && !spawnWatcher(path, outcome.error)) {
      std::filesystem::remove(path, ec);
      outcome.error = "automatic rollback watcher could not start: " + outcome.error;
      return outcome;
    }

    outcome.ok = true;
    outcome.tokenPath = path;
    outcome.deadlineEpochMs = deadline;
    outcome.id = std::move(id);
    return outcome;
  }

  bool keep(std::string_view id, std::string* error) {
    const auto path = tokenPath();
    nlohmann::json token;
    if (!readToken(path, token)) {
      return false;
    }
    if (token.value("id", std::string{}) != id) {
      if (error != nullptr) {
        *error = "trial was already ended";
      }
      return false;
    }
    std::error_code ec;
    std::filesystem::remove(path, ec);
    writeOutcome(token, false, "kept");
    return true;
  }

  bool restoreNow(std::string_view id, std::string* error) {
    std::string localError;
    nlohmann::json token;
    if (!claimToken(tokenPath(), id, token, localError)) {
      if (error != nullptr) {
        *error = localError;
      }
      return false;
    }
    if (!restoreFiles(token, localError)) {
      if (error != nullptr) {
        *error = localError;
      }
      writeOutcome(token, false, localError);
      return false;
    }
    notifyReload();
    writeOutcome(token, true, "go-back");
    return true;
  }

  bool abandon(std::string_view id) {
    const auto path = tokenPath();
    nlohmann::json token;
    if (!readToken(path, token) || token.value("id", std::string{}) != id) {
      return false;
    }
    std::error_code ec;
    std::filesystem::remove(path, ec);
    return true;
  }

  Pending pending(const std::filesystem::path& configPath) {
    Pending state;
    nlohmann::json token;
    if (!readToken(tokenPath(), token)) {
      return state;
    }
    if (token.value("config", std::string{}) != configPath.string()) {
      return state;
    }
    const long long deadline = token.value("deadline_ms", 0LL);
    if (nowEpochMs() >= deadline) {
      return state;
    }
    state.active = true;
    state.id = token.value("id", std::string{});
    state.tokenPath = tokenPath();
    state.deadlineEpochMs = deadline;
    return state;
  }

  Outcome outcome(std::string_view id) {
    Outcome result;
    nlohmann::json document;
    if (!readJsonFile(resultPath(), document)) {
      // Token gone without a result file: the watcher may still be finishing.
      if (!readToken(tokenPath(), document)) {
        result.ended = true;
      }
      return result;
    }
    if (document.value("id", std::string{}) != id) {
      return result;
    }
    result.ended = true;
    result.restored = document.value("restored", false);
    result.reason = document.value("reason", std::string{});
    result.kept = result.reason == "kept";
    return result;
  }

  int watch(const std::filesystem::path& tokenFile) {
    nlohmann::json token;
    if (!readToken(tokenFile, token)) {
      return 0;
    }
    const std::string id = token.value("id", std::string{});
    const long long deadline = token.value("deadline_ms", 0LL);
    while (nowEpochMs() < deadline) {
      const long long remaining = deadline - nowEpochMs();
      std::this_thread::sleep_for(std::chrono::milliseconds(std::min<long long>(remaining, 500LL)));
    }
    nlohmann::json current;
    if (!readToken(tokenFile, current) || current.value("id", std::string{}) != id) {
      return 0;
    }
    std::error_code ec;
    std::filesystem::remove(tokenFile, ec);
    std::string error;
    if (!restoreFiles(current, error)) {
      writeOutcome(current, false, error.empty() ? "restore failed" : error);
      return 1;
    }
    notifyReload();
    writeOutcome(current, true, "timeout");
    return 0;
  }

} // namespace trial
