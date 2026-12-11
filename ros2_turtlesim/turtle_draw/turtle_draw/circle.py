#!/usr/bin/env python3
"""让 turtlesim 小乌龟走圆：持续发布 /turtle1/cmd_vel (geometry_msgs/Twist)。"""

import rclpy
from rclpy.node import Node
from geometry_msgs.msg import Twist


class TurtleCircle(Node):
    def __init__(self):
        super().__init__('turtle_circle')

        # 可调参数：ros2 run turtle_draw circle --ros-args -p linear_speed:=3.0
        self.declare_parameter('linear_speed', 2.0)
        self.declare_parameter('angular_speed', 1.0)
        self.declare_parameter('rate_hz', 20.0)

        rate = self.get_parameter('rate_hz').value
        lin = self.get_parameter('linear_speed').value
        ang = self.get_parameter('angular_speed').value

        self.pub = self.create_publisher(Twist, '/turtle1/cmd_vel', 10)
        self.timer = self.create_timer(1.0 / rate, self.on_timer)
        self.get_logger().info(f'开始画圆：线速度={lin} 角速度={ang} 频率={rate}Hz')

    def on_timer(self):
        lin = float(self.get_parameter('linear_speed').value)
        ang = float(self.get_parameter('angular_speed').value)
        msg = Twist()
        msg.linear.x = lin      # 前进速度
        msg.angular.z = ang     # 转向角速度，非零才会拐弯
        self.pub.publish(msg)


def main(args=None):
    rclpy.init(args=args)
    node = TurtleCircle()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()