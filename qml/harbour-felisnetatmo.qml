import QtQuick 2.6
import Sailfish.Silica 1.0

ApplicationWindow {
    id: appWindow
    initialPage: Qt.resolvedUrl("pages/MainPage.qml")
    cover: Qt.resolvedUrl("cover/CoverPage.qml")
    allowedOrientations: defaultAllowedOrientations

    Component.onCompleted: {
        if (!netatmo.configured)
            pageStack.push(Qt.resolvedUrl("pages/SettingsPage.qml"))
        else
            netatmo.refresh()
    }
}
