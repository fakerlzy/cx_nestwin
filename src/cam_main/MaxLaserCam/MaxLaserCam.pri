# 打印一条当前工程路径的消息
message(MaxLaserCam Path: $$PWD)

# 添加模块专属路径
DEFINES += App_PATH=$${PWD}

## flags
#QMAKE_CXXFLAGS += -fpermissive -Zc:preprocessor
#QMAKE_CFLAGS += -Zc:preprocessor
#QMAKE_LFLAGS += -Zc:preprocessor

## 添加资源文件
#RESOURCES += \
#    $$PWD/QML/MaxLaserCam.qrc

# 添加头文件导入路径
INCLUDEPATH += $$PWD/CPP/
INCLUDEPATH += $$PWD/../AppMainFram/Include
INCLUDEPATH += $$PWD/../AppMainFram/Include/BaseStruct
INCLUDEPATH += $$PWD/CPP/Interface
INCLUDEPATH += $$PWD/CPP/Tools
parent_dir = $$PWD/..
INCLUDEPATH += $$parent_dir/ParamMge/CPP/Interface
INCLUDEPATH += $$parent_dir/ProcessCad2D/CPP
INCLUDEPATH += $$parent_dir/FileMgeCad2D/CPP
INCLUDEPATH += $$parent_dir/NestCad2D/CPP
INCLUDEPATH += $$parent_dir/VisionCad2D/CPP

HEADERS += $$PWD/CPP/Interface/MaxLaserCam.h


SOURCES += $$PWD/CPP/Interface/MaxLaserCam.cpp

# 链接 BaseStruct 库
win32{
    CONFIG(debug,debug|release){
        LIBS += -L$$PWD/../../../bin/debug -lBaseStruct
    }
    else{
        LIBS += -L$$PWD/../../../bin/release -lBaseStruct
    }
}
