# LabelDriver 5.0

一套「宿主程序 + 框架库 + 插件驱动」的设备驱动开发框架。以 DLL 插件形式扩展**后端设备驱动**与 **Qt 界面驱动**，统一管理设备树、消息/请求分发、配置文件解析与驱动加载，让设备接入专注于业务逻辑。

本仓库已内置构建所需的依赖库（`publish/`），克隆后**无需额外配置 `H:\publish`**，即可一键构建 Debug 版本。

## 目录结构

```
labelDriver5.0/                      # 仓库根（镜像开发机目录布局，保证源码中的相对路径依赖可用）
├── labelDriver5.0/
│   ├── labelDriver/                 # 框架源码与全部示例（CMake 工程）
│   │   ├── CMakeLists.txt           # 顶层工程，组织 examples
│   │   ├── cmake/                   # labelDriver.cmake / labelUi.cmake 通用配置
│   │   ├── include/                 # 对外头文件（与发布包同步）
│   │   └── examples/                # 宿主程序、后端驱动、界面驱动示例
│   └── docs/                        # 使用文档（设备驱动使用文档）
├── JHSolidCore/
│   └── JHSolidCoreAPI/              # 3D 示例依赖的公共头文件（JH::Model 等类型）
├── publish/                         # 内置依赖；构建脚本自动把 LD_PUBLISH 指向这里
│   ├── labelDriver5.0/              # 框架头文件 / 导入库 / 运行时 DLL / cmake 模块
│   ├── ossLib/                      # 基础静态库（JSON、文件、线程、日志等）
│   ├── algorithmBase/               # 3D 算法基础库（三角面片 / 线段 / STL / PLY 读写）
│   ├── libjpeg/                     # libjpeg-turbo 头文件与静态库（jpg 解码驱动）
│   ├── libPng/                      # lodePng 头文件与静态库（png 解码驱动）
│   └── vld/                         # Visual Leak Detector 头文件与库（宿主调试用）
├── build-debug.ps1                  # 一键构建 Debug 脚本（PowerShell）
├── build-debug.bat                  # 双击运行的包装脚本
├── .gitignore
└── README.md
```

## 环境要求

| 项目 | 要求 |
| --- | --- |
| 操作系统 | Windows 10 / 11 x64 |
| 编译器 | Visual Studio 2022（MSVC x64），勾选「使用 C++ 的桌面开发」 |
| CMake | ≥ 3.10（VS 2022 已自带） |
| Qt | Qt 6.x，`msvc2022_64`（仅界面类示例需要），并设置环境变量 `QT_PATH` |

> `QT_PATH` 示例：`C:\Qt\6.9.3\msvc2022_64`
> Qt 不随仓库分发，请自行安装。未设置 `QT_PATH` 时一键构建脚本会给出提示并中止。

## 一键构建（Debug）

**方式一：双击**
```
build-debug.bat
```

**方式二：命令行**
```powershell
.\build-debug.ps1
```

脚本会自动：
1. 把 `LD_PUBLISH` 指向仓库内置的 `publish/`；
2. 检测 / 校验 `QT_PATH`（未设置时尝试自动发现 `C:\Qt` 下的 `msvc*_64`）；
3. `cmake -S labelDriver5.0\labelDriver -B build -G "Visual Studio 17 2022" -A x64`；
4. `cmake --build build --config Debug`；
5. 对 `labelDeviceView` 执行 `windeployqt` 部署 Qt 运行库。

构建产物位于：
```
labelDriver5.0/labelDriver/bin/windows/x64/debug/
├── consoleTest.exe        # 控制台宿主
├── backgroundTest.exe     # 后台宿主
├── labelDeviceView.exe    # Qt 界面宿主
├── labelDriverd.dll       # 设备框架（Debug）
├── labelUid.dll           # 界面框架（Debug）
├── drvs/                  # 后端设备驱动（*.drvd.dll）
└── uis/                   # 界面驱动（*.uid.dll）
```

## 运行示例

工作目录必须切到 exe 所在目录（驱动在 `drvs/`、`uis/` 子目录）：

```powershell
cd labelDriver5.0\labelDriver\bin\windows\x64\debug
.\consoleTest.exe ..\..\..\..\examples\testMain\consoleTest\config\labelDriver.cfg
```

## 示例索引

| 示例 | 类型 | 说明 |
| --- | --- | --- |
| `testMain/consoleTest` | 控制台宿主 | 最小宿主流程 |
| `testMain/backgroundTest` | 后台宿主 | 常驻运行 |
| `testMain/labelDeviceView` | Qt 界面宿主 | 主界面与 windeployqt |
| `log/logFile` · `logUdp` | 后端驱动 | 日志落盘 / UDP 转发 |
| `log/logView` · `runningInfoView` | 界面驱动 | 日志实时查看 / 耗时展示 |
| `decoder/bmp` · `jpg` · `png` | 后端驱动 | 图片解码服务 |
| `html/*` | 界面驱动集合 | 配置化 UI 控件 |
| `about/aboutLabelDriver` | 界面驱动 | 驱动版本信息查看 |
| `3DView/3DShow` | 界面驱动 | 3D 模型展示与交互 |

## 开发驱动

- 后端驱动派生自 `LabelDeviceBase`，工程目标名 `xxx.drv`，产物放入 `drvs/`；
- 界面驱动派生自 `LabelUiBase`，工程目标名 `xxx.ui`，产物放入 `uis/`；
- 配置文件 `labelDriver.cfg`（XML 风格）声明驱动节点，节点属性作为 `DeviceInit` 初始化参数。

详细说明见仓库内 `labelDriver5.0/docs/设备驱动使用文档.md`，以及项目主页（部署网站上的「文档」入口）。

## 许可

本项目代码按现有工程约定提供；第三方依赖（Qt 等）遵循其各自许可。
