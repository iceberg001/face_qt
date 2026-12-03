# FaceAttendanceQt — 智慧人脸考勤系统（Qt 版）

本项目是人脸识别考勤系统的 **Qt Widgets 版**，业务逻辑与后端（SQLite、人脸识别 SDK、摄像头采集）。

技术栈：**Qt 5.15.2 (msvc2019_64) + Visual Studio 2022 + C++14 + CMake**。

---

## 效果图

五个页签对应的界面如下（截图位于 `image/` 目录）：

### 1. 人脸打卡

实时摄像头预览、自动/手动打卡、今日统计，以及"今日已打卡 / 未打卡人员"列表。

![人脸打卡](image/test1.png)

### 2. 人脸录入

摄像头采集或上传照片，选择员工后录入人脸特征样本（最多 10 个）。

![人脸录入](image/test2.png)

### 3. 统计报表

日期/部门筛选、出勤统计卡片、近 7 日趋势图与部门对比图、考勤明细表格，支持导出 Excel / CSV。

![统计报表](image/test3.png)

### 4. 人员管理

员工搜索、添加、编辑、删除，显示人脸录入状态。

![人员管理](image/test4.png)

### 5. 系统设置

匹配阈值、活体检测开关、摄像头旋转、识别模型切换、设备信息。

![系统设置](image/test5.png)

---

## 功能特性

- **人脸打卡**：800ms 自动比对 / 手动打卡，9:00 后判定迟到，3 秒内防重复打卡，识别成功动效。
- **人脸录入**：拍照取帧（BMP）或上传照片，调用 SDK 提取特征并保存到数据库，支持样本网格预览。
- **统计报表**：应出勤/实出勤/出勤率/异常人次统计，折线图与柱状图自绘，10 条/页分页明细，"查看"弹出考勤明细。
- **人员管理**：按姓名/工号/部门过滤，员工增删改，人脸状态标识。
- **系统设置**：阈值与活体检测配置、画面旋转、模型切换（buffalo_l / buffalo_s），配置持久化。
- **弹窗**：添加/编辑员工、日期筛选、部门筛选、考勤明细，均为无边框自绘标题栏。
- **界面**：无边框 800×600 窗口、自绘标题栏时钟、深色主题 + 青色高亮、九宫格皮肤图、扫描线动画、自绘图表。

---

## 架构说明

遵循「**一个 tab 页签 = 一个 node 组件**」的设计，与 Duilib 原版的 node 结构一一对应：

| 层 | 说明 | 主要文件 |
|---|---|---|
| 入口 | 程序启动 | `src/main.cpp` |
| 核心 | 公共工具、配置管理 | `src/core/` — `Common`、`AppManager` |
| 后端 | 数据库 / 人脸识别 / 摄像头 | `src/db/`、`src/face/`（从原工程直接复用） |
| UI 框架 | 主窗口 + 节点管理 | `src/ui/MainWindow.*`、`NodeBase.h`、`NodeManager.*` |
| 节点页面 | 5 个页签组件，继承 `NodeBase` | `src/ui/ClockPage`、`EnrollPage`、`ReportPage`、`EmployeePage`、`SettingPage` |
| 弹窗 | 4 个自绘对话框 | `src/ui/dialogs/` |
| 自绘控件 | 主题工厂、视频预览、图表、导航按钮、开关 | `Theme.*`、`VideoWidget.*`、`ChartWidget.*`、`NavButton.*`、`SwitchButton.*` |

`MainWindow` 通过 `NodeManager` 注册并切换各 node，切换时调用 `onActivate()` / `onDeactivate()` 管理摄像头与识别定时器生命周期。

---

## 目录结构

```
face_qt/
├── README.md
├── CMakeLists.txt               # CMake 构建（Ninja 方式）
├── build_*.bat / deploy.bat     # CMake 构建/部署辅助脚本
├── build_vs/                    # VS2022 解决方案（推荐）
│   ├── FaceAttendanceQt.sln
│   ├── FaceAttendanceQt.vcxproj
│   ├── FaceAttendanceQt.vcxproj.filters
│   ├── generated/               # moc 预生成代码
│   └── obj/                     # 中间产物
├── generate_vs_project.py       # 重新生成 VS 工程 + moc
├── image/                       # 效果图
├── skin/                        # 皮肤图片与原版 XML（参考）
├── src/                         # 全部源码
├── 3dparty/                     # sqlite3、face_sdk（含模型与 DLL）
├── app.rc / app.ico
└── bin/                         # 可执行程序与运行资源
    ├── FaceAttendanceQt.exe
    ├── skin/  models/  *.dll
    ├── attendance.db  config.ini
```

---

## 编译与运行

### 方式一：Visual Studio 2022（推荐，可直接调试）

1. 用 VS2022 打开 `build_vs\FaceAttendanceQt.sln`。
2. 选择 **Debug | x64**（或 Release | x64）。
3. 按 **F5** 编译并运行。

工程已配置好：输出目录为 `bin\`，调试工作目录为 `bin\`，生成后事件会自动把 `skin`、`app.ico`、SDK 的 DLL 与模型复制到 `bin\`，开箱即跑。

> **注意**：`build_vs\generated\` 中的 moc 代码是预先生成的。如果新增或修改了带 `Q_OBJECT` 的头文件，需要先运行一次 `python generate_vs_project.py` 刷新，再在 VS 里编译。

### 方式二：CMake + Ninja

```bat
build_env.bat    :: 首次配置（手动设置 MSVC 环境，规避 reg.exe 被拦截的问题）
build_run.bat    :: 增量编译
deploy.bat       :: 用 windeployqt 部署 Qt 运行时 DLL（首次执行即可）
```

默认 Qt 路径为 `E:\Qt\5.15.2\msvc2019_64`，可通过 `CMAKE_PREFIX_PATH` 覆盖。

### 直接运行

双击 `bin\FaceAttendanceQt.exe` 即可，所有依赖资源已部署到该目录。

---

## 环境与依赖

- **Qt**：5.15.2 msvc2019_64（Core / Gui / Widgets）
- **编译器**：MSVC v143（VS2022），C++14
- **CMake**：3.15+
- **第三方**：
  - SQLite 3（`3dparty/sqlite`）
  - face_sdk（`3dparty/face_sdk`）：`facedetect.lib` + ggml 运行库 + `buffalo_l/s`、`yunet-sface` 模型

> 换机器编译时，需要修改 `generate_vs_project.py` / `build_env.bat` 里的 Qt 路径、MSVC 版本与 Windows SDK 版本。

---

## 已知限制

- 系统设置页的「活体检测」开关目前只保存状态，未接入 face_sdk 的活体检测能力（原 Duilib 版本亦如此）。
- `skin/` 下保留了原版的 Duilib XML，仅供布局对照，Qt 版本不解析这些 XML。
- 人脸模型文件较大（约百 MB 级），建议随程序一起部署 `models/` 目录。
