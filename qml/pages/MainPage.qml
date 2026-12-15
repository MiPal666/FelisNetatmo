import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page
    allowedOrientations: Orientation.All
    property real uiScale: Math.max(0.75, Math.min(1.15,
                                 page.height / (Theme.itemSizeHuge * 8.7)))
    property real panelSpace: Math.max(0, page.height - pageHeader.height
                                     - 6 * Theme.paddingSmall * uiScale
                                     - (demoLabel.visible ? demoLabel.height : 0)
                                     - (loadingLabel.visible ? loadingLabel.height : 0)
                                     - (errorLabel.visible ? errorLabel.height : 0)
                                     - (statusLabel.visible ? statusLabel.height : 0)
                                     - Theme.paddingLarge)

    SilicaFlickable {
        id: flick
        anchors.fill: parent
        contentHeight: content.height
        clip: true

        PullDownMenu {
            busy: netatmo.busy
            MenuItem {
                text: qsTr("About")
                onClicked: pageStack.push(Qt.resolvedUrl("AboutPage.qml"))
            }
            MenuItem {
                text: qsTr("Help")
                onClicked: pageStack.push(Qt.resolvedUrl("HelpPage.qml"))
            }
            MenuItem {
                text: qsTr("Settings")
                onClicked: pageStack.push(Qt.resolvedUrl("SettingsPage.qml"))
            }
            MenuItem {
                // Demo is for first-time/offline previews only. Once API
                // credentials are saved, this action must not replace live data.
                visible: netatmo.credentialsReady && !netatmo.configured
                text: netatmo.demoMode ? qsTr("Exit demo") : qsTr("Demo data")
                onClicked: netatmo.setDemoMode(!netatmo.demoMode)
            }
            MenuItem {
                visible: !netatmo.credentialsReady && !netatmo.busy
                text: qsTr("Retry secure storage")
                onClicked: netatmo.retrySecureStorage()
            }
            MenuItem {
                text: qsTr("Refresh")
                enabled: !netatmo.busy && netatmo.configured && !netatmo.demoMode
                onClicked: netatmo.refresh()
            }
        }

        Column {
            id: content
            width: flick.width
            spacing: Theme.paddingSmall * page.uiScale
            PageHeader { id: pageHeader; title: "Felis Netatmo" }

            Label {
                id: demoLabel
                width: parent.width - 2 * Theme.horizontalPageMargin
                x: Theme.horizontalPageMargin
                visible: netatmo.demoMode
                text: qsTr("DEMO DATA — not actual measurements")
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeExtraSmall
                wrapMode: Text.WordWrap
            }

            // Always visible without scrolling: in older versions, errors were
            // placed below both panels and manual Refresh looked like a no-op.
            Label {
                id: statusLabel
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: netatmo.requestStatus.length > 0 && !netatmo.errorMessage.length
                text: netatmo.requestStatus
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
            }

            Label {
                id: loadingLabel
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: netatmo.busy && !statusLabel.visible
                text: qsTr("Loading Netatmo…")
                color: Theme.highlightColor
                font.pixelSize: Theme.fontSizeExtraSmall
                horizontalAlignment: Text.AlignHCenter
            }
            Label {
                id: errorLabel
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                // Return to the simple, reliable red error text from 0.1.0-10.
                // No banner and no second warning below either panel.
                // The backend clears errorMessage after a successful HS/GST read.
                visible: netatmo.errorMessage.length > 0 && !netatmo.demoMode
                text: netatmo.errorMessage
                // A pale red is much easier to read on dark Sailfish Ambiences.
                color: "#FFBABA"
                font.pixelSize: Math.round(Theme.fontSizeSmall * page.uiScale)
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
            }
            // Outside first, like the Netatmo mobile app; the weather cat is
            // decorative and does not claim to report actual sky conditions.
            StationPanel {
                width: parent.width
                uiScale: page.uiScale
                preferredHeight: page.panelSpace * 0.46
                isOutdoor: true
                readings: netatmo.outdoor
                apiSource: netatmo.outdoorApiSource
                updateFailed: netatmo.updateFailed
            }
            StationPanel {
                width: parent.width
                uiScale: page.uiScale
                preferredHeight: page.panelSpace * 0.54
                isOutdoor: false
                readings: netatmo.indoor
                apiSource: netatmo.indoorApiSource
                updateFailed: netatmo.updateFailed
            }

            Item { width: 1; height: Theme.paddingLarge }
        }
        VerticalScrollDecorator { }
    }
}
