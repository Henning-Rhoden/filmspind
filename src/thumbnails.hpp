#pragma once

#include <QObject>
#include <QSet>
#include <QString>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <thread>

class ThumbnailCache : public QObject {
    Q_OBJECT
  public:
    struct CacheStats {
        int count{};
        qint64 bytes{};
    };

    explicit ThumbnailCache(QObject* parent = nullptr);
    ~ThumbnailCache() override;

    void setCacheDir(const QString& dir);
    [[nodiscard]] QString cacheDir() const;
    [[nodiscard]] CacheStats stats() const;

    // Gibt sofort eine file://-URL zurück, wenn das Thumbnail im Cache liegt;
    // andernfalls "" und startet bei Bedarf die asynchrone Erstellung.
    [[nodiscard]] QString request(const QString& hash, const QString& videoPath, double duration);
    void remove(const QString& hash);
    void clear();

  signals:
    void ready(const QString& hash);

  private:
    struct Job {
        QString hash{};
        QString videoPath{};
        double duration{};
    };

    void ensureWorkerStarted();
    void workerLoop(std::stop_token stop);
    [[nodiscard]] bool isJobStaleLocked(std::uint64_t generation, const QString& hash) const;
    [[nodiscard]] bool isJobStale(std::uint64_t generation, const QString& hash) const;
    [[nodiscard]] QString cacheFilePath(const QString& hash) const;
    [[nodiscard]] bool generateThumbnail(const Job& job, const QString& tmpPath, std::uint64_t generation,
                                         std::stop_token stop) const;

    mutable std::mutex m_mutex;
    std::condition_variable_any m_cv;
    QString m_cacheDir{};
    QSet<QString> m_attempted;
    std::deque<Job> m_queue;
    std::uint64_t m_generation{0};
    std::uint64_t m_tmpSeq{0};
    QString m_activeHash{};
    bool m_activeCancelled{false};
    mutable bool m_hasFfmpeg{false};
    mutable bool m_ffmpegChecked{false};
    std::jthread m_worker; // zuletzt: weckt condition_variable_any via request_stop()
};
