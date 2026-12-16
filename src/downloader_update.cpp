#include "app_i18n.hpp"
#include "downloader.hpp"
#include "yt_dlp_util.hpp"

#include "media.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QTemporaryFile>
#include <algorithm>
#include <cmath>
#include <cstdio>

#ifdef Q_OS_UNIX
#include <csignal>
#include <unistd.h>
#endif

namespace {

using YtDlpUtil::formatPercent;
using YtDlpUtil::stripAnsiAndControl;

constexpr qsizetype kMaxStderrLineChars = 400;
constexpr qsizetype kMaxUpdateOutputBytes = 256 * 1024;
constexpr qint64 kMaxChecksumBytes = 1024 * 1024;
constexpr qint64 kMinBinaryBytes = 64 * 1024;
constexpr qint64 kMaxBinaryBytes = 100 * 1024 * 1024;
constexpr int kMaxRedirects = 5;
constexpr int kMetadataReplyTimeoutMs = 30000;
constexpr int kBinaryReplyTimeoutMs = 180000;
constexpr const char* kLatestReleaseUrl = "https://github.com/yt-dlp/yt-dlp/releases/latest";

QString trDl(const char* source) { return AppI18n::tr(source); }

QString extractMeaningfulError(const QStringList& tail, const QString& fallback) {
    for (qsizetype i = tail.size() - 1; i >= 0; --i) {
        const QString line = tail.at(i).trimmed();
        if (line.startsWith(QLatin1StringView("ERROR:"), Qt::CaseInsensitive)) {
            const QString clean = line.mid(6).trimmed();
            if (!clean.isEmpty())
                return clean;
        }
    }
    for (qsizetype i = tail.size() - 1; i >= 0; --i) {
        const QString line = tail.at(i).trimmed();
        if (!line.isEmpty() && !line.startsWith(QLatin1StringView("WARNING:"), Qt::CaseInsensitive)) {
            return line;
        }
    }
    return fallback;
}

QNetworkRequest makeUpdateRequest(const QUrl& url) {
    QNetworkRequest req(url);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    req.setHeader(QNetworkRequest::UserAgentHeader,
                  QStringLiteral("Filmspind/") + QStringLiteral(FILMSPIND_VERSION));
    req.setRawHeader("Accept", "*/*");
    return req;
}

void terminateProcessGroup(QProcess& proc) {
#ifdef Q_OS_UNIX
    const qint64 pid = proc.processId();
    if (pid > 0)
        (void)::killpg(static_cast<pid_t>(pid), SIGTERM);
#endif
    proc.terminate();
}

void killProcessGroup(QProcess& proc) {
#ifdef Q_OS_UNIX
    const qint64 pid = proc.processId();
    if (pid > 0)
        (void)::killpg(static_cast<pid_t>(pid), SIGKILL);
#endif
    proc.kill();
}

} // namespace

void Downloader::setUpdateState(bool updating, const QString& status, const QString& kind, double progress) {
    const bool changed = m_updating != updating || m_updateStatus != status || m_updateStatusKind != kind ||
                         !qFuzzyCompare(m_updateProgress + 2.0, progress + 2.0);
    m_updating = updating;
    m_updateStatus = status;
    m_updateStatusKind = kind;
    m_updateProgress = progress;
    if (changed) {
        emit updateChanged();
    }
}

void Downloader::finishUpdate(bool ok, const QString& status, const QString& kind) {
    m_updateTimeoutTimer.stop();
    m_replyTimeoutTimer.stop();
    cleanupUpdateTempFile();
    const QString effectiveKind =
        kind.isEmpty() ? (ok ? QStringLiteral("success") : QStringLiteral("error")) : kind;
    setUpdateState(false, status, effectiveKind, ok ? 1.0 : -1.0);
    emit updateFinished(ok, status);
    startNext();
}

void Downloader::updateYtDlp() {
    if (m_updating) {
        return;
    }
    if (busy()) {
        finishUpdate(false, trDl("Please wait for or cancel active downloads first."),
                     QStringLiteral("warning"));
        return;
    }

    resolveToolsSync();
    m_updateCancelled = false;
    ++m_updateGeneration;
    m_updateProcOutput.clear();

    if (m_ytDlpAvailable && m_ytDlpWritable) {
        if (m_updateProc.state() != QProcess::NotRunning) {
            killProcessGroup(m_updateProc);
            m_updateProc.waitForFinished(1000);
        }
        m_activeUpdateProcGen = m_updateGeneration;
        setUpdateState(true, trDl("Updating yt-dlp …"), QStringLiteral("info"), -1.0);
        m_updateTimeoutTimer.start();
        m_updateProc.start(m_ytDlpPath, {QStringLiteral("--update")});
        return;
    }

    startManagedUpdate();
}

void Downloader::onUpdateProcessError(QProcess::ProcessError procError) {
    if (procError != QProcess::FailedToStart || !m_updating || m_activeUpdateProcGen != m_updateGeneration) {
        return;
    }
    m_updateTimeoutTimer.stop();
    startManagedUpdate();
}

void Downloader::onUpdateProcessFinished(int exitCode, QProcess::ExitStatus exitStatus) {
    if (m_activeUpdateProcGen != m_updateGeneration) {
        return;
    }
    m_updateTimeoutTimer.stop();
    const QByteArray rest = m_updateProc.readAllStandardOutput();
    if (m_updateProcOutput.size() < kMaxUpdateOutputBytes) {
        m_updateProcOutput.append(rest.left(kMaxUpdateOutputBytes - m_updateProcOutput.size()));
    }
    if (!m_updating) {
        return;
    }
    if (m_updateCancelled) {
        finishUpdate(false, trDl("Update cancelled."), QStringLiteral("warning"));
        return;
    }

    const QString output = QString::fromUtf8(m_updateProcOutput);
    if (isPackageManagerMessage(output)) {
        startManagedUpdate();
        return;
    }

    if (exitStatus == QProcess::NormalExit && exitCode == 0) {
        const bool upToDate = output.contains(QLatin1StringView("up to date"), Qt::CaseInsensitive) ||
                              output.contains(QLatin1StringView("up-to-date"), Qt::CaseInsensitive);
        refreshTools();
        finishUpdate(true, upToDate ? trDl("yt-dlp is already up to date.")
                                    : trDl("yt-dlp was updated successfully."));
        return;
    }

    const QString lower = output.toLower();
    if (lower.contains(QLatin1StringView("permission denied")) ||
        lower.contains(QLatin1StringView("read-only file system")) ||
        lower.contains(QLatin1StringView("operation not permitted"))) {
        startManagedUpdate();
        return;
    }

    const QStringList lines = output.split('\n', Qt::SkipEmptyParts);
    QStringList tail;
    for (const QString& ln : lines) {
        const QString clean = stripAnsiAndControl(ln).left(kMaxStderrLineChars);
        if (!clean.isEmpty()) {
            tail.append(clean);
        }
    }
    finishUpdate(false, extractMeaningfulError(tail, trDl("yt-dlp update failed (code %1).").arg(exitCode)));
}

void Downloader::cancelUpdate() {
    if (!m_updating) {
        return;
    }
    m_updateCancelled = true;
    ++m_updateGeneration;
    m_updateTimeoutTimer.stop();
    m_replyTimeoutTimer.stop();
    if (m_updateProc.state() != QProcess::NotRunning) {
        terminateProcessGroup(m_updateProc);
        if (!m_updateProc.waitForFinished(500)) {
            killProcessGroup(m_updateProc);
            m_updateProc.waitForFinished(1000);
        }
    }
    abortActiveReply();
    joinInstallThread();
    finishUpdate(false, trDl("Update cancelled."), QStringLiteral("warning"));
}

void Downloader::resetManagedYtDlp() {
    if (m_updating || busy() || !m_ytDlpManaged) {
        return;
    }
    const QString managed = managedYtDlpPath();
    if (QFile::exists(managed) && !QFile::remove(managed)) {
        finishUpdate(false, trDl("Could not remove managed yt-dlp."));
        return;
    }
    m_toolsResolved = false;
    refreshTools();
    const QString msg = m_ytDlpAvailable ? trDl("Reset to system/package yt-dlp version.")
                                         : trDl("Managed yt-dlp removed (no system version found).");
    finishUpdate(true, msg, QStringLiteral("info"));
}

void Downloader::startManagedUpdate() {
    const QString binDir = managedBinDir();
    if (!QDir().mkpath(binDir)) {
        finishUpdate(false, trDl("Could not create yt-dlp folder: ") + binDir);
        return;
    }
    setUpdateState(true, trDl("Checking latest yt-dlp version …"), QStringLiteral("info"), -1.0);

    if (m_updateFetcherForTest) {
        const std::uint64_t gen = m_updateGeneration;
        m_updateFetcherForTest(binDir, [this, gen](std::expected<FetchedYtDlpRelease, QString> fetched) {
            if (gen != m_updateGeneration || !m_updating || m_updateCancelled) {
                if (fetched && !fetched->tempFilePath.isEmpty()) {
                    QFile::remove(fetched->tempFilePath);
                }
                return;
            }
            completeManagedInstall(std::move(fetched));
        });
        return;
    }

    ensureNetworkManager();
    fetchReleaseTag();
}

void Downloader::ensureNetworkManager() {
    if (!m_nam) {
        m_nam = new QNetworkAccessManager(this);
    }
}

void Downloader::abortActiveReply() {
    if (m_activeReply) {
        QNetworkReply* reply = m_activeReply;
        m_activeReply.clear();
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
}

void Downloader::cleanupUpdateTempFile() {
    if (m_updateTempFile) {
        m_updateTempFile->close();
        m_updateTempFile.reset();
    }
    if (!m_updateTempPath.isEmpty()) {
        QFile::remove(m_updateTempPath);
        m_updateTempPath.clear();
    }
}

void Downloader::fetchReleaseTag() {
#if QT_CONFIG(ssl)
    if (!QSslSocket::supportsSsl()) {
        finishUpdate(false, trDl("HTTPS/TLS is not available (Qt TLS plugin or OpenSSL missing)."));
        return;
    }
#else
    finishUpdate(false, trDl("HTTPS/TLS is not enabled in this Qt installation."));
    return;
#endif
    const QUrl latestUrl(QString::fromLatin1(kLatestReleaseUrl));
    if (!isAllowedUpdateUrl(latestUrl)) {
        finishUpdate(false, trDl("Invalid update URL."));
        return;
    }
    const std::uint64_t gen = m_updateGeneration;
    QNetworkReply* reply = m_nam->get(makeUpdateRequest(latestUrl));
    m_activeReply = reply;
    m_replyTimeoutTimer.start(kMetadataReplyTimeoutMs);

#if QT_CONFIG(ssl)
    connect(reply, &QNetworkReply::sslErrors, this, [reply](const QList<QSslError>&) { reply->abort(); });
#endif
    connect(reply, &QNetworkReply::finished, this, [this, reply, gen] {
        m_replyTimeoutTimer.stop();
        if (m_activeReply == reply) {
            m_activeReply.clear();
        }
        const QVariant redirAttr = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
        const QNetworkReply::NetworkError netErr = reply->error();
        const QString errStr = reply->errorString();
        const QUrl reqUrl = reply->url();
        reply->deleteLater();

        if (gen != m_updateGeneration || !m_updating || m_updateCancelled) {
            return;
        }
        if (netErr != QNetworkReply::NoError && !redirAttr.isValid()) {
            finishUpdate(false, trDl("Release check failed: ") + errStr);
            return;
        }
        const QUrl resolved = reqUrl.resolved(redirAttr.toUrl());
        const auto tag = parseReleaseTagFromLocation(resolved);
        if (!tag) {
            finishUpdate(false, trDl("Could not determine the latest yt-dlp version."));
            return;
        }
        if (m_ytDlpAvailable && !m_ytDlpVersion.isEmpty() && m_ytDlpVersion == *tag) {
            finishUpdate(true, trDl("yt-dlp %1 is already up to date.").arg(*tag));
            return;
        }
        const QUrl sumsUrl(
            QStringLiteral("https://github.com/yt-dlp/yt-dlp/releases/download/%1/SHA2-256SUMS").arg(*tag));
        setUpdateState(true, trDl("Fetching checksum for yt-dlp %1 …").arg(*tag), QStringLiteral("info"),
                       -1.0);
        fetchChecksums(*tag, sumsUrl, kMaxRedirects);
    });
}

void Downloader::fetchChecksums(const QString& tag, const QUrl& url, int redirectsLeft) {
    if (!isAllowedUpdateUrl(url)) {
        finishUpdate(false, trDl("Disallowed redirect while fetching checksum."));
        return;
    }
    const std::uint64_t gen = m_updateGeneration;
    QNetworkReply* reply = m_nam->get(makeUpdateRequest(url));
    m_activeReply = reply;
    m_replyTimeoutTimer.start(kMetadataReplyTimeoutMs);

#if QT_CONFIG(ssl)
    connect(reply, &QNetworkReply::sslErrors, this, [reply](const QList<QSslError>&) { reply->abort(); });
#endif
    connect(reply, &QNetworkReply::finished, this, [this, reply, gen, tag, url, redirectsLeft] {
        m_replyTimeoutTimer.stop();
        if (m_activeReply == reply) {
            m_activeReply.clear();
        }
        const QVariant redirAttr = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
        const QNetworkReply::NetworkError netErr = reply->error();
        const QString errStr = reply->errorString();
        const QByteArray payload = reply->read(kMaxChecksumBytes + 1);
        reply->deleteLater();

        if (gen != m_updateGeneration || !m_updating || m_updateCancelled) {
            return;
        }
        if (redirAttr.isValid()) {
            if (redirectsLeft <= 0) {
                finishUpdate(false, trDl("Too many redirects while fetching checksum."));
                return;
            }
            fetchChecksums(tag, url.resolved(redirAttr.toUrl()), redirectsLeft - 1);
            return;
        }
        if (netErr != QNetworkReply::NoError) {
            finishUpdate(false, trDl("Could not fetch checksum: ") + errStr);
            return;
        }
        if (payload.size() > kMaxChecksumBytes) {
            finishUpdate(false, trDl("Checksum file is unexpectedly large."));
            return;
        }
        const auto expected = parseSha256Sums(payload, QStringLiteral("yt-dlp"));
        if (!expected) {
            finishUpdate(false, trDl("No valid SHA-256 entry for yt-dlp found."));
            return;
        }
        const QUrl binUrl(
            QStringLiteral("https://github.com/yt-dlp/yt-dlp/releases/download/%1/yt-dlp").arg(tag));
        setUpdateState(true, trDl("Downloading yt-dlp %1 …").arg(tag), QStringLiteral("info"), 0.0);
        fetchBinary(tag, *expected, binUrl, kMaxRedirects);
    });
}

void Downloader::fetchBinary(const QString& tag, const QString& expectedSha256, const QUrl& url,
                             int redirectsLeft) {
    if (!isAllowedUpdateUrl(url)) {
        finishUpdate(false, trDl("Disallowed redirect while fetching yt-dlp."));
        return;
    }
    cleanupUpdateTempFile();
    const QString binDir = managedBinDir();
    if (!QDir().mkpath(binDir)) {
        finishUpdate(false, trDl("Could not create yt-dlp destination folder."));
        return;
    }

    QTemporaryFile probeTmp(binDir + QStringLiteral("/.yt-dlp-update-XXXXXX"));
    probeTmp.setAutoRemove(false);
    if (!probeTmp.open()) {
        finishUpdate(false, trDl("Could not create temporary update file."));
        return;
    }
    m_updateTempPath = probeTmp.fileName();
    probeTmp.close();
    m_updateTempFile = std::make_unique<QFile>(m_updateTempPath);
    if (!m_updateTempFile->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        finishUpdate(false, trDl("Could not open temporary update file."));
        return;
    }

    const std::uint64_t gen = m_updateGeneration;
    auto writtenBytes = std::make_shared<qint64>(0);
    auto writeFailed = std::make_shared<bool>(false);
    auto tooLarge = std::make_shared<bool>(false);

    QNetworkReply* reply = m_nam->get(makeUpdateRequest(url));
    m_activeReply = reply;
    m_replyTimeoutTimer.start(kBinaryReplyTimeoutMs);

#if QT_CONFIG(ssl)
    connect(reply, &QNetworkReply::sslErrors, this, [reply](const QList<QSslError>&) { reply->abort(); });
#endif
    connect(reply, &QNetworkReply::readyRead, this, [this, reply, gen, writtenBytes, writeFailed, tooLarge] {
        if (gen != m_updateGeneration || !m_updating || !m_updateTempFile) {
            return;
        }
        if (reply->attribute(QNetworkRequest::RedirectionTargetAttribute).isValid()) {
            return;
        }
        const QByteArray chunk = reply->readAll();
        *writtenBytes += chunk.size();
        if (*writtenBytes > kMaxBinaryBytes) {
            *tooLarge = true;
            reply->abort();
            return;
        }
        if (m_updateTempFile->write(chunk) != chunk.size()) {
            *writeFailed = true;
            reply->abort();
        }
    });
    connect(reply, &QNetworkReply::downloadProgress, this, [this, gen, tag](qint64 received, qint64 total) {
        if (gen != m_updateGeneration || !m_updating) {
            return;
        }
        if (total > 0) {
            const double frac =
                std::clamp(static_cast<double>(received) / static_cast<double>(total), 0.0, 1.0);
            setUpdateState(true, trDl("Downloading yt-dlp %1 (%2) …").arg(tag, formatPercent(frac)),
                           QStringLiteral("info"), frac);
        }
    });
    connect(reply, &QNetworkReply::finished, this,
            [this, reply, gen, tag, expectedSha256, url, redirectsLeft, writtenBytes, writeFailed, tooLarge] {
                m_replyTimeoutTimer.stop();
                if (m_activeReply == reply) {
                    m_activeReply.clear();
                }
                const QVariant redirAttr = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
                const QNetworkReply::NetworkError netErr = reply->error();
                const QString errStr = reply->errorString();
                if (m_updateTempFile && !redirAttr.isValid() && !*writeFailed && !*tooLarge) {
                    const QByteArray rest = reply->readAll();
                    if (!rest.isEmpty()) {
                        *writtenBytes += rest.size();
                        if (*writtenBytes > kMaxBinaryBytes) {
                            *tooLarge = true;
                        } else if (m_updateTempFile->write(rest) != rest.size()) {
                            *writeFailed = true;
                        }
                    }
                }
                reply->deleteLater();

                if (m_updateTempFile) {
                    if (!m_updateTempFile->flush() || m_updateTempFile->error() != QFileDevice::NoError) {
                        *writeFailed = true;
                    }
                    m_updateTempFile->close();
                    m_updateTempFile.reset();
                }

                if (gen != m_updateGeneration || !m_updating || m_updateCancelled) {
                    cleanupUpdateTempFile();
                    return;
                }
                if (redirAttr.isValid()) {
                    cleanupUpdateTempFile();
                    if (redirectsLeft <= 0) {
                        finishUpdate(false, trDl("Too many redirects during download."));
                        return;
                    }
                    fetchBinary(tag, expectedSha256, url.resolved(redirAttr.toUrl()), redirectsLeft - 1);
                    return;
                }
                if (*tooLarge) {
                    finishUpdate(false, trDl("Downloaded yt-dlp file is too large."));
                    return;
                }
                if (*writeFailed) {
                    finishUpdate(false, trDl("Could not write yt-dlp to disk."));
                    return;
                }
                if (netErr != QNetworkReply::NoError) {
                    finishUpdate(false, trDl("Download failed: ") + errStr);
                    return;
                }
                if (*writtenBytes < kMinBinaryBytes) {
                    finishUpdate(false, trDl("Downloaded yt-dlp file is incomplete."));
                    return;
                }
                const QString readyTemp = m_updateTempPath;
                m_updateTempPath.clear(); // Eigentum geht an completeManagedInstall
                setUpdateState(true, trDl("Verifying SHA-256 checksum …"), QStringLiteral("info"), -1.0);
                completeManagedInstall(FetchedYtDlpRelease{
                    .tag = tag,
                    .tempFilePath = readyTemp,
                    .expectedSha256 = expectedSha256,
                });
            });
}

void Downloader::completeManagedInstall(std::expected<FetchedYtDlpRelease, QString> fetched) {
    if (!fetched) {
        finishUpdate(false, fetched.error());
        return;
    }
    joinInstallThread();
    setUpdateState(true, trDl("Verifying SHA-256 checksum …"), QStringLiteral("info"), -1.0);
    const std::uint64_t gen = m_updateGeneration;
    const QString tempFile = fetched->tempFilePath;
    const QString dest = managedYtDlpPath();
    const QString expectedSha256 = fetched->expectedSha256;
    const QString tag = fetched->tag;

    m_installThread = std::jthread([this, gen, tempFile, dest, expectedSha256, tag](std::stop_token stop) {
        auto installed = installVerifiedBinary(tempFile, dest, expectedSha256, true, stop);
        QMetaObject::invokeMethod(
            this,
            [this, gen, tag, installed = std::move(installed)]() mutable {
                if (gen != m_updateGeneration || !m_updating || m_updateCancelled) {
                    return;
                }
                if (!installed) {
                    finishUpdate(false, installed.error());
                    return;
                }
                ++m_versionGeneration;
                if (m_versionProc.state() != QProcess::NotRunning) {
                    m_versionTimeoutTimer.stop();
                    m_versionProc.kill();
                    m_versionProc.waitForFinished(500);
                }
                m_toolsResolved = false;
                resolveToolsSync();
                const QString nextVersion = !installed->isEmpty() ? *installed : tag;
                if (!nextVersion.isEmpty() && m_ytDlpVersion != nextVersion) {
                    m_ytDlpVersion = nextVersion;
                    emit toolsChanged();
                }
                const QString label = m_ytDlpVersion.isEmpty() ? tag : m_ytDlpVersion;
                finishUpdate(true, trDl("yt-dlp %1 verified and installed.").arg(label));
            },
            Qt::QueuedConnection);
    });
}
