#include "obstacle_distance_grid.hpp"
#include <limits>
#include <cmath>

ObstacleDistanceGrid::ObstacleDistanceGrid()
: width_(0), height_(0), resolution_(0.05f)
{}

void ObstacleDistanceGrid::computeDistFromMap(const nav_msgs::msg::OccupancyGrid &map)
{
    width_ = map.info.width;
    height_ = map.info.height;
    resolution_ = map.info.resolution;
    origin_ = map.info.origin;

    occupancy_ = map.data;
    distances_.assign(width_ * height_, std::numeric_limits<float>::max());

    computeDistances();
}

bool ObstacleDistanceGrid::isCellInGrid(int x, int y) const
{
    return (x >= 0 && x < width_ && y >= 0 && y < height_);
}

float ObstacleDistanceGrid::getDistance(int x, int y) const
{
    if (!isCellInGrid(x, y)) return std::numeric_limits<float>::max();
    return distances_[y * width_ + x];
}

int8_t ObstacleDistanceGrid::getOccupancy(int x, int y) const
{
    if (!isCellInGrid(x, y)) return -1;  // unknown if out of bounds
    return occupancy_[y * width_ + x];
}

static inline void edt1d_squared(const std::vector<float>& f, std::vector<float>& d)
{
    // Felzenszwalb & Huttenlocher 1D squared distance transform
    const int n = static_cast<int>(f.size());
    d.resize(n);

    std::vector<int> v(n);        // locations of parabolas in lower envelope
    std::vector<float> z(n + 1);  // locations of boundaries between parabolas

    int k = 0;                    // number of parabolas - 1 (current envelope top)
    v[0] = 0;
    z[0] = -std::numeric_limits<float>::infinity();
    z[1] =  std::numeric_limits<float>::infinity();

    // Compute lower envelope
    for (int q = 1; q < n; ++q) {
        float s;
        // Find intersection with current top of envelope; pop while new is better
        while (true) {
            // intersection of parabolas from v[k] and q
            s = ((f[q] + q * q) - (f[v[k]] + v[k] * v[k])) / (2.0f * (q - v[k]));
            if (s > z[k]) break;
            if (--k < 0) break; // safety (shouldn't trigger in correct algorithm)
        }
        ++k;
        v[k] = q;
        z[k] = s;
        z[k + 1] = std::numeric_limits<float>::infinity();
    }

    // Evaluate squared distances from envelope
    int kk = 0;
    for (int q = 0; q < n; ++q) {
        while (z[kk + 1] < q) ++kk;
        float dx = static_cast<float>(q - v[kk]);
        d[q] = dx * dx + f[v[kk]];
    }
}

void ObstacleDistanceGrid::computeDistances()
{
    // std::queue<GridCell> queue;

    // TODO: Compute distances to nearest obstacle for each cell, then fill distances_ vector
    // occupancy_ is 1D array representing 2D grid
    // distances_ is also 1D array representing 2D grid
    // later we will use dist_grid_ in sensor model to compare expected vs actual measurements

    // Initialize queue with all occupied cells
    // for (int y = 0; y < height_; ++y) {
    //     for (int x = 0; x < width_; ++x) {
    //         int idx = y * width_ + x;
    //         if (occupancy_[idx] >= 50) {
    //             distances_[idx] = 0.0f;
    //             queue.emplace(x, y);
    //         }
    //     }
    // }

    // How would you implement the rest of the distance computation here? BFS is a common approach.
    const int W = width_;
    const int H = height_;
    if (W <= 0 || H <= 0) {
        distances_.clear();
        return;
    }

    const float INF = 1e20f; // sufficiently large
    distances_.assign(W * H, INF);

    // Temporary buffer to hold per-row squared distances
    std::vector<float> tmp(W * H, INF);

    // --- Pass 1: rows (horizontal) ---
    std::vector<float> f_row, d_row;
    f_row.resize(W);

    for (int y = 0; y < H; ++y) {
        // Build unary cost: 0 at obstacles, INF elsewhere
        for (int x = 0; x < W; ++x) {
            const int idx = y * W + x;
            bool is_obstacle = (occupancy_[idx] >= 50 || occupancy_[idx] == -1);
            f_row[x] = is_obstacle ? 0.0f : INF;
        }

        // 1D squared distance transform along the row
        edt1d_squared(f_row, d_row);

        // Store row result
        for (int x = 0; x < W; ++x) {
            tmp[y * W + x] = d_row[x];
        }
    }

    // --- Pass 2: columns (vertical) ---
    std::vector<float> f_col, d_col;
    f_col.resize(H);

    for (int x = 0; x < W; ++x) {
        // Column input is the squared horizontal distances from pass 1
        for (int y = 0; y < H; ++y) {
            f_col[y] = tmp[y * W + x];
        }

        // 1D squared distance transform along the column
        edt1d_squared(f_col, d_col);

        // Final Euclidean distance = sqrt(horizontal^2 + vertical^2)
        for (int y = 0; y < H; ++y) {
            const int idx = y * W + x;
            distances_[idx] = std::sqrt(std::max(0.0f, d_col[y]));
        }
    }

    // If you have a grid resolution (meters per cell), multiply here:
    for (float& v : distances_) v = v * resolution_;  // (if you kept squared)
    // (We already took sqrt above; if you want meters: for (auto& v: distances_) v *= res;)
}

