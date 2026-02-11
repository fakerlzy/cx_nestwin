# 打印一条当前工程路径的消息
message(FileMgeCad2D Path: $$PWD)

# 添加模块专属路径
DEFINES += App_PATH=$${PWD}
DEFINES += PRI_PATH=$${PWD}

# 添加资源文件
RESOURCES += \
    $$PWD/QML/FileMgeCad2D.qrc

# 添加头文件导入路径
INCLUDEPATH += $$PWD/CPP/
parent_dir = $$PWD/..
INCLUDEPATH += $$parent_dir/Cad2D/CPP/DataDraw
INCLUDEPATH += $$parent_dir/Cad2D/CPP/DataOperate
INCLUDEPATH += $$parent_dir/Cad2D/CPP/DataSource
INCLUDEPATH += $$parent_dir/Cad2D/CPP/MotionControl
INCLUDEPATH += $$parent_dir/Cad2D/CPP/ReadFile
INCLUDEPATH += $$parent_dir/Cad2D/CPP/Tools
# 使用 nestwin/include 目录
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Base
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Middleware

# 添加头文件
HEADERS += \
    $$PWD/CPP/DataDraw/file_mge_draw_2d.h \
    $$PWD/CPP/DataOperate/file_mge_operate_2d.h \
    $$PWD/CPP/DataSource/file_mge_source_2d.h \
    $$PWD/CPP/QmlShow/file_mge_qmlcad_2d.h \
    $$PWD/CPP/QmlShow/file_mge_imageprovider_2d.h \
    $$PWD/CPP/file_mge_cad_2d.h

# 添加源文件
SOURCES += \
    $$PWD/CPP/DataDraw/file_mge_draw_2d.cpp \
    $$PWD/CPP/DataOperate/file_mge_operate_2d.cpp \
    $$PWD/CPP/DataSource/file_mge_source_2d.cpp \
    $$PWD/CPP/QmlShow/file_mge_qmlcad_2d.cpp \
    $$PWD/CPP/file_mge_cad_2d.cpp
