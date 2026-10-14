import QtQuick 2.6
import Sailfish.Silica 1.0

Item {
    id: panel
    property bool isOutdoor: false
    property var readings: ({})
    property real uiScale: 1.0
    property real preferredHeight: 0
    property bool reachable: readings.online === undefined ? true : readings.online
    property string temperature: readings.temperature || "—"
    property string updated: readings.updated || qsTr("No data")
    property string apiSource: ""
    property bool updateFailed: false
    property bool hasMeasurements: !!readings.temperature && readings.temperature !== "—"
    property real horizontalPad: Theme.horizontalPageMargin
    property real verticalPad: Theme.paddingMedium * uiScale
    // The data is always formatted with a unit suffix, e.g. "1 065 ppm".
    // Prefer the raw numeric value in new caches, but accept older caches too.
    property string numericCO2: String(readings.co2 || "").replace(/[^0-9]/g, "")
    property real co2ppm: readings.co2_ppm !== undefined
                            ? Number(readings.co2_ppm)
                            : (numericCO2.length ? Number(numericCO2) : -1)
    property real heroSize: Math.min(width * 0.42, Theme.itemSizeHuge * 3.0 * uiScale)
    property real minPanelHeight: verticalPad * 2 + captionRow.height + heroRow.height
                                  + metricsRow.height + footerRow.height
                                  + 2 * Theme.paddingSmall * uiScale
    height: Math.max(preferredHeight, minPanelHeight)

    Rectangle {
        anchors.fill: parent
        radius: Theme.paddingLarge
        color: Theme.highlightBackgroundColor
        opacity: 0.13
    }

    Row {
        id: captionRow
        x: panel.horizontalPad
        y: panel.verticalPad
        width: parent.width - 2 * panel.horizontalPad
        height: Math.max(Theme.fontSizeMedium * 1.35, captionLabel.height)
        spacing: Theme.paddingMedium
        Label {
            id: captionLabel
            text: panel.isOutdoor ? qsTr("Outdoors") : qsTr("Indoors")
            color: Theme.highlightColor
            font.pixelSize: Math.round(Theme.fontSizeMedium * panel.uiScale)
            truncationMode: TruncationMode.Fade
        }
        Label {
            visible: !panel.reachable
            text: qsTr("offline")
            color: Theme.errorColor
            font.pixelSize: Math.round(Theme.fontSizeExtraSmall * panel.uiScale)
        }
    }

    Row {
        id: heroRow
        x: panel.horizontalPad
        width: parent.width - 2 * panel.horizontalPad
        height: panel.heroSize + (panel.isOutdoor ? 0 : Theme.fontSizeSmall * panel.uiScale)
        y: Math.max(captionRow.y + captionRow.height + Theme.paddingSmall,
                    (panel.height - height - metricsRow.height - footerRow.height) / 2)
        spacing: Theme.paddingSmall

        Item {
            id: visualArea
            width: heroRow.width * 0.45
            height: heroRow.height
            Image {
                visible: panel.isOutdoor
                anchors.centerIn: parent
                anchors.verticalCenterOffset: Theme.paddingMedium * panel.uiScale
                width: Math.min(parent.width, panel.heroSize)
                height: width
                source: "../images/felis-cat.png"
                fillMode: Image.PreserveAspectFit
                smooth: true
                asynchronous: true
            }
            Co2Gauge {
                visible: !panel.isOutdoor
                anchors.centerIn: parent
                width: Math.min(parent.width, panel.heroSize)
                height: parent.height
                uiScale: panel.uiScale
                ppm: isNaN(panel.co2ppm) ? -1 : panel.co2ppm
                displayValue: panel.readings.co2 || "—"
            }
        }

        Item {
            width: heroRow.width - visualArea.width - heroRow.spacing
            height: heroRow.height
            Label {
                anchors.centerIn: parent
                width: parent.width
                text: panel.temperature
                font.pixelSize: Math.round(Theme.fontSizeHuge * panel.uiScale * 1.50)
                color: Theme.primaryColor
                font.bold: true
                fontSizeMode: Text.Fit
                minimumPixelSize: Theme.fontSizeMedium
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }

    Row {
        id: metricsRow
        x: panel.horizontalPad
        y: heroRow.y + heroRow.height + Theme.paddingSmall * panel.uiScale
        width: parent.width - 2 * panel.horizontalPad
        height: Math.max(Theme.itemSizeLarge * 1.20 * panel.uiScale,
                         Theme.fontSizeSmall * 3.5 * panel.uiScale)
        spacing: Theme.paddingSmall
        Repeater {
            // Three identical columns on both panels. Outdoors uses the right
            // two columns so humidity aligns with indoor noise, battery with pressure.
            model: panel.isOutdoor ? [
                { icon: "", caption: "", value: "" },
                { icon: "humidity", caption: qsTr("Humidity"), value: panel.readings.humidity || "—" },
                { icon: "battery", caption: qsTr("Outdoor module battery"), value: panel.readings.battery || "—" }
            ] : [
                { icon: "humidity", caption: qsTr("Humidity"), value: panel.readings.humidity || "—" },
                { icon: "noise", caption: qsTr("Noise"), value: panel.readings.noise || "—" },
                { icon: "pressure", caption: qsTr("Pressure"), value: panel.readings.pressure || "—" }
            ]
            delegate: MetricTile {
                width: (metricsRow.width - 2 * metricsRow.spacing) / 3
                opacity: modelData.icon.length > 0 ? 1 : 0
                uiScale: panel.uiScale
                iconKind: modelData.icon
                caption: modelData.caption
                reading: modelData.value
            }
        }
    }

    Row {
        id: footerRow
        x: panel.horizontalPad
        y: panel.height - height - panel.verticalPad
        width: parent.width - 2 * x
        height: Math.max(apiLabel.implicitHeight, timestamp.implicitHeight)
        spacing: Theme.paddingSmall
        Label {
            id: apiLabel
            // Keep the source separate; truncating a long timestamp must never
            // hide HS/GST. A dash explicitly means no source is available.
            width: footerRow.width * 0.26
            text: qsTr("API: %1").arg(panel.apiSource.length ? panel.apiSource : "—")
            color: Theme.secondaryColor
            font.pixelSize: Math.round(Theme.fontSizeExtraSmall * panel.uiScale)
            horizontalAlignment: Text.AlignLeft
            truncationMode: TruncationMode.Fade
        }
        Label {
            id: timestamp
            width: footerRow.width - apiLabel.width - footerRow.spacing
            text: qsTr("Measured: %1").arg(panel.updated)
            color: panel.updateFailed ? "#FFBABA" : Theme.secondaryColor
            font.pixelSize: Math.round(Theme.fontSizeExtraSmall * panel.uiScale)
            fontSizeMode: Text.Fit
            minimumPixelSize: Math.round(Theme.fontSizeExtraSmall * panel.uiScale * 0.80)
            horizontalAlignment: Text.AlignRight
            truncationMode: TruncationMode.Fade
        }
    }
}
