#include "moving_laser_scan.hpp"

#include <cmath>
#include <limits>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2/LinearMath/Matrix3x3.h>

namespace {

// Linear interpolation for geometry_msgs::msg::Point
inline geometry_msgs::msg::Point linearInterpolatePoint(const geometry_msgs::msg::Point& a,
                                           const geometry_msgs::msg::Point& b,
                                           float t)
{
    geometry_msgs::msg::Point out;
    // TODO #2: Linear interpolation along x, y, z
    out.x = a.x + t * (b.x - a.x);
    out.y = a.y + t * (b.y - a.y);
    out.z = a.z + t * (b.z - a.z);

    return out;
}

// Wrap angle to (-pi, pi]
inline double wrapToPi(double a)
{
    while (a >  M_PI) a -= 2.0 * M_PI;
    while (a <= -M_PI) a += 2.0 * M_PI;
    return a;
}

// Extract planar yaw from quaternion
inline double yawFromQuaternion(const geometry_msgs::msg::Quaternion& q)
{
    tf2::Quaternion q_tf2(q.x, q.y, q.z, q.w);
    double roll, pitch, yaw;
    tf2::Matrix3x3(q_tf2).getRPY(roll, pitch, yaw);
    return yaw;
}

} // namespace

MovingLaserScan::MovingLaserScan(const sensor_msgs::msg::LaserScan& scan,
                                 const Pose& start_pose,
                                 const Pose& end_pose)
{
    interpolateRay(scan, start_pose, end_pose);
}

void MovingLaserScan::interpolateRay(const sensor_msgs::msg::LaserScan& scan,
                                     const Pose& start_pose,
                                     const Pose& end_pose)
{
    const size_t num_rays = scan.ranges.size();
    rays_.clear();
    rays_.reserve(num_rays);

    // Extract yaw from quaternions (world-frame base yaw at scan start/end)
    const double yaw_start = yawFromQuaternion(start_pose.orientation);
    const double yaw_end = yawFromQuaternion(end_pose.orientation);

    double delta_yaw = wrapToPi(yaw_end - yaw_start);

    // Iterate over all beams
    for (size_t i = 0; i < num_rays; ++i)
    {
        const float range = scan.ranges[i];

        // Drop garbage / under-range / out-of-range
        if (std::isnan(range) || range < scan.range_min || range >= scan.range_max) {
            continue;
        }

        // TODO #1: Fill up linearInterpolatePoint to get origin
        float t = i / (num_rays - 1.0f);
        geometry_msgs::msg::Point origin = linearInterpolatePoint(start_pose.position, end_pose.position, t);

        // TODO #3: Calculate beam's interpolated angle
        float beam_angle = scan.angle_min + i * scan.angle_increment;
        double current_yaw = yaw_start + t * delta_yaw;
        double world_beam_angle = wrapToPi(current_yaw + beam_angle);

        InterpolatedRay ray;
        // TODO #4: Fill in the ray fields
        ray.origin = origin;
        ray.range = range;
        ray.theta = world_beam_angle;

        rays_.push_back(ray);
    }
}
