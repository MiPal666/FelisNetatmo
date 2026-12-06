import QtQuick 2.6
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: Orientation.All

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: content.height

        Column {
            id: content
            width: parent.width
            spacing: Theme.paddingMedium

            PageHeader { title: qsTr("Help") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                text: qsTr("A compact, native Sailfish OS app for current Netatmo measurements. Set automatic refresh to 1–60 minutes in Settings. The main screen and cover update together while the app is running. Manual refresh is also available. There are no graphs or history.")
            }

            SectionHeader { text: qsTr("Supported equipment") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                text: qsTr("This version supports only ONE main indoor station and ONE outdoor module (NAModule1). Other stations and modules are not displayed. This limitation is intentional because the app has only been designed for this setup.")
            }

            SectionHeader { text: qsTr("Netatmo API setup") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                text: qsTr("Create your own application at Netatmo Connect (dev.netatmo.com/apps). Generate a refresh token with the read_station permission. In Felis Netatmo Settings, enter your Client ID, Client Secret and Refresh Token, then save. Access tokens are renewed automatically.")
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                width: parent.width - 2 * Theme.horizontalPageMargin
                text: qsTr("Netatmo Connect")
                onClicked: Qt.openUrlExternally("https://dev.netatmo.com/apps")
            }

            SectionHeader { text: qsTr("Data source") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                text: qsTr("API: HS = homestatus (preferred source, often fresher measurements). API: GST = getstationsdata (fallback if HS is unavailable). The abbreviation next to Measured identifies the source of the displayed values, including cached readings. If an update fails completely, the previous values and source remain visible.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                text: qsTr("The time includes seconds and is the station's measurement time, not the download time. HS provides a battery status when no percentage is available. Raw battery_level is not a percentage.")
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
            }

            SectionHeader { text: qsTr("CO₂ colour indicator") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                text: qsTr("Green: below 1,000 ppm; yellow: 1,000–1,399 ppm; orange: 1,400–1,999 ppm; red: 2,000 ppm and above. The dial ends at 2,000 ppm, but the displayed number does not. These are Felis Netatmo display thresholds, not an official Netatmo air-quality scale.")
            }

            SectionHeader { text: qsTr("Unavailable measurements") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                text: qsTr("If both APIs fail, the app keeps the last valid measurements and marks the timestamp in red. With no saved readings, dashes and a neutral CO2 indicator are shown. All connection, authentication and invalid-data failures use the same warning. Details are written to the diagnostic log. A successful refresh clears the warning. An unchanged measurement time alone is not an error.")
            }

            SectionHeader { text: qsTr("Privacy and access") }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                text: qsTr("You provide your own Netatmo API credentials. They are stored locally with owner-only permissions but are not encrypted. The app connects directly to Netatmo.")
            }

            Item { width: 1; height: Theme.paddingLarge }
        }

        VerticalScrollDecorator { }
    }
}
