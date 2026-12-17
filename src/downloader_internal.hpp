#pragma once

#include "app_i18n.hpp"

#include <QProcess>
#include <QString>
#include <QStringList>

#ifdef Q_OS_UNIX
#include <csignal>
#include <unistd.h>
#endif

namespace DownloaderInternal {

constexpr qsizetype kMaxStderrLineChars = 400;
constexpr qsizetype kMaxUpdateOutputBytes = 256 * 1024;

inline QString trDl(const char* source) { return AppI18n::tr(source); }

inline void terminateProcessGroup(QProcess& proc) {
#ifdef Q_OS_UNIX
    const qint64 pid = proc.processId();
    if (pid > 0) {
        (void)::killpg(static_cast<pid_t>(pid), SIGTERM);
    }
#endif
    proc.terminate();
}

inline void killProcessGroup(QProcess& proc) {
#ifdef Q_OS_UNIX
    const qint64 pid = proc.processId();
    if (pid > 0) {
        (void)::killpg(static_cast<pid_t>(pid), SIGKILL);
    }
#endif
    proc.kill();
}

inline QString extractMeaningfulError(const QStringList& tail, const QString& fallback) {
    for (qsizetype i = tail.size() - 1; i >= 0; --i) {
        const QString line = tail.at(i).trimmed();
        if (line.startsWith(QLatin1StringView("ERROR:"), Qt::CaseInsensitive)) {
            const QString clean = line.mid(6).trimmed();
            if (!clean.isEmpty()) {
                return clean;
            }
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

} // namespace DownloaderInternal
