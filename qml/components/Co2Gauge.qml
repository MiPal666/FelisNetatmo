import QtQuick 2.6
import Sailfish.Silica 1.0

// Stable pre-rendered artwork. Canvas sometimes disappears after Sailfish cover
// transitions. This Image is reliable on both the main page and when resumed.
Item {
    id: gauge
    property real ppm: -1
    property string displayValue: "—"
    property real uiScale: 1.0
    // These are Felis Netatmo display thresholds (not an official Netatmo scale).
    // The numeric ppm value is never capped at the 2,000 ppm gauge endpoint.
    property string airState: ppm < 0 ? "unknown" : ppm < 1000 ? "good"
                                      : ppm < 1400 ? "elevated"
                                      : ppm < 2000 ? "poor" : "high"
    Image {
        id: artwork
        width: Math.min(gauge.width, gauge.height * 0.77)
        height: width
        anchors.horizontalCenter: parent.horizontalCenter
        source: "../images/co2-" + gauge.airState + ".png"
        fillMode: Image.PreserveAspectFit
        smooth: true
        asynchronous: false
        cache: true
    }
    Label {
        id: co2Title
        anchors.top: artwork.bottom
        anchors.topMargin: -Theme.paddingSmall
        width: parent.width
        text: "CO₂"
        color: Theme.secondaryColor
        font.pixelSize: Math.round(Theme.fontSizeExtraSmall * gauge.uiScale)
        horizontalAlignment: Text.AlignHCenter
    }
    Label {
        anchors.top: co2Title.bottom
        anchors.topMargin: 1
        width: parent.width
        text: gauge.displayValue
        color: Theme.primaryColor
        font.pixelSize: Math.round(Theme.fontSizeMedium * gauge.uiScale)
        font.bold: true
        fontSizeMode: Text.Fit
        minimumPixelSize: Theme.fontSizeExtraSmall
        horizontalAlignment: Text.AlignHCenter
    }
}
