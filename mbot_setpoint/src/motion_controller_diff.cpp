#include <algorithm>
#include <iostream>
#include <fstream>
#include <cmath>
#include <chrono>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "geometry_msgs/msg/pose2_d.hpp"
#include "nav_msgs/msg/odometry.hpp"
#include "mbot_setpoint/msg/pose2_d_array.hpp"
#include <rclcpp/qos.hpp>

// #define SAMPLE_RATE 100
// #define TIME_CONST 0.1

#define INFO(...) RCLCPP_INFO(get_logger(), __VA_ARGS__)
#define WARN(...) RCLCPP_WARN(get_logger(), __VA_ARGS__)
#define FATAL(...) RCLCPP_FATAL(get_logger(), __VA_ARGS__)

using std::placeholders::_1;
using namespace std::chrono_literals;

class DiffMotionController : public rclcpp::Node {
public:
    DiffMotionController() : Node("diff_motion_controller") {
        rclcpp::QoS odom_qos = rclcpp::SensorDataQoS();
        odom_subscriber_ = this->create_subscription<nav_msgs::msg::Odometry>(
            "/odom", odom_qos, std::bind(&DiffMotionController::odom_callback, this, _1));
        rclcpp::QoS goal_qos = rclcpp::QoS(10).transient_local();
        goal_subscriber_ = this->create_subscription<mbot_setpoint::msg::Pose2DArray>(
            "/goal_pose_array", goal_qos, std::bind(&DiffMotionController::goal_callback, this, _1));

        cmd_vel_publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);
        
        // Open log file
        log_file_.open("/home/mbot/mbot_labs_ws/src/mbot_setpoint/logs/pid_debug_log.csv");
            log_file_ << "time,distance_error,angle_error,lin_cmd,ang_cmd\n";
            log_file_.flush();


        // linLowPass_ = rc_filter_empty();
        // angLowPass_ = rc_filter_empty();

        // lin_filter_dt_ = 1.0 / SAMPLE_RATE;
        // ang_filter_dt_ = 1.0 / SAMPLE_RATE;

        // rc_filter_first_order_lowpass(&linLowPass_, lin_filter_dt, TIME_CONST);
        // rc_filter_first_order_lowpass(&angLowPass_, ang_filter_dt, TIME_CONST);

        timer_ = this->create_wall_timer(
            50ms, std::bind(&DiffMotionController::timer_callback, this));

        RCLCPP_INFO(this->get_logger(), "DiffMotionController initialized");
    }

    ~DiffMotionController() {
        if (log_file_.is_open()) {
            log_file_.close();
        }
    }

private:
    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr odom_subscriber_;
    rclcpp::Subscription<mbot_setpoint::msg::Pose2DArray>::SharedPtr goal_subscriber_;
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_vel_publisher_;
    rclcpp::TimerBase::SharedPtr timer_;

    std::ofstream log_file_;

    double current_x_ = 0.0;
    double current_y_ = 0.0;
    
    double current_theta_ = 0.0;

    double goal_x_ = 0.0;
    double goal_y_ = 0.0;
    double goal_theta_ = 0.0;
    bool goal_received_ = false;

    std::vector<geometry_msgs::msg::Pose2D> goal_queue_;

    double lin_error_sum_ = 0.0;
    double lin_error_last_ = 0.0;
    double ang_error_sum_ = 0.0;
    double ang_error_last_ = 0.0;

    // Low-Pass Filtering
    double lin_filtered_ = 0.0;
    double  ang_filtered_ = 0.0;
    // double lin_tau_ = 0.2;
    // double ang_tau_ = 0.1;
    double lin_tau_ = 0.15;
    double ang_tau_ = 0.15;
    double dt_ = 0.05; 


    void odom_callback(const nav_msgs::msg::Odometry::SharedPtr msg) {
        current_x_ = msg->pose.pose.position.x;
        current_y_ = msg->pose.pose.position.y;

        double siny_cosp = 2 * (msg->pose.pose.orientation.w * msg->pose.pose.orientation.z +
                                msg->pose.pose.orientation.x * msg->pose.pose.orientation.y);
        double cosy_cosp = 1 - 2 * (msg->pose.pose.orientation.y * msg->pose.pose.orientation.y +
                                    msg->pose.pose.orientation.z * msg->pose.pose.orientation.z);
        current_theta_ = std::atan2(siny_cosp, cosy_cosp);
                
    }

    void goal_callback(const mbot_setpoint::msg::Pose2DArray::SharedPtr msg) {
        // Clear old goals and fill queue with new ones
        goal_queue_.clear();
        for (const auto &pose : msg->poses) {
            goal_queue_.push_back(pose);
        }
        RCLCPP_INFO(this->get_logger(), "Received %zu goals", msg->poses.size());

        // Load the first goal
        if (!goal_queue_.empty()) {
            geometry_msgs::msg::Pose2D first = goal_queue_.front();
            goal_queue_.erase(goal_queue_.begin());
            goal_x_ = first.x;
            goal_y_ = first.y;
            goal_theta_ = first.theta;
            goal_received_ = true;
        }
    }

    double low_pass_filter(double input, double &prev_output, double tau, double dt) {
        double alpha = dt / (tau + dt);
        double output = alpha * input + (1.0 - alpha) * prev_output;
        prev_output = output;
        return output;
    }
        
    void timer_callback() {
        if (!goal_received_) return;

        static rclcpp::Time t0;
        if (t0.nanoseconds() == 0) t0 = this->now();

        // Calculate errors
        double dx = goal_x_ - current_x_;
        double dy = goal_y_ - current_y_;
        double distance = std::sqrt(dx * dx + dy * dy);
        double target_angle = std::atan2(dy, dx);
        double angle_error = normalize_angle(target_angle - current_theta_);

        // Signed errors for logging (relative to heading)
        double heading_dx = std::cos(current_theta_);
        double heading_dy = std::sin(current_theta_);
        double signed_distance_error = dx * heading_dx + dy * heading_dy;
        double signed_angle_error = angle_error;

        // PID gains
        // TODO #4: Tune these gains for better performance
        double Kp_lin = 0.25;
        double Kd_lin = 0.1;
        double Kp_ang = 0.5;
        double Kd_ang = 0.1; 
        double dist_thresh = 0.04;
        double angle_thresh = 0.05;

        geometry_msgs::msg::Twist cmd;

        // INFO("Odometry Pose - (X, Y, w): (%f, %f, %f)", current_x_, current_y_, current_theta_);

        // STATE 1: Rotate towards goal
        if (distance > dist_thresh && std::fabs(angle_error) > angle_thresh) {
            // TODO #1: Implement the rotation state
            cmd.linear.x = 0.0;
            cmd.angular.z = (Kp_ang * angle_error) +  (Kd_ang * angle_error/dt_);
        }
        // STATE 2: Translate to goal
        else if (distance > dist_thresh) {
            // TODO #2: Implement the translation state
            cmd.linear.x = Kp_lin * distance + Kd_lin * (distance/dt_);
            cmd.angular.z = (Kp_lin * angle_error) +  (Kd_lin * angle_error/dt_);
        }
        // STATE 3: Rotate to final orientation
        else {
            angle_error = normalize_angle(goal_theta_ - current_theta_);
            signed_angle_error = angle_error;

            if (std::fabs(angle_error) > angle_thresh) {
                // TODO #3: Implement the final orientation state
                cmd.linear.x = 0.0;
                cmd.angular.z = (Kp_ang * angle_error) +  (Kd_ang * angle_error/dt_);

            } else {

                RCLCPP_INFO(this->get_logger(), "Goal reached.");

                // Load next goal
                if (!goal_queue_.empty()) {
                    geometry_msgs::msg::Pose2D next = goal_queue_.front();
                    goal_queue_.erase(goal_queue_.begin());
                    goal_x_ = next.x;
                    goal_y_ = next.y;
                    goal_theta_ = next.theta;
                    RCLCPP_INFO(this->get_logger(), "Next goal: (%.2f, %.2f, %.2f)", goal_x_, goal_y_, goal_theta_);
                } else {
                    goal_received_ = false;

                    // Goal complete
                    cmd.linear.x = 0.0;
                    cmd.angular.z = 0.0;

                }
            }

            // cmd.linear.x = rc_filter_march(&linLowPass_, cmd.linear.x);
            // cmd.angular.z = rc_filter_march(&angLowPass_, cmd.angular.z);

        }

        // Safety limits
        // cmd.linear.x = std::clamp(cmd.linear.x, -0.3, 0.3);
        // cmd.angular.z = std::clamp(cmd.angular.z, -1.0, 1.0);
        cmd.linear.x = std::clamp(cmd.linear.x, -0.2, 0.2);
        cmd.angular.z = std::clamp(cmd.angular.z, -3.14/4, 3.14/4);
        // cmd.linear.x = std::clamp(cmd.linear.x, -0.6, 0.6);
        // cmd.angular.z = std::clamp(cmd.angular.z, -3.14/1, 3.14/1);

        cmd.linear.x = low_pass_filter(cmd.linear.x, lin_filtered_, lin_tau_, dt_);
        cmd.angular.z = low_pass_filter(cmd.angular.z, ang_filtered_, ang_tau_, dt_);

        cmd_vel_publisher_->publish(cmd);

        // Log
        rclcpp::Time now = this->now();
        log_file_ << (now - t0).seconds() << ","
                  << signed_distance_error << ","
                  << signed_angle_error << ","
                  << cmd.linear.x << ","
                  << cmd.angular.z << "\n";

        static int log_count = 0;
        if (++log_count % 10 == 0) log_file_.flush();
    }

    // void timer_callback() {
    //     if (!goal_received_) return;

    //     static rclcpp::Time t0;
    //     if (t0.nanoseconds() == 0) t0 = this->now();

    //     // Calculate errors
    //     double dx = goal_x_ - current_x_;
    //     double dy = goal_y_ - current_y_;
    //     double distance = std::sqrt(dx * dx + dy * dy);
    //     double target_angle = std::atan2(dy, dx);
    //     double alpha = normalize_angle(target_angle - current_theta_);
    //     double beta = normalize_angle(goal_theta_ - current_theta_);

    //     // Signed errors for logging (relative to heading)
    //     double heading_dx = std::cos(current_theta_);
    //     double heading_dy = std::sin(current_theta_);
    //     double signed_distance_error = dx * heading_dx + dy * heading_dy;

    //     // PID gains
    //     // TODO #4: Tune these gains for better performance
    //     double Kp_lin = 0.5; 
    //     double Kp_alpha = 1.5; 
    //     double Kp_beta = -0.6; 
    //     double dist_thresh = 0.05;
    //     double angle_thresh = 0.1;

    //     geometry_msgs::msg::Twist cmd;

    //     // STATE 1: Go to goal
    //     if (distance > dist_thresh) {
    //         cmd.linear.x = Kp_lin * distance;
    //         cmd.angular.z = Kp_alpha * alpha + Kp_beta * beta;
    //     }
    //     // STATE 2: Rotate to final orientation
    //     else {
    //         if (std::fabs(beta) > angle_thresh) {
    //             cmd.linear.x = 0.0;
    //             cmd.angular.z = Kp_beta * beta;

    //         } else {
    //             // Goal complete
    //             cmd.linear.x = 0.0;
    //             cmd.angular.z = 0.0;

    //             RCLCPP_INFO(this->get_logger(), "Goal reached.");

    //             // Load next goal
    //             if (!goal_queue_.empty()) {
    //                 geometry_msgs::msg::Pose2D next = goal_queue_.front();
    //                 goal_queue_.erase(goal_queue_.begin());
    //                 goal_x_ = next.x;
    //                 goal_y_ = next.y;
    //                 goal_theta_ = next.theta;
    //                 RCLCPP_INFO(this->get_logger(), "Next goal: (%.2f, %.2f, %.2f)", goal_x_, goal_y_, goal_theta_);
    //             } else {
    //                 goal_received_ = false;
    //             }
    //         }
    //     }

    //     // Safety limits
    //     cmd.linear.x = std::clamp(cmd.linear.x, -0.3, 0.3);
    //     cmd.angular.z = std::clamp(cmd.angular.z, -1.0, 1.0);
    //     cmd_vel_publisher_->publish(cmd);

    //     // Log
    //     rclcpp::Time now = this->now();
    //     log_file_ << (now - t0).seconds() << ","
    //               << signed_distance_error << ","
    //               << beta << ","
    //               << cmd.linear.x << ","
    //               << cmd.angular.z << "\n";

    //     static int log_count = 0;
    //     if (++log_count % 10 == 0) log_file_.flush();
    // }
        
    double normalize_angle(double angle) {
        while (angle > M_PI) angle -= 2 * M_PI;
        while (angle < -M_PI) angle += 2 * M_PI;
        return angle;
    }
};

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<DiffMotionController>());
    rclcpp::shutdown();
    return 0;
}
