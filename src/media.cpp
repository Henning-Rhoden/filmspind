#include "media.hpp"
#include "app_i18n.hpp"

#include <QByteArrayView>
#include <QCryptographicHash>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QProcess>
#include <QRegularExpression>
#include <QStringList>
#include <QUrl>
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace {

constexpr qint64 kHashBufferSize = 1 << 20; // 1 MiB
constexpr int kPollIntervalMs = 50;

QString findTagCaseInsensitive(const QJsonObject& tags, std::initializer_list<const char*> keys) {
    for (const char* wanted : keys) {
        for (auto it = tags.constBegin(); it != tags.constEnd(); ++it) {
            if (it.key().compare(QLatin1StringView(wanted), Qt::CaseInsensitive) == 0) {
                const QString value = it.value().toString();
                if (!value.trimmed().isEmpty()) {
                    return value;
                }
            }
        }
    }
    return {};
}

QString firstNonEmpty(const QJsonValue& value, const QString& fallback) {
    if (value.isString()) {
        const QString text = value.toString();
        if (!text.trimmed().isEmpty()) {
            return text;
        }
    }
    return fallback;
}

double parseFrameRate(const QString& raw) {
    const QStringList parts = raw.split('/');
    double value = 0.0;
    if (parts.size() == 2) {
        const double num = parts[0].toDouble();
        const double den = parts[1].toDouble();
        if (std::isfinite(num) && std::isfinite(den) && num > 0.0 && den > 0.0) {
            value = num / den;
        }
    } else {
        value = raw.toDouble();
    }
    return (std::isfinite(value) && value > 0.0) ? value : 0.0;
}

double parseDuration(const QJsonValue& value) {
    double duration = 0.0;
    if (value.isDouble()) {
        duration = value.toDouble();
    } else if (value.isString()) {
        bool ok = false;
        const double parsed = value.toString().trimmed().toDouble(&ok);
        if (ok) {
            duration = parsed;
        }
    }
    return (std::isfinite(duration) && duration > 0.0) ? duration : 0.0;
}

int streamRotation(const QJsonObject& stream) {
    const QString tagRot = findTagCaseInsensitive(stream.value("tags").toObject(), {"rotate"});
    if (!tagRot.isEmpty()) {
        bool ok = false;
        const qlonglong rot = tagRot.trimmed().toLongLong(&ok);
        if (ok) {
            return static_cast<int>(rot % 360);
        }
    }
    for (const QJsonValue& entry : stream.value("side_data_list").toArray()) {
        const QJsonObject obj = entry.toObject();
        if (obj.contains("rotation")) {
            const QJsonValue rotVal = obj.value("rotation");
            double deg = 0.0;
            bool ok = false;
            if (rotVal.isDouble()) {
                deg = rotVal.toDouble();
                ok = true;
            } else if (rotVal.isString()) {
                deg = rotVal.toString().trimmed().toDouble(&ok);
            }
            if (ok && std::isfinite(deg)) {
                return static_cast<int>(std::llround(std::fmod(deg, 360.0)));
            }
        }
    }
    return 0;
}

} // namespace

QString normalizeKey(const QString& text) {
    return text.trimmed().normalized(QString::NormalizationForm_C).toLower();
}

QString sha256(const QString& path, std::stop_token stop) {
    if (stop.stop_requested()) {
        return {};
    }
    const QFileInfo fileInfo(path);
    if (!fileInfo.isFile()) {
        return {};
    }
    QFile file(fileInfo.absoluteFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    QByteArray buffer(kHashBufferSize, Qt::Uninitialized);
    for (;;) {
        if (stop.stop_requested()) {
            return {};
        }
        const qint64 readBytes = file.read(buffer.data(), buffer.size());
        if (readBytes < 0 || file.error() != QFileDevice::NoError) {
            return {};
        }
        if (readBytes == 0) {
            break;
        }
        hash.addData(QByteArrayView{buffer.constData(), readBytes});
    }
    return stop.stop_requested() ? QString{} : QString::fromLatin1(hash.result().toHex());
}

QString ftsQuery(const QString& text) {
    static const QRegularExpression whitespace("\\s+");
    QString cleaned = text;
    cleaned.remove(QChar('\0'));
    QStringList out;
    for (QString token : cleaned.split(whitespace, Qt::SkipEmptyParts)) {
        if (token.isEmpty()) {
            continue;
        }
        out << '"' + token.replace('"', "\"\"") + "\"*";
    }
    return out.join(' ');
}

std::expected<Media, ProbeError> probe(const QString& path, std::stop_token stop, int timeoutMs) {
    if (stop.stop_requested()) {
        return std::unexpected(ProbeError{ProbeErrorKind::Cancelled, AppI18n::tr("Import cancelled")});
    }
    const int effectiveTimeout = std::max(kPollIntervalMs, timeoutMs);
    const QFileInfo info(path);
    const QString absPath = info.absoluteFilePath();

    QProcess process;
    QElapsedTimer timer;
    timer.start();
    process.start("ffprobe",
                  {"-v", "error", "-print_format", "json", "-show_format", "-show_streams", "-i", absPath});

    const int startBudget = std::min(effectiveTimeout, 5000);
    while (process.state() == QProcess::Starting) {
        if (stop.stop_requested()) {
            process.kill();
            process.waitForFinished(1000);
            return std::unexpected(ProbeError{ProbeErrorKind::Cancelled, AppI18n::tr("Import cancelled")});
        }
        const qint64 elapsed = timer.elapsed();
        if (elapsed >= startBudget) {
            break;
        }
        const int slice = static_cast<int>(std::min<qint64>(kPollIntervalMs, startBudget - elapsed));
        if (process.waitForStarted(std::max(1, slice))) {
            break;
        }
    }
    if (process.state() == QProcess::NotRunning && process.error() == QProcess::FailedToStart) {
        return std::unexpected(
            ProbeError{ProbeErrorKind::StartFailed, AppI18n::tr("ffprobe could not be started: ") + path});
    }
    if (process.state() == QProcess::Starting) {
        process.kill();
        process.waitForFinished(1000);
        return std::unexpected(
            ProbeError{ProbeErrorKind::StartFailed, AppI18n::tr("ffprobe could not be started: ") + path});
    }

    while (process.state() != QProcess::NotRunning) {
        if (stop.stop_requested()) {
            process.kill();
            process.waitForFinished(2000);
            return std::unexpected(ProbeError{ProbeErrorKind::Cancelled, AppI18n::tr("Import cancelled")});
        }
        if (timer.elapsed() >= effectiveTimeout) {
            process.kill();
            process.waitForFinished(2000);
            return std::unexpected(
                ProbeError{ProbeErrorKind::Timeout, AppI18n::tr("ffprobe timed out: ") + path});
        }
        const int remaining = static_cast<int>(effectiveTimeout - timer.elapsed());
        process.waitForFinished(std::min(kPollIntervalMs, std::max(1, remaining)));
    }

    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        const QString detail = QString::fromUtf8(process.readAllStandardError()).simplified();
        QString msg = AppI18n::tr("ffprobe failed: ") + path;
        if (!detail.isEmpty()) {
            msg += " (" + detail + ")";
        }
        return std::unexpected(ProbeError{ProbeErrorKind::Failed, msg});
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(process.readAllStandardOutput(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        return std::unexpected(
            ProbeError{ProbeErrorKind::InvalidOutput, AppI18n::tr("Invalid ffprobe output: ") + path});
    }

    const QJsonObject root = doc.object();
    const QJsonObject format = root.value("format").toObject();
    const QJsonObject tags = format.value("tags").toObject();

    Media media{
        .path = absPath,
        .title = findTagCaseInsensitive(tags, {"title"}),
        .channel = findTagCaseInsensitive(tags, {"artist", "author"}),
        .description = findTagCaseInsensitive(tags, {"description", "comment", "synopsis"}),
        .duration = parseDuration(format.value("duration")),
        .size = std::max<qint64>(0, info.size()),
    };

    for (const QJsonValue& value : root.value("streams").toArray()) {
        const QJsonObject stream = value.toObject();
        if (stream.value("codec_type").toString() != "video") {
            continue;
        }
        if (stream.value("disposition").toObject().value("attached_pic").toInt() != 0) {
            continue; // eingebettetes Cover-Bild überspringen
        }
        media.width = std::max(0, stream.value("width").toInt());
        media.height = std::max(0, stream.value("height").toInt());
        const int rotMod = streamRotation(stream) % 180;
        if (rotMod == 90 || rotMod == -90) {
            std::swap(media.width, media.height);
        }
        media.fps = parseFrameRate(stream.value("avg_frame_rate").toString());
        if (media.fps <= 0.0) {
            media.fps = parseFrameRate(stream.value("r_frame_rate").toString());
        }
        break;
    }

    // yt-dlp --write-info-json hat Vorrang vor Container-Tags (nur nicht-leere Felder)
    constexpr qint64 kMaxSidecarBytes = 16 * 1024 * 1024;
    const QFileInfo sideInfo(info.absolutePath() + '/' + info.completeBaseName() + ".info.json");
    QFile sidecar(sideInfo.absoluteFilePath());
    if (sideInfo.isFile() && sideInfo.size() >= 0 && sideInfo.size() <= kMaxSidecarBytes &&
        sidecar.open(QIODevice::ReadOnly)) {
        const QByteArray sideData = sidecar.read(kMaxSidecarBytes + 1);
        if (sideData.size() <= kMaxSidecarBytes) {
            QJsonParseError sideError{};
            const QJsonDocument sideDoc = QJsonDocument::fromJson(sideData, &sideError);
            if (sideError.error == QJsonParseError::NoError && sideDoc.isObject()) {
                const QJsonObject json = sideDoc.object();
                media.title = firstNonEmpty(json.value("title"), media.title);
                media.channel = firstNonEmpty(json.value("channel"),
                                              firstNonEmpty(json.value("uploader"), media.channel));
                media.description = firstNonEmpty(json.value("description"), media.description);

                const QString rawUrl = json.value("webpage_url").toString().trimmed();
                QString validatedHost;
                if (!rawUrl.isEmpty() && rawUrl.size() <= 2048) {
                    const QUrl parsed(rawUrl, QUrl::StrictMode);
                    if (parsed.isValid() && parsed.scheme() == QLatin1StringView("https") &&
                        !parsed.host().isEmpty() && parsed.userInfo().isEmpty() &&
                        (parsed.port() == -1 || parsed.port() == 443)) {
                        media.sourceUrl = parsed.toString();
                        validatedHost = parsed.host().toLower();
                    }
                }

                const QString extractor = json.value("extractor_key").toString().trimmed().toLower();
                const QString rawId = json.value("id").toString();
                const bool isYouTubeHost = validatedHost == QLatin1StringView("youtube.com") ||
                                           validatedHost == QLatin1StringView("www.youtube.com") ||
                                           validatedHost == QLatin1StringView("m.youtube.com") ||
                                           validatedHost == QLatin1StringView("music.youtube.com") ||
                                           validatedHost == QLatin1StringView("youtu.be");
                const bool isYouTubeExtractor =
                    extractor == QLatin1StringView("youtube") || (extractor.isEmpty() && isYouTubeHost);
                static const QRegularExpression ytIdRe(QStringLiteral(R"(\A[A-Za-z0-9_-]{11}\z)"));
                if (isYouTubeExtractor && ytIdRe.match(rawId).hasMatch()) {
                    media.videoId = rawId;
                }
            }
        }
    }
    if (media.title.trimmed().isEmpty()) {
        media.title = info.completeBaseName();
    }

    media.hash = sha256(absPath, stop);
    if (stop.stop_requested()) {
        return std::unexpected(ProbeError{ProbeErrorKind::Cancelled, AppI18n::tr("Import cancelled")});
    }
    if (media.hash.isEmpty()) {
        return std::unexpected(
            ProbeError{ProbeErrorKind::Unreadable, AppI18n::tr("File not readable: ") + path});
    }
    return media;
}
