TEMPLATE = subdirs

# 配置编译顺序，按照依赖关系依次编译
CONFIG += ordered

# 定义所有子项目
SUBDIRS += \
    basestruct \
    baseapplication \
    dataalgorithm \
    cad2dbase \
    cadmotion \
    cadnest \
    readfile \
    cam_main

# 定义项目路径和依赖关系
basestruct.file = src/basestruct/BaseStruct.pro

baseapplication.file = src/baseapplication/BaseApplication.pro
baseapplication.depends = basestruct

dataalgorithm.file = src/dataalgorithm/DataAlgorithm.pro
dataalgorithm.depends = basestruct baseapplication

cad2dbase.file = src/cad2dbase/Cad2dBase.pro
cad2dbase.depends = basestruct baseapplication dataalgorithm

cadmotion.file = src/cadmotion/CadMotion.pro
cadmotion.depends = basestruct baseapplication

cadnest.file = src/cadnest/CadNest.pro
cadnest.depends = basestruct baseapplication

readfile.file = src/readfile/ReadFile.pro
readfile.depends = basestruct baseapplication

cam_main.file = src/cam_main/MaxLaserCam.pro
cam_main.depends = basestruct baseapplication dataalgorithm cad2dbase cadmotion cadnest readfile

# 打印编译顺序信息
message("=== NestWin 项目编译配置 ===")
message("编译顺序:")
message("  1. BaseStruct      - 基础数据结构模块")
message("  2. BaseApplication - 基础应用模块 (所有模块依赖)")
message("  3. DataAlgorithm   - 数据算法模块")
message("  4. Cad2dBase       - 2D CAD 基础模块")
message("  5. CadMotion       - 运动控制模块")
message("  6. CadNest         - 排样模块")
message("  7. ReadFile        - 文件读取模块")
message("  8. MaxLaserCam     - 主程序")
message("==============================")
