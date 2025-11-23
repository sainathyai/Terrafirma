#ifndef POINT_CLOUD_H
#define POINT_CLOUD_H

#include "../network/packet_types.h"
#include <vector>
#include <glm/glm.hpp>

class PointCloud {
public:
    PointCloud();
    PointCloud(int roverID, double timestamp);
    ~PointCloud();

    // Add points
    void addPoints(const std::vector<LidarPoint>& points);
    void addPoint(const glm::vec3& point);

    // Get points
    const std::vector<glm::vec3>& getPoints() const { return points_; }
    size_t size() const { return points_.size(); }

    // Metadata
    int getRoverID() const { return roverID_; }
    double getTimestamp() const { return timestamp_; }
    void setTimestamp(double timestamp) { timestamp_ = timestamp; }

    // Clear
    void clear();

private:
    int roverID_;
    double timestamp_;
    std::vector<glm::vec3> points_;
};

#endif // POINT_CLOUD_H

