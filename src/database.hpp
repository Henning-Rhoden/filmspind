#pragma once

#include "media.hpp"

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QMetaType>
#include <QPair>
#include <QSet>
#include <QSqlDatabase>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <expected>

struct ImportItem {
    Media media{};
    bool oldPathMissing{};
};
Q_DECLARE_METATYPE(ImportItem)
Q_DECLARE_METATYPE(QList<ImportItem>)

struct VideoFilter {
    QString text{};
    int sort{};
    QString channel{};
    QString tags{};
    bool anyTag{};
    int minDur{};
    int maxDur{};
    int height{};
    int watched{}; // 0 = alle, 1 = gesehen, 2 = ungesehen
    int rating{};  // 0 = alle, -1 = unbewertet, 1..5 = mindestens N Sterne
    int missing{}; // 0 = alle, 1 = vorhanden, 2 = fehlt
    int days{};
    qint64 playlist{};

    static VideoFilter fromVariantMap(const QVariantMap& map, const QString& text, int sort);
};

struct LibraryStats {
    int count{};
    int unwatchedCount{};
    int topRatedCount{};
    double totalDuration{};
    qint64 totalSize{};
};

struct BatchSummary {
    int added{};
    int duplicates{};
    int moved{};
    int errors{};
    QList<qint64> insertedIds{};
    QStringList newChannels{};
    QString lastError{};
};

struct DeletedVideoSnapshot {
    QList<QVariantMap> videos{};
    QHash<qint64, QStringList> tags{};
    QHash<qint64, QList<QPair<qint64, int>>> playlists{};
    QHash<QString, QString> colors{};
};

class Database {
  public:
    static constexpr int kSchemaVersion = 4;
    static const QList<QByteArray>& videoFields();

    Database();
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    [[nodiscard]] std::expected<void, QString> open(const QString& filePath);
    void close();
    [[nodiscard]] bool isOpen() const;

    // Optional totalCount: receives the total number of matching rows when the query returns
    // at least one row. Callers handle empty results themselves (e.g. total = 0 at offset 0
    // or total = loaded rows when a refill returns no next row).
    [[nodiscard]] std::expected<QList<QVariantMap>, QString>
    queryVideos(const VideoFilter& filter, int limit = -1, int offset = 0, int* totalCount = nullptr) const;
    [[nodiscard]] std::expected<int, QString> countVideos(const VideoFilter& filter) const;
    [[nodiscard]] std::expected<QVariantMap, QString> videoById(qint64 id) const;
    [[nodiscard]] std::expected<LibraryStats, QString> stats() const;
    [[nodiscard]] std::expected<QVariantList, QString> list(const QString& what) const;
    [[nodiscard]] std::expected<QHash<QString, QString>, QString> loadColors() const;
    [[nodiscard]] std::expected<QSet<QString>, QString> existingTagKeys() const;
    [[nodiscard]] std::expected<QSet<QString>, QString> knownPaths() const;
    [[nodiscard]] std::expected<QList<QPair<qint64, QString>>, QString> videoPaths() const;
    [[nodiscard]] std::expected<int, QString> setFileMissing(const QHash<qint64, bool>& states);
    [[nodiscard]] std::expected<QHash<QString, QString>, QString> knownHashes() const;
    [[nodiscard]] std::expected<QString, QString> titleByVideoId(const QString& videoId) const;
    [[nodiscard]] std::expected<qint64, QString> idByHash(const QString& hash) const;

    [[nodiscard]] BatchSummary batchInsert(const QList<ImportItem>& items);
    [[nodiscard]] std::expected<void, QString> setRating(qint64 id, int stars);
    [[nodiscard]] std::expected<void, QString> setWatched(qint64 id, bool watched);
    [[nodiscard]] std::expected<void, QString> deleteVideo(qint64 id);
    [[nodiscard]] std::expected<int, QString> setRating(const QList<qint64>& ids, int stars);
    [[nodiscard]] std::expected<int, QString> setWatched(const QList<qint64>& ids, bool watched);
    [[nodiscard]] std::expected<QStringList, QString> deleteVideos(const QList<qint64>& ids);
    [[nodiscard]] std::expected<DeletedVideoSnapshot, QString>
    snapshotForDelete(const QList<qint64>& ids) const;
    [[nodiscard]] std::expected<void, QString> restoreDeleteSnapshot(const DeletedVideoSnapshot& snapshot);

    [[nodiscard]] std::expected<void, QString> addTag(qint64 id, const QString& tag);
    [[nodiscard]] std::expected<int, QString> addTag(const QList<qint64>& ids, const QString& tag);
    [[nodiscard]] std::expected<void, QString> removeTag(qint64 id, const QString& tag);
    [[nodiscard]] std::expected<int, QString> tagChannel(const QString& channel);
    [[nodiscard]] std::expected<void, QString> renameTag(const QString& oldTag, const QString& newTag);
    [[nodiscard]] std::expected<void, QString> deleteTag(const QString& tag);
    [[nodiscard]] std::expected<void, QString> setColor(const QString& tag, const QString& color);

    [[nodiscard]] std::expected<qint64, QString> createPlaylist(const QString& name);
    [[nodiscard]] std::expected<void, QString> renamePlaylist(qint64 playlist, const QString& name);
    [[nodiscard]] std::expected<void, QString> deletePlaylist(qint64 playlist);
    [[nodiscard]] std::expected<bool, QString> addToPlaylist(qint64 playlist, qint64 video);
    [[nodiscard]] std::expected<int, QString> addToPlaylist(qint64 playlist, const QList<qint64>& ids);
    [[nodiscard]] std::expected<void, QString> removeFromPlaylist(qint64 playlist, qint64 video);
    [[nodiscard]] std::expected<int, QString> removeFromPlaylist(qint64 playlist, const QList<qint64>& ids);
    [[nodiscard]] std::expected<bool, QString> moveInPlaylist(qint64 playlist, qint64 video, int delta);

    [[nodiscard]] std::expected<void, QString> checkIntegrity() const;

  private:
    [[nodiscard]] QSqlDatabase db() const;
    [[nodiscard]] std::expected<void, QString> exec(const QString& sql, const QVariantList& args = {}) const;
    [[nodiscard]] bool tableExists(const QString& name) const;
    [[nodiscard]] std::expected<bool, QString> videoColumnExists(const QString& column) const;
    [[nodiscard]] std::expected<bool, QString> hasRequiredSchemaObjects() const;
    [[nodiscard]] std::expected<void, QString> ensureVideoSourceColumns() const;
    [[nodiscard]] std::expected<void, QString> ensureVideoMissingColumn() const;
    [[nodiscard]] std::expected<void, QString> migrate();
    [[nodiscard]] std::expected<void, QString> migrateToV1();
    [[nodiscard]] std::expected<void, QString> migrateToV2();
    [[nodiscard]] std::expected<void, QString> migrateToV3();
    [[nodiscard]] std::expected<void, QString> migrateToV4();
    [[nodiscard]] std::expected<void, QString> createSchemaV1Tables(bool asNew) const;
    [[nodiscard]] std::expected<void, QString> createIndexesAndFts(bool rebuildFts) const;
    [[nodiscard]] std::expected<void, QString> pruneOrphanColors() const;

    QString m_connectionName{};
};
