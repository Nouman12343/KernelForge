QT += core gui widgets svg
CONFIG += c++17

TARGET = KernelForge
TEMPLATE = app

SOURCES += \
    src/main.cpp \
    src/memory.cpp \
    src/memorypage.cpp \
    src/scheduler.cpp \
    src/schedulerpage.cpp \
    src/shell.cpp \
    src/terminalpage.cpp

HEADERS += \
    src/gantt.h \
    src/memory.h \
    src/pages.h \
    src/scheduler.h \
    src/shell.h \
    src/theme.h \
    src/icons.h \
    src/ui.h

RESOURCES += resources.qrc