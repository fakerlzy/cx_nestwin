# 引入主框架
include(./AppMainFram.pri)
## 引入main文件
SOURCES += ./Function/main.cpp
# 添加头文件
HEADERS += \
    $$PWD/Function/ProFile/acppmain.h
# 添加源文件
SOURCES += \
    $$PWD/Function/ProFile/acppmain.cpp
# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
