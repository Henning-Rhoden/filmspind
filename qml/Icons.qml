pragma Singleton

import QtQuick

QtObject {
    // Schlichte 24x24 Vektor-Icons (QtSvg-Tiny-kompatibel, crisp auf GPU & Software-Renderer)
    readonly property var strokes: ({
        library: '<rect x="3" y="4" width="7" height="7" rx="1.5"/><rect x="14" y="4" width="7" height="7" rx="1.5"/><rect x="3" y="13" width="7" height="7" rx="1.5"/><rect x="14" y="13" width="7" height="7" rx="1.5"/>',
        film: '<rect x="2.5" y="4.5" width="19" height="15" rx="2"/><line x1="7" y1="4.5" x2="7" y2="19.5"/><line x1="17" y1="4.5" x2="17" y2="19.5"/><line x1="2.5" y1="12" x2="21.5" y2="12"/><line x1="2.5" y1="8.25" x2="7" y2="8.25"/><line x1="2.5" y1="15.75" x2="7" y2="15.75"/><line x1="17" y1="8.25" x2="21.5" y2="8.25"/><line x1="17" y1="15.75" x2="21.5" y2="15.75"/>',
        eyeOff: '<path d="M10.6 10.6a2 2 0 0 0 2.8 2.8"/><path d="M9.9 4.2A10.9 10.9 0 0 1 12 4c5.5 0 9.5 4.8 10 8a11.7 11.7 0 0 1-3.1 4.8"/><path d="M6.6 6.6A11.8 11.8 0 0 0 2 12c.5 3.2 4.5 8 10 8 1.5 0 2.9-.3 4.2-.9"/><line x1="3" y1="3" x2="21" y2="21"/>',
        star: '<polygon points="12 2.8 14.9 8.6 21.3 9.5 16.6 14 17.7 20.4 12 17.4 6.3 20.4 7.4 14 2.7 9.5 9.1 8.6 12 2.8"/>',
        playlist: '<line x1="4" y1="6" x2="16" y2="6"/><line x1="4" y1="11" x2="16" y2="11"/><line x1="4" y1="16" x2="11" y2="16"/><polygon points="15.5 13.5 21 16.7 15.5 19.9 15.5 13.5"/>',
        tag: '<path d="M20.6 13.4l-7.2 7.2a2 2 0 0 1-2.8 0L2.5 12.5V3.5h9l8.1 8.1a2 2 0 0 1 0 2.8z"/><circle cx="7.5" cy="8.5" r="1.2"/>',
        chart: '<line x1="18" y1="20" x2="18" y2="10"/><line x1="12" y1="20" x2="12" y2="4"/><line x1="6" y1="20" x2="6" y2="14"/>',
        info: '<circle cx="12" cy="12" r="9"/><line x1="12" y1="16" x2="12" y2="11.5"/><line x1="12" y1="8.2" x2="12.01" y2="8.2"/>',
        search: '<circle cx="11" cy="11" r="7"/><line x1="20.5" y1="20.5" x2="16.2" y2="16.2"/>',
        close: '<line x1="6" y1="6" x2="18" y2="18"/><line x1="18" y1="6" x2="6" y2="18"/>',
        filter: '<polygon points="3 5 21 5 14 13.2 14 19 10 21 10 13.2 3 5"/>',
        plus: '<line x1="12" y1="5" x2="12" y2="19"/><line x1="5" y1="12" x2="19" y2="12"/>',
        download: '<path d="M12 4v11"/><polyline points="7 10 12 15 17 10"/><path d="M4 17v2a1.5 1.5 0 0 0 1.5 1.5h13A1.5 1.5 0 0 0 20 19v-2"/>',
        grid: '<rect x="3.5" y="3.5" width="7" height="7" rx="1.3"/><rect x="13.5" y="3.5" width="7" height="7" rx="1.3"/><rect x="3.5" y="13.5" width="7" height="7" rx="1.3"/><rect x="13.5" y="13.5" width="7" height="7" rx="1.3"/>',
        list: '<line x1="8" y1="6" x2="20" y2="6"/><line x1="8" y1="12" x2="20" y2="12"/><line x1="8" y1="18" x2="20" y2="18"/><circle cx="4.5" cy="6" r="1"/><circle cx="4.5" cy="12" r="1"/><circle cx="4.5" cy="18" r="1"/>',
        folder: '<path d="M3 6.5A1.5 1.5 0 0 1 4.5 5h4.3l2 2.2h8.7A1.5 1.5 0 0 1 21 8.7v9.8a1.5 1.5 0 0 1-1.5 1.5h-15A1.5 1.5 0 0 1 3 18.5v-12z"/>',
        copy: '<rect x="9" y="9" width="11" height="11" rx="2"/><path d="M5 15H4.5A1.5 1.5 0 0 1 3 13.5v-9A1.5 1.5 0 0 1 4.5 3h9A1.5 1.5 0 0 1 15 4.5V5"/>',
        trash: '<polyline points="4 6.5 20 6.5"/><path d="M18.5 6.5l-.8 12.2a1.8 1.8 0 0 1-1.8 1.8H8.1a1.8 1.8 0 0 1-1.8-1.8L5.5 6.5"/><path d="M9.5 6.5V4.5A1.5 1.5 0 0 1 11 3h2a1.5 1.5 0 0 1 1.5 1.5v2"/>',
        edit: '<path d="M14.8 4.8l4.4 4.4L8.4 20H4v-4.4L14.8 4.8z"/>',
        check: '<polyline points="4.5 12.5 9.8 17.8 19.5 6.8"/>',
        checkSquare: '<rect x="3.5" y="3.5" width="17" height="17" rx="3"/><polyline points="8 12.2 10.8 15 16 9.2"/>',
        external: '<path d="M15 4h5v5"/><line x1="10" y1="14" x2="20" y2="4"/><path d="M18.5 13.5V19a1.5 1.5 0 0 1-1.5 1.5H5A1.5 1.5 0 0 1 3.5 19V7A1.5 1.5 0 0 1 5 5.5h5.5"/>',
        more: '<circle cx="12" cy="5.5" r="1.4"/><circle cx="12" cy="12" r="1.4"/><circle cx="12" cy="18.5" r="1.4"/>',
        clock: '<circle cx="12" cy="12" r="9"/><polyline points="12 7 12 12 15.5 14"/>',
        hardDrive: '<line x1="22" y1="12" x2="2" y2="12"/><path d="M5.5 5.1L2 12v6a2 2 0 0 0 2 2h16a2 2 0 0 0 2-2v-6l-3.5-6.9A2 2 0 0 0 16.7 4H7.3a2 2 0 0 0-1.8 1.1z"/>',
        rotateCcw: '<polyline points="3 7 3 12 8 12"/><path d="M4.6 15.5a8 8 0 1 0 1.4-9.2L3 12"/>',
        sort: '<line x1="4" y1="7" x2="14" y2="7"/><line x1="4" y1="12" x2="11" y2="12"/><line x1="4" y1="17" x2="8" y2="17"/><polyline points="15 15 18 18 21 15"/><line x1="18" y1="6" x2="18" y2="18"/>',
        shield: '<path d="M12 3l7 3v5.5c0 4.5-3 8.2-7 9.5-4-1.3-7-5-7-9.5V6l7-3z"/><polyline points="9 12.2 11 14.2 15.2 9.8"/>',
        panelLeft: '<rect x="3" y="4" width="18" height="16" rx="2"/><line x1="9" y1="4" x2="9" y2="20"/>',
        chevronLeft: '<polyline points="15 6 9 12 15 18"/>',
        chevronRight: '<polyline points="9 6 15 12 9 18"/>',
        chevronDown: '<polyline points="6 9 12 15 18 9"/>',
        settings: '<circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09a1.65 1.65 0 0 0-1-1.51 1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09a1.65 1.65 0 0 0 1.51-1 1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33h.01a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51h.01a1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82v.01a1.65 1.65 0 0 0 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/>',
        keyboard: '<rect x="2" y="5" width="20" height="14" rx="2"/><line x1="6" y1="9" x2="6.01" y2="9"/><line x1="10" y1="9" x2="10.01" y2="9"/><line x1="14" y1="9" x2="14.01" y2="9"/><line x1="18" y1="9" x2="18.01" y2="9"/><line x1="6" y1="12.5" x2="6.01" y2="12.5"/><line x1="10" y1="12.5" x2="10.01" y2="12.5"/><line x1="14" y1="12.5" x2="14.01" y2="12.5"/><line x1="18" y1="12.5" x2="18.01" y2="12.5"/><line x1="8" y1="16" x2="16" y2="16"/>',
        checkCircle: '<circle cx="12" cy="12" r="9"/><polyline points="8.5 12.3 10.9 14.7 15.8 9.6"/>',
        alertCircle: '<circle cx="12" cy="12" r="9"/><line x1="12" y1="8" x2="12" y2="12.5"/><line x1="12" y1="16" x2="12.01" y2="16"/>',
        playlistAdd: '<line x1="3" y1="6" x2="15" y2="6"/><line x1="3" y1="11" x2="15" y2="11"/><line x1="3" y1="16" x2="10" y2="16"/><line x1="17" y1="13" x2="17" y2="19"/><line x1="14" y1="16" x2="20" y2="16"/>',
        folderOpen: '<path d="M3 6.5A1.5 1.5 0 0 1 4.5 5h4.2l2 2.2h8.3A1.5 1.5 0 0 1 20.5 8.7V11H5.2L3 18.5v-12z"/><path d="M3 18.5L5.2 11h16.3l-2.1 7.1a1.5 1.5 0 0 1-1.4 1.1H4.4A1.4 1.4 0 0 1 3 18.5z"/>',
        database: '<ellipse cx="12" cy="5.5" rx="8" ry="2.8"/><path d="M4 5.5v13c0 1.5 3.6 2.8 8 2.8s8-1.3 8-2.8v-13"/><path d="M4 12c0 1.5 3.6 2.8 8 2.8s8-1.3 8-2.8"/>',
        image: '<rect x="3" y="4" width="18" height="16" rx="2"/><circle cx="8.5" cy="9.5" r="1.5"/><polyline points="21 15 16 10 5 20"/>',
        arrowUp: '<line x1="12" y1="19" x2="12" y2="5"/><polyline points="6 11 12 5 18 11"/>',
        arrowDown: '<line x1="12" y1="5" x2="12" y2="19"/><polyline points="6 13 12 19 18 13"/>'
    })
    readonly property var fills: ({
        play: '<path d="M7.5 5.6C7.5 4.8 8.4 4.3 9.1 4.7l10.2 6.4c.6.4.6 1.4 0 1.8L9.1 19.3c-.7.4-1.6-.1-1.6-.9V5.6z"/>',
        xLogo: '<path d="M18.244 2.25h3.308l-7.227 8.26 8.502 11.24H16.17l-5.214-6.817L4.99 21.75H1.68l7.73-8.835L1.254 2.25H8.08l4.713 6.231zm-1.161 17.52h1.833L7.084 4.126H5.117z"/>'
    })
    readonly property var uriCache: ({})
    readonly property var cornerCache: ({})
    // Mehrfarbiges Icon-Set (SVG, 24x24, feste Verlaeufe). Farbe wird nur fuer
    // die schlichten Alt-Fallbacks unten verwendet.
    readonly property var uiIcons: ({
        library: "library",
        film: "film",
        eyeOff: "unseen",
        unseen: "unseen",
        star: "star",
        starFilled: "star-filled",
        "star-filled": "star-filled",
        topRated: "top-rated",
        "top-rated": "top-rated",
        playlist: "playlist",
        playlistAdd: "playlist",
        tag: "tag",
        tagPlus: "tag-plus",
        "tag-plus": "tag-plus",
        chart: "stats",
        stats: "stats",
        info: "info",
        search: "search",
        close: "close",
        filter: "filter",
        plus: "plus",
        download: "download",
        downloads: "downloads",
        grid: "grid",
        list: "list",
        folder: "folder",
        folderOpen: "folder",
        copy: "copy",
        trash: "trash",
        check: "check",
        checkCircle: "check",
        external: "external",
        more: "more",
        clock: "clock",
        hardDrive: "drive",
        drive: "drive",
        rotateCcw: "refresh",
        refresh: "refresh",
        sort: "sort",
        shield: "shield",
        panelLeft: "panel-left",
        "panel-left": "panel-left",
        chevronLeft: "chevron-left",
        "chevron-left": "chevron-left",
        chevronRight: "chevron-right",
        "chevron-right": "chevron-right",
        settings: "settings",
        keyboard: "keyboard",
        database: "database",
        image: "image",
        play: "play",
        cancel: "cancel",
        bolt: "bolt",
        calendar: "calendar",
        code: "code",
        gauge: "gauge",
        importFolder: "import-folder",
        "import-folder": "import-folder",
        monitor: "monitor",
        scissors: "scissors",
        terminal: "terminal",
        user: "user"
    })

    function uri(name: string, color: string): string {
        const hasOwn = Object.prototype.hasOwnProperty
        if (hasOwn.call(uiIcons, name)) {
            return "qrc:/filmspind/ui/" + String(uiIcons[name]) + ".svg"
        }
        const c = String(color || "#eef2f6")
        const key = name + "|" + c
        if (hasOwn.call(uriCache, key)) {
            return String(uriCache[key])
        }
        let svg = ""
        if (hasOwn.call(fills, name)) {
            svg = '<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="' +
                  c + '">' + fills[name] + '</svg>'
        } else {
            const body = hasOwn.call(strokes, name) ? strokes[name] : ""
            svg = '<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"' +
                  ' fill="none" stroke="' + c + '" stroke-width="1.9" stroke-linecap="round"' +
                  ' stroke-linejoin="round">' + body + '</svg>'
        }
        const out = "data:image/svg+xml;utf8," + encodeURIComponent(svg)
        uriCache[key] = out
        return out
    }

    // Viertelkreis-Maske für echte abgerundete Bild-Ecken (funktioniert auf OpenGL & Software-Renderer)
    function cornerMask(color: string): string {
        const hasOwn = Object.prototype.hasOwnProperty
        const c = String(color || Theme.bgSurface.toString())
        if (hasOwn.call(cornerCache, c)) {
            return String(cornerCache[c])
        }
        const svg = '<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16" viewBox="0 0 16 16">' +
                    '<path d="M0 0 H16 A16 16 0 0 0 0 16 Z" fill="' + c + '"/></svg>'
        const out = "data:image/svg+xml;utf8," + encodeURIComponent(svg)
        cornerCache[c] = out
        return out
    }
}
