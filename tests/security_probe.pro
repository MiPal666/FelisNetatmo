QT += core network testlib
QT -= gui
CONFIG += console testcase c++11 link_pkgconfig
CONFIG -= app_bundle
PKGCONFIG += sailfishsecrets
TARGET = security_probe
SOURCES += security_probe.cpp
HEADERS += ../src/netatmoclient.h
