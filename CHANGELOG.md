# 更新日志

## 1.1.0（待发布）

增强汉化词库全面扩展并补齐工程校验与文档，公开接口与安装／回退方式保持兼容。

- **翻译覆盖扩展**：简体中文词库由 29 项（4 个上下文）扩展至 **134 项（26 个上下文）**，覆盖 Gazebo Jetty（`gz-gui 10.2.0`、`gz-sim 10.7.0`）及 `Tail Orbit` 中全部可静态翻译的 `qsTr()` 字符串，新增施加力／力矩、环境加载与可视化、点云、图像显示、激光雷达／视锥体／接触点可视化、网格配置、遥控、发布器、视角参考、鼠标拖拽、导航卫星地图、全局光照（VCT／CI-VCT）、光源颜色与退出按钮等界面译文。
- **Qt 标准对话框本地化**：`GazeboZhCn` 插件在安装自定义词库前可选加载 Qt 6 内置 `qtbase_zh_CN` 与 `qtdeclarative_zh_CN` 词库，覆盖标准文件／颜色／消息对话框与文本框右键菜单；缺失时优雅跳过不影响启动。
- **术语审计与规范**：核对全部 134 项上下文与源字符串（与锁定 Jetty 二进制内嵌 QML 一致），新增 [plugins/zh-cn/GLOSSARY.md](plugins/zh-cn/GLOSSARY.md) 统一中英文术语与标点规范，并在 [plugins/zh-cn/README.md](plugins/zh-cn/README.md) 明确记录上游未包装 `qsTr()` 的不可翻译界面限制与回归核对清单。
- **工程校验与 CI**：新增零外部依赖校验脚本 [tools/check_ts.py](tools/check_ts.py)（校验 XML 结构、空／未完成译文、重复项、占位符、子菜单符号、本地 QML 一致性，并支持 `--source-dir` / `--upstream-ts` / `--lrelease` 验证）以及 GitHub Actions 工作流 [.github/workflows/check-translations.yml](.github/workflows/check-translations.yml)。

## 1.0.0

首个正式发行版，定义安装与回退命令、目标前缀选项和中文启动器。包内包含预编译的 Tail Orbit 和增强汉化（29 项简体中文翻译）。
