QT       += core gui network widgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

TARGET = ChatClient
TEMPLATE = app

SOURCES += \
    main.cpp \
    chatwindow.cpp \
    connectionmanager.cpp \
    settingsmanager.cpp \
    settingsdialog.cpp \
    titlebar.cpp \
    chatbubbledelegate.cpp

HEADERS += \
    chatwindow.h \
    connectionmanager.h \
    settingsmanager.h \
    settingsdialog.h \
    titlebar.h \
    chatbubbledelegate.h

RESOURCES += \
    resources.qrc
