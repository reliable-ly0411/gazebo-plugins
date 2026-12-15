# 更新日志

## 1.1.0（待发布）

增强汉化升级为 **Qt `QTranslator` + 运行时 QML 界面翻译层** 双层方案，大幅扩展中文覆盖范围并补齐工程校验与文档，公开接口与安装／回退方式保持兼容。

- **标准 Qt 词库扩展**：[plugins/zh-cn/gazebo_zh_CN.ts](plugins/zh-cn/gazebo_zh_CN.ts) 由 29 项（4 个上下文）扩展至 **134 项（26 个上下文）**，覆盖锁定 Gazebo Jetty（`gz-gui 10.2.0`、`gz-sim 10.7.0`）与 `Tail Orbit` 中全部可静态翻译的 `qsTr()` 字符串。
- **运行时 QML 界面翻译层**：新增 [plugins/zh-cn/ui_strings_zh_CN.json](plugins/zh-cn/ui_strings_zh_CN.json)（**674 项** + 11 类动态模板规则）并在 [plugins/zh-cn/GazeboZhCn.cc](plugins/zh-cn/GazeboZhCn.cc) 中实现安全对象树翻译（支持 `QQuickToolTipAttached` / `QQuickToolTip` 工具提示、带前后缩进空格的标签保留缩进翻译、以及 `GAZEBO_ZH_AUDIT=1` 未译词审计模式），覆盖上游未包裹 `qsTr()` 的左上角主菜单、右上角全部 54 个插件列表项、卡片标题与设置、实体树、组件检查器（含全部 161 个组件名与编辑模式）、几何体／光源／变换／截图工具栏、测距工具、对齐／视角／录制／遥控／网格等核心界面；同时跳过可编辑输入框与实体树实例名。
- **Qt 标准对话框本地化**：`GazeboZhCn` 可选加载 Qt 6 内置 `qtbase_zh_CN` 与 `qtdeclarative_zh_CN` 词库，覆盖文件／颜色／消息对话框与文本框右键菜单。
- **术语审计与工程校验**：新增术语表 [plugins/zh-cn/GLOSSARY.md](plugins/zh-cn/GLOSSARY.md)、零依赖校验脚本 [tools/check_ts.py](tools/check_ts.py)（同时校验 `.ts` 与运行时 `.json` 词库）与 GitHub Actions 工作流 [.github/workflows/check-translations.yml](.github/workflows/check-translations.yml)。

## 1.0.0

首个正式发行版，定义安装与回退命令、目标前缀选项和中文启动器。包内包含预编译的 Tail Orbit 和增强汉化（29 项简体中文翻译）。
