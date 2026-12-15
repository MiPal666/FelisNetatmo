import QtQuick 2.6
import Sailfish.Silica 1.0

Dialog {
    id: dialog
    // Existing secrets are never displayed. Saving only the interval must not
    // overwrite the current rotating OAuth refresh token.
    property bool credentialsEdited: idField.text.trim() !== netatmo.clientId
                                     || secretField.text.length > 0
                                     || refreshField.text.length > 0
    property bool completeCredentials: idField.text.trim().length > 0
                                       && secretField.text.trim().length > 0
                                       && refreshField.text.trim().length > 0
    canAccept: netatmo.credentialsReady && !netatmo.busy && (!credentialsEdited || completeCredentials)

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium

            DialogHeader {
                title: "Netatmo API"
                acceptText: qsTr("Save")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                color: Theme.secondaryColor
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSizeSmall
                text: qsTr("Create an app at dev.netatmo.com/apps and generate a token with read_station permission using the Token generator. Enter the Client ID, Client Secret and Refresh Token.")
            }

            SectionHeader { text: qsTr("Automatic updates") }

            Slider {
                id: refreshSlider
                width: parent.width
                minimumValue: 1
                maximumValue: 60
                stepSize: 1
                // Start from a safe local default; initialize from C++ once the
                // component is complete, avoiding a transient/visible 0 min.
                value: 5
                Component.onCompleted: {
                    var stored = Number(netatmo.refreshIntervalMinutes)
                    value = (isFinite(stored) && stored >= 1 && stored <= 60)
                            ? Math.round(stored) : 5
                }
                label: qsTr("Refresh interval")
                valueText: Math.max(1, Math.min(60, Math.round(value))) + " min"
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
                wrapMode: Text.WordWrap
                text: qsTr("Updates run while the app is open or in its cover. The interval is saved independently of the API credentials.")
            }

            SectionHeader { text: qsTr("Netatmo API credentials") }

            TextField {
                id: idField
                width: parent.width
                label: "Client ID"
                text: netatmo.clientId
                inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                EnterKey.iconSource: "image://theme/icon-m-enter-next"
                EnterKey.onClicked: secretField.focus = true
            }
            PasswordField {
                id: secretField
                width: parent.width
                label: "Client Secret"
                inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                EnterKey.iconSource: "image://theme/icon-m-enter-next"
                EnterKey.onClicked: refreshField.focus = true
            }
            PasswordField {
                id: refreshField
                width: parent.width
                label: "Refresh Token"
                inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                EnterKey.iconSource: "image://theme/icon-m-enter-accept"
                EnterKey.onClicked: if (dialog.canAccept) dialog.accept()
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeExtraSmall
                wrapMode: Text.WordWrap
                text: qsTr("Leave Client Secret and Refresh Token empty to keep your existing credentials. To change access, enter all three fields. Credentials are stored in Sailfish Secrets.")
            }

            Button {
                visible: netatmo.configured
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Remove access")
                enabled: !netatmo.busy
                onClicked: {
                    netatmo.clearCredentials()
                    pageStack.pop()
                }
            }
        }
        VerticalScrollDecorator { }
    }

    onAccepted: {
        // Save new OAuth credentials first: saving them starts a request.
        // Doing this after the interval change could clash with an immediate
        // refresh if the shorter interval is already overdue.
        if (dialog.credentialsEdited && dialog.completeCredentials)
            netatmo.saveCredentials(idField.text, secretField.text, refreshField.text)
        netatmo.setRefreshIntervalMinutes(Math.round(refreshSlider.value))
    }
}
