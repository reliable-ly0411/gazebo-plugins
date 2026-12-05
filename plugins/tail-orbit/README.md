# Tail Orbit 机尾环绕

Tail Orbit 是 Gazebo Jetty 的实体右键菜单扩展。在 PX4 SITL 中，场景第一次出现符合 `advanced_plane_<实例编号>` 的模型时，视角自动移到该模型正后方约 4 米、高约 1.5 米。其他模型可在实体树或场景右键菜单选择 **Follow Options → Tail Orbit**。启用增强汉化后，菜单是 **跟随选项 → 机尾环绕**。

## 操作

| 输入 | 效果 |
| --- | --- |
| 中键拖动，或 Shift + 左键拖动 | 绕目标旋转 |
| 滚轮，或右键上下拖动 | 改变追踪距离 |
| Esc，或切换到其他相机模式 | 退出环绕 |

默认的 Follow、Free Look 和 Look At 可在同一子菜单切换。若 PX4 启动时发布自定义 `PX4_GZ_FOLLOW_OFFSET_*`，设置可能覆盖初始偏移。此时可在右键菜单重新启用机尾环绕。

## 安装和回退

从 [Releases](https://github.com/reliable-ly0411/gazebo-plugins/releases) 下载对应 Linux x86-64 的 Jetty 包，关闭该环境的 GUI，解压后运行 `./install.sh`，然后重开 Gazebo。回退执行 `./rollback.sh` 后重开 GUI。如果 Jetty 放在其他 Pixi 目录，两个命令都传同一个 `--prefix /path/to/.pixi/envs/default`。安装程序会校验目标运行库版本和包内容。

这是 GUI 模块。远程仿真可以把它装在运行 Gazebo 窗口的一侧，连接仿真时沿用现有的发现分区和资源路径。
