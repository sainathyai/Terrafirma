#include "point_cloud.h"

PointCloud::PointCloud() : roverID_(0), timestamp_(0.0) {
}

PointCloud::PointCloud(int roverID, double timestamp) 
    : roverID_(roverID), timestamp_(timestamp) {
}

PointCloud::~PointCloud() {
}

void PointCloud::addPoints(const std::vector<LidarPoint>& points) {
    points_.reserve(points_.size() + points.size());
    for (const auto& p : points) {
        points_.emplace_back(p.x, p.y, p.z);
    }
}

void PointCloud::addPoint(const glm::vec3& point) {
    points_.push_back(point);
}

void PointCloud::clear() {
    points_.clear();
}

