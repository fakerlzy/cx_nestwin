# 打印一条当前工程路径的消息
message(VisionCad2DPath: $$PWD)

# 添加模块专属路径
DEFINES += App_PATH=$${PWD}

# 添加资源文件
RESOURCES += \
    $$PWD/QML/VisionCad2D.qrc

# 添加头文件导入路径
INCLUDEPATH += $$PWD/CPP/
# 使用 nestwin/include 目录
INCLUDEPATH += $$PWD/../../../include/BaseApplication
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Base
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Middleware

# 添加头文件
HEADERS += \
    $$PWD/CPP/DataDraw/vision_draw_2d.h \
    $$PWD/CPP/DataOperate/vision_operate_2d.h \
    $$PWD/CPP/DataSource/vision_source_2d.h \
    $$PWD/CPP/QmlShow/vision_qmlcad_2d.h \
    $$PWD/CPP/vision_cad_2d.h

# 添加源文件
SOURCES += \
    $$PWD/CPP/DataDraw/vision_draw_2d.cpp \
    $$PWD/CPP/DataOperate/vision_operate_2d.cpp \
    $$PWD/CPP/DataSource/vision_source_2d.cpp \
    $$PWD/CPP/QmlShow/vision_qmlcad_2d.cpp \
    $$PWD/CPP/vision_cad_2d.cpp
