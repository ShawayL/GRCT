#pragma once

#include <vector>

namespace GRCT {

struct ClusterResult {
    int countX = 0;
    int countY = 0;
    int clusterCount = 0;
    std::vector<int> clusterIds;

    bool IsInBounds(int x, int y) const;
    int Index(int x, int y) const;
    int ClusterIdAt(int x, int y) const;
};

bool BuildClusterMap(
    const double* grid,
    int countX,
    int countY,
    double minZ,
    double maxZ,
    ClusterResult* outResult);

bool IsConnected(const ClusterResult& result, int x1, int y1, int x2, int y2);

}  // namespace GRCT
