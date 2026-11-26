#-------------------------------------------------
#
# Project created by QtCreator 2018-05-01T12:34:56
#
#-------------------------------------------------

# default CONFIG contains debug,release,debug_and_release
CONFIG -= debug
CONFIG += release
#CONFIG -= debug_and_release
CONFIG += sdk_no_version_check

win32-msvc {
    DEFINES += WIN64 _WIN64
}

DEFINES -= UNICODE _UNICODE

QT       += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TEMPLATE = app
RC_ICONS = favicon.ico
RC_FILE = hplayer.rc

TARGET          = hplayer
MOC_DIR         = tmp/moc
RCC_DIR         = tmp/rcc
UI_DIR          = tmp/ui
OBJECTS_DIR     = tmp/obj

#PRECOMPILED_HEADER  = src/ui/qtheaders.h

DEFINES += QT_DEPRECATED_WARNINGS
RESOURCES += rc/skin.qrc rc/image.qrc
TRANSLATIONS = rc/lang/app_zh_CN.ts rc/lang/app_zh_CN.qm

INCLUDEPATH += src

# hv
DEFINES += HV_SOURCE
INCLUDEPATH += src/hv src/hv/base src/hv/utils
HEADERS += \
    src/hv/hv.h \
    src/hv/base/hplatform.h \
    src/hv/base/hdef.h \
    src/hv/base/hbase.h \
    src/hv/base/hversion.h \
    src/hv/base/htime.h \
    src/hv/base/herr.h \
    src/hv/base/hbuf.h \
    src/hv/base/hlog.h \
    src/hv/base/hscope.h \
    src/hv/base/hstring.h \
    src/hv/base/hmutex.h \
    src/hv/base/hthread.h \
    src/hv/utils/singleton.h \
    src/hv/utils/iniparser.h \

SOURCES += \
    src/hv/base/hversion.c \
    src/hv/base/hbase.c \
    src/hv/base/herr.c \
    src/hv/base/htime.c \
    src/hv/base/hlog.c \
    src/hv/base/hstring.cpp \
    src/hv/utils/iniparser.cpp \

# http_client
# INCLUDEPATH += src/hv/http src/hv/http/client
# HEADERS += \
#     src/hv/http/client/http_client.h \
#     src/hv/http/httpdef.h \
#     src/hv/http/http_parser.h \
#     src/hv/http/multipart_parser.h \
#     src/hv/http/http_content.h \
#     src/hv/http/HttpMessage.h \
#     src/hv/http/HttpParser.h \
#     src/hv/http/Http1Parser.h \
#     src/hv/base/hsocket.h \
#     src/hv/base/hurl.h \

# SOURCES += \
#     src/hv/http/client/http_client.cpp \
#     src/hv/http/httpdef.c \
#     src/hv/http/http_parser.c \
#     src/hv/http/multipart_parser.c \
#     src/hv/http/http_content.cpp \
#     src/hv/http/HttpMessage.cpp \
#     src/hv/http/HttpParser.cpp \
#     src/hv/http/Http1Parser.cpp \
#     src/hv/base/hsocket.c \
#     src/hv/base/hurl.cpp \

# qt
INCLUDEPATH += src/qt
HEADERS += \
    src/qt/qtheaders.h \
    src/qt/qtfunctions.h \
    src/qt/qtrcloader.h \
    src/qt/HGLWidget.h \

SOURCES += \
    src/qt/qtrcloader.cpp \
    src/qt/HGLWidget.cpp \

# ui
INCLUDEPATH += src/ui
HEADERS +=  \
    src/ui/qtstyles.h   \
    src/ui/CustomEventType.h \
    src/ui/htable.h \
    src/ui/MainWindow.h \
    src/ui/CustomTitleBar.h \
    src/ui/CentralWidget.h \
    src/ui/HMultiView.h \
    src/ui/HVideoWidget.h \
    src/ui/HVideoTitlebar.h \
    src/ui/HVideoToolbar.h \
    src/ui/HVideoWnd.h \
    src/ui/HOpenMediaDlg.h \
    src/ui/HMediaInfoDlg.h \
    src/ui/HVideoWndFactory.h \
    src/ui/GLWnd.h \
    src/ui/LsideWidget.h \
    src/ui/RsideWidget.h \

SOURCES +=  \
    src/ui/htable.cpp \
    src/ui/MainWindow.cpp \
    src/ui/CustomTitleBar.cpp \
    src/ui/CentralWidget.cpp \
    src/ui/HMultiView.cpp \
    src/ui/HVideoWidget.cpp \
    src/ui/HVideoTitlebar.cpp \
    src/ui/HVideoToolbar.cpp \
    src/ui/HVideoWnd.cpp \
    src/ui/HOpenMediaDlg.cpp \
    src/ui/HMediaInfoDlg.cpp \
    src/ui/GLWnd.cpp \
    src/ui/LsideWidget.cpp \
    src/ui/RsideWidget.cpp \

# GL
DEFINES += GLEW_STATIC GLEW_NO_GLU
INCLUDEPATH += src/GL
HEADERS += src/GL/glew.h
SOURCES += src/GL/glew.c

# video
INCLUDEPATH += src/video
HEADERS +=  \
    src/video/hmedia.h \
    src/video/HVideoPlayer.h \
    src/video/HVideoPlayerFactory.h \
    src/video/hffplayer.h \

SOURCES += \
    src/video/hffplayer.cpp \

# win32
INCLUDEPATH += src/win32
HEADERS += src/win32/hdevice.h
SOURCES += src/win32/hdevice.cpp

# util
INCLUDEPATH += src/util
HEADERS += \
    src/util/ffmpeg_util.h \
    src/util/sdl_util.h \
    src/util/hgl.h \
    src/util/hframe.h \
    src/util/hgui.h \

SOURCES += src/util/hframe.cpp

# SDL
HEADERS += src/ui/SDL2Wnd.h
SOURCES += src/ui/SDL2Wnd.cpp

# global
HEADERS += src/appdef.h src/confile.h src/avdef.h
SOURCES += src/main.cpp

INCLUDEPATH += 3rd/include

PROJECT_ROOT = $$_PRO_FILE_PWD_
BUILD_ROOT = $$OUT_PWD

win32 {
    DEFINES += WIN32_LEAN_AND_MEAN

    ## Windows API
    LIBS += -lkernel32    \
            -luser32      \
            -lgdi32       \
            \
            -lopengl32    \
            -lglu32       \
            \
            -lole32       \
            -loleaut32    \
            -lstrmiids    \
            \
            -lws2_32      \
            -lsecur32     \

    win32-msvc {
    QMAKE_LFLAGS += /MACHINE:X64
    BIN_MSVC_PATH = $$PROJECT_ROOT/bin/msvc2015_x64
    DESTDIR = $$relative_path($$BIN_MSVC_PATH, $$BUILD_ROOT)
    THIRD_LIB_MSVC_PATH = $$PROJECT_ROOT/3rd/lib/msvc2015_x64
    LIBS += -L$$relative_path($$THIRD_LIB_MSVC_PATH, $$BUILD_ROOT)
    LIBS += -lSDL2 \
            -lavformat \
            -lavdevice \
            -lavcodec \
            -lswresample \
            -lswscale \
            -lavutil
}

    OPENCV_ROOT_PATH = $$PROJECT_ROOT/opencv4.10/build
    OPENCV_ROOT = $$relative_path($$OPENCV_ROOT_PATH, $$BUILD_ROOT)
    OPENCV_INC  = $$OPENCV_ROOT/include
    OPENCV_X64_VC16_BIN = $$OPENCV_ROOT/x64/vc16/bin
    OPENCV_X64_VC16_LIB = $$OPENCV_ROOT/x64/vc16/lib

    exists($$OPENCV_INC/opencv2/opencv.hpp) {
        win32-msvc {
            contains(DEFINES, WIN64) {
                INCLUDEPATH += $$OPENCV_INC
                DEFINES += HPLAYER_WITH_OPENCV

                OPENCV_WORLD_LIB = opencv_world4100
                OPENCV_WORLD_DLL = opencv_world4100.dll
                CONFIG(debug, debug|release) {
                    OPENCV_WORLD_LIB = opencv_world4100d
                    OPENCV_WORLD_DLL = opencv_world4100d.dll
                }

                LIBS += -L$$OPENCV_X64_VC16_LIB -l$$OPENCV_WORLD_LIB

                OPENCV_DSTDIR_WIN = $$system_path($$DESTDIR)
                OPENCV_BIN_WIN = $$system_path($$OPENCV_X64_VC16_BIN)

                QMAKE_POST_LINK += $$quote(if not exist \"$$OPENCV_DSTDIR_WIN\" mkdir \"$$OPENCV_DSTDIR_WIN\") $$escape_expand(\\n\\t)
                QMAKE_POST_LINK += $$quote($$QMAKE_COPY \"$$OPENCV_BIN_WIN\\$$OPENCV_WORLD_DLL\" \"$$OPENCV_DSTDIR_WIN\") $$escape_expand(\\n\\t)
                exists($$OPENCV_X64_VC16_BIN/opencv_videoio_ffmpeg4100_64.dll) {
                    QMAKE_POST_LINK += $$quote($$QMAKE_COPY \"$$OPENCV_BIN_WIN\\opencv_videoio_ffmpeg4100_64.dll\" \"$$OPENCV_DSTDIR_WIN\") $$escape_expand(\\n\\t)
                }
                exists($$OPENCV_X64_VC16_BIN/opencv_videoio_msmf4100_64.dll) {
                    QMAKE_POST_LINK += $$quote($$QMAKE_COPY \"$$OPENCV_BIN_WIN\\opencv_videoio_msmf4100_64.dll\" \"$$OPENCV_DSTDIR_WIN\") $$escape_expand(\\n\\t)
                }
                exists($$OPENCV_X64_VC16_BIN/opencv_videoio_msmf4100_64d.dll) {
                    QMAKE_POST_LINK += $$quote($$QMAKE_COPY \"$$OPENCV_BIN_WIN\\opencv_videoio_msmf4100_64d.dll\" \"$$OPENCV_DSTDIR_WIN\") $$escape_expand(\\n\\t)
                }
                OPENCV_HAAR_SRC = $$OPENCV_ROOT/etc/haarcascades/haarcascade_frontalface_default.xml
                exists($$OPENCV_HAAR_SRC) {
                    OPENCV_HAAR_WIN = $$system_path($$OPENCV_HAAR_SRC)
                    QMAKE_POST_LINK += $$quote($$QMAKE_COPY \"$$OPENCV_HAAR_WIN\" \"$$OPENCV_DSTDIR_WIN\") $$escape_expand(\\n\\t)
                }
            } else {
                message("OpenCV4.10: found headers, but only x64 vc16 libs exist under opencv4.10/build/x64/vc16")
            }
        }
    } else {
        message("OpenCV4.10: opencv4.10/build/include/opencv2/opencv.hpp not found, vision features will compile without OpenCV")
    }

    win32-g++ {
        QMAKE_CFLAGS += -std=c99
        QMAKE_CXXFLAGS += -std=c++11
        if (contains(DEFINES, WIN64)) {
            BIN_MINGW64_PATH = $$PROJECT_ROOT/bin/mingw64
            DESTDIR = $$relative_path($$BIN_MINGW64_PATH, $$BUILD_ROOT)
            THIRD_LIB_MINGW64_PATH = $$PROJECT_ROOT/3rd/lib/mingw64
            LIBS += -L$$relative_path($$THIRD_LIB_MINGW64_PATH, $$BUILD_ROOT) -lSDL2
        } else {
            BIN_MINGW32_PATH = $$PROJECT_ROOT/bin/mingw32
            DESTDIR = $$relative_path($$BIN_MINGW32_PATH, $$BUILD_ROOT)
            THIRD_LIB_MINGW32_PATH = $$PROJECT_ROOT/3rd/lib/mingw32
            LIBS += -L$$relative_path($$THIRD_LIB_MINGW32_PATH, $$BUILD_ROOT) -lSDL2
        }

        # for ffmpeg staticlib
        LIBS += -liconv \
        -lz     \
        -lbz2   \
        -llzma  \
        -lcrypto \
        -lbcrypt
    }
}

unix {
    ## opencv
    ##LIBS += -lopencv_highgui    \
    ##        -lopencv_imgproc    \
    ##        -lopencv_core       \

    ## FFmpeg
    LIBS += -lavformat      \
            -lavdevice      \
            -lavcodec       \
            -lswresample    \
            -lswscale       \
            -lavutil        \


    QMAKE_CFLAGS += -std=c99
    QMAKE_CXXFLAGS += -std=c++11

    linux-g++ {
        BIN_LINUX_PATH = $$PROJECT_ROOT/bin/linux
        DESTDIR = $$relative_path($$BIN_LINUX_PATH, $$BUILD_ROOT)
        THIRD_LIB_LINUX_PATH = $$PROJECT_ROOT/3rd/lib/linux
        LIBS += -L$$relative_path($$THIRD_LIB_LINUX_PATH, $$BUILD_ROOT)
        LIBS += -L$$DESTDIR

        ## sys
        LIBS += -lGLU   \
                -lGL    \
                -lpthread   \
                -lm         \
    }

    macx-clang {
        BIN_MAC_PATH = $$PROJECT_ROOT/bin/mac
        DESTDIR = $$relative_path($$BIN_MAC_PATH, $$BUILD_ROOT)
        THIRD_LIB_MAC_PATH = $$PROJECT_ROOT/3rd/lib/mac
        LIBS += -L$$relative_path($$THIRD_LIB_MAC_PATH, $$BUILD_ROOT)
        LIBS += -L$$DESTDIR/$${TARGET}.app/Contents/Frameworks
        QMAKE_RPATHDIR += @executable_path/../Frameworks
    }
}

message("ARCH=$$QMAKE_HOST.arch")
message("QT_VERSION=$$QT_VERSION")
message("QMAKE=$$QMAKE_QMAKE")
message("QMAKESPEC=$$QMAKESPEC")
message("CC=$$QMAKE_CC")
message("CXX=$$QMAKE_CXX")
message("LINK=$$QMAKE_LINK")
message("CFLAGS=$$QMAKE_CFLAGS")
message("CXXFLAGS=$$QMAKE_CXXFLAGS")

message("PWD=$$PWD")
message("TARGET=$$DESTDIR/$$TARGET")
message("DEFINES=$$DEFINES")
message("CONFIG=$$CONFIG")
message("INCLUDEPATH=$$INCLUDEPATH")
message("LIBS=$$LIBS")
