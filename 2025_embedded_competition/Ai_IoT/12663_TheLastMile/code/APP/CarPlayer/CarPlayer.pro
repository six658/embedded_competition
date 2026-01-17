QT       += core gui multimedia opengl network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

#LIBS  += $$PWD/ffmpeg6.1/mqttlib/libQt5Mqtt.a   #Relase版本用这个
LIBS  += $$PWD/ffmpeg6.1/mqttlib/Qt5Mqtt.dll  # Debug版本用这个

SOURCES += \
    FFmpeg.cpp \
    MQTTClient.cpp \
    MQTTManager.cpp \
    OpenGLWidget.cpp \
    form_km.cpp \
    main.cpp \
    MainUI.cpp

HEADERS += \
    FFmpeg.h \
    Global.h \
    MQTTClient.h \
    MQTTManager.h \
    MainUI.h \
    OpenGLWidget.h \
    form_km.h

FORMS += \
    MainUI.ui \
    form_km.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

LIBS         += -L$$PWD/ffmpeg6.1/lib/ -lavcodec\
                -L$$PWD/ffmpeg6.1/lib/ -lavdevice\
                -L$$PWD/ffmpeg6.1/lib/ -lavfilter\
                -L$$PWD/ffmpeg6.1/lib/ -lavformat\
                -L$$PWD/ffmpeg6.1/lib/ -lavutil\
                -L$$PWD/ffmpeg6.1/lib/ -lswresample\
                -L$$PWD/ffmpeg6.1/lib/ -lswscale\


INCLUDEPATH += $$PWD/ffmpeg6.1/include
DEPENDPATH += $$PWD/ffmpeg6.1/include

RESOURCES += \
    MainUI.qrc


