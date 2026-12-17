#pragma once

#include "download_types.hpp"

#include <QAbstractListModel>
#include <QByteArray>
#include <QList>
#include <QPointer>
#include <QProcess>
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
#include <memory>
#include <optional>
#include <stop_token>
#include <thread>

class Library;
class QFile;
class QNetworkAccessManager;
class QNetworkReply;

class Downloader : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Downloader is provided by C++.")

    Q_PROPERTY(int count READ count NOTIFY queueChanged)
    Q_PROPERTY(int activeCount READ activeCount NOTIFY queueChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY queueChanged)
    Q_PROPERTY(bool hasCompletedItems READ hasCompletedItems NOTIFY queueChanged)
    Q_PROPERTY(double currentProgress READ currentProgress NOTIFY queueChanged)
    Q_PROPERTY(QString currentSummary READ currentSummary NOTIFY queueChanged)

    Q_PROPERTY(QString downloadDir READ downloadDir WRITE setDownloadDir NOTIFY downloadDirChanged)
    Q_PROPERTY(QString quality READ quality WRITE setQuality NOTIFY qualityChanged)
    Q_PROPERTY(QVariantList qualityOptions READ qualityOptions NOTIFY toolsChanged)

    Q_PROPERTY(bool ytDlpAvailable READ ytDlpAvailable NOTIFY toolsChanged)
    Q_PROPERTY(bool ytDlpManaged READ ytDlpManaged NOTIFY toolsChanged)
    Q_PROPERTY(bool ytDlpWritable READ ytDlpWritable NOTIFY toolsChanged)
    Q_PROPERTY(QString ytDlpVersion READ ytDlpVersion NOTIFY toolsChanged)
    Q_PROPERTY(QString ytDlpPath READ ytDlpPath NOTIFY toolsChanged)
    Q_PROPERTY(bool ffmpegAvailable READ ffmpegAvailable NOTIFY toolsChanged)
    Q_PROPERTY(QString jsRuntime READ jsRuntime NOTIFY toolsChanged)

    Q_PROPERTY(bool updating READ updating NOTIFY updateChanged)
    Q_PROPERTY(QString updateStatus READ updateStatus NOTIFY updateChanged)
    Q_PROPERTY(QString updateStatusKind READ updateStatusKind NOTIFY updateChanged)
    Q_PROPERTY(double updateProgress READ updateProgress NOTIFY updateChanged)

  public:
    enum ItemStatus {
        Queued = 0,
        Downloading,
        Merging,
        Importing,
        Done,
        Duplicate,
        Cancelled,
        Failed,
    };
    Q_ENUM(ItemStatus)

    enum Role {
        IdRole = Qt::UserRole,
        UrlRole,
        VideoIdRole,
        TitleRole,
        QualityRole,
        QualityLabelRole,
        TargetDirRole,
        PlaylistIdRole,
        StatusRole,
        StatusLabelRole,
        ProgressRole,
        SpeedRole,
        EtaRole,
        DetailRole,
        FilePathRole,
        ImportedVideoIdRole,
    };

#ifdef FILMSPIND_ENABLE_TEST_HOOKS
    using UpdateFetchCallback = std::function<void(std::expected<FetchedYtDlpRelease, QString>)>;
    using UpdateFetcher = std::function<void(const QString& managedBinDir, UpdateFetchCallback done)>;
#endif

    explicit Downloader(Library* library = nullptr, QObject* parent = nullptr);
    ~Downloader() override;
    Downloader(const Downloader&) = delete;
    Downloader& operator=(const Downloader&) = delete;

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] int count() const { return static_cast<int>(m_items.size()); }
    [[nodiscard]] int activeCount() const { return m_activeCount; }
    [[nodiscard]] bool busy() const { return m_activeCount > 0; }
    [[nodiscard]] bool hasCompletedItems() const { return m_hasCompleted; }
    [[nodiscard]] double currentProgress() const { return m_currentProgress; }
    [[nodiscard]] const QString& currentSummary() const { return m_currentSummary; }

    [[nodiscard]] const QString& downloadDir() const { return m_downloadDir; }
    void setDownloadDir(const QString& dir);

    [[nodiscard]] const QString& quality() const { return m_quality; }
    void setQuality(const QString& quality);
    [[nodiscard]] QVariantList qualityOptions() const;

    [[nodiscard]] bool ytDlpAvailable() const { return m_ytDlpAvailable; }
    [[nodiscard]] bool ytDlpManaged() const { return m_ytDlpManaged; }
    [[nodiscard]] bool ytDlpWritable() const { return m_ytDlpWritable; }
    [[nodiscard]] const QString& ytDlpVersion() const { return m_ytDlpVersion; }
    [[nodiscard]] const QString& ytDlpPath() const { return m_ytDlpPath; }
    [[nodiscard]] bool ffmpegAvailable() const { return m_ffmpegAvailable; }
    [[nodiscard]] const QString& jsRuntime() const { return m_jsRuntime; }

    [[nodiscard]] bool updating() const { return m_updating; }
    [[nodiscard]] const QString& updateStatus() const { return m_updateStatus; }
    [[nodiscard]] const QString& updateStatusKind() const { return m_updateStatusKind; }
    [[nodiscard]] double updateProgress() const { return m_updateProgress; }

    Q_INVOKABLE QVariantMap enqueue(const QString& url, const QString& quality = {},
                                    const QString& targetDir = {}, qint64 playlistId = 0);
    Q_INVOKABLE void cancelItem(int id);
    Q_INVOKABLE void removeItem(int id);
    Q_INVOKABLE void retryItem(int id);
    Q_INVOKABLE void cancelAll();
    Q_INVOKABLE void clearFinished();
    Q_INVOKABLE void setDownloadDirUrl(const QUrl& folderUrl);
    Q_INVOKABLE QUrl downloadDirUrl() const { return QUrl::fromLocalFile(m_downloadDir); }
    Q_INVOKABLE void refreshTools();
    Q_INVOKABLE void retranslate();
    Q_INVOKABLE void updateYtDlp();
    Q_INVOKABLE void cancelUpdate();
    Q_INVOKABLE void resetManagedYtDlp();
    Q_INVOKABLE QString defaultDownloadDirPath() const;
    Q_INVOKABLE QString qualityLabel(const QString& quality) const;
    // Rückgabe per Wert (Q_INVOKABLE mit const QString& liefert in Qt-6-QML sonst undefined)
    // cppcheck-suppress returnByReference
    Q_INVOKABLE QString managedBinaryPath() const { return managedYtDlpPath(); }

    void stopAndWait();

#ifdef FILMSPIND_ENABLE_TEST_HOOKS
    // Test-Hooks (nicht für QML exponiert, nur in Test-Builds kompiliert)
    void setManagedBinDir(const QString& dir);
    void setUpdateFetcherForTest(UpdateFetcher fetcher);
#endif

    // Reine Hilfsfunktionen (auch direkt durch Unit-Tests abgedeckt)
    [[nodiscard]] static std::expected<ParsedYouTubeUrl, QString> parseYouTubeUrl(const QString& raw);
    [[nodiscard]] static QString normalizeQuality(const QString& quality);
    [[nodiscard]] static QString formatSpecForQuality(const QString& quality);
    [[nodiscard]] static QString labelForQuality(const QString& quality);
    [[nodiscard]] static QString labelForStatus(ItemStatus status);
    [[nodiscard]] static QString defaultDownloadDir();
    [[nodiscard]] static std::optional<DownloadProgressSample> parseProgressLine(const QString& line);
    [[nodiscard]] static std::optional<QString> parseSha256Sums(const QByteArray& content,
                                                                const QString& fileName);
    [[nodiscard]] static std::optional<QString> parseReleaseTagFromLocation(const QUrl& location);
    [[nodiscard]] static bool isAllowedUpdateUrl(const QUrl& url);
    [[nodiscard]] static bool isPackageManagerMessage(const QString& output);
    [[nodiscard]] static std::expected<QString, QString>
    installVerifiedBinary(const QString& tempFile, const QString& destFile, const QString& expectedSha256,
                          bool verifyExecutable = true, std::stop_token stop = {});

  signals:
    void queueChanged();
    void downloadDirChanged();
    void qualityChanged();
    void toolsChanged();
    void updateChanged();
    void downloadFinished(int id, const QString& title, bool added, const QString& message);
    void updateFinished(bool ok, const QString& message);

  private:
    struct QueueItem {
        int id{};
        QString url{};
        QString videoId{};
        QString title{};
        QString quality{};
        QString targetDir{};
        qint64 playlistId{};
        ItemStatus status{Queued};
        double progress{-1.0};
        QString speed{};
        QString eta{};
        QString detail{};
        QString filePath{};
        qint64 importedVideoId{};
    };

    [[nodiscard]] QString managedBinDir() const;
    [[nodiscard]] QString managedYtDlpPath() const;
    [[nodiscard]] qsizetype indexOfId(int id) const;
    static bool isActiveStatus(ItemStatus status);

    void notifyRow(qsizetype row);
    void recomputeSummary();
    void resolveToolsSync();
    void startNext();
    void onDownloadStdout();
    void onDownloadStderr();
    void handleStdoutLine(const QString& line);
    void onDownloadFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onDownloadError(QProcess::ProcessError procError);
    void startProbeForActive(const QString& filePath);
    void joinProbeThread();
    void joinInstallThread();

    void setUpdateState(bool updating, const QString& status, const QString& kind, double progress = -1.0);
    void finishUpdate(bool ok, const QString& status, const QString& kind = {});
    void onUpdateProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onUpdateProcessError(QProcess::ProcessError procError);
    void startManagedUpdate();
    void ensureNetworkManager();
    void fetchReleaseTag();
    void fetchChecksums(const QString& tag, const QUrl& url, int redirectsLeft);
    void fetchBinary(const QString& tag, const QString& expectedSha256, const QUrl& url, int redirectsLeft);
    void abortActiveReply();
    void cleanupUpdateTempFile();
    void completeManagedInstall(std::expected<FetchedYtDlpRelease, QString> fetched);

    QPointer<Library> m_library;
    QList<QueueItem> m_items;
    int m_nextId{1};
    int m_activeItemId{0};
    bool m_activeCancelled{false};
    std::uint64_t m_activeGeneration{0};
    QByteArray m_stdoutBuf;
    QByteArray m_stderrBuf;
    QStringList m_stderrTail;
    QString m_activeOutputFile{};

    int m_activeCount{0};
    int m_lastCount{0};
    bool m_hasCompleted{false};
    double m_currentProgress{-1.0};
    QString m_currentSummary{};

    QString m_downloadDir{};
    QString m_quality{QStringLiteral("best")};
    QString m_managedBinDirOverride{};

    bool m_toolsResolved{false};
    bool m_ytDlpAvailable{false};
    bool m_ytDlpManaged{false};
    bool m_ytDlpWritable{false};
    QString m_ytDlpVersion{};
    QString m_ytDlpPath{};
    bool m_ffmpegAvailable{false};
    QString m_jsRuntime{};

    bool m_updating{false};
    bool m_updateCancelled{false};
    std::uint64_t m_updateGeneration{0};
    std::uint64_t m_activeUpdateProcGen{0};
    std::uint64_t m_versionGeneration{0};
    std::uint64_t m_activeVersionProcGen{0};
    QString m_updateStatus{};
    QString m_updateStatusKind{QStringLiteral("info")};
    double m_updateProgress{-1.0};
    QByteArray m_updateProcOutput;

    QProcess m_downloadProc;
    QTimer m_downloadKillTimer;
    QProcess m_versionProc;
    QTimer m_versionTimeoutTimer;
    QProcess m_updateProc;
    QTimer m_updateTimeoutTimer;
    QTimer m_replyTimeoutTimer;

    QNetworkAccessManager* m_nam{nullptr};
    QPointer<QNetworkReply> m_activeReply;
    std::unique_ptr<QFile> m_updateTempFile;
    QString m_updateTempPath{};
#ifdef FILMSPIND_ENABLE_TEST_HOOKS
    UpdateFetcher m_updateFetcherForTest{};
#endif

    std::jthread m_probeThread;
    std::jthread m_installThread;
};
