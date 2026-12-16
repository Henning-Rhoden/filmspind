#include "app_i18n.hpp"
#include "media.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <algorithm>
#include <cmath>

namespace {

bool hasSpreadsheetFormulaPrefix(const QString& value) {
    if (value.isEmpty()) {
        return false;
    }
    const QChar first = value.front();
    if (first == QChar(0x09) || first == QChar(0x0D) || first == QChar(0x0A)) {
        return true;
    }

    qsizetype i = 0;
    while (i < value.size()) {
        const QChar ch = value.at(i);
        if (ch.isSpace() || ch == QChar(0x200B) || ch == QChar(0x2060) || ch == QChar(0xFEFF)) {
            ++i;
            continue;
        }
        return ch == QLatin1Char('=') || ch == QLatin1Char('+') || ch == QLatin1Char('-') ||
               ch == QLatin1Char('@');
    }
    return false;
}

QString sanitizeCsvCell(QString value) {
    if (hasSpreadsheetFormulaPrefix(value)) {
        value.prepend(QChar(0x27));
    }
    value.replace(QLatin1Char('"'), QString(2, QLatin1Char('"')));
    value.prepend(QLatin1Char('"'));
    value.append(QLatin1Char('"'));
    return value;
}

QString sanitizeM3uPath(QString path) {
    path.remove('\r');
    path.remove('\n');
    return path;
}

} // namespace

std::expected<QByteArray, QString> serialize(const QList<QVariantMap>& rows, const QString& format) {
    const QString fmt = format.trimmed().toLower();
    if (fmt == "json") {
        QJsonArray array;
        for (const QVariantMap& row : rows) {
            QJsonObject obj = QJsonObject::fromVariantMap(row);
            obj.insert("watched", row.value("watched").toInt() != 0 || row.value("watched").toBool());
            QJsonArray tagArray;
            const QString tagText = row.value("tags").toString();
            if (!tagText.isEmpty()) {
                for (const QString& tag : tagText.split(", ", Qt::SkipEmptyParts)) {
                    tagArray.append(tag);
                }
            }
            obj.insert("tags", tagArray);
            array.append(obj);
        }
        return QJsonDocument(array).toJson(QJsonDocument::Indented);
    }

    if (fmt == "m3u" || fmt == "m3u8") {
        QString out = "#EXTM3U\n#EXTENC:UTF-8\n";
        constexpr double kMaxM3uDuration = 1e12;
        for (const QVariantMap& row : rows) {
            const double dur = row.value("duration").toDouble();
            const qlonglong seconds =
                (std::isfinite(dur) && dur > 0.0)
                    ? static_cast<qlonglong>(std::llround(std::min(dur, kMaxM3uDuration)))
                    : 0;
            out += QString("#EXTINF:%1,%2\n%3\n")
                       .arg(seconds)
                       .arg(row.value("title").toString().simplified(),
                            sanitizeM3uPath(row.value("path").toString()));
        }
        return out.toUtf8();
    }

    if (fmt == "csv") {
        static const QStringList keys{"title",  "channel", "duration", "width", "height",      "fps", "size",
                                      "rating", "watched", "imported", "tags",  "description", "path"};
        QString out = keys.join(',') + "\r\n";
        for (const QVariantMap& row : rows) {
            QStringList cells;
            cells.reserve(keys.size());
            for (const QString& key : keys) {
                cells << sanitizeCsvCell(row.value(key).toString());
            }
            out += cells.join(',') + "\r\n";
        }
        return out.toUtf8();
    }

    const QString detail = fmt.isEmpty() ? AppI18n::tr("(no extension)") : fmt;
    return std::unexpected(AppI18n::tr("Unsupported export format: ") + detail);
}
