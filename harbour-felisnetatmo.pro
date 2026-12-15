TARGET = harbour-felisnetatmo

# On some Sailfish build engines recursive installation of qml/ fails with
# EOVERFLOW ("Value too large for defined data type"). Install individual
# QML files instead of using sailfishapp's recursive qml.files = qml rule.
CONFIG += sailfishapp_no_deploy_qml sailfishapp c++11
QT += network
CONFIG += link_pkgconfig
# Explicitly link both modules when using link_pkgconfig.
PKGCONFIG += sailfishapp sailfishsecrets
QMAKE_CXXFLAGS += -fstack-protector-strong -fPIC
QMAKE_LFLAGS += -pie -Wl,-z,relro,-z,now

# Use the RPM version and release supplied by the spec; no second hardcoded version.
FELISNETATMO_BUILD_VERSION = $$VERSION
isEmpty(FELISNETATMO_BUILD_VERSION): FELISNETATMO_BUILD_VERSION = development
!isEmpty(VERSION):!isEmpty(RELEASE): FELISNETATMO_BUILD_VERSION = $${VERSION}-$${RELEASE}
DEFINES += APP_VERSION=\\\"$$FELISNETATMO_BUILD_VERSION\\\"

SOURCES += src/main.cpp \
           src/netatmoclient.cpp
HEADERS += src/netatmoclient.h

# Install files individually: qmake emits install -m 644 commands rather
# than cp -R, which fails when stat() on a source directory overflows.
qml_root.files = qml/harbour-felisnetatmo.qml
qml_root.path = /usr/share/$${TARGET}/qml

qml_pages.files = qml/pages/MainPage.qml \
                  qml/pages/SettingsPage.qml \
                  qml/pages/AboutPage.qml \
                  qml/pages/HelpPage.qml
qml_pages.path = /usr/share/$${TARGET}/qml/pages

qml_components.files = qml/components/StationPanel.qml \
                       qml/components/Co2Gauge.qml \
                       qml/components/MetricTile.qml
qml_components.path = /usr/share/$${TARGET}/qml/components

qml_cover.files = qml/cover/CoverPage.qml
qml_cover.path = /usr/share/$${TARGET}/qml/cover

qml_images.files = qml/images/felis-cat.png
qml_images.path = /usr/share/$${TARGET}/qml/images


# Raster assets: render reliably after background/cover transitions.
qml_images.files += qml/images/co2-unknown.png qml/images/co2-good.png \
                    qml/images/co2-elevated.png qml/images/co2-poor.png qml/images/co2-high.png \
                    qml/images/metric-humidity.png qml/images/metric-battery.png \
                    qml/images/metric-noise.png qml/images/metric-pressure.png

INSTALLS += qml_root qml_pages qml_components qml_cover qml_images

# English is the source language. Locale files remain in translations/.
# The .qm catalogues are built in rpm/*.spec with lrelease, intentionally
# not sailfishapp_i18n: its automatic lupdate recursively scans src/ and
# qml/, which may fail with EOVERFLOW and erase existing translations.
TRANSLATIONS += translations/harbour-felisnetatmo-cs.ts

DISTFILES += qml/harbour-felisnetatmo.qml \
             qml/pages/MainPage.qml \
             qml/pages/SettingsPage.qml \
             qml/pages/AboutPage.qml \
             qml/pages/HelpPage.qml \
             qml/components/StationPanel.qml \
             qml/components/Co2Gauge.qml \
             qml/components/MetricTile.qml \
             qml/images/felis-cat.png \
             qml/images/co2-unknown.png qml/images/co2-good.png \
             qml/images/co2-elevated.png qml/images/co2-poor.png qml/images/co2-high.png \
             qml/images/metric-humidity.png qml/images/metric-battery.png \
             qml/images/metric-noise.png qml/images/metric-pressure.png \
             qml/cover/CoverPage.qml \
             harbour-felisnetatmo.desktop \
             translations/harbour-felisnetatmo-cs.ts \
             rpm/harbour-felisnetatmo.spec \
             LICENSE \
             README.md \
             CHANGELOG.md

SAILFISHAPP_ICONS = 86x86 108x108 128x128 172x172
