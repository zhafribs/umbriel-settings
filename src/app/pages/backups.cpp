#include "app/window_internal.h"

#include <chrono>
#include <ctime>
#include <format>
#include <iomanip>
#include <sstream>
#include <vector>

using namespace settings_ui;

namespace {

  std::string formatBytes(std::uintmax_t bytes) {
    if (bytes < 1024) {
      return std::format("{} B", bytes);
    }
    if (bytes < 1024 * 1024) {
      return std::format("{:.1f} KB", static_cast<double>(bytes) / 1024.0);
    }
    return std::format("{:.1f} MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
  }

} // namespace

std::unique_ptr<Node> SettingsWindow::buildBackupsPage(Renderer& renderer, float scale, Flex& header) {
  (void)renderer;
  auto page = ui::column({
      .align = FlexAlign::Stretch,
      .gap = Style::spaceMd * scale,
  });
  addGeneralNotice(header, scale);
  header.addChild(buildPageHero(
      "history", "Backups",
      "Timestamped snapshots taken before each save. Restore one to bring that file back, or delete old snapshots.",
      scale
  ));
  const std::vector<files::BackupInfo> backups = files::listBackups();
  auto summary = ui::row({
      .align = FlexAlign::Center,
      .gap = Style::spaceSm * scale,
      .fillWidth = true,
  });
  summary->addChild(makeLabel(
      backups.empty() ? "No backups yet" : std::format("{} backup{}", backups.size(), backups.size() == 1 ? "" : "s"),
      Style::fontSizeBody * scale, colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
  ));
  summary->addChild(ui::spacer());
  summary->addChild(makeLabel(
      files::backupDirectory().string(), Style::fontSizeMini * scale,
      colorSpecFromRole(ColorRole::OnSurfaceVariant)
  ));
  page->addChild(std::move(summary));

  if (backups.empty()) {
    page->addChild(makeLabel(
        "Backups appear here after settings are applied or a config file is updated.",
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    return page;
  }

  for (const files::BackupInfo& backup : backups) {
    const bool confirmingDelete = !m_pendingDeleteBackup.empty() && m_pendingDeleteBackup == backup.path;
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
        .gap = Style::spaceSm * scale,
        .fillWidth = true,
    });
    titleRow->addChild(makeLabel(
        backup.path.filename().string(), Style::fontSizeBody * scale,
        colorSpecFromRole(ColorRole::OnSurface), FontWeight::Bold
    ));
    titleRow->addChild(makeBadge(
        formatBytes(backup.size), colorSpecFromRole(ColorRole::SurfaceContainerHighest, 0.55F),
        colorSpecFromRole(ColorRole::OnSurfaceVariant), scale
    ));
    titleRow->addChild(ui::spacer());
    titleRow->addChild(ui::button({
        .text = "Restore",
        .fontSize = Style::fontSizeMini * scale,
        .enabled = !backup.target.empty(),
        .variant = ButtonVariant::Outline,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this, backup]() {
              std::string error;
              if (!files::restoreBackup(backup.path, &error)) {
                m_applyNotice = error.empty() ? "Could not restore the backup." : error;
                m_applyNoticeError = true;
                requestRebuild();
                return;
              }
              m_pendingDeleteBackup.clear();
              if (!hasPendingChanges()) {
                reloadConfiguration();
                m_applyNotice = "Restored " + backup.target.filename().string() + " from backup.";
                m_applyNoticeError = false;
                requestRebuild();
              } else {
                m_applyNotice = "Restored " + backup.target.filename().string()
                    + " from backup. Apply or discard pending edits, then Reload to use it.";
                m_applyNoticeError = false;
                requestRebuild();
              }
            },
    }));
    titleRow->addChild(ui::button({
        .text = confirmingDelete ? "Confirm delete" : "Delete",
        .fontSize = Style::fontSizeMini * scale,
        .variant = confirmingDelete ? ButtonVariant::Destructive : ButtonVariant::Ghost,
        .minHeight = Style::controlHeightSm * scale,
        .paddingV = Style::spaceXs * scale,
        .paddingH = Style::spaceSm * scale,
        .radius = Style::scaledRadiusMd(scale),
        .onClick =
            [this, backup, confirmingDelete]() {
              if (!confirmingDelete) {
                m_pendingDeleteBackup = backup.path;
                requestRebuild();
                return;
              }
              std::string error;
              if (!files::deleteBackup(backup.path, &error)) {
                m_applyNotice = error.empty() ? "Could not delete the backup." : error;
                m_applyNoticeError = true;
              } else {
                m_applyNotice = "Deleted backup " + backup.path.filename().string() + ".";
                m_applyNoticeError = false;
              }
              m_pendingDeleteBackup.clear();
              requestRebuild();
            },
    }));
    card->addChild(std::move(titleRow));
    card->addChild(makeLabel(
        backup.target.empty() ? "Target path was not recorded for this older backup; only delete is available."
                              : "Target: " + backup.target.string(),
        Style::fontSizeCaption * scale, colorSpecFromRole(ColorRole::OnSurfaceVariant)
    ));
    page->addChild(std::move(card));
  }
  return page;
}
