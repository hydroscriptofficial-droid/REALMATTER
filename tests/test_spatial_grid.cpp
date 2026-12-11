#include "grid/SpatialGrid.hpp"
#include <cstdio>

#define RM_EXPECT(cond) do { \
    if (!(cond)) { \
        std::printf("[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int runSpatialGridTests() {
    int failures = 0;
    using namespace rm::grid;
    using namespace rm::particles;

    SpatialGrid grid;
    RM_EXPECT(grid.configure(100.0f, 100.0f, 25.0f, 4) == GridError::None);
    RM_EXPECT(grid.cols() == 4);
    RM_EXPECT(grid.rows() == 4);
    RM_EXPECT(grid.cellCount() == 16);

    bool clamped = false;
    std::size_t cell0 = grid.cellIndexForPosition(10.0f, 10.0f, clamped);
    RM_EXPECT(cell0 == 0);
    RM_EXPECT(!clamped);

    std::size_t cellEdge = grid.cellIndexForPosition(150.0f, 150.0f, clamped);
    RM_EXPECT(cellEdge == 15);
    RM_EXPECT(clamped);

    RM_EXPECT(grid.insert(-5.0f, 10.0f, 5) == InsertStatus::ClampedToEdge);
    RM_EXPECT(grid.insert(10.0f, 10.0f, 7) == InsertStatus::Inserted);
    RM_EXPECT(grid.insert(12.0f, 12.0f, 8) == InsertStatus::Inserted);
    RM_EXPECT(grid.insert(15.0f, 15.0f, 9) == InsertStatus::Inserted);
    RM_EXPECT(grid.insert(16.0f, 16.0f, 10) == InsertStatus::CellFull);
    RM_EXPECT(grid.droppedInsertsThisStep() == 1);

    SlotIndex found[2]{INVALID_SLOT, INVALID_SLOT};
    std::size_t rCount = grid.queryRadius(10.0f, 10.0f, 10.0f, found, 2);
    RM_EXPECT(rCount == 2);
    RM_EXPECT(grid.wasLastQueryTruncated());

    grid.clear();
    RM_EXPECT(grid.cellCountInCell(0) == 0);
    RM_EXPECT(grid.totalInsertedThisStep() == 0);
    RM_EXPECT(!grid.wasLastQueryTruncated());

    return failures;
}
