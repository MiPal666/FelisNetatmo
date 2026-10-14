import QtQuick 2.6
import Sailfish.Silica 1.0

CoverBackground {
    id: cover
    Column {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: -Theme.itemSizeSmall / 3
        width: parent.width - 2 * Theme.paddingMedium
        spacing: Theme.paddingMedium

        Label {
            width: parent.width
            text: "Felis Netatmo"
            color: Theme.highlightColor
            font.pixelSize: Theme.fontSizeSmall
            horizontalAlignment: Text.AlignHCenter
            truncationMode: TruncationMode.Fade
        }
        Label {
            width: parent.width
            text: qsTr("Indoors")
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
            horizontalAlignment: Text.AlignHCenter
        }
        Label {
            width: parent.width
            text: netatmo.indoor.temperature || "—"
            color: Theme.primaryColor
            font.pixelSize: Theme.fontSizeLarge
            horizontalAlignment: Text.AlignHCenter
            fontSizeMode: Text.Fit
            minimumPixelSize: Theme.fontSizeMedium
        }
        Label {
            width: parent.width
            text: qsTr("Outdoors")
            color: Theme.secondaryColor
            font.pixelSize: Theme.fontSizeExtraSmall
            horizontalAlignment: Text.AlignHCenter
        }
        Label {
            width: parent.width
            text: netatmo.outdoor.temperature || "—"
            color: Theme.primaryColor
            font.pixelSize: Theme.fontSizeLarge
            horizontalAlignment: Text.AlignHCenter
            fontSizeMode: Text.Fit
            minimumPixelSize: Theme.fontSizeMedium
        }
        Label {
            // Keep cover warning in lockstep with the main page, using the
            // same backend property (errorMessage / errorChanged).
            // A successful HS/GST publish clears errorMessage.
            visible: netatmo.errorMessage.length > 0 && !netatmo.demoMode
            width: parent.width
            text: qsTr("Data unavailable")
            color: "#FFBABA"
            font.pixelSize: Theme.fontSizeExtraSmall
            horizontalAlignment: Text.AlignHCenter
            fontSizeMode: Text.Fit
            minimumPixelSize: Theme.fontSizeExtraSmall * 0.85
        }
        Label {
            visible: netatmo.demoMode
            width: parent.width
            text: qsTr("DEMO")
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.highlightColor
            horizontalAlignment: Text.AlignHCenter
        }
    }

    CoverActionList {
        enabled: netatmo.configured && !netatmo.demoMode && !netatmo.busy
        CoverAction {
            iconSource: "image://theme/icon-cover-refresh"
            onTriggered: netatmo.refresh()
        }
    }
}
