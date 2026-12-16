#pragma once

#include "database.hpp"

#include <QHash>
#include <QList>
#include <QMetaType>
#include <QObject>
#include <QSet>
#include <QString>
#include <atomic>
#include <cstdint>
#include <thread>

struct ImportFailure {
    QString path{};
    QString reason{};
};
Q_DECLARE_METATYPE(ImportFailure)
Q_DECLARE_METATYPE(QList<ImportFailure>)

[[nodiscard]] bool isLikelyUnmountedRemovable(const QString& filePath);

class Importer : public QObject {
    Q_OBJECT
  public:
    explicit Importer(QObject* parent = nullptr);
    ~Importer() override;

    void start(const QString& rootDir, QSet<QString> knownPaths, QHash<QString, QString> knownHashes);
    void cancel();
    void stopAndWait();
    [[nodiscard]] bool isRunning() const { return m_running.load(); }

  signals:
    void scanFinished(int total);
    void progressChanged(int done, int total, const QString& currentName);
    void batchReady(const QList<ImportItem>& items);
    void finished(int scanned, bool cancelled, const QList<ImportFailure>& failures);

  private:
    std::atomic<bool> m_running{false};
    std::atomic<std::uint64_t> m_session{0};
    std::jthread m_worker; // zuletzt: wird zuerst gestoppt und gejoint
};
