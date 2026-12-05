# AdvancedLiftDrag 高级气动系统

Jetty 自带 `gz-sim-advanced-lift-drag-system`，由仿真服务端按模型 SDF 加载。PX4 的 `gz_advanced_plane` 已配置该系统。运行现成模型只需 Gazebo。AVL 用于离线生成新模型的气动参数。 [Gazebo Sim API](https://gazebosim.org/api/sim/10/classgz_1_1sim_1_1systems_1_1AdvancedLiftDrag.html) · [PX4 模型示例](https://github.com/PX4/PX4-gazebo-models/blob/bb0b9cf974acf4f1bcb5f5fcf80b88841562dea9/models/advanced_plane/model.sdf)

| 资源 | 上游版本 |
| --- | --- |
| 高级气动系统源码 | Gazebo Sim `gz-sim10_10.7.0`。[来源和校验值](UPSTREAM.json) |
| [官方示例世界](examples/advanced_lift_drag_system.sdf) | 同一 Gazebo 标签。[来源和校验值](examples/UPSTREAM.json) |
| [AVL Automation](avl_automation/) | PX4 `v1.18.0` 锁定的模型库提交 `bb0b9cf`。[来源和校验值](avl_automation/UPSTREAM.json) · [上游说明](avl_automation/README.md) |

## 运行 Gazebo 官方示例

在本仓库根目录，用 Jetty 打开示例。它包含演示飞机、舵机、关节状态发布器和高级气动系统。首次打开时会从 Gazebo Fuel 获取机体网格。

```bash
export GZ_PARTITION=advanced-lift-drag-demo
gz sim -r upstream/advanced-lift-drag/examples/advanced_lift_drag_system.sdf
```

使用本机的 Pixi 包装命令时，把 `gz` 换成 `gz-jetty`。只运行服务端时加 `-s`。在同一分区的另一个终端读取一条关节状态确认模型已运行：

```bash
export GZ_PARTITION=advanced-lift-drag-demo
gz topic -e -n 1 \
  -t /world/advanced_lift_drag/model/advanced_lift_drag_demo_model/joint_state
```

用 `gz sdf -k upstream/advanced-lift-drag/examples/advanced_lift_drag_system.sdf` 校验原版世界。文件开头的上游注释包含连续的连字符，严格 XML 解析器可能拒绝该注释，Jetty 可以直接读取原文件。

## 用 PX4 AVL Automation 生成参数

准备 Python 3.10 或以上版本、PyYAML 和 MIT AVL 3.36。按 [MIT AVL 文档](https://web.mit.edu/drela/Public/web/avl/) 构建求解器，并确认 `$HOME/Avl/bin/avl` 可执行、`$HOME/Avl/runs` 可写。上游脚本按 Linux 的 `/home/$USER/Avl` 寻找求解器。使用该默认布局可避免 `--avl_path` 移动目录或改写工作副本中的 `process.sh`。几何绘图使用 X11，Evince 用于打开生成的 PostScript。

若在 Ubuntu 上从源码构建 AVL 3.36，可安装 `gfortran`、`gcc`、`make` 和 `libx11-dev`，将 MIT 源码包解压到上述目录，再执行：

```bash
make -C "$HOME/Avl/plotlib" gfortran FC='gfortran -fallow-argument-mismatch'
make -C "$HOME/Avl/eispack" -f Makefile.gfortran FC='gfortran -fallow-argument-mismatch'
make -C "$HOME/Avl/bin" -f Makefile.gfortran avl \
  FC='gfortran -fallow-argument-mismatch' BINDIR=./local-bin
```

执行第三条命令前先创建 `$HOME/Avl/bin/local-bin`。编译后的程序会出现在 `$HOME/Avl/bin/avl`。

从仓库根目录复制工具到临时工作目录。建议使用无空格的路径，因为上游脚本在部分命令里直接拼接路径。

```bash
work=$(mktemp -d /tmp/px4-avl.XXXXXXXX)
cp -a upstream/advanced-lift-drag/avl_automation/. "$work/"
cd "$work"
python3 -m venv .venv
. .venv/bin/activate
python -m pip install PyYAML
python input_avl.py --yaml_file input.yml
```

示例会在 `plane_example_2/` 下生成 `.avl`、`.ps` 和 `.sdf`。两个气动导数文本文件位于 `~/Avl/runs/`，再次执行会更新它们。每次运行可使用独立工作副本，避免覆盖已有结果。

这个上游版本会在生成的 SDF 片段中产生不匹配的 `<directon>…</direction>` 标签。以下命令只处理生成的片段并验证 XML：

```bash
sed 's/<directon>/<direction>/g' \
  plane_example_2/plane_example_2.sdf > plane_example_2/plane_example_2.jetty.sdf
python -c 'import sys, xml.etree.ElementTree as ET; ET.parse(sys.argv[1])' \
  plane_example_2/plane_example_2.jetty.sdf
```

将校验后的 `<plugin>…</plugin>` 合入目标模型的 `<model>`。用于其他模型时，确认连杆和舵机关节名与目标 SDF 一致，并按模型复核坐标轴、舵面方向和失速参数。AVL 不计算失速值，当前脚本沿用示例飞机的失速参数。 [PX4 v1.18 工具指南](https://docs.px4.io/v1.18/en/sim_gazebo_gz/tools_avl_automation)

## 同步和许可证

同步脚本分别按 Gazebo Sim 10 和 PX4 1.18 的稳定标签取源。两边的版本记录和许可证随各自内容保留。MIT AVL 求解器从 MIT 获取。
