QT       += widgets
CONFIG   += c++17
TEMPLATE  = app
TARGET    = ScoreManagerQt

INCLUDEPATH += "../Header Files"

SOURCES += \
    src/main.cpp \
    src/loginwidget.cpp \
    src/mainwindow.cpp \
    src/chartwidget.cpp \
    "../Source Files/DataManager.cpp" \
    "../Source Files/AuthManager.cpp" \
    "../Source Files/ScoreService.cpp" \
    "../Source Files/Logger.cpp"

HEADERS += \
    src/loginwidget.h \
    src/mainwindow.h \
    src/chartwidget.h \
    src/datastore.h
