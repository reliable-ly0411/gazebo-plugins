# Gazebo 简体中文术语表（EN → ZH）

本术语表用于约束 [gazebo_zh_CN.ts](gazebo_zh_CN.ts) 的用词一致性，面向 Gazebo Jetty（`gz-gui 10.2.0` / `gz-sim 10.7.0`）与 `Tail Orbit` 插件。

## 仿真与实体

| 英文原词 | 简体中文译文 | 说明 |
| --- | --- | --- |
| Simulation | 仿真 | 统一使用“仿真”，不混用“模拟” |
| Real time factor | 实时因子 | WorldStats 指标 |
| Simulation time | 仿真时间 | WorldStats 指标 |
| Wall-clock time | 实际经过时间 | WorldStats 指标，区分于仿真时间 |
| Simulation iterations | 仿真迭代次数 | WorldStats 指标 |
| Model | 模型 | 实体层级术语 |
| Link | 连杆 | 刚体连杆 |
| Joint / Joints | 关节 | 实体右键显示项 |
| Center of Mass (COM) | 质心 | 如 `Offset (from COM):` → `偏移（相对质心）：` |
| Collisions | 碰撞体 | 实体右键显示项 |
| Inertia | 惯性 | 实体右键显示项 |
| Frames | 坐标系 | 实体右键显示项 |
| Force / Torque | 力 / 力矩 | 施加外力/外力矩插件 |
| Mag. (Magnitude) | 大小 | 力与力矩模长，统一标注单位 `(N)` / `(N·m)` |
| Stiffness | 刚度 | MouseDrag 旋转刚度 / 位置刚度 |
| Contacts | 接触点 | VisualizeContacts |

## 相机与视角

| 英文原词 | 简体中文译文 | 说明 |
| --- | --- | --- |
| Move To | 移至 | 实体右键菜单 |
| Follow / Follow Options | 跟随 / 跟随选项 | 实体右键菜单 |
| Free Look | 自由观察 | 实体右键菜单 |
| Look At | 看向目标 | 实体右键菜单 |
| Tail Orbit | 机尾环绕 | Tail Orbit 插件菜单项 |
| Track | 追踪 | 实体右键菜单 |
| Track position | 跟踪位置 | NavSatMap 地图定位 |
| Camera FPS | 相机帧率 | CameraFps 工具提示 |
| View > | 显示选项 > | 实体右键子菜单 |
| Transparent / Wireframe | 透明显示 / 线框显示 | 实体显示模式 |
| Frustum | 视锥体 | Logical Camera 可视化 |

## 话题、传感器与数据

| 英文原词 | 简体中文译文 | 说明 |
| --- | --- | --- |
| Gazebo Transport | Gazebo Transport | 保留英文专有名词 |
| Topic | 话题 | 统一使用“话题”，不混用“主题” |
| Echo | 监听 | TopicEcho 动作，保留 v1.0.0 公开译文 |
| Publish / Stop publishing / Start publishing | 发布 / 停止发布 / 开始发布 | Publisher 与 Teleop |
| Point cloud / PointCloudPacked | 点云 / PointCloudPacked | 消息类型名保留英文 |
| FloatV / Image / NavSat / LaserScan | FloatV / Image / NavSat / LaserScan | Protobuf 消息类型名保留英文 |
| Logical Camera Sensor | 逻辑相机传感器 | VisualizeFrustum |
| Laser scan / Lidar | 激光扫描 / 激光雷达 | VisualizeLidar |
| Non Hitting Rays | 未命中射线 | VisualizeLidar |
| Depth Visualization | 深度可视化 | ImageDisplay |
| Plottable Fields \| Components | 可绘制字段或组件 | Chart 拖放提示 |

## 渲染与光照

| 英文原词 | 简体中文译文 | 说明 |
| --- | --- | --- |
| Specular Color | 镜面反射颜色 | Light 组件属性 |
| Diffuse Color | 漫反射颜色 | Light 组件属性 |
| Cascade / Cascades | 级联 | GlobalIlluminationCiVct |
| BounceCount | 反弹次数 | VCT/CI-VCT 光线反弹次数 |
| Resolution | 分辨率 | VCT/CI-VCT 体素分辨率 |
| OctantCount | 八叉分区数 | VCT/CI-VCT 八叉树分区数 |
| ThinWallCounter | 薄壁补偿系数 | VCT/CI-VCT 薄壁防漏光参数 |
| AreaHalfSize | 区域半尺寸 | CI-VCT 级联覆盖半宽 |
| Anisotropic | 各向异性 | 全局光照选项 |
| DebugVisualization | 调试可视化 | 全局光照调试视图 |
| Conserve Memory | 节省内存 | VCT 内存优化开关 |

## 排版与标点约定

1. **中英文混排**：中文与英文单词、数字或括号内单位之间保留半角空格（如 `X 轴 (N)`、`发布 Image 消息的 Gazebo Transport 话题`）。
2. **标点符号**：句尾冒号、全角括号在完整中文词组中使用全角（如 `模型：`、`旋转（Ctrl+左键）`）；菜单箭头沿用上游 `>`（如 `跟随选项 >`）；省略号沿用 `...`；SI 复合单位使用中点 `N·m`。
3. **不翻译内容**：专有名词（`Gazebo Transport`、`point_cloud` 面板标识）、Protobuf 消息类型名（`Image`、`NavSat`、`PointCloudPacked`、`FloatV`、`LaserScan`）保持英文原名，便于对照命令行与文档。
