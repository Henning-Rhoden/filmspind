pragma Singleton

import QtQuick

QtObject {
    // Abgestufte dunkle Flächen (Modern Studio Dark – verfeinerte Hierarchie)
    readonly property color bgCanvas: "#0a0e13"
    readonly property color bgSidebar: "#0e131a"
    readonly property color bgTopBar: "#0e131a"
    readonly property color bgSurface: "#141a22"
    readonly property color bgSurfaceHover: "#1a222d"
    readonly property color bgSurfaceElevated: "#1c2531"
    readonly property color bgSurfaceElevatedHover: "#243040"
    readonly property color bgSurfaceActive: "#15263b"
    readonly property color bgPopup: "#141b24"
    readonly property color bgInput: "#0c1117"
    readonly property color bgModalDim: "#b304070b"
    readonly property color bgBadgeDark: "#e30a0e13"

    // Rahmen & Trennlinien
    readonly property color borderSubtle: "#1d2530"
    readonly property color borderDefault: "#2a3544"
    readonly property color borderStrong: "#3d4b5e"
    readonly property color borderAccent: "#3b82f6"
    readonly property color borderFocus: "#60a5fa"

    // Typografie (leicht verbesserter Kontrast für textMuted)
    readonly property color textPrimary: "#f0f4f8"
    readonly property color textSecondary: "#9da9b8"
    readonly property color textMuted: "#748091"

    // Akzente & Semantik
    readonly property color accent: "#3b82f6"
    readonly property color accentHover: "#5899ff"
    readonly property color accentPressed: "#2563eb"
    readonly property color accentText: "#79c0ff"
    readonly property color accentSubtle: "#152942"
    readonly property color success: "#3fb950"
    readonly property color successSubtle: "#12291b"
    readonly property color warning: "#e3b341"
    readonly property color warningSubtle: "#2b2412"
    readonly property color danger: "#f85149"
    readonly property color dangerHover: "#ff6b63"
    readonly property color dangerSubtle: "#2e1619"
    readonly property color purple: "#bc8cff"

    // Radien
    readonly property int radiusSm: 6
    readonly property int radiusMd: 10
    readonly property int radiusLg: 14
    readonly property int radiusPill: 999

    // Layout-Maße
    readonly property int sidebarWidth: 236
    readonly property int sidebarCollapsedWidth: 64
    readonly property int topBarHeight: 60
    readonly property int statusBarHeight: 34

    // Karten-Mindestbreite je nach Dichte-Stufe
    function cardMinWidth(density: string): int {
        if (density === "compact") return 208
        if (density === "large") return 312
        return 252
    }

    // Deterministischer dunkler Studio-Farbverlauf für Karten ohne Thumbnail
    function channelPalette(seed: string): var {
        const palettes = [
            ["#16263d", "#0e1522", "#58a6ff"],
            ["#152e27", "#0d1715", "#3fb950"],
            ["#281c3c", "#130f1e", "#bc8cff"],
            ["#332215", "#17110d", "#f0883e"],
            ["#162a33", "#0d161b", "#56d4dd"],
            ["#331926", "#170e13", "#f778ba"]
        ]
        const s = String(seed || "")
        let hash = 0
        for (let i = 0; i < s.length; ++i) {
            hash = ((hash << 5) - hash + s.charCodeAt(i)) | 0
        }
        return palettes[Math.abs(hash) % palettes.length]
    }

    function resolutionColor(videoHeight: int): color {
        if (videoHeight >= 2160) {
            return purple
        }
        if (videoHeight >= 1080) {
            return accentText
        }
        return textSecondary
    }
}
