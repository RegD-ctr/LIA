QT += core gui widgets

CONFIG += c++17

TARGET = LIA_GUI
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    codeeditor.cpp \
    ../LIA/LIA.cpp

HEADERS += \
    mainwindow.h \
    codeeditor.h \
    ../LIA/LIA.h

DEFINES += LIA_GUI_MODE

QMAKE_LFLAGS += -municode