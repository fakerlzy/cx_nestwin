# 引入自身组件
include(ParamMge.pri)

# 引入各个需要用到的组件
include(../../Standard/Standard.pri)

# 配置软件图标（默认64x64的匠怀logo）
# RC_ICONS = $$PWD/QML/Image/icon.ico

# 加载参数文件路径的定义
DEFINES += PARA_PATH=$${PWD}

# 打印当前工程名
message(Current SoftWare: $$TARGET)
DEFINES += SOFTWARE=$${TARGET}

# 加载程序入口
SOURCES += $$PWD/CPP/main.cpp

# 定义程序生成路径
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target



