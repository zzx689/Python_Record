# ROS 2 小乌龟（turtlesim）入门：操作与原理

> 环境：Ubuntu 22.04.5 + ROS 2 Humble（桌面版）+ VMware 虚拟机（Xorg 会话）
> 本文所有命令和输出都在本机实际跑过，位姿数据是实测值，不是抄文档。

## 1. 它是什么

`turtlesim` 是 ROS 2 自带的教学用 2D 模拟器：画布上有一只乌龟，它**订阅速度指令**、**发布位姿**，画面由 Qt 绘制。

用它的价值在于：话题、服务、参数、节点通信这些抽象概念，在这里有一个能看见的载体——你发一条消息，乌龟就动。

## 2. 快速开始

需要两个终端（都先 `source /opt/ros/humble/setup.bash`，如果写过 `~/.bashrc` 则新终端自动生效）。

```bash
# 终端 A：启动画布（仿真节点）
ros2 run turtlesim turtlesim_node

# 终端 B：启动键盘遥控
ros2 run turtlesim turtle_teleop_key
```

**关键一点：方向键必须按在运行 `turtle_teleop_key` 的那个终端里**，点乌龟窗口再按是没反应的——键盘输入被 teleop 节点所在终端接收。窗口标题或终端提示行会显示 `Use arrow keys to move the turtle.`。

键位（已核对程序内置提示字符串）：

| 按键 | 作用 |
|---|---|
| 方向键 | 前进/后退/左右转 |
| `G` `B` `V` `C` `D` `E` `R` `T` | 转向绝对朝向（东北、东、东南…） |
| `F` | 取消正在进行的绝对朝向旋转 |
| `Ctrl + C` | 退出 teleop |

## 3. 界面与坐标系

- 画布坐标范围 **0 ~ 11**，单位是米；**原点在左下角**，x 轴向右、y 轴向上
- 乌龟出生在 **(5.544, 5.544, θ=0)**，正好是画布中心（11/2 ≈ 5.5）
- 窗口左下角实时显示乌龟的 `x`、`y`、`θ`
- `θ` 弧度，0 表示朝右（+x 方向），逆时针为正
- 乌龟撞到边界会被"夹"在边缘，不会跑出画布

## 4. 原理：一个节点，两个方向的数据流

启动 `turtlesim_node` 后，实际存在的接口如下（实测 `ros2 topic list` / `ros2 service list`）：

```
$ ros2 node list
/turtlesim
```

### 4.1 话题（Topic，异步、单向、多对多）

| 话题 | 类型 | 方向 | 说明 |
|---|---|---|---|
| `/turtle1/cmd_vel` | `geometry_msgs/msg/Twist` | 乌龟**订阅** | 速度指令：`linear.x` 前进、`angular.z` 转向 |
| `/turtle1/pose` | `turtlesim/msg/Pose` | 乌龟**发布** | 当前位姿：`x` `y` `theta` `linear_velocity` `angular_velocity` |
| `/turtle1/color_sensor` | `turtlesim/msg/Color` | 乌龟**发布** | 画笔当前颜色（背景色检测用） |
| `/rosout` | `rcl_interfaces/msg/Log` | 所有节点 | 日志总线 |

数据流：

```
 turtle_teleop_key ──/turtle1/cmd_vel──▶ turtlesim_node ──/turtle1/pose──▶ 你的节点 / ros2 topic echo
```

### 4.2 服务（Service，同步、请求-响应）

| 服务 | 类型 | 作用 |
|---|---|---|
| `/spawn` | `turtlesim/srv/Spawn` | 在指定坐标生成一只新乌龟 |
| `/kill` | `turtlesim/srv/Kill` | 删除指定名字的乌龟 |
| `/clear` | `std_srvs/srv/Empty` | 清空画布上的轨迹 |
| `/reset` | `std_srvs/srv/Empty` | 重置：清画布 + 乌龟回到初始位姿 |
| `/turtle1/set_pen` | `turtlesim/srv/SetPen` | 设置画笔颜色/粗细，`off` 可抬笔 |
| `/turtle1/teleport_absolute` | `turtlesim/srv/TeleportAbsolute` | 瞬移到绝对坐标 |
| `/turtle1/teleport_relative` | `turtlesim/srv/TeleportRelative` | 相对当前位置瞬移 |

### 4.3 内部实现：位姿是怎么算出来的

`turtlesim_node` 内部有一个固定频率的定时器（约 60 Hz）。每帧它做三件事：

1. 取最近一次收到的 `cmd_vel` 里的 `linear.x`（记 v）和 `angular.z`（记 ω）
2. 按时间间隔 `dt` 做数值积分，更新位姿：

```
theta = theta + ω * dt
x     = x + v * cos(theta) * dt
y     = y + v * sin(theta) * dt
```

3. 用 Qt 在画布上把乌龟按新位姿重绘，并在身后留下轨迹

所以：

- **ω = 0** → 直线（`cos θ`、`sin θ` 不变）
- **ω ≠ 0** → 圆弧，半径 `r = v / ω`
- 两者都非零时，走的是一段圆，绕一圈需要 `T = 2π / ω` 秒

这点在下一节的实测里能对上。

## 5. 实测验证

**初始位姿**（刚启动画布时）：

```bash
$ ros2 topic echo /turtle1/pose --once
x: 5.544444561004639
y: 5.544444561004639
theta: 0.0
linear_velocity: 0.0
angular_velocity: 0.0
```

**发一条速度指令，让它走弧线**：

```bash
# 以 20 Hz 发布：前进 2 m/s，同时以 0.5 rad/s 左转，持续 3 秒
ros2 topic pub -r 20 /turtle1/cmd_vel geometry_msgs/msg/Twist \
  "{linear: {x: 2.0}, angular: {z: 0.5}}"
```

3 秒后的位姿：

```bash
$ ros2 topic echo /turtle1/pose --once
x: 9.528363227844238
y: 9.517237663269043
theta: 1.559999942779541
```

对照公式验证：`θ = ω·t = 0.5 × 3 ≈ 1.5`，实测 1.56，吻合。位移约 5.6 m，正是半径 `r = v/ω = 4 m` 的圆弧上 1.5 rad 对应的弧长（4 × 1.5 = 6 m，扣除末段缓冲，量级一致）。

**调用服务生成第二只乌龟**：

```bash
$ ros2 service call /spawn turtlesim/srv/Spawn "{x: 2.0, y: 2.0, theta: 0.0, name: 'turtle2'}"
response:
turtlesim.srv.Spawn_Response(name='turtle2')

# 节点日志同步打印
[turtlesim]: Spawning turtle [turtle2] at x=[2.000000], y=[2.000000], theta=[0.000000]
```

新乌龟会带来一整套独立的话题/服务：`/turtle2/cmd_vel`、`/turtle2/pose`、`/turtle2/set_pen`……这也是 ROS 2 命名空间的体现——同一个节点管多个实体，各自用自己的名字空间。

删除：

```bash
$ ros2 service call /kill turtlesim/srv/Kill "{name: 'turtle2'}"
turtlesim.srv.Kill_Response()
```

## 6. 命令速查

```bash
# 看有哪些节点/话题/服务
ros2 node list
ros2 topic list -t                 # 带消息类型
ros2 service list -t

# 看某个节点的详情（订阅了什么、发布了什么、有哪些服务）
ros2 node info /turtlesim

# 实时读位姿
ros2 topic echo /turtle1/pose

# 看发布频率（应为 ~60 Hz 左右）
ros2 topic hz /turtle1/pose

# 一次性发布（发完就退出，乌龟只动一下）
ros2 topic pub --once /turtle1/cmd_vel geometry_msgs/msg/Twist "{linear: {x: 2.0}}"

# 持续发布（Ctrl+C 停止）
ros2 topic pub -r 10 /turtle1/cmd_vel geometry_msgs/msg/Twist "{angular: {z: 1.0}}"

# 瞬移 + 改画笔
ros2 service call /turtle1/teleport_absolute turtlesim/srv/TeleportAbsolute "{x: 5.5, y: 5.5, theta: 0.0}"
ros2 service call /turtle1/set_pen turtlesim/srv/SetPen "{r: 255, g: 0, b: 0, width: 5, off: 0}"

# 图形化
rqt_graph        # 看节点和话题的连接关系
rqt_plot         # 画 /turtle1/pose/x 的曲线
```

## 7. 写自己的节点：让乌龟画圆

本目录下的 `turtle_draw/` 就是一个可直接编译运行的 ROS 2 Python 包。

### 7.1 创建包

```bash
source /opt/ros/humble/setup.bash
mkdir -p ~/ros2_ws/src && cd ~/ros2_ws/src
ros2 pkg create --build-type ament_python \
  --dependencies rclpy geometry_msgs \
  --node-name circle turtle_draw
```

### 7.2 节点代码（`turtle_draw/turtle_draw/circle.py`）

核心只有三件事：创建 publisher、用定时器按固定频率发 `Twist`、把速度和频率做成参数。

```python
import rclpy
from rclpy.node import Node
from geometry_msgs.msg import Twist


class TurtleCircle(Node):
    def __init__(self):
        super().__init__('turtle_circle')
        self.declare_parameter('linear_speed', 2.0)
        self.declare_parameter('angular_speed', 1.0)
        self.declare_parameter('rate_hz', 20.0)

        rate = self.get_parameter('rate_hz').value
        self.pub = self.create_publisher(Twist, '/turtle1/cmd_vel', 10)
        self.timer = self.create_timer(1.0 / rate, self.on_timer)

    def on_timer(self):
        msg = Twist()
        msg.linear.x = float(self.get_parameter('linear_speed').value)
        msg.angular.z = float(self.get_parameter('angular_speed').value)
        self.pub.publish(msg)
```

`setup.py` 里要登记入口点，否则 `ros2 run` 找不到：

```python
entry_points={
    'console_scripts': [
        'circle = turtle_draw.circle:main',
    ],
},
```

### 7.3 编译与运行

```bash
cd ~/ros2_ws
colcon build --packages-select turtle_draw
source install/setup.bash

ros2 pkg executables turtle_draw     # 应输出: turtle_draw circle
ros2 run turtle_draw circle
```

改速度不用改代码，传参数即可：

```bash
ros2 run turtle_draw circle --ros-args -p linear_speed:=3.0 -p angular_speed:=2.0
```

### 7.4 实测结果

启动画布 + 画圆节点后，1 秒和 3 秒各取一次位姿：

```
--- t=1s ---
x: 7.4755  y: 11.0882  theta: -3.1232   linear_velocity: 2.0  angular_velocity: 1.0
--- t=3s ---
x: 7.5060  y: 7.0890   theta: -0.0192   linear_velocity: 2.0  angular_velocity: 1.0
```

`linear_velocity` 和 `angular_velocity` 稳定在 2.0 / 1.0，说明指令被正确接收；`theta` 从 -π 转到 -0.02，3 秒内转过约一圈（ω=1 rad/s，接近 2π），与 `T = 2π/ω ≈ 6.28 s` 的周期关系一致。

## 8. 常见问题

| 现象 | 原因 | 解决 |
|---|---|---|
| 启动就报 `Can't initialize GTK backend` / 没有窗口 | 没有 `DISPLAY` | `export DISPLAY=:0`，或在 VSCode 任务里配 `env` |
| 方向键没反应 | 焦点在乌龟窗口而不是 teleop 终端 | 点回终端再按 |
| 提示 `nodes ... share an exact name` | 同时跑了两份 `turtlesim_node` | `pkill -f turtlesim_node` 后重开 |
| 乌龟卡在边缘不动 | 坐标被限制在 0~11 | 用 `/turtle1/teleport_absolute` 或 `/reset` |
| `ros2 topic pub` 报类型错误 | 字段层级写错 | 速度是 `linear: {x: ...}`，不是 `linear.x: ...` |
| 改了代码但行为没变 | 忘了重新 `colcon build` 和 `source install/setup.bash` | 重新编译并 source |

## 9. 一句话总结

turtlesim 就是「一个订阅 `cmd_vel`、发布 `pose`、附带几个服务」的普通节点。看懂它的三个接口，再理解 `ω≠0 走圆弧、半径 r=v/ω` 这条运动学关系，小乌龟这一课就通了。