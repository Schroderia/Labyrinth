#pragma once

#include <vector>

#include "GameData.h"

struct PathResult {
    std::vector<Pos> path;
    int cost = -1;
    bool found = false;
};

class PathFinder {
public:
    static constexpr int INF = 1000000000;

    static bool IsWalkable(int tile);

    static int EnterCost(int tile);

    static PathResult ShortestPath(const std::vector<std::vector<int>>& grid,
                                   Pos start, Pos goal);

    static Pos NextMonsterStep(const std::vector<std::vector<int>>& grid,
                               Pos monster, Pos player);
};
