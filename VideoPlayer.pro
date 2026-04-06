QT += widgets multimedia multimediawidgets
CONFIG += c++17
TEMPLATE = app
TARGET = VideoPlayer

SOURCES += \
    main.cpp \
    playerwindow.cpp \
    transcoder.cpp

HEADERS += \
    playerwindow.h \
    transcoder.h

# Windows / MinGW
QMAKE_CXXFLAGS += -O2 -Wall
