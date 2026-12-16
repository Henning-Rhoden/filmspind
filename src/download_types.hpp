#pragma once

#include <QString>

// Shared download-related value types (kept out of downloader.hpp to limit include weight).

struct ParsedYouTubeUrl {
    QString videoId{};
    QString canonicalUrl{};
};

struct DownloadProgressSample {
    double progress{-1.0}; // 0.0..1.0 or -1.0 if unknown
    QString speed{};
    QString eta{};
    QString title{};
};

struct FetchedYtDlpRelease {
    QString tag{};
    QString tempFilePath{};
    QString expectedSha256{};
};
