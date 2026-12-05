# Gazebo 增强汉化

简体中文词库包含 29 项，覆盖实体右键菜单、仿真播放／暂停／重置提示、仿真统计提示和部分话题监听文字。实体菜单由同一安装包的 Tail Orbit 模块提供。其余界面显示 Jetty 原文。

## 启动中文界面

从 [Releases](https://github.com/reliable-ly0411/gazebo-plugins/releases) 安装对应 Jetty 包后，运行安装程序打印的 `gz-jetty-zh` 路径：

- `gz-jetty-zh -g` 连接已有的 Gazebo 服务端，沿用相同的 `GZ_PARTITION`、`GZ_IP` 和模型资源环境。
- `gz-jetty-zh shapes.sdf` 启动一个含 GUI 的示例仿真。
- `GAZEBO_PLUGINS_GUI_CONFIG=/path/to/gui.config gz-jetty-zh -g` 在自定义布局上加载翻译。

默认路径是 `~/.local/opt/gazebo-jetty/.pixi/envs/default/bin/gz-jetty-zh`。如果其目录在 `PATH` 里，可以直接输入命令。启动器优先使用用户的 Jetty GUI 布局，缺少时使用包内的官方 Jetty 布局。启动器生成独立的临时配置。正常启动 Gazebo 可使用英文。关闭 GUI 后运行包内的 `./rollback.sh` 即可卸载。

## 维护译文

在 [gazebo_zh_CN.ts](gazebo_zh_CN.ts) 修改译文，并用锁定的 Qt 6 LinguistTools 构建。翻译需要匹配 Qt 上下文和源字符串。改变公开菜单文字或支持范围时，在发布说明里记录变化。
