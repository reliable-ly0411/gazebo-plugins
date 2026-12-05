# AdvancedLiftDrag 高级气动系统

本目录镜像 Gazebo Sim 的高级气动系统源文件，版本、提交和校验值见 [UPSTREAM.json](UPSTREAM.json)。Gazebo Jetty 已提供 `gz-sim-advanced-lift-drag-system`，由模型的 SDF 在仿真服务端加载。PX4 的 `gz_advanced_plane` 已包含相应 SDF 配置。 [Gazebo Sim API](https://gazebosim.org/api/sim/10/classgz_1_1sim_1_1systems_1_1AdvancedLiftDrag.html) · [PX4 模型示例](https://github.com/PX4/PX4-gazebo-models/blob/bb0b9cf974acf4f1bcb5f5fcf80b88841562dea9/models/advanced_plane/model.sdf)

## 附属工具

| 名称 | 用途 |
| --- | --- |
| Gazebo `advanced_lift_drag_system.sdf` | 官方示例世界，展示高级气动系统如何配置和加载。 [Jetty 示例源码](https://github.com/gazebosim/gz-sim/blob/gz-sim10_10.7.0/examples/worlds/advanced_lift_drag_system.sdf) |
| PX4 AVL Automation | 独立的离线参数生成流程。它通过 YAML 模板输入模型数据，调用 AVL，并把结果写入高级气动 SDF 片段。核心文件包括 `input_avl.py`、`process.sh`、`avl_out_parse.py`、示例 `input.yml` 和 SDF 模板。 [PX4 v1.18 指南](https://docs.px4.io/v1.18/en/sim_gazebo_gz/tools_avl_automation) · [PX4 v1.18 对应工具源码](https://github.com/PX4/PX4-gazebo-models/tree/bb0b9cf974acf4f1bcb5f5fcf80b88841562dea9/tools/avl_automation) |
| MIT Athena Vortex Lattice（AVL） | 上述自动化工具调用的外部求解器。PX4 指南使用 AVL 3.36 作示例。 [MIT 下载与文档](https://web.mit.edu/drela/Public/web/avl/) |

PX4 工具和 MIT 求解器从各自上游获取。运行现成 Gazebo 模型只需 Jetty 的高级气动系统，AVL 用于准备新模型参数。GUI 插件包安装 Tail Orbit 和简体中文，气动系统由 Jetty 自身管理。
