# 打印一条当前工程路径的消息
message(ProcessCad2D Path: $$PWD)

# 添加模块专属路径
DEFINES += App_PATH=$${PWD}

# 添加资源文件
#RESOURCES += \
#    $$PWD/QML/ProcessCad2D.qrc

# 添加头文件导入路径
INCLUDEPATH += $$PWD/CPP/

# 使用 nestwin/include 目录
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Base
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Middleware

# 添加头文件
HEADERS += \
    $$PWD/CPP/DataDraw/process_draw_2d.h \
    $$PWD/CPP/DataOperate/process_operate_2d.h \
    $$PWD/CPP/DataSource/process_source_2d.h \
    $$PWD/CPP/QmlShow/process_qmlcad_2d.h \
    $$PWD/CPP/process_cad_2d.h

# 添加源文件
SOURCES += \
    $$PWD/CPP/DataDraw/process_draw_2d.cpp \
    $$PWD/CPP/DataOperate/process_operate_2d.cpp \
    $$PWD/CPP/DataSource/process_source_2d.cpp \
    $$PWD/CPP/QmlShow/process_qmlcad_2d.cpp \
    $$PWD/CPP/process_cad_2d.cpp
