# Gazebo Plugins

面向 Gazebo Jetty 的插件与扩展。预编译包适用于 Ubuntu 24.04 x86-64 上由 Pixi 锁定的 Gazebo Sim 10.7.0、Gazebo GUI 10.2.0 和 Qt 6.12.0。

| 组件 | 说明书 |
| --- | --- |
| Tail Orbit | [安装与机尾环绕操作](plugins/tail-orbit/README.md) |
| Gazebo 简体中文 | [中文启动器、翻译覆盖范围与术语表](plugins/zh-cn/README.md)（[术语表](plugins/zh-cn/GLOSSARY.md)） |
| AdvancedLiftDrag | [上游高级气动与附属工具](upstream/advanced-lift-drag/README.md) |

## 安装

在 [Releases](https://github.com/reliable-ly0411/gazebo-plugins/releases) 下载 Linux x86-64 安装包和校验文件。解包后运行 `./install.sh`，回退运行 `./rollback.sh`。默认目标是 `~/.local/opt/gazebo-jetty/.pixi/envs/default`。其他已锁定的 Jetty Pixi 环境用 `--prefix` 指定。发行包的 [安装说明](packaging/README.md) 包含中文启动器用法。

如果还没有相同的 Jetty 环境，可克隆本仓库后运行 `pixi install --locked`，然后把该仓库的 `.pixi/envs/default` 传给安装包。

## 维护

源码构建需要 Pixi、CMake 3.22+、Ninja 和 C++17 编译器。正式包以 [VERSION](VERSION) 为准；变更记录见 [CHANGELOG.md](CHANGELOG.md)。开发者在本地校验译文并构建发行包时使用以下命令：

```bash
pixi install --locked
python3 tools/check_ts.py plugins/zh-cn/gazebo_zh_CN.ts \
  --verify-local-dir plugins/tail-orbit \
  --ui-json plugins/zh-cn/ui_strings_zh_CN.json \
  --lrelease "$PWD/.pixi/envs/default/bin/lrelease6"
python3 tools/package_jetty.py --prefix "$PWD/.pixi/envs/default"
```

首次发行从 1.0.0 开始，约定的公开接口包括安装和回退命令、`--prefix`、`gz-jetty-zh` 启动器及 `GAZEBO_PLUGINS_GUI_CONFIG`。二进制包的目标 ABI 和依赖构建见包内 `manifest.json`。

[译文校验工作流](.github/workflows/check-translations.yml) 在推送和拉取请求时校验 `.ts` 词库完整性与 Python 工具脚本语法。[同步工作流](.github/workflows/sync-upstream.yml) 每周及手动触发时分别检查 Gazebo Sim 10 和 PX4 1.18 的稳定标签。Gazebo 标签决定气动系统和官方示例世界的版本，PX4 标签固定 AVL Automation 所在模型库的子模块提交。新版本生成审阅分支。手动验证当前镜像可执行 `python3 tools/sync_upstream.py --check --tag gz-sim10_10.7.0 --px4-tag v1.18.0`。

本仓库采用 [Apache 2.0](LICENSE)。上游镜像沿用原标签与许可。
