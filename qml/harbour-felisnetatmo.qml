import QtQuick 2.6
import Sailfish.Silica 1.0

ApplicationWindow {
    id: appWindow
    initialPage: Qt.resolvedUrl("pages/MainPage.qml")
    cover: Qt.resolvedUrl("cover/CoverPage.qml")
    allowedOrientations: defaultAllowedOrientations

    // C++ starts the first refresh only after Secrets migration/recovery.
    property bool initialAccessChecked: false
    function checkInitialAccess() {
        if (!initialAccessChecked && netatmo.credentialsReady) {
            initialAccessChecked = true
            if (!netatmo.configured)
                pageStack.push(Qt.resolvedUrl("pages/SettingsPage.qml"))
        }
    }
    Component.onCompleted: checkInitialAccess()
    Connections {
        target: netatmo
        onCredentialsReadyChanged: appWindow.checkInitialAccess()
    }
}
