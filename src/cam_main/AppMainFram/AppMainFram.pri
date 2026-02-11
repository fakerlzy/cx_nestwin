# 加载Qt官方模块
QT += qml quick core network widgets gui sql concurrent

# 加载Qt的官方配置
CONFIG += c++11

# 定义编译模式 EHa是异步模式 Ehs是同步模式 同步模式不能捕获内存访问错误
QMAKE_CFLAGS += /EHa

# 允许程序申请超过2G的内存
QMAKE_LFLAGS_WINDOWS += /LARGEADDRESSAWARE

# 加载Qt官方需要的一些定义
DEFINES += QT_DEPRECATED_WARNINGS \
           QT_NO_WARNING_OUTPUT

# 日志完整信息
DEFINES += QT_MESSAGELOGCONTEXT

# 添加QML的路径
QML_IMPORT_PATH = $$PWD/
DEFINES += JHQML_PATH=\\\"qrc:///\\\"
#message($$QML_IMPORT_PATH)

# 添加头文件路径 (使用 nestwin/include 目录)
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Base
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Middleware
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Tools
INCLUDEPATH += $$PWD/../../../include

# 加载图标文件
#RC_ICONS = $$PWD/JHQML/Image/ys_128x128_new.ico
RC_ICONS = $$PWD/JHQML/Image/zm_128x128_new.ico

# 加载资源文件
RESOURCES += $$PWD/JHQML/standard.qrc

# 打印提示消息
# message('MainFrame Path $$PWD')

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

# 解决使用VS编译代码的时候，汉字编码出现乱码的问题
win32-msvc*: {
    QMAKE_CFLAGS *= /utf-8
    QMAKE_CXXFLAGS *= /utf-8
    # 添加崩溃日志的库
    LIBS += -lDbgHelp
    QMAKE_CXXFLAGS_RELEASE = $$QMAKE_CFLAGS_RELEASE_WITH_DEBUGINFO
    QMAKE_LFLAGS_RELEASE = $$QMAKE_LFLAGS_RELEASE_WITH_DEBUGINFO
}

TARGET_ARCH = $${QT_ARCH}

# 注意: 头文件路径已在上方统一配置到 nestwin/include 目录

win32{
    CONFIG(debug,debug|release){
        LIBS += -L$$PWD/../../../bin/debug -lBaseApplication
    }
    else{
        LIBS += -L$$PWD/../../../bin/release -lBaseApplication
    }

}
else{
    contains(TARGET_ARCH,arm){
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/Libs/debug_arm -lBaseApplication
        }
        else{
            LIBS += -L$$PWD/Libs/release_arm -lBaseApplication
        }
    }else{
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/Libs/debug_ubuntu -lBaseApplication
        }
        else{
            LIBS += -L$$PWD/Libs/release_ubuntu -lBaseApplication
        }
    }

}


# 加载C++文件
# 注意：BaseApplication库中包含Q_OBJECT的头文件不应该添加到HEADERS中，
# 因为它们已经在BaseApplication.dll中编译过了，会导致moc重复处理并产生dllimport错误
# 只保留在INCLUDEPATH中即可使用这些头文件
# BaseApplication.h 没有Q_OBJECT，可以保留
HEADERS += \
    $$PWD/BaseApplication.h \
    $$PWD/Global.h

SOURCES += \
    $$PWD/BaseApplication.cpp


DISTFILES +=





