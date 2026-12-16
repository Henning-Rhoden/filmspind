pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

ColumnLayout {
    id: root

    required property Library lib
    property int cacheCount: 0
    property real cacheBytes: 0
    property string cachePath: ""
    property string dbPath: ""

    signal feedback(string message, string kind)

    spacing: 8

                        Label {
                            text: L10n.sectionStorage
                            font.pixelSize: 10
                            font.weight: Font.Bold
                            font.letterSpacing: 0.8
                            color: Theme.textMuted
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: storeCol.implicitHeight + 24
                            radius: Theme.radiusMd
                            color: Theme.bgSurface
                            border.width: 1
                            border.color: Theme.borderSubtle

                            ColumnLayout {
                                id: storeCol
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 12

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 10
                                    Rectangle {
                                        Layout.preferredWidth: 34; Layout.preferredHeight: 34; radius: Theme.radiusSm
                                        color: Theme.accentSubtle
                                        Icon { anchors.centerIn: parent; name: "image"; size: 16; color: Theme.accentText }
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Label {
                                            text: L10n.thumbnailCache + " · " + root.cacheCount + " " +
                                                  (root.cacheCount === 1 ? L10n.imageSingular : L10n.imagePlural) + " (" +
                                                  Format.formatSize(root.cacheBytes) + ")"
                                            textFormat: Text.PlainText
                                            font.pixelSize: 13
                                            font.weight: Font.Medium
                                            color: Theme.textPrimary
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            text: root.cachePath ? root.lib.prettyPath(root.cachePath) : L10n.notConfigured
                                            textFormat: Text.PlainText
                                            elide: Text.ElideMiddle
                                            font.pixelSize: 11
                                            color: Theme.textMuted
                                        }
                                    }
                                    AppButton {
                                        iconName: "folderOpen"
                                        variant: "secondary"
                                        size: "sm"
                                        enabled: root.cachePath.length > 0
                                        tooltip: L10n.openCacheFolder
                                        onClicked: root.lib.revealInFileManager(root.cachePath)
                                    }
                                    AppButton {
                                        text: L10n.clearCache
                                        iconName: "trash"
                                        variant: "danger"
                                        size: "sm"
                                        enabled: root.cacheCount > 0
                                        onClicked: {
                                            root.lib.clearThumbnailCache()
                                            root.feedback(L10n.t("Thumbnail-Cache geleert", "Thumbnail cache cleared"), "info")
                                        }
                                    }
                                }

                                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.borderSubtle }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 10
                                    Rectangle {
                                        Layout.preferredWidth: 34; Layout.preferredHeight: 34; radius: Theme.radiusSm
                                        color: Theme.bgSurfaceElevated
                                        Icon { anchors.centerIn: parent; name: "database"; size: 16; color: Theme.textSecondary }
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Label {
                                            text: L10n.sqliteLibrary
                                            font.pixelSize: 13
                                            font.weight: Font.Medium
                                            color: Theme.textPrimary
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            text: root.dbPath ? root.lib.prettyPath(root.dbPath) : "–"
                                            textFormat: Text.PlainText
                                            elide: Text.ElideMiddle
                                            font.pixelSize: 11
                                            color: Theme.textMuted
                                        }
                                    }
                                    AppButton {
                                        text: L10n.openFolder
                                        iconName: "folderOpen"
                                        variant: "secondary"
                                        size: "sm"
                                        enabled: root.dbPath.length > 0 && root.dbPath !== ":memory:"
                                        onClicked: root.lib.revealInFileManager(root.dbPath)
                                    }
                                }
                            }
                        }
}
