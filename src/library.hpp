#pragma once

#include "database.hpp"
#include "importer.hpp"
#include "thumbnails.hpp"

#include <QAbstractListModel>
#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>
#include <cstdint>
#include <expected>
#include <functional>
#include <optional>

class Library : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Library is provided by C++.")

    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString statusKind READ statusKind NOTIFY statusChanged)
    Q_PROPERTY(QString stats READ stats NOTIFY statsChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY statsChanged)
    Q_PROPERTY(int unwatchedCount READ unwatchedCount NOTIFY statsChanged)
    Q_PROPERTY(int topRatedCount READ topRatedCount NOTIFY statsChanged)
    Q_PROPERTY(double totalDuration READ totalDuration NOTIFY statsChanged)
    Q_PROPERTY(qint64 totalSize READ totalSize NOTIFY statsChanged)
    Q_PROPERTY(int visibleCount READ visibleCount NOTIFY visibleCountChanged)
    Q_PROPERTY(int matchedCount READ matchedCount NOTIFY matchedCountChanged)
    Q_PROPERTY(int selectionCount READ selectionCount NOTIFY selectionChanged)
    Q_PROPERTY(bool hasMore READ hasMore NOTIFY hasMoreChanged)
    Q_PROPERTY(int pageSize READ pageSize CONSTANT)
    Q_PROPERTY(bool playlistFiltered READ playlistFiltered NOTIFY filterChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool cancelling READ cancelling NOTIFY busyChanged)
    Q_PROPERTY(bool undoAvailable READ undoAvailable NOTIFY undoAvailableChanged)
    Q_PROPERTY(int colorRevision READ colorRevision NOTIFY colorsChanged)
    Q_PROPERTY(int thumbnailRevision READ thumbnailRevision NOTIFY thumbnailsChanged)
    Q_PROPERTY(QVariantList tags READ tags NOTIFY tagsChanged)
    Q_PROPERTY(QVariantList playlists READ playlists NOTIFY playlistsChanged)
    Q_PROPERTY(QVariantList channels READ channels NOTIFY channelsChanged)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)

  public:
    enum PlaylistAddResult {
        PlaylistAddError = -1,
        PlaylistAlreadyExists = 0,
        PlaylistAdded = 1,
    };
    Q_ENUM(PlaylistAddResult)

    struct SingleImportResult {
        enum class Outcome { Added, Duplicate, Moved, Error };
        Outcome outcome{Outcome::Error};
        qint64 videoId{};
        QString message{};
    };

    explicit Library(QObject* parent = nullptr);
    ~Library() override = default;

    [[nodiscard]] std::expected<void, QString> open(const QString& dbPath = {}, const QString& cacheDir = {});
    [[nodiscard]] bool isOpen() const { return m_db.isOpen(); }
    [[nodiscard]] QString titleForVideoId(const QString& videoId);
    [[nodiscard]] QHash<QString, QString> knownHashes();
    [[nodiscard]] SingleImportResult importProbedMedia(const Media& media, qint64 playlistId = 0,
                                                       bool oldPathMissing = false);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] const QString& status() const { return m_status; }
    [[nodiscard]] const QString& statusKind() const { return m_statusKind; }
    [[nodiscard]] const QString& stats() const { return m_stats; }
    [[nodiscard]] int totalCount() const { return m_totalCount; }
    [[nodiscard]] int unwatchedCount() const { return m_unwatchedCount; }
    [[nodiscard]] int topRatedCount() const { return m_topRatedCount; }
    [[nodiscard]] double totalDuration() const { return m_totalDuration; }
    [[nodiscard]] qint64 totalSize() const { return m_totalSize; }
    [[nodiscard]] int visibleCount() const { return static_cast<int>(m_rows.size()); }
    [[nodiscard]] int matchedCount() const { return m_matchedCount; }
    [[nodiscard]] int selectionCount() const { return static_cast<int>(m_selected.size()); }
    [[nodiscard]] bool hasMore() const { return m_hasMore; }
    [[nodiscard]] int pageSize() const { return kPageSize; }
    [[nodiscard]] bool playlistFiltered() const { return m_playlistFiltered; }
    [[nodiscard]] double progress() const { return m_progress; }
    [[nodiscard]] bool busy() const { return m_busy; }
    [[nodiscard]] bool cancelling() const { return m_cancelling; }
    [[nodiscard]] bool undoAvailable() const { return m_undoSnapshot.has_value(); }
    [[nodiscard]] int colorRevision() const { return m_colorRevision; }
    [[nodiscard]] int thumbnailRevision() const { return m_thumbnailRevision; }
    [[nodiscard]] QVariantList tags() const { return m_tags; }
    [[nodiscard]] QVariantList playlists() const { return m_playlists; }
    [[nodiscard]] QVariantList channels() const { return m_channels; }
    [[nodiscard]] QString appVersion() const;

    Q_INVOKABLE void setUiLanguage(const QString& language);
    Q_INVOKABLE void importFolder(const QUrl& folder);
    Q_INVOKABLE void cancelImport();
    Q_INVOKABLE void search(const QString& text, int sort);
    Q_INVOKABLE void setFilter(const QVariantMap& filter);
    Q_INVOKABLE void loadMore();
    Q_INVOKABLE QVariantList list(const QString& what) const;
    Q_INVOKABLE QVariantList timeline() const;
    Q_INVOKABLE QVariantMap byId(qint64 id) const;
    Q_INVOKABLE QVariantMap get(int row) const { return m_rows.value(row); }
    Q_INVOKABLE int indexOfVideo(qint64 id) const;

    Q_INVOKABLE QString color(const QString& tag) const;
    Q_INVOKABLE bool setColor(const QString& tag, const QString& color);
    Q_INVOKABLE bool addTag(qint64 id, const QString& tag);
    Q_INVOKABLE bool removeTag(qint64 id, const QString& tag);
    Q_INVOKABLE bool tagChannel(const QString& channel);
    Q_INVOKABLE QStringList tagChannels(const QStringList& channels);
    Q_INVOKABLE bool renameTag(const QString& oldTag, const QString& newTag);
    Q_INVOKABLE bool deleteTag(const QString& tag);

    Q_INVOKABLE bool createPlaylist(const QString& name);
    Q_INVOKABLE bool renamePlaylist(qint64 playlist, const QString& name);
    Q_INVOKABLE bool deletePlaylist(qint64 playlist);
    Q_INVOKABLE PlaylistAddResult addToPlaylist(qint64 playlist, qint64 video);
    Q_INVOKABLE bool removeFromPlaylist(qint64 playlist, qint64 video);
    Q_INVOKABLE bool move(qint64 playlist, qint64 video, int delta);

    Q_INVOKABLE bool rate(qint64 id, int stars);
    Q_INVOKABLE bool setWatched(qint64 id, bool watched);
    Q_INVOKABLE bool deleteVideo(qint64 id);
    Q_INVOKABLE void checkFiles();
    Q_INVOKABLE bool undoDelete();

    Q_INVOKABLE bool isSelected(qint64 id) const;
    Q_INVOKABLE void toggleSelected(qint64 id);
    Q_INVOKABLE void setRangeSelected(int fromRow, int toRow, bool selected);
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE bool bulkSetWatched(bool watched);
    Q_INVOKABLE bool bulkRate(int stars);
    Q_INVOKABLE bool bulkAddTag(const QString& tag);
    Q_INVOKABLE int bulkAddToPlaylist(qint64 playlist);
    Q_INVOKABLE bool bulkRemoveFromPlaylist(qint64 playlist);
    Q_INVOKABLE bool bulkDelete();

    Q_INVOKABLE bool exportTo(const QUrl& file);
    Q_INVOKABLE void play(qint64 id, const QString& path);
    Q_INVOKABLE void openSourceUrl(const QString& rawUrl);
    Q_INVOKABLE void revealInFileManager(const QString& path);
    Q_INVOKABLE void copyToClipboard(const QString& text);
    Q_INVOKABLE QString thumbnailUrl(const QString& hash, const QString& videoPath, double duration = 0.0);
    Q_INVOKABLE void clearThumbnailCache();
    Q_INVOKABLE QVariantMap thumbnailCacheInfo() const;
    // Rückgabe per Wert (Q_INVOKABLE mit const QString& liefert in Qt-6-QML sonst undefined)
    // cppcheck-suppress returnByReference
    Q_INVOKABLE QString libraryPath() const { return m_dbPath; }
    Q_INVOKABLE QString prettyPath(const QString& path) const;
    Q_INVOKABLE QUrl firstDirectoryUrl(const QList<QUrl>& urls) const;

#ifdef FILMSPIND_ENABLE_TEST_HOOKS
    void setOpenUrlHandlerForTest(std::function<bool(const QUrl&)> handler);
#endif

  signals:
    void statusChanged();
    void statsChanged();
    void visibleCountChanged();
    void matchedCountChanged();
    void selectionChanged();
    void hasMoreChanged();
    void filterChanged();
    void progressChanged();
    void busyChanged();
    void undoAvailableChanged();
    void colorsChanged();
    void thumbnailsChanged();
    void tagsChanged();
    void playlistsChanged();
    void channelsChanged();
    void videoUpdated(qint64 id);
    void videoRemoved(qint64 id);
    void error(const QString& message);
    void suggest(const QStringList& channels);

  private:
    static int roleForField(QByteArrayView name);
    static int selectedRole();
    static constexpr int kPageSize = 100;
    void applySelection(QSet<qint64> next);
    [[nodiscard]] QList<qint64> selectedIds() const;
    void rebuildRowIndex();
    [[nodiscard]] bool computePlaylistFiltered() const;
    void updatePlaylistFiltered();
    void clearState();
    void setStatus(const QString& text, const QString& kind = QStringLiteral("info"));
    void setProgress(double value);
    void reload();
    void reloadStats();
    void reloadTags();
    void reloadPlaylists();
    void reloadChannels();
    void reloadColors();
    void refreshMatchedCount();
    void refillLoadedPage();
    void reloadAllMeta();
    void refreshSingleRow(qint64 id);
    void updateFileMissing(qint64 id, bool missing);
    void onBatchReady(const QList<ImportItem>& items);
    void onImportFinished(int scanned, bool cancelled, const QList<ImportFailure>& failures);

    Database m_db;
    QList<QVariantMap> m_rows;
    QHash<qint64, int> m_rowIndex;
    QSet<qint64> m_selected;
    int m_matchedCount{};
    bool m_hasMore{};
    QString m_text{};
    int m_sort{};
    QVariantMap m_filterMap{};
    VideoFilter m_filter{};
    bool m_hasFilter{};
    bool m_playlistFiltered{};
    std::optional<DeletedVideoSnapshot> m_undoSnapshot;

    QString m_dbPath{};
    QString m_status{};
    QString m_statusKind{QStringLiteral("info")};
    QString m_stats{};
    int m_totalCount{};
    int m_unwatchedCount{};
    int m_topRatedCount{};
    double m_totalDuration{};
    qint64 m_totalSize{};
    double m_progress{};
    bool m_busy{};
    bool m_cancelling{};
    int m_colorRevision{};
    int m_thumbnailRevision{};
    std::uint64_t m_thumbnailEpoch{};
    QHash<QString, std::uint64_t> m_hashThumbEpochs;

    QHash<QString, QString> m_colors;
    QVariantList m_tags;
    QVariantList m_playlists;
    QVariantList m_channels;

    // Zähler für den laufenden Import
    int m_importAdded{};
    int m_importDuplicates{};
    int m_importMoved{};
    int m_importDbErrors{};
    QSet<QString> m_importNewChannels;

    QTimer m_thumbNotifyTimer;
    ThumbnailCache m_thumbnails;
    Importer m_importer; // zuletzt: stoppt Worker vor Zerstörung von m_db
#ifdef FILMSPIND_ENABLE_TEST_HOOKS
    std::function<bool(const QUrl&)> m_openUrlHandlerForTest{};
#endif
};
