QT       += core gui charts

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    UDPSocket.cpp \
    adpage.cpp \
    chartspage.cpp \
    framelesswindow.cpp \
    historypage.cpp \
    imageviewer.cpp \
    interface.cpp \
    iot_frameless.cpp \
    linechart.cpp \
    listchart.cpp \
    main.cpp \
    iotui.cpp \
    settingpage.cpp

HEADERS += \
    MThread.hpp \
    UDPSocket.h \
    adpage.h \
    chartspage.h \
    framelesswindow.h \
    historypage.h \
    imageviewer.h \
    interface.h \
    iot_frameless.h \
    iotui.h \
    linechart.h \
    listchart.h \
    settingpage.h

FORMS += \
    iotui.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    Image.qrc
