# 引入各个需要用到的组件
include(../AppMainFram/AppMainFram.pri)
include(../Standard/MainFrame/MainFrame.pri)

# 引入自身组件
include(FileMgeCad2D.pri)
include(../Cad2D/Cad2D.pri)
# 配置软件图标（默认64x64logo）
# RC_ICONS = $$PWD/QML/Image/icon.ico

# 加载参数文件路径的定义
DEFINES += PARA_PATH=$${PWD}
DEFINES += PRO_PATH=$${PWD}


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
#RESOURCES += \
#    $$PWD/QMl/ProcessCad2D.qrc

# 加载程序入口
SOURCES += $$PWD/CPP/main_file_mge.cpp

# 添加头文件
HEADERS += \
    $$PWD/CPP/Tools/acppmain_file_mge.h
# 添加源文件
SOURCES += \
    $$PWD/CPP/Tools/acppmain_file_mge.cpp
# 定义程序生成路径
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target



