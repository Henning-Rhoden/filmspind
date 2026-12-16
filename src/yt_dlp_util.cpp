#include "yt_dlp_util.hpp"
#include "app_i18n.hpp"
#include "downloader.hpp"

#include "media.hpp"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrlQuery>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

constexpr qsizetype kMaxUrlLength = 2048;
constexpr int kPollIntervalMs = 50;
constexpr int kVersionTimeoutMs = 5000;

QString cleanField(const QString& raw) {
    const QString trimmed = raw.trimmed();
    if (trimmed.isEmpty() || trimmed == QLatin1StringView("NA") || trimmed == QLatin1StringView("None") ||
        trimmed == QLatin1StringView("Unknown")) {
        return {};
    }
    return trimmed;
}

QString trDownloader(const char* source) { return AppI18n::tr(source); }

} // namespace

namespace YtDlpUtil {

std::expected<ParsedYouTubeUrl, QString> parseYouTubeUrl(const QString& raw) {
    const QString trimmed = raw.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > kMaxUrlLength) {
        return std::unexpected(trDownloader(
            "Please enter a valid YouTube video URL (https://youtube.com/watch?v=… or https://youtu.be/…)."));
    }
    const QUrl url(trimmed, QUrl::StrictMode);
    if (!url.isValid() || url.scheme() != QLatin1StringView("https") || url.host().isEmpty() ||
        !url.userInfo().isEmpty() || (url.port() != -1 && url.port() != 443)) {
        return std::unexpected(trDownloader("Only secure YouTube URLs with https:// are supported."));
    }

    const QString host = url.host().toLower();
    static const QRegularExpression idRe(QStringLiteral(R"(\A[A-Za-z0-9_-]{11}\z)"));
    const QStringList segments = url.path(QUrl::FullyEncoded).split('/', Qt::SkipEmptyParts);
    QString videoId;

    if (host == QLatin1StringView("youtu.be")) {
        if (segments.size() == 1) {
            videoId = segments.first();
        }
    } else if (host == QLatin1StringView("youtube.com") || host == QLatin1StringView("www.youtube.com") ||
               host == QLatin1StringView("m.youtube.com") || host == QLatin1StringView("music.youtube.com")) {
        if (segments.size() == 1 && segments.first() == QLatin1StringView("watch")) {
            const QUrlQuery query(url);
            videoId = query.queryItemValue(QStringLiteral("v"), QUrl::FullyEncoded);
        } else if (segments.size() == 1 && segments.first() == QLatin1StringView("playlist")) {
            return std::unexpected(trDownloader("Only single YouTube videos are supported (no playlists)."));
        } else if (segments.size() == 2 && (segments.first() == QLatin1StringView("shorts") ||
                                            segments.first() == QLatin1StringView("live") ||
                                            segments.first() == QLatin1StringView("embed"))) {
            videoId = segments.at(1);
        }
    } else {
        return std::unexpected(trDownloader("Only YouTube links (youtube.com / youtu.be) are supported."));
    }

    if (!idRe.match(videoId).hasMatch()) {
        return std::unexpected(trDownloader("No valid YouTube video ID found in the URL."));
    }
    return ParsedYouTubeUrl{
        .videoId = videoId,
        .canonicalUrl = QStringLiteral("https://www.youtube.com/watch?v=") + videoId,
    };
}

QString normalizeQuality(const QString& quality) {
    const QString q = quality.trimmed().toLower();
    if (q == QLatin1StringView("1080") || q == QLatin1StringView("720") || q == QLatin1StringView("480") ||
        q == QLatin1StringView("mp4") || q == QLatin1StringView("best")) {
        return q;
    }
    return QStringLiteral("best");
}

QString formatSpecForQuality(const QString& quality) {
    const QString q = normalizeQuality(quality);
    if (q == QLatin1StringView("1080")) {
        return QStringLiteral("bv*[height<=1080]+ba/b[height<=1080]/b");
    }
    if (q == QLatin1StringView("720")) {
        return QStringLiteral("bv*[height<=720]+ba/b[height<=720]/b");
    }
    if (q == QLatin1StringView("480")) {
        return QStringLiteral("bv*[height<=480]+ba/b[height<=480]/b");
    }
    if (q == QLatin1StringView("mp4")) {
        return QStringLiteral("bv*[ext=mp4]+ba[ext=m4a]/b[ext=mp4]/bv*+ba/b");
    }
    return QStringLiteral("bv*+ba/b");
}

QString labelForQuality(const QString& quality) {
    const QString q = normalizeQuality(quality);
    if (q == QLatin1StringView("1080")) {
        return trDownloader("Full HD (1080p)");
    }
    if (q == QLatin1StringView("720")) {
        return trDownloader("HD (720p)");
    }
    if (q == QLatin1StringView("480")) {
        return trDownloader("SD (480p)");
    }
    if (q == QLatin1StringView("mp4")) {
        return trDownloader("MP4-compatible");
    }
    return trDownloader("Best quality");
}

QString labelForStatus(int status) {
    switch (static_cast<Downloader::ItemStatus>(status)) {
    case Downloader::Queued:
        return trDownloader("Queued");
    case Downloader::Downloading:
        return trDownloader("Downloading");
    case Downloader::Merging:
        return trDownloader("Processing");
    case Downloader::Importing:
        return trDownloader("Importing");
    case Downloader::Done:
        return trDownloader("Done");
    case Downloader::Duplicate:
        return trDownloader("Already present");
    case Downloader::Cancelled:
        return trDownloader("Cancelled");
    case Downloader::Failed:
        return trDownloader("Failed");
    }
    return {};
}

QString stripAnsiAndControl(QString text) {
    static const QRegularExpression ansiRe(QStringLiteral(R"(\x1B\[[0-9;?]*[ -/]*[@-~])"));
    static const QRegularExpression controlRe(
        QStringLiteral(R"([\x00-\x08\x0B\x0C\x0E-\x1F\x7F\x{0080}-\x{009F}])"));
    text.remove(ansiRe);
    text.remove(controlRe);
    return text.simplified();
}

QString formatPercent(double progress) {
    const double pct = std::clamp(progress * 100.0, 0.0, 100.0);
    const int n = static_cast<int>(std::lround(pct));
    // German typography uses a narrow space before %; English typically does not.
    return AppI18n::isGerman() ? (QString::number(n) + QStringLiteral(" %"))
                               : (QString::number(n) + QStringLiteral("%"));
}

QString defaultDownloadDir() {
    const QString movies = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    if (!movies.isEmpty()) {
        return QDir::cleanPath(movies + QStringLiteral("/Filmspind"));
    }
    return QDir::cleanPath(QDir::homePath() + QStringLiteral("/Videos/Filmspind"));
}

std::optional<DownloadProgressSample> parseProgressLine(const QString& line) {
    constexpr QLatin1StringView kPrefix("FILMSPIND_PROG:");
    if (!line.startsWith(kPrefix)) {
        return std::nullopt;
    }
    const QString body = line.mid(kPrefix.size());
    QString fields[6];
    qsizetype pos = 0;
    for (int i = 0; i < 6; ++i) {
        const qsizetype sep = body.indexOf('|', pos);
        if (sep < 0) {
            return std::nullopt;
        }
        fields[i] = body.mid(pos, sep - pos);
        pos = sep + 1;
    }
    const QString rawTitle = body.mid(pos);

    DownloadProgressSample sample;
    bool dlOk = false;
    bool totOk = false;
    bool estOk = false;
    const double downloaded = fields[1].trimmed().toDouble(&dlOk);
    const double total = fields[2].trimmed().toDouble(&totOk);
    const double estimate = fields[3].trimmed().toDouble(&estOk);
    const bool validDl = dlOk && std::isfinite(downloaded) && downloaded >= 0.0;
    const bool validTot = totOk && std::isfinite(total) && total > 0.0;
    const bool validEst = estOk && std::isfinite(estimate) && estimate > 0.0;
    if (validDl && (validTot || validEst)) {
        const double denom = validTot ? total : estimate;
        sample.progress = std::clamp(downloaded / denom, 0.0, 1.0);
    } else {
        QString pctText = fields[0].trimmed();
        pctText.remove('%');
        pctText = pctText.trimmed();
        bool pctOk = false;
        const double pct = pctText.toDouble(&pctOk);
        if (pctOk && std::isfinite(pct)) {
            sample.progress = std::clamp(pct / 100.0, 0.0, 1.0);
        }
    }
    sample.speed = cleanField(fields[4]);
    sample.eta = cleanField(fields[5]);
    sample.title = cleanField(rawTitle);
    return sample;
}

std::optional<QString> parseSha256Sums(const QByteArray& content, const QString& fileName) {
    if (fileName.isEmpty()) {
        return std::nullopt;
    }
    static const QRegularExpression hexRe(QStringLiteral(R"(\A[0-9a-fA-F]{64}\z)"));
    const QList<QByteArray> lines = content.split('\n');
    for (QByteArray line : lines) {
        if (line.endsWith('\r')) {
            line.chop(1);
        }
        if (line.size() < 67) {
            continue;
        }
        const QString digest = QString::fromLatin1(line.left(64));
        const char sep1 = line.at(64);
        const char sep2 = line.at(65);
        if (sep1 != ' ' || (sep2 != ' ' && sep2 != '*')) {
            continue;
        }
        const QString name = QString::fromUtf8(line.mid(66));
        if (name == fileName && hexRe.match(digest).hasMatch()) {
            return digest.toLower();
        }
    }
    return std::nullopt;
}

bool isAllowedUpdateUrl(const QUrl& url) {
    if (!url.isValid() || url.scheme() != QLatin1StringView("https") || url.host().isEmpty() ||
        !url.userInfo().isEmpty() || (url.port() != -1 && url.port() != 443)) {
        return false;
    }
    const QString host = url.host().toLower();
    if (host == QLatin1StringView("github.com")) {
        const QString rawPath = url.path(QUrl::FullyEncoded);
        const QString lowerPath = rawPath.toLower();
        if (lowerPath.contains(QLatin1StringView("%2e")) || lowerPath.contains(QLatin1StringView("%2f")) ||
            lowerPath.contains(QLatin1StringView("%5c")) || rawPath.contains('\\')) {
            return false;
        }
        const QStringList segs = rawPath.split('/', Qt::SkipEmptyParts);
        if (std::ranges::any_of(segs, [](const QString& seg) {
                return seg == QLatin1StringView(".") || seg == QLatin1StringView("..");
            })) {
            return false;
        }
        const QString normPath = url.adjusted(QUrl::NormalizePathSegments).path(QUrl::FullyEncoded);
        return rawPath.startsWith(QLatin1StringView("/yt-dlp/yt-dlp/")) &&
               normPath.startsWith(QLatin1StringView("/yt-dlp/yt-dlp/"));
    }
    return host == QLatin1StringView("release-assets.githubusercontent.com") ||
           host == QLatin1StringView("objects.githubusercontent.com");
}

std::optional<QString> parseReleaseTagFromLocation(const QUrl& location) {
    if (!isAllowedUpdateUrl(location) || location.host().toLower() != QLatin1StringView("github.com")) {
        return std::nullopt;
    }
    constexpr QLatin1StringView kPrefix("/yt-dlp/yt-dlp/releases/tag/");
    const QString path = location.path(QUrl::FullyEncoded);
    if (!path.startsWith(kPrefix)) {
        return std::nullopt;
    }
    const QString tag = path.mid(kPrefix.size());
    static const QRegularExpression tagRe(QStringLiteral(R"(\A[0-9]{4}\.[0-9]{2}\.[0-9]{2}(?:\.[0-9]+)?\z)"));
    if (!tagRe.match(tag).hasMatch()) {
        return std::nullopt;
    }
    return tag;
}

bool isPackageManagerMessage(const QString& output) {
    const QString lower = output.toLower();
    return lower.contains(QLatin1StringView("you installed yt-dlp with")) ||
           lower.contains(QLatin1StringView("you installed yt-dlp using")) ||
           lower.contains(QLatin1StringView("installed via")) ||
           lower.contains(QLatin1StringView("package manager")) ||
           lower.contains(QLatin1StringView("please update using")) ||
           lower.contains(QLatin1StringView("cannot be updated with -u")) ||
           lower.contains(QLatin1StringView("self-update is disabled"));
}

std::expected<QString, QString> installVerifiedBinary(const QString& tempFile, const QString& destFile,
                                                      const QString& expectedSha256, bool verifyExecutable,
                                                      std::stop_token stop) {
    const auto removeTemp = [&tempFile] {
        if (!tempFile.isEmpty()) {
            QFile::remove(tempFile);
        }
    };

    static const QRegularExpression hexRe(QStringLiteral(R"(\A[0-9a-fA-F]{64}\z)"));
    if (!hexRe.match(expectedSha256).hasMatch()) {
        removeTemp();
        return std::unexpected(trDownloader("Invalid expected SHA-256 checksum."));
    }
    const QFileInfo tmpInfo(tempFile);
    if (!tmpInfo.isFile()) {
        removeTemp();
        return std::unexpected(trDownloader("Temporary update file is missing."));
    }

    const QString actual = sha256(tempFile, stop);
    if (stop.stop_requested()) {
        removeTemp();
        return std::unexpected(trDownloader("Update cancelled."));
    }
    if (actual.isEmpty() || actual.compare(expectedSha256, Qt::CaseInsensitive) != 0) {
        removeTemp();
        return std::unexpected(trDownloader("SHA-256 checksum mismatch – update discarded."));
    }

    QFile file(tempFile);
    const QFileDevice::Permissions perms =
        QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner | QFileDevice::ReadGroup |
        QFileDevice::ExeGroup | QFileDevice::ReadOther | QFileDevice::ExeOther;
    if (!file.setPermissions(perms)) {
        removeTemp();
        return std::unexpected(trDownloader("Could not set execute permissions."));
    }

    QString reportedVersion;
    if (verifyExecutable) {
        QProcess check;
        check.setProcessChannelMode(QProcess::SeparateChannels);
        QElapsedTimer timer;
        timer.start();
        check.start(tempFile, {QStringLiteral("--version")});
        while (check.state() == QProcess::Starting) {
            if (stop.stop_requested() || timer.elapsed() >= 2000) {
                check.kill();
                check.waitForFinished(1000);
                removeTemp();
                return std::unexpected(
                    stop.stop_requested()
                        ? trDownloader("Update cancelled.")
                        : trDownloader("New yt-dlp is not executable (Python 3.11+ required)."));
            }
            check.waitForStarted(kPollIntervalMs);
        }
        while (check.state() == QProcess::Running) {
            if (stop.stop_requested() || timer.elapsed() >= kVersionTimeoutMs) {
                check.kill();
                check.waitForFinished(1000);
                removeTemp();
                return std::unexpected(
                    stop.stop_requested()
                        ? trDownloader("Update cancelled.")
                        : trDownloader("New yt-dlp is not executable (Python 3.11+ required)."));
            }
            check.waitForFinished(kPollIntervalMs);
        }
        if (check.exitStatus() != QProcess::NormalExit || check.exitCode() != 0 ||
            check.error() == QProcess::FailedToStart) {
            removeTemp();
            return std::unexpected(trDownloader("New yt-dlp is not executable (Python 3.11+ required)."));
        }
        const QString out = QString::fromUtf8(check.readAllStandardOutput());
        const qsizetype nl = out.indexOf('\n');
        reportedVersion = (nl >= 0 ? out.left(nl) : out).trimmed();
    }

    if (stop.stop_requested()) {
        removeTemp();
        return std::unexpected(trDownloader("Update cancelled."));
    }

    const QString destDir = QFileInfo(destFile).absolutePath();
    if (!QDir().mkpath(destDir)) {
        removeTemp();
        return std::unexpected(trDownloader("Could not create destination folder: ") + destDir);
    }

#ifdef Q_OS_UNIX
    if (std::rename(QFile::encodeName(tempFile).constData(), QFile::encodeName(destFile).constData()) != 0) {
        removeTemp();
        return std::unexpected(trDownloader("Could not move yt-dlp to the destination."));
    }
#else
    if (QFile::exists(destFile) && !QFile::remove(destFile)) {
        removeTemp();
        return std::unexpected(trDownloader("Could not replace existing yt-dlp."));
    }
    if (!QFile::rename(tempFile, destFile)) {
        removeTemp();
        return std::unexpected(trDownloader("Could not move yt-dlp to the destination."));
    }
#endif
    return reportedVersion;
}

} // namespace YtDlpUtil
