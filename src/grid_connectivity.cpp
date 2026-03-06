#include "grct/grid_connectivity.h"

#include <array>
#include <cstdint>
#include <limits>
#include <queue>

namespace GRCT {

bool ClusterResult::IsInBounds(int x, int y) const {
    return x >= 0 && x < countX && y >= 0 && y < countY;
}

int ClusterResult::Index(int x, int y) const {
    return y * countX + x;
}

int ClusterResult::ClusterIdAt(int x, int y) const {
    if (!IsInBounds(x, y)) {
        return -1;
    }
    return clusterIds[Index(x, y)];
}

bool BuildClusterMap(
    const double* grid,
    int countX,
    int countY,
    double minZ,
    double maxZ,
    ClusterResult* outResult) {
    if (outResult == nullptr || grid == nullptr || countX <= 0 || countY <= 0 || minZ > maxZ) {
        return false;
    }

    const std::int64_t totalCells64 = static_cast<std::int64_t>(countX) * static_cast<std::int64_t>(countY);
    if (totalCells64 > static_cast<std::int64_t>(std::numeric_limits<int>::max())) {
        return false;
    }

    const int totalCells = static_cast<int>(totalCells64);
    ClusterResult result;
    result.countX = countX;
    result.countY = countY;
    result.clusterIds.assign(static_cast<size_t>(totalCells), -1);

    constexpr std::array<int, 8> kDx = {-1, 0, 1, -1, 1, -1, 0, 1};
    constexpr std::array<int, 8> kDy = {-1, -1, -1, 0, 0, 1, 1, 1};

    for (int y = 0; y < countY; ++y) {
        for (int x = 0; x < countX; ++x) {
            const int index = y * countX + x;
            if (result.clusterIds[index] != -1) {
                continue;
            }

            const double value = grid[index];
            if (value < minZ || value > maxZ) {
                continue;
            }

            const int clusterId = result.clusterCount;
            std::queue<int> toVisit;
            result.clusterIds[index] = clusterId;
            toVisit.push(index);

            while (!toVisit.empty()) {
                const int currentIndex = toVisit.front();
                toVisit.pop();

                const int cx = currentIndex % countX;
                const int cy = currentIndex / countX;

                for (size_t i = 0; i < kDx.size(); ++i) {
                    const int nx = cx + kDx[i];
                    const int ny = cy + kDy[i];
                    if (nx < 0 || nx >= countX || ny < 0 || ny >= countY) {
                        continue;
                    }

                    const int neighborIndex = ny * countX + nx;
                    if (result.clusterIds[neighborIndex] != -1) {
                        continue;
                    }

                    const double neighborValue = grid[neighborIndex];
                    if (neighborValue < minZ || neighborValue > maxZ) {
                        continue;
                    }

                    result.clusterIds[neighborIndex] = clusterId;
                    toVisit.push(neighborIndex);
                }
            }

            ++result.clusterCount;
        }
    }

    *outResult = result;
    return true;
}

bool IsConnected(const ClusterResult& result, int x1, int y1, int x2, int y2) {
    if (!result.IsInBounds(x1, y1) || !result.IsInBounds(x2, y2)) {
        return false;
    }

    const int id1 = result.ClusterIdAt(x1, y1);
    const int id2 = result.ClusterIdAt(x2, y2);
    if (id1 < 0 || id2 < 0) {
        return false;
    }

    return id1 == id2;
}

}  // namespace GRCT
