import QtQuick 2.6
import Sailfish.Silica 1.0

// Bitmap icons avoid Canvas context loss when Sailfish background/resumes.
Item {
    id: tile
    property string iconKind: ""
    property string caption: ""
    property string reading: "—"
    property real uiScale: 1.0
    height: Math.max(Theme.itemSizeLarge * 1.25 * uiScale,
                     Theme.fontSizeSmall * 4.4 * uiScale)
    Column {
        anchors.centerIn: parent
        width: parent.width
        spacing: Math.max(1, Theme.paddingSmall / 3)
        Item {
            width: parent.width
            height: Theme.iconSizeSmall * 0.92
            Image {
                visible: tile.iconKind.length > 0
                width: Theme.iconSizeSmall * 0.88
                height: width
                anchors.centerIn: parent
                source: tile.iconKind.length ? "../images/metric-" + tile.iconKind + ".png" : ""
                fillMode: Image.PreserveAspectFit
                smooth: true
                asynchronous: false
            }
        }
        Label {
            text: tile.caption
            width: parent.width
            height: Math.round(Theme.fontSizeExtraSmall * 2.5 * tile.uiScale)
            color: Theme.secondaryColor
            font.pixelSize: Math.round(Theme.fontSizeExtraSmall * tile.uiScale)
            minimumPixelSize: Math.round(Theme.fontSizeExtraSmall * 0.8 * tile.uiScale)
            fontSizeMode: Text.Fit
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter
        }
        Label {
            text: tile.reading || "—"
            width: parent.width
            color: Theme.primaryColor
            font.pixelSize: Math.round(Theme.fontSizeSmall * tile.uiScale)
            horizontalAlignment: Text.AlignHCenter
            minimumPixelSize: Theme.fontSizeExtraSmall
            fontSizeMode: Text.Fit
            truncationMode: TruncationMode.Fade
        }
    }
}
