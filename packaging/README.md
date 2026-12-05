# Gazebo Jetty 插件安装包

支持 Ubuntu 24.04 x86-64 上的 Pixi/conda-forge Gazebo Jetty。目标环境使用仓库锁定的 Gazebo Sim 10.7.0、Gazebo GUI 10.2.0、Qt 6.12.0 及对应 conda-forge 构建。安装包包含预编译的 Tail Orbit 和增强汉化，需已有 Jetty 和 Python 3。

## 安装和启用

关闭目标 Jetty 的 GUI。解压后在包目录执行：

```bash
./install.sh
```

默认使用 `~/.local/opt/gazebo-jetty/.pixi/envs/default`，其他 Pixi 项目可指定 `./install.sh --prefix /path/to/.pixi/envs/default`。安装会打印汉化启动器的完整路径。Tail Orbit 会在下次开启该 Jetty GUI 时生效。

- 已有仿真服务端时，沿用其 `GZ_PARTITION`、`GZ_IP` 和资源环境，运行打印出的启动器并加 `-g`。
- 单独验证时，将 `-g` 换成 `shapes.sdf`，同时启动示例服务端和 GUI。
- 可通过 `GAZEBO_PLUGINS_GUI_CONFIG=/path/to/gui.config` 为中文启动器指定基础布局。

## 回退

关闭目标 Gazebo GUI，在解压目录执行：

```bash
./rollback.sh
```

安装使用自定义路径时，回退也传入同一个 `--prefix`。回退恢复安装前的菜单文件并移除中文启动器，已有 GUI 配置保留。假如其他工具已更换菜单模块，回退会保留该文件并报告冲突。

[机尾环绕](Tail-Orbit.md) · [增强汉化](Simplified-Chinese.md) · [高级气动](AdvancedLiftDrag.md)

后备 GUI 布局 `stock-gui.config` 原样取自 [Gazebo Sim 10.7.0](https://github.com/gazebosim/gz-sim/blob/gz-sim10_10.7.0/src/gui/gui.config)，许可见 [LICENSE](LICENSE)。
