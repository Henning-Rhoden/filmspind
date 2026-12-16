pragma Singleton

import QtQuick

QtObject {
    function clampRating(rating: int): int {
        return Math.max(0, Math.min(5, rating || 0))
    }

    function formatDuration(seconds: real): string {
        if (!isFinite(seconds) || seconds <= 0) {
            return "0:00"
        }
        const total = Math.round(seconds)
        const hours = Math.floor(total / 3600)
        const minutes = Math.floor((total % 3600) / 60)
        const secs = total % 60
        if (hours > 0) {
            return hours + ":" + String(minutes).padStart(2, "0") + ":" + String(secs).padStart(2, "0")
        }
        return minutes + ":" + String(secs).padStart(2, "0")
    }

    function formatHoursLong(seconds: real): string {
        if (!isFinite(seconds) || seconds <= 0) {
            return "0 min"
        }
        const total = Math.round(seconds)
        const hours = Math.floor(total / 3600)
        const minutes = Math.floor((total % 3600) / 60)
        if (hours > 0) {
            return hours + " h " + minutes + " min"
        }
        return minutes + " min"
    }

    function resolutionLabel(videoHeight: int): string {
        if (videoHeight >= 2160) {
            return "4K"
        }
        if (videoHeight >= 1440) {
            return "1440p"
        }
        if (videoHeight > 0) {
            return videoHeight + "p"
        }
        return "–"
    }

    function formatSize(bytes: real): string {
        if (!isFinite(bytes) || bytes <= 0) {
            return "0 B"
        }
        const units = ["B", "KiB", "MiB", "GiB", "TiB"]
        let scaled = bytes
        let idx = 0
        while (scaled >= 1024 && idx < units.length - 1) {
            scaled /= 1024
            idx++
        }
        if (idx === 0) {
            return Math.round(scaled) + " B"
        }
        const decimals = idx >= 3 ? 2 : 1
        return scaled.toFixed(decimals).replace(".", ",") + " " + units[idx]
    }

    function formatDate(isoUtc: string): string {
        if (!isoUtc) {
            return "–"
        }
        const normalized = isoUtc.indexOf("T") >= 0 ? isoUtc : (isoUtc.replace(" ", "T") + "Z")
        const dt = new Date(normalized)
        if (isNaN(dt.getTime())) {
            return isoUtc
        }
        const dd = String(dt.getDate()).padStart(2, "0")
        const mm = String(dt.getMonth() + 1).padStart(2, "0")
        const yyyy = dt.getFullYear()
        return dd + "." + mm + "." + yyyy
    }

    function normalizeKey(text: string): string {
        const trimmed = String(text || "").trim()
        const normalized = (typeof trimmed.normalize === "function") ? trimmed.normalize("NFC") : trimmed
        return normalized.toLowerCase()
    }

    function toOpaqueHex(c: color): string {
        const toHex = v => Math.max(0, Math.min(255, Math.round(v * 255))).toString(16).padStart(2, "0")
        return "#" + toHex(c.r) + toHex(c.g) + toHex(c.b)
    }

    function truncate(text: string, maxLen: int): string {
        const s = String(text || "")
        if (s.length <= maxLen) {
            return s
        }
        return s.slice(0, Math.max(1, maxLen - 1)) + "…"
    }

    function hasKey(obj: var, key: string): bool {
        return obj !== null && obj !== undefined &&
               Object.prototype.hasOwnProperty.call(obj, key)
    }

    function withAlpha(hexColor: string, alpha: real): string {
        const raw = String(hexColor || "").trim()
        const validHex = /^#([0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/.test(raw)
        const c = Qt.color(validHex ? raw : "#58a6ff")
        return Qt.rgba(c.r, c.g, c.b, Math.max(0, Math.min(1, isFinite(alpha) ? alpha : 1))).toString()
    }
}
