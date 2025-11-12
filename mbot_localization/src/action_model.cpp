#include "action_model.hpp"
#include "localization_utils.hpp"

#include <random>
#include <utility>
#include <cmath>
#include <iostream>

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

    double delta_theta = theta_curr - theta_prev; // an older example didn't use angleDiff for this, switch back if necessary
    // double delta_theta = angleDiff(theta_curr, theta_prev); 

    double direction = 1;

    rot1_ = std::atan2(dy, dx) - theta_prev;

    if(std::abs(rot1_) > M_PI/2.0){
        rot1_ = angleDiff(M_PI,rot1_);
        direction = -1;
    }

    trans_ = delta_trans;
    rot2_ = angleDiff(delta_theta, rot1_);

    const bool moved =
        (delta_trans >= min_trans_) ||
        (std::abs(delta_theta) >= min_rot_);



    if (moved) {
        std::cout << "Rot 1_: " << rot1_ << std::endl;
        std::cout << "Rot 2_: " << rot2_ << std::endl;
        std::cout << "Trans_: " << trans_ << "\n" << std::endl;
        // TODO #2: calcuate standard deviations (alpha-model)
        // Hint: use k1_ and k2_ member variables
        // rot1_std_  = k1_ * std::abs(rot1_);
        // trans_std_ = k2_ * std::abs(trans_);
        // rot2_std_  = k1_ * std::abs(rot2_);

        rot1_std_  = std::sqrt(k1_ * std::abs(rot1_)); // a non ROS2 example from Dr. Gaskell uses the sqrt of the value on the slides
        trans_std_ = std::sqrt(k2_ * std::abs(trans_));
        rot2_std_  = std::sqrt(k1_ * std::abs(rot2_));

        std::cout << "Rot 1_std: " << rot1_std_ << std::endl;
        std::cout << "Rot 2_std: " << rot2_std_ << std::endl;
        std::cout << "Trans_std: " << trans_std_ << "\n" << std::endl;
    }

    trans_ *= direction;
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

    geometry_msgs::msg::Pose new_pose = pose;
    // // The below is what we had the first time, commented out, replacing with what Dr. Gaskell had though it is equivalent as far as I can tell
    // std::normal_distribution<double> rot1Gauss(0, rot1_std_);
    // std::normal_distribution<double> rot2Gauss(0, rot2_std_);
    // std::normal_distribution<double> transGauss(0, trans_std_);

    // double rot1_e  = rot1Gauss(random_gen);
    // double trans_e = transGauss(random_gen);
    // double rot2_e  = rot2Gauss(random_gen);

    // // std::cout << "Rot 1_std:" << rot1_std_ << std::endl;
    // // std::cout << "Rot 2_std:" << rot2_std_ << std::endl;
    // // std::cout << "Trans_std:" << trans_std_ << "\n" << std::endl;


    // double particle_yaw = yawFromQuaternion(pose.orientation);

    // // TODO #4: Update particle position and orientation based on sampled motion
    // // Replace 0s with the correct expressions
    // // new_pose.position.x += trans_e + std::cos(particle_yaw + rot1_e);
    // // new_pose.position.y += trans_e + std::cos(particle_yaw + rot2_e);

    // // setOrientationFromYaw(new_pose, wrapToPi(particle_yaw + rot1_e + rot2_e));

    // new_pose.position.x = pose.position.x + (trans_ + trans_e) * cos(particle_yaw + rot1_ + rot1_e);
    // new_pose.position.y = pose.position.y + (trans_ + trans_e) * sin(particle_yaw + rot1_ + rot1_e);

    // // std::cout << "Old Pose - (X: " << pose.position.x << ", Y: " << pose.position.y << ")" << std::endl;
    // // std::cout << "New Pose - (X: " << new_pose.position.x << ", Y: " << new_pose.position.y << ")\n" << std::endl;

    // // theta_t = theta_t-1 + (alpha + (dtheta - alpha) + e1 + e2)
    // setOrientationFromYaw(new_pose, wrapToPi(particle_yaw + (rot1_ + rot2_) + rot1_e + rot2_e));


    // The following is basically what Dr. Gaskell had

    // Get particle yaw
    double particle_yaw = yawFromQuaternion(pose.orientation);

    // Sample from each distribution
    double sampledRot1 = std::normal_distribution<double>(rot1_, rot1_std_)(random_gen);
    double sampledRot2 = std::normal_distribution<double>(rot2_, rot2_std_)(random_gen);
    double sampledTrans = std::normal_distribution<double>(trans_, trans_std_)(random_gen);

    // Apply to the new sample
    new_pose.position.x += sampledTrans * cos(particle_yaw + sampledRot1);
    new_pose.position.y += sampledTrans * sin(particle_yaw + sampledRot1);
    setOrientationFromYaw(new_pose, wrapToPi(particle_yaw + sampledRot1 + sampledRot2));

    return new_pose;
}
