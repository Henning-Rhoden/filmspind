#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QVariantMap>
#include <expected>
#include <stop_token>

struct Media {
    QString path{};
    QString title{};
    QString channel{};
    QString description{};
    QString hash{};
    QString videoId{};
    QString sourceUrl{};
    double duration{};
    double fps{};
    int width{};
    int height{};
    qint64 size{};
};

enum class ProbeErrorKind {
    StartFailed,
    Timeout,
    Failed,
    InvalidOutput,
    Unreadable,
    Cancelled,
};

struct ProbeError {
    ProbeErrorKind kind{ProbeErrorKind::Failed};
    QString message{};
};

[[nodiscard]] std::expected<Media, ProbeError> probe(const QString& path, std::stop_token stop = {},
                                                     int timeoutMs = 30000);
[[nodiscard]] QString sha256(const QString& path, std::stop_token stop = {});
[[nodiscard]] QString ftsQuery(const QString& text);
[[nodiscard]] QString normalizeKey(const QString& text);
[[nodiscard]] std::expected<QByteArray, QString> serialize(const QList<QVariantMap>& rows,
                                                           const QString& format);
