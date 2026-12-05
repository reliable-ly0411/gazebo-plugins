# Gazebo Plugins

这是面向 Gazebo Jetty 的插件仓库。当前验收环境为 Ubuntu 24.04 x86-64、Pixi/conda-forge、Gazebo Sim 10.7.0、Gazebo GUI 10.2.0 和 Qt 6.12。其他安装渠道和平台需要在目标环境单独构建与验证。

| 组件 | 功能 | 路径 |
| --- | --- | --- |
| AdvancedLiftDrag | Gazebo 上游高级气动系统的原样镜像 | [上游源码与校验信息](upstream/advanced-lift-drag/UPSTREAM.json) |
| Tail Orbit | 机尾跟随，支持鼠标绕实体旋转 | [插件源码](plugins/tail-orbit) |
| Gazebo 简体中文 | 实体右键菜单和常用仿真控件的中文翻译 | [插件和翻译源文件](plugins/zh-cn) |

## 构建

需要 Pixi、CMake 3.22 或更高版本、Ninja 和支持 C++17 的编译器。在新克隆的仓库根目录执行：

```bash
pixi install --locked
prefix="$PWD/.pixi/envs/default"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$prefix"
cmake --build build --parallel 2

export PATH="$prefix/bin:$PATH"
export GZ_CONFIG_PATH="$prefix/share/gz"
gz sim --versions
```

Gazebo Sim 10.7.0 已随 Jetty 提供 `gz-sim-advanced-lift-drag-system`。高级气动目录保留配套的官方源码和版本记录。如需独立修改并重建该系统，在对应 Gazebo Sim 源码树中使用上游构建规则。

## 安装 Tail Orbit

关闭使用该环境的 Gazebo GUI 后执行。若服务器与 GUI 分开运行，可以保留服务器。

```bash
module="$prefix/lib/gz-sim-10/plugins/gui/GzSim/libEntityContextMenu.so"
backup="$PWD/libEntityContextMenu.upstream.so"

test -f "$module" && {
  if [ ! -e "$backup" ]; then
    cp -p -- "$module" "$backup"
  fi
} && {
  staged=$(mktemp "$(dirname "$module")/.tail-orbit.XXXXXXXX") &&
    install -m 0755 -- build/plugins/tail-orbit/libEntityContextMenu.so "$staged" &&
    mv -T -- "$staged" "$module"
}
```

PX4 `gz_advanced_plane` 生成 `advanced_plane_<实例编号>` 后默认进入机尾环绕。其他模型可从右键 **Follow Options → Tail Orbit** 启用。中键或 Shift + 左键拖动可环绕，滚轮或右键拖动可缩放，Esc 可退出。保留 Follow、Free Look 和 Look At。使用自定义 `PX4_GZ_FOLLOW_OFFSET_*` 时，PX4 启动命令可能覆盖初始机尾视角。

恢复时，用同一版本保存的原版模块执行上述原子替换，把 `install` 的源文件改成 `"$backup"`，然后重开 GUI。

## 启用增强汉化

以已有的 Jetty GUI 配置为基础生成一份中文配置。该配置只影响显式用它启动的 GUI。在标准 Jetty 环境中，如果尚未生成用户配置，可先运行一次 `gz sim shapes.sdf`。

```bash
cat ~/.gz/sim/10/gui.config plugins/zh-cn/plugin.config > build/gui-zh-cn.config
export GZ_GUI_PLUGIN_PATH="$PWD/build/plugins/zh-cn${GZ_GUI_PLUGIN_PATH:+:$GZ_GUI_PLUGIN_PATH}"
gz sim shapes.sdf --gui-config "$PWD/build/gui-zh-cn.config"
```

连接已有仿真时，保持服务端的 `GZ_PARTITION` 和网络设置，使用 `gz sim -g --gui-config "$PWD/build/gui-zh-cn.config"`。不用中文配置启动即可恢复英文界面。实体右键菜单的中文需要上面的 Tail Orbit 模块。该词库包含 29 条翻译，覆盖实体右键菜单、仿真播放和暂停提示、仿真统计提示及话题监听的部分文字。其他界面会显示上游界面原文。

## 同步上游

每周一及手动触发时，[GitHub Actions](.github/workflows/sync-upstream.yml) 检查 Gazebo Sim 10 的最新稳定标签。只要镜像有变化，就创建 `upstream-sync/<标签>` 分支。工作流摘要提供比较链接，由维护者审阅并合入。镜像记录上游标签、提交和文件 SHA-256 值。

可在本地运行同一脚本：

```bash
python3 tools/sync_upstream.py
python3 tools/sync_upstream.py --check --tag gz-sim10_10.7.0
```

上游镜像沿用 Gazebo 标签。此仓库的自制组件在发布时使用独立的 SemVer 版本。本仓库采用 [Apache 2.0](LICENSE)，上游源码保留原版权与许可。
