pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtCharts
import Filmspind

Dialog {
    id: dlg

    property Library lib: null
    property real maxWidth: 720
    property real maxHeight: 760
    property var channels: []
    property var months: []
    property bool refreshQueued: false

    signal tagSelected(string tagName)

    readonly property var tags: lib ? lib.tags : []
    readonly property int maxTagCount: {
        let m = 1
        for (let i = 0; i < tags.length; ++i) {
            m = Math.max(m, Number(tags[i].n || 0))
        }
        return m
    }

    readonly property int channelTick: tickStep(channels)
    readonly property int channelMax: axisCeiling(channels, channelTick)
    readonly property int monthTick: tickStep(months)
    readonly property int monthMax: axisCeiling(months, monthTick)

    objectName: "stats"
    width: Math.min(720, Math.max(400, maxWidth))
    height: Math.min(760, Math.max(380, maxHeight))
    modal: true
    anchors.centerIn: parent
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

    function rawPeak(rows: var): int {
        let m = 0
        for (let i = 0; i < rows.length; ++i) {
            m = Math.max(m, Number(rows[i].n || 0))
        }
        return m
    }

    function tickStep(rows: var): int {
        return Math.max(1, Math.ceil(Math.max(1, rawPeak(rows)) / 5))
    }

    function axisCeiling(rows: var, step: int): int {
        const peak = Math.max(1, rawPeak(rows))
        return step * Math.max(1, Math.ceil(peak / step))
    }

    function tagFontSize(count: int): int {
        if (maxTagCount <= 1) {
            return 12
        }
        const ratio = Math.log(count + 1) / Math.log(maxTagCount + 1)
        return 11 + Math.round(7 * ratio)
    }

    function uniqueCategories(rows: var, maxLen: int): var {
        const counts = ({})
        return rows.map(r => {
            const base = Format.truncate(String(r.name || ""), maxLen)
            const n = Format.hasKey(counts, base) ? (counts[base] + 1) : 1
            counts[base] = n
            return n === 1 ? base : (base + " (" + n + ")")
        })
    }

    function refresh(): void {
        refreshQueued = false
        if (!lib) {
            return
        }
        channels = lib.channels.slice(0, 8).reverse() // größter oben
        months = lib.timeline()
    }

    function scheduleRefresh(): void {
        if (refreshQueued) {
            return
        }
        refreshQueued = true
        Qt.callLater(refresh)
    }

    function show(): void {
        if (!lib) {
            return
        }
        refresh()
        open()
    }

    Connections {
        target: dlg.lib
        enabled: dlg.visible
        function onStatsChanged(): void { dlg.scheduleRefresh() }
        function onChannelsChanged(): void { dlg.scheduleRefresh() }
    }

    component KpiCard: Rectangle {
        id: kpi
        property string iconName: ""
        property color tint: Theme.accentText
        property string caption: ""
        property string val: ""

        Layout.fillWidth: true
        Layout.preferredHeight: 60
        radius: Theme.radiusMd
        color: Theme.bgSurface
        border.width: 1
        border.color: Theme.borderSubtle

        RowLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 12

            Rectangle {
                Layout.preferredWidth: 36
                Layout.preferredHeight: 36
                radius: Theme.radiusSm
                color: Format.withAlpha(kpi.tint.toString(), 0.14)
                Icon {
                    anchors.centerIn: parent
                    name: kpi.iconName
                    size: 17
                    color: kpi.tint
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Label {
                    text: kpi.caption
                    font.pixelSize: 11
                    color: Theme.textMuted
                }
                Label {
                    text: kpi.val
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                    font.pixelSize: 16
                    font.weight: Font.Bold
                    color: Theme.textPrimary
                }
            }
        }
    }

    contentItem: ColumnLayout {
        spacing: 0

        // Header
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 14
            Layout.topMargin: 16
            Layout.bottomMargin: 12

            Icon { name: "chart"; size: 18; color: Theme.accentText }
            Label {
                text: L10n.statistics
                font.pixelSize: 17
                font.weight: Font.Bold
                color: Theme.textPrimary
            }
            Item { Layout.fillWidth: true }
            AppButton {
                iconName: "close"
                variant: "ghost"
                size: "sm"
                tooltip: L10n.close
                onClicked: dlg.close()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: 1
            Layout.rightMargin: 1
            Layout.preferredHeight: 1
            color: Theme.borderSubtle
        }

        ScrollView {
            id: statsScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.bottomMargin: 4
            contentWidth: availableWidth
            clip: true
            ScrollBar.vertical: AppScrollBar {}

            Item {
                width: statsScroll.availableWidth
                implicitHeight: statsCol.implicitHeight + 24

                ColumnLayout {
                    id: statsCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: 18
                    anchors.rightMargin: 18
                    anchors.topMargin: 12
                    spacing: 8

                    // KPI-Karten
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        KpiCard {
                            iconName: "film"
                            tint: Theme.accentText
                            caption: L10n.videosTotal
                            val: dlg.lib ? String(dlg.lib.totalCount) : "0"
                        }
                        KpiCard {
                            iconName: "clock"
                            tint: Theme.warning
                            caption: L10n.totalDuration
                            val: dlg.lib ? Format.formatHoursLong(dlg.lib.totalDuration) : "0 min"
                        }
                        KpiCard {
                            iconName: "hardDrive"
                            tint: Theme.success
                            caption: L10n.diskSpace
                            val: dlg.lib ? Format.formatSize(dlg.lib.totalSize) : "0 B"
                        }
                    }

                    // Top-Kanäle
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: chCol.implicitHeight + 24
                        radius: Theme.radiusMd
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderSubtle

                        ColumnLayout {
                            id: chCol
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 6

                            Label {
                                text: L10n.topChannels
                                font.pixelSize: 13
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                            Label {
                                visible: dlg.channels.length === 0
                                text: L10n.noChannelsYet
                                font.pixelSize: 12
                                color: Theme.textMuted
                            }
                            ChartView {
                                Layout.fillWidth: true
                                Layout.preferredHeight: Math.max(132, Math.min(176, dlg.channels.length * 22 + 28))
                                visible: dlg.channels.length > 0
                                antialiasing: true
                                legend.visible: false
                                dropShadowEnabled: false
                                backgroundRoundness: 0
                                margins.top: 2
                                margins.bottom: 2
                                margins.left: 4
                                margins.right: 10
                                backgroundColor: Theme.bgSurface
                                plotAreaColor: Theme.bgSurface

                                HorizontalBarSeries {
                                    axisY: BarCategoryAxis {
                                        categories: dlg.uniqueCategories(dlg.channels, 22)
                                        truncateLabels: false
                                        labelsFont.pixelSize: 11
                                        labelsColor: Theme.textSecondary
                                        gridVisible: false
                                        lineVisible: false
                                    }
                                    axisX: ValueAxis {
                                        min: 0
                                        max: dlg.channelMax
                                        labelFormat: "%d"
                                        color: Theme.borderDefault
                                        labelsFont.pixelSize: 11
                                        labelsColor: Theme.textMuted
                                        gridLineColor: Theme.borderSubtle
                                        tickType: ValueAxis.TicksDynamic
                                        tickInterval: dlg.channelTick
                                    }
                                    BarSet {
                                        label: L10n.videosWord
                                        color: Theme.accent
                                        borderColor: Theme.accent
                                        values: dlg.channels.map(r => Number(r.n))
                                    }
                                }
                            }
                        }
                    }

                    // Tag-Wolke
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: tagCol.implicitHeight + 24
                        radius: Theme.radiusMd
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderSubtle

                        ColumnLayout {
                            id: tagCol
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 8

                            RowLayout {
                                Label {
                                    text: L10n.tagCloud
                                    font.pixelSize: 13
                                    font.weight: Font.DemiBold
                                    color: Theme.textPrimary
                                }
                                Label {
                                    text: L10n.clickFilters
                                    font.pixelSize: 11
                                    color: Theme.textMuted
                                }
                            }
                            Label {
                                visible: dlg.tags.length === 0
                                text: L10n.noTagsYet
                                font.pixelSize: 12
                                color: Theme.textMuted
                            }
                            Flow {
                                id: tagCloudFlow
                                Layout.fillWidth: true
                                visible: dlg.tags.length > 0
                                spacing: 7

                                Repeater {
                                    model: dlg.tags
                                    delegate: Rectangle {
                                        id: tagPill
                                        required property var modelData
                                        readonly property string tName: String(modelData.name)
                                        readonly property int tCount: Number(modelData.n || 0)
                                        readonly property string hex: dlg.lib && dlg.lib.colorRevision >= 0
                                            ? dlg.lib.color(tName) : "#58a6ff"

                                        height: tagLbl.implicitHeight + 10
                                        width: Math.min(Math.max(48, tagCloudFlow.width), tagLbl.implicitWidth + 18)
                                        radius: Theme.radiusPill
                                        color: Format.withAlpha(hex, (tagMouse.containsMouse || tagPill.activeFocus) ? 0.25 : 0.13)
                                        border.width: tagPill.activeFocus ? 2 : 1
                                        border.color: tagPill.activeFocus ? Theme.accentText
                                                    : Format.withAlpha(hex, tagMouse.containsMouse ? 0.7 : 0.35)
                                        activeFocusOnTab: true
                                        Accessible.role: Accessible.Button
                                        Accessible.name: L10n.t("Nach Tag filtern: ", "Filter by tag: ")
                                            + tagPill.tName
                                        Accessible.onPressAction: {
                                            dlg.tagSelected(tagPill.tName)
                                            dlg.close()
                                        }
                                        Keys.onReturnPressed: event => {
                                            dlg.tagSelected(tagPill.tName)
                                            dlg.close()
                                            event.accepted = true
                                        }
                                        Keys.onEnterPressed: event => {
                                            dlg.tagSelected(tagPill.tName)
                                            dlg.close()
                                            event.accepted = true
                                        }
                                        Keys.onSpacePressed: event => {
                                            if (!event.isAutoRepeat) {
                                                dlg.tagSelected(tagPill.tName)
                                                dlg.close()
                                            }
                                            event.accepted = true
                                        }

                                        Label {
                                            id: tagLbl
                                            anchors.centerIn: parent
                                            width: Math.min(implicitWidth, Math.max(24, tagPill.width - 16))
                                            text: tagPill.tName
                                            textFormat: Text.PlainText
                                            elide: Text.ElideRight
                                            color: tagPill.hex
                                            font.pixelSize: dlg.tagFontSize(tagPill.tCount)
                                            font.weight: Font.Medium
                                        }

                                        MouseArea {
                                            id: tagMouse
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: {
                                                tagPill.forceActiveFocus()
                                                dlg.tagSelected(tagPill.tName)
                                                dlg.close()
                                            }
                                        }

                                        ToolTip.visible: tagMouse.containsMouse
                                        ToolTip.delay: 250
                                        ToolTip.text: tagPill.tCount + " " + (tagPill.tCount === 1 ? L10n.videoWord : L10n.videosWord)
                                    }
                                }
                            }
                        }
                    }

                    // Importe pro Monat
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: moCol.implicitHeight + 24
                        radius: Theme.radiusMd
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderSubtle

                        ColumnLayout {
                            id: moCol
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 6

                            Label {
                                text: L10n.importsPerMonth
                                font.pixelSize: 13
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                            Label {
                                visible: dlg.months.length === 0
                                text: L10n.noImportsYet
                                font.pixelSize: 12
                                color: Theme.textMuted
                            }
                            ChartView {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 170
                                visible: dlg.months.length > 0
                                antialiasing: true
                                legend.visible: false
                                dropShadowEnabled: false
                                backgroundRoundness: 0
                                margins.top: 4
                                margins.bottom: 2
                                margins.left: 4
                                margins.right: 10
                                backgroundColor: Theme.bgSurface
                                plotAreaColor: Theme.bgSurface

                                BarSeries {
                                    axisX: BarCategoryAxis {
                                        categories: dlg.months.map(r => String(r.name))
                                        truncateLabels: false
                                        labelsAngle: -35
                                        labelsFont.pixelSize: 10
                                        color: Theme.borderDefault
                                        labelsColor: Theme.textSecondary
                                        gridVisible: false
                                    }
                                    axisY: ValueAxis {
                                        min: 0
                                        max: dlg.monthMax
                                        labelFormat: "%d"
                                        color: Theme.borderDefault
                                        labelsFont.pixelSize: 11
                                        labelsColor: Theme.textMuted
                                        gridLineColor: Theme.borderSubtle
                                        tickType: ValueAxis.TicksDynamic
                                        tickInterval: dlg.monthTick
                                    }
                                    BarSet {
                                        label: L10n.importsWord
                                        color: Theme.success
                                        borderColor: Theme.success
                                        values: dlg.months.map(r => Number(r.n))
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
