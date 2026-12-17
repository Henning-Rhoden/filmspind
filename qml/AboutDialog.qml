pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Dialog {
    id: dlg

    required property Library lib
    property real maxWidth: 624
    property real maxHeight: 624
    readonly property string githubUrl: "https://github.com/rhodenhenning-commits/filmspind"

    readonly property var features: [
        L10n.t("YouTube-Downloads & Warteschlange (yt-dlp)", "YouTube downloads & queue (yt-dlp)"),
        L10n.t("Live-Fortschritt im Download-Popup", "Live progress panel in the downloads popup"),
        L10n.t("Vorab-Duplikatprüfung per Video-ID", "Pre-download duplicate check by video ID"),
        L10n.t("Rekursiver Import & yt-dlp (.info.json)", "Recursive import & yt-dlp (.info.json)"),
        L10n.t("SHA-256-Duplikat- & Umzugs-Erkennung", "SHA-256 duplicate & moved-file detection"),
        L10n.t("FTS5-Volltextsuche & #tag-Filter", "FTS5 full-text search & #tag filters"),
        L10n.t("Video-Thumbnails im XDG-Cache", "Video thumbnails in XDG cache"),
        L10n.t("Karten- (S/M/L) & Listenansicht", "Card (S/M/L) & list views"),
        L10n.t("Farbige Tags, Merge & Autocomplete", "Colored tags, merge & autocomplete"),
        L10n.t("Lokale, sortierbare Playlists", "Local sortable playlists"),
        L10n.t("5-Sterne-Bewertung & Gesehen-Status (auto beim Abspielen)",
                "5-star ratings & watched status (automatic on playback)"),
        L10n.t("Sidebar-Ansichten & Filter immer synchron", "Sidebar views & filters always in sync"),
        L10n.t("Statistiken, Tag-Wolke & Zeitreihe", "Statistics, tag cloud & timeline"),
        L10n.t("Export als M3U, M3U8, JSON & CSV", "Export as M3U, M3U8, JSON & CSV"),
        L10n.t("Mehrfachauswahl & Sammelaktionen", "Multi-select & bulk actions"),
        L10n.t("Echte Pagination & seitenübergreifende Navigation", "True pagination & cross-page navigation"),
        L10n.t("Schnellere Abfragen durch Filter-Indizes", "Faster queries through filter indexes"),
        L10n.t("Klare Datenbankfehler & schnelle Playlist-Reihenfolge",
                "Clear database errors & fast playlist ordering"),
        L10n.t("Tastatur- & Screenreader-Zugänglichkeit", "Keyboard & screen reader accessibility"),
        L10n.t("UI-Sprache Deutsch / English inkl. Fehlermeldungen & Qt-Dialogen",
                "UI language German / English incl. error messages & Qt dialogs")
    ]

    objectName: "about"
    modal: true
    anchors.centerIn: parent
    width: Math.min(624, Math.max(380, maxWidth))
    height: Math.min(624, Math.max(380, maxHeight))
    padding: 0
    topPadding: 0
    bottomPadding: 0
    leftPadding: 0
    rightPadding: 0

    background: Rectangle {
        radius: Theme.radiusLg
        color: Theme.bgSidebar
        border.width: 1
        border.color: Theme.borderStrong
    }

    Overlay.modal: Rectangle {
        color: Theme.bgModalDim
    }

    contentItem: ColumnLayout {
        spacing: 0

        // Hero-Banner
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 158

            Rectangle {
                anchors.fill: parent
                anchors.leftMargin: 1
                anchors.rightMargin: 1
                anchors.topMargin: 1
                radius: Theme.radiusLg - 1
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#192a42" }
                    GradientStop { position: 1.0; color: "#111822" }
                }
            }

            // Untere Ecken des Hero-Banners gerade ziehen
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.leftMargin: 1
                anchors.rightMargin: 1
                height: Theme.radiusLg
                color: "#111822"
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.leftMargin: 1
                anchors.rightMargin: 1
                height: 1
                color: Theme.borderSubtle
            }

            // Schließen-Button oben rechts
            AppButton {
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: 12
                size: "sm"
                variant: "ghost"
                iconName: "close"
                iconSize: 15
                tooltip: L10n.close
                onClicked: dlg.close()
            }

            ColumnLayout {
                anchors.centerIn: parent
                spacing: 8

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 68
                    Layout.preferredHeight: 68
                    radius: 16
                    color: "#132033"
                    border.width: 1
                    border.color: Theme.borderStrong

                    Image {
                        anchors.centerIn: parent
                        width: 50
                        height: 50
                        source: "qrc:/filmspind/icon.png"
                        sourceSize: Qt.size(128, 128)
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                        mipmap: true
                    }
                }

                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 8

                    Label {
                        text: "Filmspind"
                        font.pixelSize: 22
                        font.weight: Font.Bold
                        color: Theme.textPrimary
                    }

                    Rectangle {
                        color: Theme.accentSubtle
                        border.width: 1
                        border.color: Theme.borderAccent
                        radius: Theme.radiusPill
                        Layout.preferredHeight: 22
                        Layout.preferredWidth: verBadge.implicitWidth + 14

                        Label {
                            id: verBadge
                            anchors.centerIn: parent
                            text: "Version " + dlg.lib.appVersion
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.accentText
                        }
                    }
                }

                Label {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.maximumWidth: Math.max(240, dlg.width - 44)
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                    text: L10n.t("Lokales Videoarchiv mit optionalem YouTube-Download via yt-dlp",
                                "Local video archive with optional YouTube downloads via yt-dlp")
                    font.pixelSize: 12
                    color: Theme.textSecondary
                }
            }
        }

        // Scrollbarer Inhalt
        ScrollView {
            id: aboutScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true
            ScrollBar.vertical: AppScrollBar {}

            Item {
                width: aboutScroll.availableWidth
                implicitHeight: aboutCol.implicitHeight + 32

                ColumnLayout {
                    id: aboutCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: 20
                    anchors.rightMargin: 20
                    anchors.topMargin: 16
                    spacing: 14

                    // Autor & X-Link
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: authorRow.implicitHeight + 24
                        radius: Theme.radiusMd
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderSubtle

                        RowLayout {
                            id: authorRow
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 12

                            Rectangle {
                                Layout.preferredWidth: 38
                                Layout.preferredHeight: 38
                                radius: Theme.radiusPill
                                color: Theme.accentSubtle
                                border.width: 1
                                border.color: Theme.borderAccent

                                Label {
                                    anchors.centerIn: parent
                                    text: "HR"
                                    font.pixelSize: 13
                                    font.weight: Font.Bold
                                    color: Theme.accentText
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1

                                Label {
                                    Layout.fillWidth: true
                                    text: L10n.t("AUTOR & ENTWICKLER", "AUTHOR & DEVELOPER")
                                    font.pixelSize: 10
                                    font.weight: Font.Bold
                                    font.letterSpacing: 0.7
                                    color: Theme.textMuted
                                }
                                Label {
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                    text: "Henning Rhoden (Henne)"
                                    textFormat: Text.PlainText
                                    font.pixelSize: 14
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }
                            }

                            // Klickbarer GitHub-Button
                            Rectangle {
                                id: githubButton
                                objectName: "githubRepoButton"
                                Layout.preferredHeight: 34
                                Layout.preferredWidth: ghBtnRow.implicitWidth + 22
                                radius: Theme.radiusPill
                                color: ghMouse.containsMouse ? Theme.bgSurfaceElevated : Theme.bgCanvas
                                border.width: activeFocus ? 2 : 1
                                border.color: (ghMouse.containsMouse || activeFocus) ? Theme.borderAccent : Theme.borderStrong
                                Behavior on border.color { ColorAnimation { duration: 120 } }
                                activeFocusOnTab: true
                                Accessible.role: Accessible.Button
                                Accessible.name: L10n.t("GitHub-Repository", "GitHub repository")
                                Accessible.description: dlg.githubUrl

                                RowLayout {
                                    id: ghBtnRow
                                    anchors.centerIn: parent
                                    spacing: 7

                                    Label {
                                        text: "GitHub"
                                        font.pixelSize: 12
                                        font.weight: Font.DemiBold
                                        color: Theme.textPrimary
                                    }
                                    Icon {
                                        name: "external"
                                        size: 11
                                        color: Theme.textMuted
                                    }
                                }

                                function openRepository(): void {
                                    Qt.openUrlExternally(dlg.githubUrl)
                                }
                                Keys.onReturnPressed: event => {
                                    githubButton.openRepository()
                                    event.accepted = true
                                }
                                Keys.onEnterPressed: event => {
                                    githubButton.openRepository()
                                    event.accepted = true
                                }
                                Keys.onSpacePressed: event => {
                                    githubButton.openRepository()
                                    event.accepted = true
                                }
                                MouseArea {
                                    id: ghMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        githubButton.forceActiveFocus()
                                        githubButton.openRepository()
                                    }
                                }
                                ToolTip.visible: ghMouse.containsMouse
                                ToolTip.delay: 250
                                ToolTip.text: L10n.t("GitHub-Repository im Browser öffnen", "Open GitHub repository in browser")
                            }

                            // Klickbarer X-Account-Button
                            Rectangle {
                                id: xButton
                                objectName: "xProfileButton"
                                Layout.preferredHeight: 34
                                Layout.preferredWidth: xBtnRow.implicitWidth + 22
                                radius: Theme.radiusPill
                                color: (xMouse.containsMouse || xButton.activeFocus)
                                       ? Theme.bgSurfaceElevated : Theme.bgCanvas
                                border.width: xButton.activeFocus ? 2 : 1
                                border.color: (xMouse.containsMouse || xButton.activeFocus)
                                              ? Theme.borderAccent : Theme.borderStrong
                                Behavior on border.color { ColorAnimation { duration: 120 } }
                                activeFocusOnTab: true
                                Accessible.role: Accessible.Button
                                Accessible.name: "X @Henne_Real"
                                Accessible.description: "https://x.com/Henne_Real"

                                RowLayout {
                                    id: xBtnRow
                                    anchors.centerIn: parent
                                    spacing: 7

                                    Icon {
                                        name: "xLogo"
                                        size: 13
                                        color: Theme.textPrimary
                                    }
                                    Label {
                                        text: "@Henne_Real"
                                        font.pixelSize: 12
                                        font.weight: Font.DemiBold
                                        color: Theme.textPrimary
                                    }
                                    Icon {
                                        name: "external"
                                        size: 11
                                        color: Theme.textMuted
                                    }
                                }

                                Accessible.onPressAction: Qt.openUrlExternally("https://x.com/Henne_Real")
                                Keys.onReturnPressed: event => {
                                    Qt.openUrlExternally("https://x.com/Henne_Real")
                                    event.accepted = true
                                }
                                Keys.onEnterPressed: event => {
                                    Qt.openUrlExternally("https://x.com/Henne_Real")
                                    event.accepted = true
                                }
                                Keys.onSpacePressed: event => {
                                    Qt.openUrlExternally("https://x.com/Henne_Real")
                                    event.accepted = true
                                }
                                MouseArea {
                                    id: xMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        xButton.forceActiveFocus()
                                        Qt.openUrlExternally("https://x.com/Henne_Real")
                                    }
                                }
                                ToolTip.visible: xMouse.containsMouse
                                ToolTip.delay: 250
                                ToolTip.text: L10n.t("X-Profil @Henne_Real im Browser öffnen", "Open X profile @Henne_Real in browser")
                            }
                        }
                    }

                    // Lizenz-Karte
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: licCol.implicitHeight + 24
                        radius: Theme.radiusMd
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderSubtle

                        ColumnLayout {
                            id: licCol
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 6

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Icon {
                                    name: "shield"
                                    size: 15
                                    color: Theme.success
                                }
                                Label {
                                    text: L10n.t("Lizenz", "License")
                                    font.pixelSize: 13
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }
                                Item { Layout.fillWidth: true }
                                Rectangle {
                                    color: Theme.successSubtle
                                    border.width: 1
                                    border.color: Theme.success
                                    radius: Theme.radiusPill
                                    Layout.preferredHeight: 20
                                    Layout.preferredWidth: gplLbl.implicitWidth + 12

                                    Label {
                                        id: gplLbl
                                        anchors.centerIn: parent
                                        text: "GNU GPL-3.0-or-later"
                                        font.pixelSize: 10
                                        font.weight: Font.Bold
                                        color: Theme.success
                                    }
                                }
                            }

                            Label {
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                                font.pixelSize: 12
                                lineHeight: 1.3
                                color: Theme.textSecondary
                                        text: L10n.t("Copyright © 2026 Henning Rhoden (Henne). Freie Software unter der GNU General Public License, Version 3 oder neuer (siehe LICENSE.md). Diagramme nutzen QtCharts unter GPLv3. Optionale Downloads und Metadaten nutzen die externen Werkzeuge yt-dlp, ffmpeg/ffprobe und ggf. eine JS-Runtime (z. B. deno) unter ihren jeweiligen Lizenzen.",
                                                        "Copyright © 2026 Henning Rhoden (Henne). Free software under the GNU General Public License, version 3 or later (see LICENSE.md). Charts use QtCharts under GPLv3. Optional downloads and metadata use the external tools yt-dlp, ffmpeg/ffprobe and, where applicable, a JavaScript runtime such as deno under their respective licenses.")
                            }
                        }
                    }

                    // Feature-Liste
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Label {
                            text: L10n.t("FUNKTIONEN", "FEATURES")
                            font.pixelSize: 10
                            font.weight: Font.Bold
                            font.letterSpacing: 0.8
                            color: Theme.textMuted
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: dlg.width >= 480 ? 2 : 1
                            columnSpacing: 14
                            rowSpacing: 7

                            Repeater {
                                model: dlg.features
                                delegate: RowLayout {
                                    id: featRow
                                    required property string modelData
                                    Layout.fillWidth: true
                                    spacing: 7

                                    Rectangle {
                                        Layout.preferredWidth: 16
                                        Layout.preferredHeight: 16
                                        radius: Theme.radiusPill
                                        color: Theme.accentSubtle

                                        Icon {
                                            anchors.centerIn: parent
                                            name: "check"
                                            size: 10
                                            color: Theme.accentText
                                        }
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: featRow.modelData
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        font.pixelSize: 12
                                        color: Theme.textPrimary
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // Footer
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 52

            Rectangle {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 1
                anchors.rightMargin: 1
                height: 1
                color: Theme.borderSubtle
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20

                Label {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: "C++23 · Qt 6.8+ · QML · SQLite FTS5"
                    font.pixelSize: 11
                    color: Theme.textMuted
                }

                AppButton {
                    text: L10n.close
                    variant: "secondary"
                    onClicked: dlg.close()
                }
            }
        }
    }
}
