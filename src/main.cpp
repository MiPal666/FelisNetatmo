#include <sailfishapp.h>
#include <QGuiApplication>
#include <QQuickView>
#include <QQmlContext>
#include <QScopedPointer>
#include "netatmoclient.h"

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    QScopedPointer<QQuickView> view(SailfishApp::createView());
    app->setApplicationName(QStringLiteral("harbour-felisnetatmo"));
    app->setApplicationVersion(QStringLiteral(APP_VERSION));
    app->setOrganizationName(QStringLiteral("cz.mipal"));
    NetatmoClient netatmo;
    // Qt timers may be delayed while the device sleeps. On returning to the
    // foreground, refresh if the configured interval has elapsed.
    QObject::connect(app.data(), &QGuiApplication::applicationStateChanged,
                     &netatmo, [&netatmo](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive)
            netatmo.refreshIfStale();
    });
    view->rootContext()->setContextProperty(QStringLiteral("netatmo"), &netatmo);
    view->rootContext()->setContextProperty(QStringLiteral("appVersion"), app->applicationVersion());
    view->setSource(SailfishApp::pathTo(QStringLiteral("qml/harbour-felisnetatmo.qml")));
    view->show();
    return app->exec();
}
