# Gazebo 增强汉化

采用 **Qt `QTranslator` + 运行时 QML 界面翻译层** 双层方案，为 Gazebo Jetty（`gz-gui 10.2.0`、`gz-sim 10.7.0`）与 `Tail Orbit` 提供完整简体中文界面：

- **标准 Qt 词库（[gazebo_zh_CN.ts](gazebo_zh_CN.ts)）**：**134 项**译文（覆盖 **26 个** Qt 上下文），覆盖上游全部可静态翻译的 `qsTr()` 字符串。
- **Qt 6 内置词库（可选加载）**：自动加载环境自带的 `qtbase_zh_CN` 与 `qtdeclarative_zh_CN`，汉化文件／颜色／确认对话框与文本框右键菜单。
- **运行时 QML 界面词库（[ui_strings_zh_CN.json](ui_strings_zh_CN.json)）**：**674 项**（`521 exact` + `153 controls_only`）+ 11 类动态模板规则，在不修改 `libgz-gui.so` 等官方库的前提下，将上游未包裹 `qsTr()` 的硬编码英文界面（含 54 个插件列表项、全部 161 个组件检查器组件名、工具提示与带缩进空格的检查器标签）一并汉化，同时跳过可编辑输入框内容与实体树中的用户模型／连杆名称。

## 翻译覆盖范围

| 类别 | 机制 | 主要覆盖内容 |
| --- | --- | --- |
| 主菜单与窗口对话框 | 运行时词库 + Qt 内置词库 | 左上角菜单（保存世界、另存为、加载／保存客户端配置、样式设置、关于、退出）、退出／重置确认框、文件／颜色对话框 |
| 右上角插件列表与面板卡片 | 运行时词库 | 全部 50+ 内置插件名称、卡片标题栏、卡片设置菜单（显示标题栏／关闭／停靠／折叠／背景颜色／位置／尺寸／清除锚点） |
| 实体右键菜单 | `gazebo_zh_CN.ts`（Tail Orbit） | 移至、跟随选项、机尾环绕、显示选项、质心／碰撞体／惯性／关节／坐标系、透明／线框显示 |
| 实体树与组件检查器 | 运行时词库 + `.ts` | 实体树标题与添加实体菜单、组件检查器（锁定／解锁实体、暂停／恢复更新、添加系统／连杆／光源／关节／传感器、惯性／材质／光照／物理／球面坐标／噪声参数） |
| 顶部工具栏与操控面板 | 运行时词库 + `.ts` | 几何体／光源／变换控制（选择／平移／旋转／缩放／吸附）、截图、复制／粘贴、视频录制、对齐工具、视角切换、施加力／力矩、鼠标拖拽、遥控、测距工具（含动态距离显示） |
| 仿真控制、统计与话题可视化 | 运行时词库 + `.ts` | 播放／暂停／重置、实时因子／仿真时间／实际时间／迭代次数、网格配置、话题监听／发布器／绘图、图像／点云／激光雷达／视锥体／接触点、环境加载、全局光照（VCT／CI-VCT） |

## 设计边界

- 保留用户自定义数据原文：不翻译实体树中的模型／连杆／传感器实例名，不翻译可编辑输入框内的用户输入，不修改 `PluginMenu` 的底层 `modelData`（确保点击加载插件与关键词搜索行为不受影响）。
- 不破坏动态 `ToolTip.text` 绑定：在共享 `QQuickToolTip` 弹出层显示与更新时进行翻译，保留原按钮的状态切换绑定。
- 第三方外部插件或未收录的新增硬编码英文字符串仍显示原文，可按需补充至 [ui_strings_zh_CN.json](ui_strings_zh_CN.json)。

## 启动中文界面

从 [Releases](https://github.com/reliable-ly0411/gazebo-plugins/releases) 安装对应 Jetty 包后，运行安装程序打印的 `gz-jetty-zh` 路径：

- `gz-jetty-zh -g` 连接已有的 Gazebo 服务端，沿用相同的 `GZ_PARTITION`、`GZ_IP` 和模型资源环境。
- `gz-jetty-zh shapes.sdf` 启动一个含 GUI 的示例仿真。
- `GAZEBO_PLUGINS_GUI_CONFIG=/path/to/gui.config gz-jetty-zh -g` 在自定义布局上加载翻译。

默认路径是 `~/.local/opt/gazebo-jetty/.pixi/envs/default/bin/gz-jetty-zh`。如果其目录在 `PATH` 里，可以直接输入命令。启动器优先使用用户的 Jetty GUI 布局，缺少时使用包内的官方 Jetty 布局。启动器生成独立的临时配置。正常启动 Gazebo 可使用英文。关闭 GUI 后运行包内的 `./rollback.sh` 即可卸载。

## 维护译文与校验

- 术语规范见 [GLOSSARY.md](GLOSSARY.md)。
- 本地校验 `.ts` 词库、运行时 JSON 词库、本地 QML 一致性及 `.qm` 编译：

```bash
python3 tools/check_ts.py plugins/zh-cn/gazebo_zh_CN.ts \
  --verify-local-dir plugins/tail-orbit \
  --ui-json plugins/zh-cn/ui_strings_zh_CN.json \
  --lrelease .pixi/envs/default/bin/lrelease6
```

- 改变公开菜单文字或支持范围时，在 [CHANGELOG.md](../../CHANGELOG.md) 与发布说明中记录变化。
