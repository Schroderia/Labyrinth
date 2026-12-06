#include "../include/PathFinder.h"

#include <cstdlib>
#include <iostream>
#include <vector>

static int g_failCount = 0;

static void Check(bool condition, const char* name) {
    if (condition) {
        std::cout << "[PASS] " << name << std::endl;
    } else {
        std::cout << "[FAIL] " << name << std::endl;
        g_failCount++;
    }
}

static bool IsAdjacent(Pos a, Pos b) {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y) == 1;
}

static void TestNormalPath() {
    std::vector<std::vector<int>> grid = {
        {-1, 0, -2}
    };

    PathResult r = PathFinder::ShortestPath(grid, {0, 0}, {2, 0});

    Check(r.found, "normal path found");
    Check(r.cost == 2, "normal path cost == 2");
    Check(r.path.size() == 3, "normal path size == 3");
}

static void TestGrassCost() {
    std::vector<std::vector<int>> grid = {
        {-1, 2, -2}
    };

    PathResult r = PathFinder::ShortestPath(grid, {0, 0}, {2, 0});

    Check(r.found, "grass path found");
    Check(r.cost == 4, "grass path cost == 1 + 3");
}

static void TestLavaDetour() {
    std::vector<std::vector<int>> grid = {
        {-1, 3, -2},
        { 0, 0,  0}
    };

    PathResult r = PathFinder::ShortestPath(grid, {0, 0}, {2, 0});

    Check(r.found, "lava detour found");
    Check(r.cost < 1000, "lava detour avoids lava cost");

    bool throughLava = false;
    for (Pos p : r.path) {
        if (p.x == 1 && p.y == 0) throughLava = true;
    }
    Check(!throughLava, "lava detour does not go through lava");
}

static void TestLavaForced() {
    std::vector<std::vector<int>> grid = {
        {-1, 3, -2}
    };

    PathResult r = PathFinder::ShortestPath(grid, {0, 0}, {2, 0});

    Check(r.found, "forced lava path found");
    Check(r.cost == 1001, "forced lava path cost == 1000 + 1");
}

static void TestUnreachable() {
    std::vector<std::vector<int>> grid = {
        {-1, 1, -2},
        { 1, 1,  1}
    };

    PathResult r = PathFinder::ShortestPath(grid, {0, 0}, {2, 0});

    Check(!r.found, "unreachable path not found");
}

static void TestOutOfBounds() {
    std::vector<std::vector<int>> grid = {
        {-1, 0, -2}
    };

    PathResult r1 = PathFinder::ShortestPath(grid, {-1, 0}, {2, 0});
    PathResult r2 = PathFinder::ShortestPath(grid, {0, 0}, {2, 5});

    Check(!r1.found, "out-of-bounds start rejected");
    Check(!r2.found, "out-of-bounds goal rejected");
}

static void TestMonsterNextStep() {
    std::vector<std::vector<int>> grid = {
        {0, 0},
        {0, 0}
    };

    Pos next = PathFinder::NextMonsterStep(grid, {0, 0}, {1, 0});

    Check(next.x == 1 && next.y == 0, "monster moves toward player");
}

static void TestMonsterBlocked() {
    std::vector<std::vector<int>> grid = {
        {0, 1, 0}
    };

    Pos monster = {0, 0};
    Pos next = PathFinder::NextMonsterStep(grid, monster, {2, 0});

    Check(next.x == monster.x && next.y == monster.y, "blocked monster stays");
}

static void TestPathValidity() {
    std::vector<std::vector<int>> grid = {
        {-1, 0, 0, 0},
        { 1, 1, 0, 1},
        { 0, 0, 0, 0},
        { 0, 1, 1, -2}
    };

    Pos start = {0, 0};
    Pos goal = {3, 3};
    PathResult r = PathFinder::ShortestPath(grid, start, goal);

    Check(r.found, "validity path found");
    if (!r.found) return;

    Check(r.path.front().x == start.x && r.path.front().y == start.y,
          "path starts at start");
    Check(r.path.back().x == goal.x && r.path.back().y == goal.y,
          "path ends at goal");

    bool allAdjacent = true;
    bool noWall = true;
    for (size_t i = 0; i < r.path.size(); ++i) {
        if (grid[r.path[i].y][r.path[i].x] == 1) noWall = false;
        if (i > 0 && !IsAdjacent(r.path[i - 1], r.path[i])) allAdjacent = false;
    }

    Check(allAdjacent, "path steps are adjacent");
    Check(noWall, "path does not pass walls");
}

int main() {
    TestNormalPath();
    TestGrassCost();
    TestLavaDetour();
    TestLavaForced();
    TestUnreachable();
    TestOutOfBounds();
    TestMonsterNextStep();
    TestMonsterBlocked();
    TestPathValidity();

    if (g_failCount == 0) {
        std::cout << "All PathFinder tests passed." << std::endl;
        return 0;
    }

    std::cout << g_failCount << " PathFinder tests failed." << std::endl;
    return 1;
}
