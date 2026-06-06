QT       += core gui network widgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

TARGET = ChatServer
TEMPLATE = app

SOURCES += \
    main.cpp \
    servermanager.cpp \
    chatserver.cpp \
    clienthandler.cpp \
    clienthandlerfactory.cpp \
    messagebroadcaster.cpp \
    clientregistry.cpp \
    servermainwindow.cpp

HEADERS += \
    servermanager.h \
    chatserver.h \
    clienthandler.h \
    clienthandlerfactory.h \
    messagebroadcaster.h \
    clientregistry.h \
    servermainwindow.h

RESOURCES += \
    resources.qrc
