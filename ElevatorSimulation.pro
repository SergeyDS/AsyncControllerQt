QT += core gui widgets multimedia

CONFIG += c++11

TARGET = ElevatorSimulation
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    elevator.cpp

HEADERS += \
    mainwindow.h \
    elevator.h

RESOURCES += resources.qrc \
    resources.qrc

DISTFILES += \
    .gitignore




