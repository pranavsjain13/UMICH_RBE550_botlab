import rclpy
from rclpy.node import Node

from apriltag_msgs.msg import AprilTagDetectionArray
from geometry_msgs.msg import Pose



class DockingNode(Node):

    def __init__(self):
        super().__init__("DockingNode")

        self.tagDetectionSub = self.create_subscription(AprilTagDetectionArray, "/detections", self.tagDetectCallback, 5)


    def tagDetectCallback(self, msg):
        
        for detection in msg.detections:
            pass



def main(args=None):
    rclpy.init(args=args)

    docking_node = DockingNode()

    rclpy.spin(docking_node)
    docking_node.destroy_node()
    rclpy.shutdown()


if __name__ == '__main__':
    main()