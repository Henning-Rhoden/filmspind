#pragma once

#include "download_types.hpp"

#include <QByteArray>
#include <QString>
#include <QUrl>
#include <expected>
#include <optional>
#include <stop_token>

// Pure helpers extracted from Downloader for testability and smaller translation units.
// Public API of Downloader keeps thin wrappers that call into these functions.

namespace YtDlpUtil {

[[nodiscard]] std::expected<ParsedYouTubeUrl, QString> parseYouTubeUrl(const QString& raw);
[[nodiscard]] QString normalizeQuality(const QString& quality);
[[nodiscard]] QString formatSpecForQuality(const QString& quality);
[[nodiscard]] QString labelForQuality(const QString& quality);
[[nodiscard]] QString labelForStatus(int status); // Downloader::ItemStatus values
[[nodiscard]] QString stripAnsiAndControl(QString text);
[[nodiscard]] QString formatPercent(double progress);
[[nodiscard]] QString defaultDownloadDir();
[[nodiscard]] std::optional<DownloadProgressSample> parseProgressLine(const QString& line);
[[nodiscard]] std::optional<QString> parseSha256Sums(const QByteArray& content, const QString& fileName);
[[nodiscard]] bool isAllowedUpdateUrl(const QUrl& url);
[[nodiscard]] std::optional<QString> parseReleaseTagFromLocation(const QUrl& location);
[[nodiscard]] bool isPackageManagerMessage(const QString& output);
[[nodiscard]] std::expected<QString, QString>
installVerifiedBinary(const QString& tempFile, const QString& destFile, const QString& expectedSha256,
                      bool verifyExecutable = true, std::stop_token stop = {});

} // namespace YtDlpUtil
