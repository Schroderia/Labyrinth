#include "PathFinder.h"

#include <algorithm>

bool PathFinder::IsWalkable(int tile) {
    return tile != TILE_WALL;
}

int PathFinder::EnterCost(int tile) {
    if (tile == TILE_GRASS) return 3;
    if (tile == TILE_LAVA) return 1000;
    return 1;
}

PathResult PathFinder::ShortestPath(const std::vector<std::vector<int>>& grid,
                                    Pos start, Pos goal) {
    PathResult result;

    int rows = (int)grid.size();
    if (rows == 0) return result;
    int cols = (int)grid[0].size();
    if (cols == 0) return result;

    
    if (start.x < 0 || start.x >= cols || start.y < 0 || start.y >= rows) return result;
    if (goal.x < 0 || goal.x >= cols || goal.y < 0 || goal.y >= rows) return result;

    if (!IsWalkable(grid[start.y][start.x])) return result;
    if (!IsWalkable(grid[goal.y][goal.x])) return result;

    std::vector<std::vector<int>> dist(rows, std::vector<int>(cols, INF));
    std::vector<std::vector<bool>> visited(rows, std::vector<bool>(cols, false));
    std::vector<std::vector<Pos>> prev(rows, std::vector<Pos>(cols, {-1, -1}));

    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};

    dist[start.y][start.x] = 0;

    for (int step = 0; step < rows * cols; ++step) {
        int ux = -1, uy = -1, best = INF;
        for (int y = 0; y < rows; ++y) {
            for (int x = 0; x < cols; ++x) {
                if (!visited[y][x] && dist[y][x] < best) {
                    best = dist[y][x];
                    ux = x;
                    uy = y;
                }
            }
        }
        if (ux == -1) break;
        visited[uy][ux] = true;
        if (ux == goal.x && uy == goal.y) break;

        for (int k = 0; k < 4; ++k) {
            int nx = ux + dx[k];
            int ny = uy + dy[k];
            if (nx < 0 || nx >= cols || ny < 0 || ny >= rows) continue;
            if (!IsWalkable(grid[ny][nx])) continue;

            int newDist = dist[uy][ux] + EnterCost(grid[ny][nx]);
            if (newDist < dist[ny][nx]) {
                dist[ny][nx] = newDist;
                prev[ny][nx] = {ux, uy};
            }
        }
    }

    if (dist[goal.y][goal.x] == INF) return result;

    for (Pos p = goal;; p = prev[p.y][p.x]) {
        result.path.push_back(p);
        if (p.x == start.x && p.y == start.y) break;
    }
    std::reverse(result.path.begin(), result.path.end());

    result.found = true;
    result.cost = dist[goal.y][goal.x];
    return result;
}

Pos PathFinder::NextMonsterStep(const std::vector<std::vector<int>>& grid,
                                Pos monster, Pos player) {
    if (monster.x == player.x && monster.y == player.y) return monster;

    PathResult r = ShortestPath(grid, monster, player);
    if (r.found && r.path.size() >= 2) {
        return r.path[1];
    }
    return monster;