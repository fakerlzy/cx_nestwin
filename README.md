# NestWin - 激光切割排版CAM系统

## 项目简介

NestWin 是一个专业的激光切割CAM（计算机辅助制造）系统，提供完整的2D CAD设计、智能排版优化、工艺规划和切割路径生成功能。基于Qt框架开发，支持多种CAD文件格式，具备高效的自动排版算法和灵活的工艺参数配置。

## 项目结构

```
NestWin/
├── README.md                   # 项目说明文档
├── NestWin.pro                 # 顶层qmake项目文件
├── CMakeLists.txt              # CMake配置（可选）
├── .gitignore                  # Git忽略文件配置
│
├── src/                        # 源代码目录
│   ├── basestruct/             # 基础数据结构模块
│   │   ├── BaseStruct.pro      # 模块项目文件
│   │   ├── Include/            # 公共头文件
│   │   └── Source/             # 源代码实现
│   │
│   ├── baseapplication/        # 基础应用框架模块
│   │   ├── BaseApplication.pro
│   │   ├── Include/
│   │   └── Source/
│   │
│   ├── dataalgorithm/          # 数据算法模块
│   │   ├── DataAlgorithm.pro
│   │   ├── Include/
│   │   └── Source/
│   │
│   ├── cad2dbase/              # 2D CAD基础功能模块
│   │   ├── Cad2dBase.pro
│   │   ├── Include/
│   │   └── Source/
│   │
│   ├── cadmotion/              # 运动控制模块
│   │   ├── CadMotion.pro
│   │   ├── Include/
│   │   └── Source/
│   │
│   ├── cadnest/                # 智能排版优化模块
│   │   ├── CadNest.pro
│   │   ├── Include/
│   │   └── Source/
│   │
│   ├── readfile/               # 文件读写模块
│   │   ├── ReadFile.pro
│   │   ├── include/
│   │   └── source/
│   │
│   └── cam_main/               # 主应用程序
│       ├── MaxLaserCam.pro     # 主程序项目文件
│       ├── AppMainFram/        # 应用主框架
│       ├── Cad2D/              # 2D CAD界面
│       ├── ProcessCad2D/       # 工艺处理
│       ├── FileMgeCad2D/       # 文件管理
│       ├── NestCad2D/          # 排版界面
│       ├── VisionCad2D/        # 视觉模块
│       └── ParamMge/           # 参数管理
│
├── include/                    # 统一头文件目录（转发头文件）
│   ├── BaseStruct/             # 指向 src/basestruct/Include/
│   ├── BaseApplication/        # 指向 src/baseapplication/Include/
│   ├── DataAlgorithm/          # 指向 src/dataalgorithm/Include/
│   ├── CadMotion/              # 指向 src/cadmotion/Include/
│   ├── CadNest/                # 指向 src/cadnest/Include/
│   └── ReadFile/               # 指向 src/readfile/include/
│
├── bin/                        # 可执行文件和DLL输出目录
│   ├── debug/                  # Debug版本
│   │   ├── MaxLaserCam.exe     # 主程序
│   │   ├── BaseStruct.dll      # 各模块DLL
│   │   ├── DataAlgorithm.dll
│   │   ├── Cad2dBase.dll
│   │   ├── CadMotion.dll
│   │   ├── CadNest.dll
│   │   └── ReadFile.dll
│   │
│   └── release/                # Release版本
│       ├── MaxLaserCam.exe
│       └── *.dll
│
└── third_party/                # 第三方库
    ├── eigen-3.4.0/            # 矩阵运算库
    ├── Clipper2/               # 几何裁剪库
    ├── range-v3/               # 范围库
    ├── cppcoro/                # 协程库
    └── GSL/                    # 指南支持库
```

## 模块说明

### 核心模块（按编译顺序）

#### 1. BaseStruct（基础数据结构）
- **功能**: 定义所有基础数据结构和几何元素
- **包含**: 点、线、圆、椭圆、贝塞尔曲线、样条曲线等
- **依赖**: Qt、第三方数学库（Eigen、GMP、MPFR）
- **输出**: BaseStruct.dll

#### 2. BaseApplication（基础应用框架）
- **功能**: 提供应用程序基础框架
- **包含**: 窗口管理、事件处理、通信机制
- **依赖**: BaseStruct
- **输出**: BaseApplication.dll

#### 3. DataAlgorithm（数据算法）
- **功能**: 几何计算和数据处理算法
- **包含**: 布尔运算、偏移、相交检测、曲线拟合、排序算法
- **依赖**: BaseStruct、BaseApplication
- **输出**: DataAlgorithm.dll

#### 4. Cad2dBase（2D CAD基础）
- **功能**: 2D CAD核心绘图和编辑功能
- **包含**: 图形绘制、编辑操作、图层管理、显示控制
- **依赖**: BaseStruct、BaseApplication、DataAlgorithm
- **输出**: Cad2dBase.dll

#### 5. CadMotion（运动控制）
- **功能**: 切割路径规划和运动控制
- **包含**: 路径优化、速度规划、加减速控制
- **依赖**: BaseStruct、BaseApplication
- **输出**: CadMotion.dll

#### 6. CadNest（智能排版）
- **功能**: 自动排版和材料优化
- **包含**: 矩形排版、不规则排版、材料利用率优化
- **依赖**: BaseStruct、BaseApplication
- **输出**: CadNest.dll

#### 7. ReadFile（文件读写）
- **功能**: 支持多种CAD文件格式的读写
- **包含**: DXF、DWG、NC代码解析
- **依赖**: BaseStruct、BaseApplication
- **输出**: ReadFile.dll

#### 8. MaxLaserCam（主程序）
- **功能**: 集成所有模块的主应用程序
- **包含**: 用户界面、工艺管理、参数配置、排版控制
- **依赖**: 所有上述模块
- **输出**: MaxLaserCam.exe

## 构建说明

### 环境要求

- **操作系统**: Windows 10 或更高版本
- **编译器**: MSVC 2017/2019 或更高版本
- **Qt**: Qt 5.12.9 或更高版本（MSVC 64位）
- **构建工具**: qmake + jom 或 Qt Creator

### 使用 Qt Creator 构建

#### 方法一：打开顶层项目文件（推荐）

1. **打开项目**
   ```
   文件 -> 打开文件或项目 -> 选择 NestWin.pro
   ```

2. **配置构建套件**
   - 选择 MSVC 2017 64bit 或更高版本
   - 配置 Debug 和 Release 构建

3. **构建项目**
   - 点击左下角"构建"按钮（或按 Ctrl+B）
   - 系统会按照依赖顺序自动编译所有模块：
     1. BaseStruct
     2. BaseApplication
     3. DataAlgorithm
     4. Cad2dBase
     5. CadMotion
     6. CadNest
     7. ReadFile
     8. MaxLaserCam

4. **运行程序**
   - 点击"运行"按钮（或按 Ctrl+R）
   - 可执行文件位于 `bin/debug/MaxLaserCam.exe` 或 `bin/release/MaxLaserCam.exe`

#### 方法二：单独编译各模块

如果需要单独编译某个模块：

1. **打开模块项目文件**
   ```
   例如：src/basestruct/BaseStruct.pro
   ```

2. **构建该模块**
   - 点击"构建"按钮

**注意**: 单独编译时需要确保依赖的模块已经编译完成。

### 使用命令行构建

#### 1. 配置 MSVC 环境

```batch
REM 使用 VS2017
"C:\Program Files (x86)\Microsoft Visual Studio\2017\Community\VC\Auxiliary\Build\vcvars64.bat"

REM 或使用 VS2019
"C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat"
```

#### 2. 创建构建目录

```batch
cd c:\Users\MX18040\Desktop
mkdir build-NestWin-Release
cd build-NestWin-Release
```

#### 3. 运行 qmake

```batch
qmake ..\code\NestWin.pro -spec win32-msvc "CONFIG+=release"
```

#### 4. 编译项目

```batch
jom
```

或使用 nmake：

```batch
nmake
```

#### 5. Debug 版本构建

```batch
qmake ..\code\NestWin.pro -spec win32-msvc "CONFIG+=debug"
jom
```

### 清理构建

#### Qt Creator 中清理

```
构建 -> 清理项目"NestWin"
```

#### 命令行清理

```batch
jom clean
```

或删除整个 build 目录：

```batch
cd c:\Users\MX18040\Desktop
rmdir /s /q build-NestWin-Release
```

## 运行说明

### 输出位置

构建完成后，所有文件位于 `bin` 目录：

```
bin/
├── debug/
│   ├── MaxLaserCam.exe          # 主程序
│   ├── BaseStruct.dll           # 依赖DLL
│   ├── BaseApplication.dll
│   ├── DataAlgorithm.dll
│   ├── Cad2dBase.dll
│   ├── CadMotion.dll
│   ├── CadNest.dll
│   ├── ReadFile.dll
│   └── *.pdb                    # 调试符号文件
│
└── release/
    ├── MaxLaserCam.exe
    └── *.dll
```

### 启动程序

直接运行对应版本的可执行文件：

- Debug版本: `bin\debug\MaxLaserCam.exe`
- Release版本: `bin\release\MaxLaserCam.exe`

**注意**: 确保所有依赖的 DLL 文件都在同一目录下。

## 开发指南

### 添加新模块

1. **创建模块目录**
   ```
   src/newmodule/
   ```

2. **创建项目文件**
   ```
   src/newmodule/NewModule.pro
   ```

3. **更新顶层项目文件**
   
   编辑 `NestWin.pro`，添加：
   ```qmake
   SUBDIRS += newmodule
   
   newmodule.file = src/newmodule/NewModule.pro
   newmodule.depends = basestruct baseapplication
   ```

4. **创建头文件转发**
   
   在 `include/NewModule/` 目录下创建转发头文件

### 模块间依赖规则

- **BaseStruct**: 无依赖，提供基础数据结构
- **BaseApplication**: 依赖 BaseStruct
- **其他模块**: 至少依赖 BaseStruct 和 BaseApplication
- **MaxLaserCam**: 依赖所有模块

### 头文件包含规范

使用统一的 include 路径：

```cpp
// 正确方式
#include <BaseStruct/DataBasic/CDraw.h>
#include <DataAlgorithm/Include/SortAlgo.h>

// 避免使用相对路径
// #include "../../basestruct/Include/DataBasic/CDraw.h"  // 不推荐
```

### 代码规范

- **C++标准**: C++17
- **编码格式**: UTF-8
- **命名约定**: 
  - 类名: 大驼峰（PascalCase）
  - 函数名: 小驼峰（camelCase）
  - 成员变量: `m_` 前缀 + 小驼峰
- **缩进**: 4个空格
- **注释**: 
  - 公共API必须有注释
  - 复杂算法需要详细说明

### Qt 元对象系统注意事项

对于包含 `Q_OBJECT` 宏的类：

1. **头文件必须在项目文件中声明**
   ```qmake
   HEADERS += \
       Include/MyClass.h
   ```

2. **使用实际头文件路径，不使用转发头文件**
   ```qmake
   # 正确
   HEADERS += src/basestruct/Include/DataBasic/LayerInfo.h
   
   # 错误 - 不要使用转发头文件
   # HEADERS += include/BaseStruct/DataBasic/LayerInfo.h
   ```

3. **每个带 Q_OBJECT 的类必须有对应的 .cpp 文件**

## 依赖管理

### Qt 框架

项目使用 Qt 5.12.9 MSVC 2017 64bit 版本，主要模块：

- QtCore: 核心功能
- QtGui: 图形界面基础
- QtWidgets: 控件库
- QtQml: QML 引擎
- QtQuick: Quick 界面
- QtSql: 数据库支持
- QtNetwork: 网络功能

### 第三方库

位于 `third_party/` 目录：

- **Eigen 3.4.0**: 矩阵运算和线性代数
- **Clipper2**: 2D 几何裁剪和布尔运算
- **range-v3**: 现代 C++ 范围库
- **cppcoro**: 协程支持
- **GSL**: Microsoft 指南支持库
- **GMP/MPFR**: 高精度数学运算

### 内部模块依赖关系

```
MaxLaserCam (主程序)
    ├── BaseStruct (基础)
    ├── BaseApplication (框架)
    ├── DataAlgorithm
    │   ├── BaseStruct
    │   └── BaseApplication
    ├── Cad2dBase
    │   ├── BaseStruct
    │   ├── BaseApplication
    │   └── DataAlgorithm
    ├── CadMotion
    │   ├── BaseStruct
    │   └── BaseApplication
    ├── CadNest
    │   ├── BaseStruct
    │   └── BaseApplication
    └── ReadFile
        ├── BaseStruct
        └── BaseApplication
```

## 常见问题

### 1. 编译错误：找不到头文件

**问题**: `fatal error C1083: 无法打开包括文件`

**解决方案**:
- 检查 `include/` 目录下的转发头文件是否正确
- 确认模块的 INCLUDEPATH 配置正确
- 使用 `<模块名/路径/头文件.h>` 格式包含

### 2. 链接错误：无法解析的外部符号

**问题**: `LNK2001: 无法解析的外部符号`

**解决方案**:
- 确保依赖的模块已经编译
- 检查 .pro 文件中的 LIBS 配置
- 对于 Qt 的 Q_OBJECT 类，确保头文件在 HEADERS 中使用实际路径

### 3. 运行时错误：找不到 DLL

**问题**: `无法启动此程序，因为计算机中丢失 xxx.dll`

**解决方案**:
- 所有 DLL 必须与 exe 在同一目录
- 检查 bin/debug 或 bin/release 目录
- 重新编译对应的模块

### 4. qmake 错误：Cannot find file

**问题**: `Cannot find file: xxx.pro`

**解决方案**:
- 检查 NestWin.pro 中的 `.file` 路径是否正确
- 确认模块的 .pro 文件名与配置一致
- 例如：cam_main 使用 MaxLaserCam.pro，不是 cam_main.pro

## 许可证

[待添加许可证信息]

## 贡献指南

欢迎贡献代码！请遵循以下步骤：

1. Fork 本仓库
2. 创建特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 提交 Pull Request

## 更新日志

### v2.0.0 (2025-10-10)
- ✅ 完成项目结构重构
- ✅ 实现基于 qmake 的统一构建系统
- ✅ 优化模块依赖关系
- ✅ 规范化头文件包含路径
- ✅ 修复 Qt 元对象系统相关问题
- ✅ 统一 DLL 输出到 bin 目录
- ✅ 创建顶层 NestWin.pro 实现一键编译

### v1.0.0 (之前版本)
- 基础功能实现
- 各模块独立开发

---

**项目维护**: NestWin 开发团队  
**最后更新**: 2025年10月10日

