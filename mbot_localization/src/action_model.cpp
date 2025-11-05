#include "action_model.hpp"
#include "localization_utils.hpp"

#include <random>
#include <utility>
#include <cmath>

using namespace mbot_localization;

ActionModel::ActionModel()
{
    std::random_device rd;
    random_gen = std::mt19937(rd());
}

void ActionModel::setOdomReference(const nav_msgs::msg::Odometry& odom)
{
    prev_odom_   = odom;
}

bool ActionModel::processOdometry(const nav_msgs::msg::Odometry& odom)
{

    const double dx = odom.pose.pose.position.x - prev_odom_.pose.pose.position.x;
    const double dy = odom.pose.pose.position.y - prev_odom_.pose.pose.position.y;
    const double theta_prev = yawFromQuaternion(prev_odom_.pose.pose.orientation);
    const double theta_curr = yawFromQuaternion(odom.pose.pose.orientation);

    // TODO #1: Compute the rotation-translation-rotation motion components
    // Replace 0s with the correct expressions
    double delta_trans = sqrt(dx*dx + dy*dy);
    double delta_theta = angleDiff(theta_curr, theta_prev);
    rot1_ = std::atan2(dy, dx);
    trans_ = delta_trans;
    rot2_ = angleDiff(theta_curr, rot1_);

    const bool moved =
        (delta_trans >= min_trans_) ||
        (std::abs(delta_theta) >= min_rot_);

    if (moved) {
        // TODO #2: calcuate standard deviations (alpha-model)
        // Hint: use k1_ and k2_ member variables
        rot1_std_  = k1_ * abs(rot1_);
        trans_std_ = k2_ * abs(trans_);
        rot2_std_  = k1_ * abs(rot2_);
    }

    prev_odom_ = odom;

    return moved;
}

geometry_msgs::msg::Pose ActionModel::propagateParticle(const geometry_msgs::msg::Pose& pose)
{
    // TODO #3: Sample noisy motion components
    // Hint: use std::normal_distribution
    // Hint: random_gen is available as a member variable
    // e.g., std::normal_distribution<double> dist(mean, std_dev);
    //       double sample = dist(random_gen);
    //       where mean should be the odometry
    // Replace 0s with the correct expressions


    std::normal_distribution<double> rot1Gauss(0.0, rot1_std_);
    std::normal_distribution<double> rot2Gauss(0.0, rot2_std_);
    std::normal_distribution<double> transGauss(0.0, trans_std_);

    double rot1_e  = rot1Gauss(random_gen);
    double trans_e = transGauss(random_gen);
    double rot2_e  = rot2Gauss(random_gen);

    double particle_yaw = yawFromQuaternion(pose.orientation);

    // TODO #4: Update particle position and orientation based on sampled motion
    // Replace 0s with the correct expressions
    geometry_msgs::msg::Pose new_pose;
    new_pose.position.x = pose.position.x + (trans_ + trans_e) * cos(particle_yaw + rot1_ + rot1_e);
    new_pose.position.y = pose.position.y + (trans_ + trans_e) * sin(particle_yaw + rot1_ + rot1_e);

    // theta_t = theta_t-1 + (alpha + (dtheta - alpha) + e1 + e2)
    setOrientationFromYaw(new_pose, wrapToPi(particle_yaw + (rot1_ + rot2_) + rot1_e + rot2_e));

    return new_pose;
}
