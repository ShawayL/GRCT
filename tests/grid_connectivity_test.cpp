#include <gtest/gtest.h>

#include "grct/grid_connectivity.h"

#include <array>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

const char* kAnsiReset = "\x1b[0m";
const char* kAnsiRed = "\x1b[31m";
const char* kAnsiGreen = "\x1b[32m";

std::string WrapWithColor(const std::string& text, const std::string& colorCode) {
    return colorCode + text + kAnsiReset;
}

std::string ClusterColorCode(int clusterId) {
    if (clusterId < 0) {
        return kAnsiRed;
    }

    // Bright, high-contrast palette that avoids red and very dark colors.
    // Colors are intentionally spaced across green/cyan/blue/yellow ranges.
    static const std::array<std::array<int, 3>, 14> kClusterPalette = {{
        {{0, 170, 255}},   // bright blue
        {{255, 235, 80}},  // bright yellow
        {{0, 235, 150}},   // vivid spring green
        {{0, 225, 255}},   // bright cyan
        {{120, 255, 90}},  // bright lime
        {{90, 190, 255}},  // light azure
        {{170, 255, 100}}, // yellow-green
        {{80, 255, 220}},  // aqua
        {{140, 220, 255}}, // sky blue
        {{210, 255, 120}}, // pale lime
        {{120, 255, 255}}, // light cyan
        {{70, 210, 120}},  // medium bright green
        {{190, 240, 110}}, // light olive green
        {{60, 200, 255}},  // ocean blue
    }};

    const std::array<int, 3>& rgb =
        kClusterPalette[static_cast<size_t>(clusterId) % kClusterPalette.size()];

    std::ostringstream code;
    code << "\x1b[38;2;" << rgb[0] << ";" << rgb[1] << ";" << rgb[2] << "m";
    return code.str();
}

std::string RenderInputGrid(
    const double* grid,
    int countX,
    int countY,
    double minZ,
    double maxZ) {
    std::ostringstream oss;
    oss << "Input Grid (minZ=" << minZ << ", maxZ=" << maxZ << ")\n";
    oss << "      ";
    for (int x = 0; x < countX; ++x) {
        oss << std::setw(9) << x;
    }
    oss << "\n";

    for (int y = 0; y < countY; ++y) {
        oss << "y=" << std::setw(2) << y << " ";
        for (int x = 0; x < countX; ++x) {
            const int index = y * countX + x;
            const double value = grid[index];
            const bool valid = (value >= minZ && value <= maxZ);

            std::ostringstream cell;
            cell << std::fixed << std::setprecision(1) << value << (valid ? "(T)" : "(F)");

            std::ostringstream padded;
            padded << std::setw(11) << cell.str();

            oss << WrapWithColor(padded.str(), valid ? kAnsiGreen : kAnsiRed);
        }
        oss << "\n";
    }
    return oss.str();
}

std::string RenderClusterGrid(const GRCT::ClusterResult& result) {
    std::ostringstream oss;
    oss << "Cluster Result Grid (clusterId, -1 means invalid cell)\n";
    oss << "      ";
    for (int x = 0; x < result.countX; ++x) {
        oss << std::setw(8) << x;
    }
    oss << "\n";

    for (int y = 0; y < result.countY; ++y) {
        oss << "y=" << std::setw(2) << y << " ";
        for (int x = 0; x < result.countX; ++x) {
            const int clusterId = result.ClusterIdAt(x, y);

            std::ostringstream cell;
            cell << std::setw(8) << clusterId;
            oss << WrapWithColor(cell.str(), ClusterColorCode(clusterId));
        }
        oss << "\n";
    }
    oss << "clusterCount=" << result.clusterCount << "\n";
    return oss.str();
}

}  // namespace

// 测试内容：非法输入应返回空结果（空指针、零尺寸、负尺寸、minZ 大于 maxZ）。
TEST(GridConnectivityTest, InvalidInputReturnsFalse) {
    const std::vector<double> grid = {1.0, 1.0, 1.0, 1.0};
    GRCT::ClusterResult result;

    EXPECT_FALSE(GRCT::BuildClusterMap(nullptr, 2, 2, 0.0, 2.0, &result));
    EXPECT_FALSE(GRCT::BuildClusterMap(grid.data(), 0, 2, 0.0, 2.0, &result));
    EXPECT_FALSE(GRCT::BuildClusterMap(grid.data(), 2, 0, 0.0, 2.0, &result));
    EXPECT_FALSE(GRCT::BuildClusterMap(grid.data(), -1, 2, 0.0, 2.0, &result));
    EXPECT_FALSE(GRCT::BuildClusterMap(grid.data(), 2, -1, 0.0, 2.0, &result));
    EXPECT_FALSE(GRCT::BuildClusterMap(grid.data(), 2, 2, 2.0, 1.0, &result));
    EXPECT_FALSE(GRCT::BuildClusterMap(grid.data(), 2, 2, 0.0, 2.0, nullptr));
}

// 测试内容：当 countX*countY 超过 int 上限时应安全返回空结果，避免溢出。
TEST(GridConnectivityTest, OverflowCellCountReturnsFalse) {
    const double dummy = 1.0;
    GRCT::ClusterResult result;
    EXPECT_FALSE(GRCT::BuildClusterMap(&dummy, 50000, 50000, 0.0, 2.0, &result));
}

// 测试内容：单格网格有效时应形成一个簇，并且自连通为 true。
TEST(GridConnectivityTest, SingleCellValidFormsOneCluster) {
    const std::vector<double> grid = {5.0};
    GRCT::ClusterResult result;

    ASSERT_TRUE(GRCT::BuildClusterMap(grid.data(), 1, 1, 5.0, 5.0, &result));

    EXPECT_EQ(result.clusterCount, 1);
    EXPECT_EQ(result.ClusterIdAt(0, 0), 0);
    EXPECT_TRUE(GRCT::IsConnected(result, 0, 0, 0, 0));
}

// 测试内容：单格网格无效时应无簇，且对该点查询连通性为 false。
TEST(GridConnectivityTest, SingleCellInvalidFormsNoCluster) {
    const std::vector<double> grid = {5.0};
    GRCT::ClusterResult result;

    ASSERT_TRUE(GRCT::BuildClusterMap(grid.data(), 1, 1, 0.0, 1.0, &result));

    EXPECT_EQ(result.clusterCount, 0);
    EXPECT_EQ(result.ClusterIdAt(0, 0), -1);
    EXPECT_FALSE(GRCT::IsConnected(result, 0, 0, 0, 0));
}

// 测试内容：阈值边界采用闭区间，恰好等于 minZ 或 maxZ 的点应被视为有效。
TEST(GridConnectivityTest, RangeBoundaryIsInclusive) {
    const std::vector<double> grid = {
        0.5, 1.0,
        1.5, 2.0,
    };
    GRCT::ClusterResult result;

    ASSERT_TRUE(GRCT::BuildClusterMap(grid.data(), 2, 2, 1.0, 1.5, &result));

    EXPECT_EQ(result.clusterCount, 1);
    EXPECT_TRUE(GRCT::IsConnected(result, 1, 0, 0, 1));
    EXPECT_EQ(result.ClusterIdAt(0, 0), -1);
    EXPECT_EQ(result.ClusterIdAt(1, 1), -1);
}

// 测试内容：对角相邻在 8 邻域中应连通。
TEST(GridConnectivityTest, DiagonalCellsAreConnectedInEightNeighborhood) {
    const std::vector<double> grid = {
        5.0, 0.0,
        0.0, 5.0,
    };
    GRCT::ClusterResult result;

    ASSERT_TRUE(GRCT::BuildClusterMap(grid.data(), 2, 2, 5.0, 5.0, &result));

    EXPECT_EQ(result.clusterCount, 1);
    EXPECT_TRUE(GRCT::IsConnected(result, 0, 0, 1, 1));
}

// 测试内容：多个互相分离的有效区域应被识别为不同簇。
TEST(GridConnectivityTest, MultipleSeparatedClustersAreDetected) {
    const std::vector<double> grid = {
        1.0, 1.0, 0.0, 0.0,
        1.0, 0.0, 0.0, 2.0,
        0.0, 0.0, 2.0, 2.0,
    };
    GRCT::ClusterResult result;

    ASSERT_TRUE(GRCT::BuildClusterMap(grid.data(), 4, 3, 1.0, 2.0, &result));

    EXPECT_EQ(result.clusterCount, 2);
    EXPECT_TRUE(GRCT::IsConnected(result, 0, 0, 1, 0));
    EXPECT_TRUE(GRCT::IsConnected(result, 3, 1, 2, 2));
    EXPECT_FALSE(GRCT::IsConnected(result, 0, 0, 3, 2));
}

// 测试内容：中间整行无效点作为障碍时，即使 8 邻域也无法跨越，形成两个簇。
TEST(GridConnectivityTest, BarrierSeparatesClustersEvenWithEightNeighborhood) {
    const std::vector<double> grid = {
        1.0, 1.0, 1.0,
        0.0, 0.0, 0.0,
        1.0, 1.0, 1.0,
    };
    GRCT::ClusterResult result;

    ASSERT_TRUE(GRCT::BuildClusterMap(grid.data(), 3, 3, 1.0, 1.0, &result));

    EXPECT_EQ(result.clusterCount, 2);
    EXPECT_FALSE(GRCT::IsConnected(result, 0, 0, 2, 2));
}

// 测试内容：一维网格（单列）也应按相同规则聚类并识别断点。
TEST(GridConnectivityTest, OneDimensionalGridWorksCorrectly) {
    const std::vector<double> grid = {
        1.0,
        1.0,
        0.0,
        1.0,
        1.0,
        1.0,
    };
    GRCT::ClusterResult result;

    ASSERT_TRUE(GRCT::BuildClusterMap(grid.data(), 1, 6, 1.0, 1.0, &result));

    EXPECT_EQ(result.clusterCount, 2);
    EXPECT_TRUE(GRCT::IsConnected(result, 0, 0, 0, 1));
    EXPECT_TRUE(GRCT::IsConnected(result, 0, 3, 0, 5));
    EXPECT_FALSE(GRCT::IsConnected(result, 0, 1, 0, 3));
}

// 测试内容：全无效网格时 clusterIds 应全部为 -1，且 clusterCount 为 0。
TEST(GridConnectivityTest, InvalidCellsRemainMinusOne) {
    const std::vector<double> grid = {
        0.0, 0.0, 0.0,
        0.0, 0.0, 0.0,
    };
    GRCT::ClusterResult result;

    ASSERT_TRUE(GRCT::BuildClusterMap(grid.data(), 3, 2, 1.0, 2.0, &result));

    EXPECT_EQ(result.clusterCount, 0);
    for (int clusterId : result.clusterIds) {
        EXPECT_EQ(clusterId, -1);
    }
}

// 测试内容：全有效网格应形成单一大簇，任意两点连通。
TEST(GridConnectivityTest, EntireGridCanFormSingleCluster) {
    const std::vector<double> grid = {
        1.0, 1.0, 1.0,
        1.0, 1.0, 1.0,
        1.0, 1.0, 1.0,
    };
    GRCT::ClusterResult result;

    ASSERT_TRUE(GRCT::BuildClusterMap(grid.data(), 3, 3, 1.0, 1.0, &result));

    EXPECT_EQ(result.clusterCount, 1);
    EXPECT_TRUE(GRCT::IsConnected(result, 0, 0, 2, 2));
}

// 测试内容：clusterId 应连续编号（0..clusterCount-1），且与 clusterCount 一致。
TEST(GridConnectivityTest, ClusterIdsAreContinuousAndConsistent) {
    const std::vector<double> grid = {
        1.0, 0.0, 2.0,
        0.0, 0.0, 0.0,
        3.0, 3.0, 0.0,
    };
    GRCT::ClusterResult result;

    ASSERT_TRUE(GRCT::BuildClusterMap(grid.data(), 3, 3, 1.0, 3.0, &result));

    std::vector<bool> seen(static_cast<size_t>(result.clusterCount), false);
    for (int id : result.clusterIds) {
        if (id < 0) {
            continue;
        }
        ASSERT_LT(id, result.clusterCount);
        seen[static_cast<size_t>(id)] = true;
    }

    for (bool present : seen) {
        EXPECT_TRUE(present);
    }
}

// 测试内容：越界点与无效点参与查询时都应返回 false。
TEST(GridConnectivityTest, OutOfBoundsOrInvalidQueriesReturnFalse) {
    const std::vector<double> grid = {
        1.0, 1.0,
        1.0, 0.0,
    };
    GRCT::ClusterResult result;

    ASSERT_TRUE(GRCT::BuildClusterMap(grid.data(), 2, 2, 1.0, 1.0, &result));

    EXPECT_FALSE(GRCT::IsConnected(result, -1, 0, 0, 0));
    EXPECT_FALSE(GRCT::IsConnected(result, 0, 0, 2, 1));
    EXPECT_FALSE(GRCT::IsConnected(result, 0, 0, 1, 1));
}

// 测试内容：可视化输出输入网格与聚类结果网格，便于人工验证聚类是否正确。
TEST(GridConnectivityVisualizationTest, PrintInputAndClusterResultForManualValidation) {
    const std::vector<double> grid = {
        0.0, 1.0, 1.0, 0.0, 2.0,
        1.0, 1.0, 0.0, 0.0, 2.0,
        0.0, 0.0, 0.0, 2.0, 2.0,
        3.0, 0.0, 4.0, 4.0, 0.0,
    };

    const int countX = 5;
    const int countY = 4;
    const double minZ = 1.0;
    const double maxZ = 4.0;

    GRCT::ClusterResult result;
    ASSERT_TRUE(GRCT::BuildClusterMap(grid.data(), countX, countY, minZ, maxZ, &result));

    std::cout << "\n========== Grid Visualization Begin ==========" << std::endl;
    std::cout << RenderInputGrid(grid.data(), countX, countY, minZ, maxZ);
    std::cout << RenderClusterGrid(result);
    std::cout << "=========== Grid Visualization End ===========\n" << std::endl;

    // 保留基本断言，确保可视化样例也具备自动校验价值。
    EXPECT_EQ(result.clusterCount, 3);
    EXPECT_TRUE(GRCT::IsConnected(result, 1, 0, 0, 1));
    EXPECT_TRUE(GRCT::IsConnected(result, 4, 0, 3, 2));
    EXPECT_TRUE(GRCT::IsConnected(result, 2, 3, 3, 3));
    EXPECT_FALSE(GRCT::IsConnected(result, 1, 0, 2, 3));
}
