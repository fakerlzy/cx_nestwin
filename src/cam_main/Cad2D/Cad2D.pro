# 引入各个需要用到的组件
include(../Standard/MainFrame/MainFrame.pri)

# 引入自身组件
include(Cad2D.pri)

# 配置软件图标（默认64x64的匠怀logo）
# RC_ICONS = $$PWD/QML/Image/icon.ico

# 加载参数文件路径的定义
DEFINES += PARA_PATH=$${PWD}
DEFINES += PRO_PATH=$${PWD}

# 矩阵库
INCLUDEPATH += $$PWD/CPP/ThirdParty/eigen-3.4.0
INCLUDEPATH += $$PWD/CPP/ThirdParty/cppcoro
INCLUDEPATH += $$PWD/CPP/ThirdParty/range-v3
INCLUDEPATH += $$PWD/CPP/ThirdParty/GSL
INCLUDEPATH += $$PWD/CPP/ThirdParty/Clipper2
INCLUDEPATH += $$PWD/../../include

LIBS += -L$$PWD/Libs -lMxGeoAlgo

# 加载Qt官方模块
QT += core gui
QT +=svg
QT +=xml
QT +=printsupport
QT += widgets
QT += concurrent
QT += network
QT += core gui gui-private

# 打印当前工程名
message(Current SoftWare: $$TARGET)
DEFINES += SOFTWARE=$${TARGET}

# 添加资源文件
RESOURCES += \
    $$PWD/QMl/Cad2D.qrc

# 加载程序入口
SOURCES += $$PWD/CPP/main.cpp

# 添加头文件
HEADERS += \
    $$PWD/CPP/Tools/acppmain.h
# 添加源文件
SOURCES += \
    $$PWD/CPP/Tools/acppmain.cpp
# 定义程序生成路径
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target



