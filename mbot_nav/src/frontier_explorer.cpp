#include "frontier_explorer.hpp"
#include <queue>
#include <limits>
#include "rclcpp/rclcpp.hpp"
#include <utility>

#define INFO(...) RCLCPP_INFO(rclcpp::get_logger("frontier_explorer"), __VA_ARGS__)
#define WARN(...) RCLCPP_WARN(rclcpp::get_logger("frontier_explorer"), __VA_ARGS__)
#define FATAL(...) RCLCPP_FATAL(rclcpp::get_logger("frontier_explorer"), __VA_ARGS__)

namespace mbot_nav
{

FrontierExplorer::FrontierExplorer()
{
}

std::optional<geometry_msgs::msg::Pose2D> FrontierExplorer::selectGoal(
    const geometry_msgs::msg::Pose2D &robot_pose,
    const ObstacleDistanceGrid &dist_grid)
{
    // Convert robot pose to grid coordinates
    int robot_gx = static_cast<int>((robot_pose.x - dist_grid.getOrigin().position.x) / dist_grid.getResolution());
    int robot_gy = static_cast<int>((robot_pose.y - dist_grid.getOrigin().position.y) / dist_grid.getResolution());

    // Detect frontier cells
    auto raw_frontiers = detectFrontiers(robot_gx, robot_gy, dist_grid);

    if (raw_frontiers.empty()) {
        RCLCPP_INFO(rclcpp::get_logger("frontier_explorer"), "No frontiers found");
        return std::nullopt;
    }

    // Filter frontiers by clearance
    // TODO #4: tune the parameter goal_clearance
    std::vector<geometry_msgs::msg::Point> clearance_filtered;
    for (const auto& point : raw_frontiers) {
        int gx = static_cast<int>((point.x - dist_grid.getOrigin().position.x) / dist_grid.getResolution());
        int gy = static_cast<int>((point.y - dist_grid.getOrigin().position.y) / dist_grid.getResolution());

        if (dist_grid.isCellInGrid(gx, gy) &&
            dist_grid.getDistance(gx, gy) >= goal_clearance) {
            clearance_filtered.push_back(point);
        }
    }

    if (clearance_filtered.empty()) {
        RCLCPP_WARN(rclcpp::get_logger("frontier_explorer"),
                    "No frontiers with sufficient clearance.");
        return std::nullopt;
    }

    auto clustered = clusterFrontiers(clearance_filtered, dist_grid);

    // Pick the closest frontier cluster
    double closest_distance = std::numeric_limits<double>::max();
    geometry_msgs::msg::Point best_frontier;

    for (const auto& centroid : clustered) {
        double dx = centroid.x - robot_pose.x;
        double dy = centroid.y - robot_pose.y;
        double distance = std::sqrt(dx * dx + dy * dy);

        // Skip if too close to robot
        // TODO #5: tune the paramter min_frontier_distance
        if (distance < min_frontier_distance) {
            continue;
        }

        if (distance < closest_distance) {
            closest_distance = distance;
            best_frontier = centroid;
        }
    }

    // Check if we found a valid frontier
    if (closest_distance == std::numeric_limits<double>::max()) {
        RCLCPP_INFO(rclcpp::get_logger("frontier_explorer"), "No valid frontiers (all too close)");
        return std::nullopt;
    }

    // Calculate heading toward the frontier
    double dx = best_frontier.x - robot_pose.x;
    double dy = best_frontier.y - robot_pose.y;
    double approach_angle = std::atan2(dy, dx);

    geometry_msgs::msg::Pose2D goal;
    goal.x = best_frontier.x;
    goal.y = best_frontier.y;
    goal.theta = approach_angle;

    return goal;
}

std::vector<geometry_msgs::msg::Point> FrontierExplorer::detectFrontiers(
    int robot_gx, int robot_gy,
    const ObstacleDistanceGrid &dist_grid)
{
    int width = dist_grid.getWidth();
    int height = dist_grid.getHeight();
    std::vector<geometry_msgs::msg::Point> frontier_points;

    // TODO #1: find all the frontier_points
    //  utilize the function isFrontierCell to check if cell is a frontier
    //  utilize the function gridToWorld to convert grid coordinates to world
    for (int x = 0; x < width; x++) {
        for (int y = 0; y < height; y++) {
            if (isFrontierCell(x, y, dist_grid)) {
                geometry_msgs::msg::Point p = gridToWorld(x, y, dist_grid);
                frontier_points.push_back(p);
            }
        }
    }

    INFO("Detected %zu raw frontiers!", frontier_points.size());

    return frontier_points;
}



std::vector<geometry_msgs::msg::Point> FrontierExplorer::clusterFrontiers(
    const std::vector<geometry_msgs::msg::Point> &frontiers,
    const ObstacleDistanceGrid &dist_grid)
{

    std::vector<geometry_msgs::msg::Point> frontierGrid;

    for(geometry_msgs::msg::Point p : frontiers)
    {
        frontierGrid.push_back(worldToGrid(p, dist_grid));
    }

    std::vector<geometry_msgs::msg::Point> unclustered = frontierGrid;
    std::vector<geometry_msgs::msg::Point> clustered;

    while(unclustered.size() > 0)
    {
        geometry_msgs::msg::Point p = unclustered.front();
        std::vector<geometry_msgs::msg::Point> cluster = findCluster(p, dist_grid);
        for(size_t i = 0; i < cluster.size(); i++)
        {
            unclustered.erase(find(unclustered.begin(), unclustered.end(), cluster[i]));
            if (cluster.size() == 0) {
                clustered.push_back(gridToWorld(p.x, p.y, dist_grid));
            } else {
                double sum_x = 0.0;
                double sum_y = 0.0;
                for(size_t j = 0; j < cluster.size(); j++)
                {
                    geometry_msgs::msg::Point centroid_j = gridToWorld(cluster[j].x, cluster[j].y, dist_grid);
                    sum_x += centroid_j.x;
                    sum_y += centroid_j.y;
                }
                geometry_msgs::msg::Point centroid;
                centroid.x = sum_x / cluster.size();
                centroid.y = sum_y / cluster.size();
                centroid.z = 0.0;
                
                clustered.push_back(centroid);
            }
        }

    }

    return clustered;



    // // TODO #3: cluster the frontiers nearby
    // //  Hint: when frontiers are all clustered together,
    // //  we can calculate a centroid within a distance
    // //  utilize the parameters in the header file => frontier_cluster_distance
    // INFO("Sanity check!");
    // if (frontiers.empty()) return clustered;
    // INFO("Sanity check 2!");
    // const double cluster_dist = frontier_cluster_distance;

    // std::vector<bool> used(frontiers.size(), false);
    // for (size_t i = 0; i < frontiers.size(); i++) {
    //     if (used[i]) continue;

    //     double sum_x = 0.0;
    //     double sum_y = 0.0;
    //     double count = 0.0;

    //     for (size_t j = i; j < frontiers.size(); j++) {
    //         if (used[j]) continue;
    //         double dx = frontiers[j].x - frontiers[i].x;
    //         double dy = frontiers[j].y - frontiers[i].y;
    //         double d = std::hypot(dx, dy);
    //         if (d <= cluster_dist) {
    //             used[j] = true;
    //             sum_x += frontiers[j].x;
    //             sum_y += frontiers[j].y;
    //             count++;
    //         }
    //     }

    //     if (count == 0) {
    //         clustered.push_back(frontiers[i]);
    //     } else {
    //         geometry_msgs::msg::Point centroid;
    //         centroid.x = sum_x / count;
    //         centroid.y = sum_y / count;
    //         centroid.z = 0.0;
    //         clustered.push_back(centroid);
    //     }
    // }

    // INFO("Number of frontier points: %zu", clustered.size());
    // return clustered;
}

std::vector<geometry_msgs::msg::Point> FrontierExplorer::findCluster(geometry_msgs::msg::Point p, const ObstacleDistanceGrid grid)
{
    std::unordered_set<std::pair<int, int>, PairHash> visited; 
    std::queue<std::pair<int, int>> queue;
    std::vector<geometry_msgs::msg::Point> cluster;

    std::pair<int, int> firstPoint;
    firstPoint.first = p.x;
    firstPoint.second = p.y;

    queue.push(firstPoint);

    const int dx[8] = {1, -1, 0, 0,  1,  1, -1, -1};
    const int dy[8] = {0, 0, 1, -1,  1, -1,  1, -1};

    // As long as there is more to search
    while(queue.size() > 0)
    {
        // Grab next point and mark as visited
        std::pair<int, int> currPoint = queue.front();
        queue.pop();
        visited.insert(currPoint);

        // Loop through its neighbors
        for(size_t i = 0; i < std::size(dx); i++)
        {
            int nx = currPoint.first + dx[i];
            int ny = currPoint.second + dy[i];

            std::pair<int, int> neighPoint;
            neighPoint.first = nx;
            neighPoint.second = ny;
            
            // If a neighbor is a frontier point and hasn't been visited, add it to the queue
            if(isFrontierCell(nx, ny, grid) && visited.find(neighPoint) == visited.end())
            {
                queue.push(neighPoint);
            }
        }
    }

    // Convert pairs back to Point messages
    for(std::pair<int, int> pair : visited)
    {
        geometry_msgs::msg::Point tempPoint;
        tempPoint.x = pair.first;
        tempPoint.y = pair.second;
        cluster.push_back(tempPoint);
    }

    return cluster;
}


bool FrontierExplorer::isFrontierCell(int x, int y, const ObstacleDistanceGrid &dist_grid)
{
    // Must be in bounds
    if (!dist_grid.isCellInGrid(x, y)) {
        return false;
    }

    // Must be a free cell (occupancy = 0)
    if (dist_grid.getOccupancy(x, y) > 50) {
        return false;
    }

    // TODO #2: what else to define a frontier cell?
    const int dx[8] = {1, -1, 0, 0,  1,  1, -1, -1};
    const int dy[8] = {0, 0, 1, -1,  1, -1,  1, -1};

    for (int i = 0; i < 8; i++) {
        int nx = x + dx[i];
        int ny = y + dy[i];
        if (!dist_grid.isCellInGrid(nx, ny)) continue;
        int occ = dist_grid.getOccupancy(nx, ny);
        if (occ == -1) {
            return true;
        }
    }

    return false;
}

geometry_msgs::msg::Point FrontierExplorer::gridToWorld(
    int x, int y,
    const ObstacleDistanceGrid &dist_grid)
{
    geometry_msgs::msg::Point pt;
    pt.x = dist_grid.getOrigin().position.x + (x + 0.5) * dist_grid.getResolution();
    pt.y = dist_grid.getOrigin().position.y + (y + 0.5) * dist_grid.getResolution();
    pt.z = 0.0;
    return pt;
}

geometry_msgs::msg::Point FrontierExplorer::worldToGrid(
    geometry_msgs::msg::Point pt,
    const ObstacleDistanceGrid &dist_grid)
{
    geometry_msgs::msg::Point grid_pt;
    grid_pt.x = ((pt.x - dist_grid.getOrigin().position.x) / dist_grid.getResolution()) - 0.5;
    grid_pt.y = ((pt.y - dist_grid.getOrigin().position.y) / dist_grid.getResolution()) - 0.5;
    grid_pt.z = 0;
    return grid_pt;
}

// std::vector<std::pair<int, int>> FrontierExplorer::buildCluster()



} // namespace mbot_nav
