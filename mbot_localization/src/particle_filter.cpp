#include "particle_filter.hpp"
#include "localization_utils.hpp"

#include <algorithm>
#include <numeric>
#include <random>
#include <cmath>
#include <iostream>

#include <chrono>
#include "rclcpp/rclcpp.hpp"

using namespace mbot_localization;

// Constructor
ParticleFilter::ParticleFilter()
: num_particles_(NUM_PARTICLES),
  action_model_(),
  sensor_model_()
{
    particle_cloud_.particles.resize(num_particles_);

    std::random_device seed_source;
    random_gen = std::mt19937(seed_source());
}

void ParticleFilter::initializeAtPose(const geometry_msgs::msg::Pose& pose)
{
    const double w = 1.0 / static_cast<double>(num_particles_);
    for (auto& p : particle_cloud_.particles) {
        p.pose   = pose;
        p.weight = w;
    }
    pose_estimate_ = pose;
}

// Main update cycle
geometry_msgs::msg::Pose ParticleFilter::update(const nav_msgs::msg::Odometry&     odom,
                                                const sensor_msgs::msg::LaserScan& scan,
                                                const ObstacleDistanceGrid&        dist_grid)
{
    auto start = std::chrono::steady_clock::now();
    // TODO #1: Implement processOdometry - check action_model.cpp
    // IMPLEMENTED
    bool moved = action_model_.processOdometry(odom);


    // don't we want to avoid resampling if we haven't moved?(I added this line instead of the other)
    nav2_msgs::msg::ParticleCloud resampled_particles = systematicResample();
    // nav2_msgs::msg::ParticleCloud resampled_particles = moved ? systematicResample() : particle_cloud_;
    nav2_msgs::msg::ParticleCloud prior = moved ? propagate(resampled_particles) : resampled_particles;
    particle_cloud_ = weightParticles(prior, scan, dist_grid);
    pose_estimate_ = computeBestEstimate(particle_cloud_);

    auto end = std::chrono::steady_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    RCLCPP_INFO(rclcpp::get_logger("ParticleFilter"), "Particle filter update took %f seconds.", elapsed.count());

    return pose_estimate_;
}

nav2_msgs::msg::ParticleCloud ParticleFilter::systematicResample() const
{
    // TODO #2: Resample the particles
    nav2_msgs::msg::ParticleCloud resampled;

    resampled.particles.reserve(num_particles_);
    nav2_msgs::msg::ParticleCloud pCloud = particle_cloud_;

    // Ensure that the particle weights are normalized
    double wSum = 0;
    for(int idx = 0; idx < num_particles_; idx++)
    {
        wSum += pCloud.particles[idx].weight;   
    }
    for(int idx = 0; idx < num_particles_; idx++)
    {
        pCloud.particles[idx].weight = pCloud.particles[idx].weight / wSum;
    }

    // Initialize stuff
    double M_inv = 1.0/num_particles_;
    double r = std::uniform_real_distribution<double>(0.0, M_inv)(random_gen);
    double c = pCloud.particles[0].weight;
    int i = 0;

    for(int m = 0; m < num_particles_; m++)
    {
        double U = r + (m) * M_inv;

        while(U > c)
        {
            i++;
            c += pCloud.particles[i].weight;
        }
        resampled.particles.push_back(pCloud.particles[i]);
    }

    // Put weights back to a uniform distribution
    for(int idx = 0; idx < num_particles_; idx++)
    {
        resampled.particles[idx].weight = 1.0/num_particles_;
    }
    
    return resampled;
}

// Propagate each particle through ActionModel
nav2_msgs::msg::ParticleCloud ParticleFilter::propagate(const nav2_msgs::msg::ParticleCloud& resampled_particles)
{
    nav2_msgs::msg::ParticleCloud prior;
    prior.particles.reserve(num_particles_);

    for (const auto& particle : resampled_particles.particles) {
        nav2_msgs::msg::Particle q = particle;
        // TODO #3: Propagate each resampled particles through the action model
        // Implement propagateParticle function in action_model.cpp
        // IMPLEMENTED
        q.pose = action_model_.propagateParticle(particle.pose);
        prior.particles.push_back(std::move(q));
    }
    return prior;
}

// Weight each particle with SensorModel
nav2_msgs::msg::ParticleCloud ParticleFilter::weightParticles(const nav2_msgs::msg::ParticleCloud& prior,
                                                                const sensor_msgs::msg::LaserScan& scan,
                                                                const ObstacleDistanceGrid& dist_grid) const
{
    nav2_msgs::msg::ParticleCloud posterior = prior;
    double sum_w = 0.0;

    for (auto& p : posterior.particles) {
        // TODO #4: Weight the particles using the sensor model
        // Implement likelihood function in sensor_model.cpp
        p.weight = sensor_model_.likelihood(p.pose, scan, dist_grid);
        sum_w   += p.weight;
    }

    // Avoid division by zero
    if (sum_w <= 0.0) {
        const double w = 1.0 / static_cast<double>(num_particles_);
        for (auto& p : posterior.particles) p.weight = w;
        return posterior;
    }

    // Normalize
    for (auto& p : posterior.particles) p.weight /= sum_w;

    return posterior;
}

// Function to compare particles as greater or less than based on their assigned weight
bool compare(nav2_msgs::msg::Particle a, nav2_msgs::msg::Particle b)
{
    return a.weight > b.weight;
}

// Compute pose estimate
geometry_msgs::msg::Pose ParticleFilter::computeBestEstimate(const nav2_msgs::msg::ParticleCloud& cloud) const
{
    double x=0.0, y=0.0, cos_sum=0.0, sin_sum=0.0;

    geometry_msgs::msg::Pose est;

    double weightSum = 0;
    for(auto& p : cloud.particles)
    {
        x += p.weight * p.pose.position.x;
        y += p.weight * p.pose.position.y;
        sin_sum += p.weight * sin(yawFromQuaternion(p.pose.orientation));
        cos_sum += p.weight * cos(yawFromQuaternion(p.pose.orientation));
        weightSum += p.weight;
    }

    // TODO #5: Compute the best estimate pose
    // Fill in x, y, cos_sum, sin_sum
    est.position.x = x / weightSum;
    est.position.y = y / weightSum;
    sin_sum /= weightSum;
    cos_sum /= weightSum;
    est.position.z = 0.0;
    setOrientationFromYaw(est, std::atan2(sin_sum, cos_sum));
    return est;
}
