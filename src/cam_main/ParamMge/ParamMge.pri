# 打印一条当前工程路径的消息
message(ParamMge Path: $$PWD)

# 添加模块专属路径
DEFINES += App_PATH=$${PWD}

## 添加资源文件
#RESOURCES += \
#    $$PWD/QML/ParamMge.qrc

# 添加头文件导入路径
INCLUDEPATH += $$PWD/CPP/
# 使用 nestwin/include 目录
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Base
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Middleware

# 添加头文件
HEADERS += \
    $$PWD/CPP/Interface/ParamMge.h \
#    $$PWD/CPP/Tools/acppmain.h

# 添加源文件
SOURCES += \
    $$PWD/CPP/Interface/ParamMge.cpp \
#    $$PWD/CPP/Tools/acppmain.cpp
