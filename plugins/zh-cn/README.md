# Gazebo 增强汉化

简体中文词库包含 **134 项**译文（覆盖 **26 个** Qt 上下文），覆盖 Gazebo Jetty（`gz-gui 10.2.0`、`gz-sim 10.7.0`）以及同包 `Tail Orbit` 中所有可静态翻译的 `qsTr()` 字符串，同时自动加载 Qt 6 内置简体中文词库（`qtbase_zh_CN`、`qtdeclarative_zh_CN`），使标准文件／颜色／确认对话框与输入框右键菜单也显示中文。

## 翻译覆盖范围

| 类别 | Qt 上下文 | 条目数 | 主要覆盖内容 |
| --- | --- | ---: | --- |
| 实体右键菜单 | `EntityContextMenu`（由 Tail Orbit 提供） | 18 | 移至、跟随选项、机尾环绕、显示选项、质心／碰撞体／惯性／关节／坐标系等 |
| 仿真控制与统计 | `WorldControl`、`WorldStats`、`ShutdownButton` | 8 | 运行／暂停／重置仿真、实时因子、仿真时间、实际经过时间、仿真迭代次数、退出 |
| 视角与交互操控 | `AlignTool`、`ApplyForceTorque`、`CameraFps`、`MouseDrag`、`Teleop`、`ViewAngle` | 31 | 对齐反向、施加力／力矩、相机帧率、鼠标拖拽刚度、遥控面板、视角参考图 |
| 话题与数据可视化 | `Chart`、`ImageDisplay`、`NavSatMap`、`PointCloud`、`Publisher`、`TopicEcho` | 21 | 绘图拖放提示、深度图翻转、卫星地图、点云着色、话题发布与监听 |
| 传感器与场景网格 | `GridConfig`、`VisualizeContacts`、`VisualizeFrustum`、`VisualizeLidar` | 11 | 场景网格、接触点、逻辑相机视锥体、激光雷达与未命中射线 |
| 环境数据与全局光照 | `CiVctCascadePrivate`、`EnvironmentLoader`、`EnvironmentVisualization`、`GlobalIlluminationCiVct`、`GlobalIlluminationVct`、`Light` | 45 | 环境数据文件与维度加载、点云采样、光源漫反射／镜面反射颜色、VCT／CI-VCT 级联全局光照 |
| Qt 标准对话框 | `qtbase_zh_CN`、`qtdeclarative_zh_CN`（可选加载） | — | 打开／保存文件对话框、颜色选择器、消息确认框与文本框右键菜单 |

## 已知限制（上游不可翻译项）

本插件基于 Qt `QTranslator` 机制实现，仅对源码中使用静态 `qsTr()` 包装的文本生效。经核查 Gazebo Jetty 锁定版本源码（`gz-gui10_10.2.0` 与 `gz-sim10_10.7.0`）：

- 上游共有 116 个界面 QML 文件，其中仅 29 个包含 `qsTr()` 调用，C++ 源码中无 `tr()` 调用。
- 以下界面在上游均为硬编码英文字符串（未使用 `qsTr()`），因此仍显示 Jetty 原文：
  - 主窗口侧边抽屉菜单（`SideDrawer.qml`）、插件列表菜单（`PluginMenu.qml`）以及卡片设置菜单（`GzCard.qml`、`GzCardSettings.qml`）。
  - 实体树（`EntityTree.qml`）、组件检查器主面板（`ComponentInspector.qml`）、变换控制（`TransformControl.qml`）、几何体工具栏（`Shapes.qml`）、灯光工具栏（`Lights.qml`）、话题查看器（`TopicViewer.qml`）、截图工具（`Screenshot.qml`）与快速启动对话框（`QuickStart.qml`）。
- 测距工具（`TapeMeasure.qml`）中的 `qsTr(" Distance (m): " + distance.toFixed(3))` 在运行时动态拼接数值，静态 `.qm` 词库无法匹配。
- `Main.qml` 中的 `"Gazebo GUI"`（会被 `gz-sim` 覆盖为 `"Gazebo Sim"`）、`FuelThumbnail.qml` 中的默认占位符 `"Label"` 及 `PlaybackScrubber.qml` 中的纯分隔符 `"/   "` 未纳入译文。

## 启动中文界面

从 [Releases](https://github.com/reliable-ly0411/gazebo-plugins/releases) 安装对应 Jetty 包后，运行安装程序打印的 `gz-jetty-zh` 路径：

- `gz-jetty-zh -g` 连接已有的 Gazebo 服务端，沿用相同的 `GZ_PARTITION`、`GZ_IP` 和模型资源环境。
- `gz-jetty-zh shapes.sdf` 启动一个含 GUI 的示例仿真。
- `GAZEBO_PLUGINS_GUI_CONFIG=/path/to/gui.config gz-jetty-zh -g` 在自定义布局上加载翻译。

默认路径是 `~/.local/opt/gazebo-jetty/.pixi/envs/default/bin/gz-jetty-zh`。如果其目录在 `PATH` 里，可以直接输入命令。启动器优先使用用户的 Jetty GUI 布局，缺少时使用包内的官方 Jetty 布局。启动器生成独立的临时配置。正常启动 Gazebo 可使用英文。关闭 GUI 后运行包内的 `./rollback.sh` 即可卸载。

## 维护译文与校验

- 术语规范见 [GLOSSARY.md](GLOSSARY.md)。修改 [gazebo_zh_CN.ts](gazebo_zh_CN.ts) 时需匹配上游 Qt 上下文与源字符串。
- 本地校验译文完整性、占位符、本地 QML 一致性及 `.qm` 编译：

```bash
python3 tools/check_ts.py plugins/zh-cn/gazebo_zh_CN.ts \
  --verify-local-dir plugins/tail-orbit \
  --lrelease .pixi/envs/default/bin/lrelease6
```

- 如需对照上游 `gz-gui` / `gz-sim` 源码或 `lupdate6` 生成的参考 `.ts` 做全量源文核对，可追加 `--source-dir <path>` 或 `--upstream-ts <ref.ts>`。
- 手动界面回归核对清单：
  1. 运行 `gz-jetty-zh shapes.sdf`，确认左下角播放／暂停／重置提示与右下角仿真统计（实时因子、仿真时间、实际经过时间、仿真迭代次数）显示中文。
  2. 右键场景实体（如 `box`），确认实体菜单（移至、跟随选项、机尾环绕、显示选项等）显示中文。
  3. 通过右上角插件菜单打开 Topic Echo、Grid Config、Apply Force and Torque、View Angle 或 Image Display，确认按钮与提示显示中文。
  4. 点击左上角菜单打开「Load configuration / Save configuration」文件对话框，确认标准按钮显示中文。
- 改变公开菜单文字或支持范围时，在 [CHANGELOG.md](../../CHANGELOG.md) 与发布说明中记录变化。
