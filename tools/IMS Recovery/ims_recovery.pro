QT += widgets sql network
CONFIG += c++17
TARGET = IMSRecovery
TEMPLATE = app
SOURCES += src/main.cpp src/recoverydb.cpp src/mainwindow.cpp src/checkin.cpp src/sysinfo.cpp src/osauth.cpp
HEADERS += src/recoverydb.h src/mainwindow.h src/theme.h src/checkin.h src/sysinfo.h src/osauth.h
win32: LIBS += -ladvapi32 -lcredui -lole32 -lshell32
equals(QT_MAJOR_VERSION, 6):qtHaveModule(multimediawidgets) {
    QT += multimedia multimediawidgets
    DEFINES += IMS_CAMERA
}
RESOURCES += resources/resources.qrc
win32: RC_ICONS = resources/ims_recovery.ico
