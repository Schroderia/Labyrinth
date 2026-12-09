// 数据与算法模块测试
#include "../include/MapManager.h"
#include "../include/PathFinder.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

static int g_failCount = 0;

static void Check(bool condition, const char* name) 
{
    if (condition) 
    {
        std::cout << "[PASS] " << name << std::endl;
    } 
    else 
    {
        std::cout << "[FAIL] " << name << std::endl;
        g_failCount++;
    }
}

// 不踩熔岩的连通性检查
static bool AllReachableWithoutLava(const GameData& game) 
{
    std::vector<std::vector<bool>> seen(game.rows, std::vector<bool>(game.cols, false));
    std::vector<Pos> stack;
    seen[game.startPos.y][game.startPos.x] = true;
    stack.push_back(game.startPos);

    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    while (!stack.empty()) 
    {
        Pos cur = stack.back();
        stack.pop_back();
        for (int k = 0; k < 4; ++k) 
        {
            int nx = cur.x + dx[k];
            int ny = cur.y + dy[k];
            if (nx < 0 || ny < 0 || nx >= game.cols || ny >= game.rows) continue;
            if (seen[ny][nx]) continue;
            int t = game.map[ny][nx];
            if (t == TILE_WALL || t == TILE_LAVA) continue;
            seen[ny][nx] = true;
            stack.push_back({nx, ny});
        }
    }
    for (int y = 0; y < game.rows; ++y) 
    {
        for (int x = 0; x < game.cols; ++x) 
        {
            int t = game.map[y][x];
            if (t != TILE_WALL && t != TILE_LAVA && !seen[y][x]) return false;
        }
    }
    return true;
}

// 地图数据
static void TestLoadMaze20() 
{
    std::cout << " 1. 地图数据：读取地图 maze20.txt " << std::endl;

    GameData g;
    bool ok = MapManager::LoadMapFile(g, "main/assets/maze20.txt");

    Check(ok, "LoadMapFile: 成功打开并解析 maze20.txt");
    Check(g.rows == 20 && g.cols == 20, "LoadMapFile: 地图尺寸为 20x20");
    Check(g.startPos.x == 1 && g.startPos.y == 1, "LoadMapFile: 起点坐标是 (1,1)");
    Check(g.endPos.x == 17 && g.endPos.y == 17, "LoadMapFile: 终点坐标是 (17,17)");
    Check(!g.randomMap, "LoadMapFile: 标记为固定地图");

    int wall = 0, floor = 0, grass = 0, lava = 0;
    bool borderOK = true;
    for (int y = 0; y < g.rows; ++y) 
    {
        for (int x = 0; x < g.cols; ++x) 
        {
            int t = g.map[y][x];
            if (t == TILE_WALL) ++wall;
            else if (t == TILE_FLOOR) ++floor;
            else if (t == TILE_GRASS) ++grass;
            else if (t == TILE_LAVA) ++lava;
            bool border = (y == 0 || x == 0 || y == g.rows - 1 || x == g.cols - 1);
            if (border && t != TILE_WALL) borderOK = false;
        }
    }
    std::cout << "       maze20.txt 统计: 墙=" << wall << " 地板=" << floor
              << " 草地=" << grass << " 熔岩=" << lava << std::endl;

    Check(borderOK, "maze20: 四周全部是墙（无缺口）");
    Check(wall > 0 && floor > 0 && grass > 0 && lava > 0, "maze20: 四种地块都存在");
    Check(AllReachableWithoutLava(g), "maze20: 所有通道不踩熔岩互通（存在安全通关路线）");
}

static void TestHelperFunctions() 
{
    std::cout << " 2. 地图数据：坐标与地块查询函数 " << std::endl;

    GameData g;
    MapManager::LoadMapFile(g, "main/assets/maze20.txt");

    Check(MapManager::IsInside(g, 0, 0) && MapManager::IsInside(g, 19, 19),
          "IsInside: 四个角落都在地图内");
    Check(!MapManager::IsInside(g, -1, 0) && !MapManager::IsInside(g, 20, 0) &&
          !MapManager::IsInside(g, 0, -1) && !MapManager::IsInside(g, 0, 20),
          "IsInside: 越界坐标全部被拒绝");

    Check(!MapManager::IsWalkableAt(g, 0, 0), "IsWalkableAt: 外墙不可走");
    Check(MapManager::IsWalkableAt(g, 1, 1), "IsWalkableAt: 起点格可走");
    Check(!MapManager::IsWalkableAt(g, 2, 2), "IsWalkableAt: 地图内墙 (2,2) 不可走");
    Check(!MapManager::IsWalkableAt(g, -5, 3), "IsWalkableAt: 越界一律视为不可走");

    Pos s = MapManager::FindTile(g, TILE_START);
    Pos e = MapManager::FindTile(g, TILE_END);
    Pos none = MapManager::FindTile(g, 99);
    Check(s.x == 1 && s.y == 1, "FindTile: 能找到起点 (-1)");
    Check(e.x == 17 && e.y == 17, "FindTile: 能找到终点 (-2)");
    Check(none.x == -1 && none.y == -1, "FindTile: 找不到时返回 (-1,-1)");
}

static void TestErrorHandling() 
{
    std::cout << " 3. 地图数据：非法地图文件的处理 " << std::endl;

    GameData g;

    Check(!MapManager::LoadMapFile(g, "main/assets/not_exists.txt"),
          "LoadMapFile: 文件不存在时返回失败");

    {
        std::ofstream f("main/tests/tmp_bad_size.txt");
        f << "2 2\n1 1\n1 1\n";
        f.close();
        Check(!MapManager::LoadMapFile(g, "main/tests/tmp_bad_size.txt"),
              "LoadMapFile: 第一行尺寸过小被拒绝");
        std::remove("main/tests/tmp_bad_size.txt");
    }
    {
        std::ofstream f("main/tests/tmp_bad_value.txt");
        f << "5 5\n"
          << "1 1 1 1 1\n"
          << "1 -1 9 1 1\n"
          << "1 1 1 1 1\n"
          << "1 1 1 1 1\n"
          << "1 1 1 -2 1\n";
        f.close();
        Check(!MapManager::LoadMapFile(g, "main/tests/tmp_bad_value.txt"),
              "LoadMapFile: 非法地块数值 (9) 被拒绝");
        std::remove("main/tests/tmp_bad_value.txt");
    }
    {
        std::ofstream f("main/tests/tmp_no_marker.txt");
        f << "5 5\n"
          << "1 1 1 1 1\n"
          << "1 0 0 0 1\n"
          << "1 0 0 0 1\n"
          << "1 0 0 0 1\n"
          << "1 1 1 1 1\n";
        f.close();
        Check(!MapManager::LoadMapFile(g, "main/tests/tmp_no_marker.txt"),
              "LoadMapFile: 缺少起点/终点时被拒绝");
        std::remove("main/tests/tmp_no_marker.txt");
    }
}

//  算法部分 
static void TestRandomMap() 
{
    std::cout << " 4. 算法：随机迷宫生成 " << std::endl;

    const int N = 100;
    int badSize = 0, badBorder = 0, badMarkers = 0, badReach = 0;
    int minLava = 9999;
    long sumLava = 0;

    for (int it = 0; it < N; ++it) 
    {
        GameData g;
        MapManager::GenerateRandomMap(g, 20, 20);

        if (!g.randomMap || g.rows != 20 || g.cols != 20) ++badSize;

        bool border = true;
        for (int x = 0; x < g.cols; ++x) 
        {
            if (g.map[0][x] != TILE_WALL || g.map[g.rows - 1][x] != TILE_WALL) border = false;
        }
        for (int y = 0; y < g.rows; ++y) 
        {
            if (g.map[y][0] != TILE_WALL || g.map[y][g.cols - 1] != TILE_WALL) border = false;
        }
        if (!border) ++badBorder;

        int starts = 0, ends = 0, lavas = 0;
        for (const auto& row : g.map) 
        {
            for (int t : row) 
            {
                if (t == TILE_START) ++starts;
                else if (t == TILE_END) ++ends;
                else if (t == TILE_LAVA) ++lavas;
            }
        }
        if (starts != 1 || ends != 1) ++badMarkers;
        if (!AllReachableWithoutLava(g)) ++badReach;

        if (lavas < minLava) minLava = lavas;
        sumLava += lavas;
    }

    std::cout << "       共生成 " << N << " 张: 熔岩最少 " << minLava
              << " 块, 平均 " << (double)sumLava / N << " 块" << std::endl;

    Check(badSize == 0, "随机地图: 100 张尺寸和随机标记全部正确");
    Check(badBorder == 0, "随机地图: 100 张四周封闭");
    Check(badMarkers == 0, "随机地图: 100 张恰好各有一个起点和终点");
    Check(badReach == 0, "随机地图: 100 张都能不踩熔岩互通（无死路陷阱）");
    Check(minLava >= 1, "随机地图: 每张至少生成 1 块熔岩");
}

static bool IsAdjacent(Pos a, Pos b) {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y) == 1;
}

static void TestDijkstraCost() 
{
    std::cout << " 5.最短路径 Dijkstra " << std::endl;

    // 普通地板：每步代价 1
    {
        std::vector<std::vector<int>> grid = 
        {
            {-1, 0, -2}
        };
        PathResult r = PathFinder::ShortestPath(grid, {0, 0}, {2, 0});
        Check(r.found, "normal path found");
        Check(r.cost == 2, "normal path cost == 2");
        Check(r.path.size() == 3, "normal path size == 3");
    }

    // 草地：每步代价 3
    {
        std::vector<std::vector<int>> grid = 
        {
            {-1, 2, -2}
        };
        PathResult r = PathFinder::ShortestPath(grid, {0, 0}, {2, 0});
        Check(r.found, "grass path found");
        Check(r.cost == 4, "grass path cost == 1 + 3");
    }

    // 算法绕开熔岩
    {
        std::vector<std::vector<int>> grid = 
        {
            {-1, 3, -2},
            { 0, 0,  0}
        };
        PathResult r = PathFinder::ShortestPath(grid, {0, 0}, {2, 0});
        Check(r.found, "lava detour found");
        Check(r.cost < 1000, "lava detour avoids lava cost");
        bool throughLava = false;
        for (Pos p : r.path) 
        {
            if (p.x == 1 && p.y == 0) throughLava = true;
        }
        Check(!throughLava, "lava detour does not go through lava");
    }

    // 当熔岩是唯一通路时
    {
        std::vector<std::vector<int>> grid = 
        {
            {-1, 3, -2}
        };
        PathResult r = PathFinder::ShortestPath(grid, {0, 0}, {2, 0});
        Check(r.found, "forced lava path found");
        Check(r.cost == 1001, "forced lava path cost == 1000 + 1");
    }
}

static void TestDijkstraEdgeCases() 
{
    std::cout << "6. 最短路径 Dijkstra合法性" << std::endl;

    // 终点被墙完全隔开
    {
        std::vector<std::vector<int>> grid = 
        {
            {-1, 1, -2},
            { 1, 1,  1}
        };
        PathResult r = PathFinder::ShortestPath(grid, {0, 0}, {2, 0});
        Check(!r.found, "unreachable path not found");
    }

    // 起点 / 终点越界
    {
        std::vector<std::vector<int>> grid = 
        {
            {-1, 0, -2}
        };
        PathResult r1 = PathFinder::ShortestPath(grid, {-1, 0}, {2, 0});
        PathResult r2 = PathFinder::ShortestPath(grid, {0, 0}, {2, 5});
        Check(!r1.found, "out-of-bounds start rejected");
        Check(!r2.found, "out-of-bounds goal rejected");
    }

    // 在 4x4 障碍迷宫里检查整条路径的合法性
    {
        std::vector<std::vector<int>> grid = 
        {
            {-1, 0, 0, 0},
            { 1, 1, 0, 1},
            { 0, 0, 0, 0},
            { 0, 1, 1, -2}
        };
        Pos start = {0, 0};
        Pos goal = {3, 3};
        PathResult r = PathFinder::ShortestPath(grid, start, goal);

        Check(r.found, "validity path found");
        if (r.found) 
        {
            Check(r.path.front().x == start.x && r.path.front().y == start.y,
                  "path starts at start");
            Check(r.path.back().x == goal.x && r.path.back().y == goal.y,
                  "path ends at goal");

            bool allAdjacent = true;
            bool noWall = true;
            for (size_t i = 0; i < r.path.size(); ++i) 
            {
                if (grid[r.path[i].y][r.path[i].x] == 1) noWall = false;
                if (i > 0 && !IsAdjacent(r.path[i - 1], r.path[i])) allAdjacent = false;
            }

            Check(allAdjacent, "path steps are adjacent");
            Check(noWall, "path does not pass walls");
        }
    }
}

static void TestMonsterStep() {
    std::cout << " 7. 怪物寻路 NextMonsterStep " << std::endl;

    {
        std::vector<std::vector<int>> grid = 
        {
            {0, 0},
            {0, 0}
        };
        Pos next = PathFinder::NextMonsterStep(grid, {0, 0}, {1, 0});
        Check(next.x == 1 && next.y == 0, "monster moves toward player");
    }

    {
        std::vector<std::vector<int>> grid = 
        {
            {0, 1, 0}
        };
        Pos monster = {0, 0};
        Pos next = PathFinder::NextMonsterStep(grid, monster, {2, 0});
        Check(next.x == monster.x && next.y == monster.y, "blocked monster stays");
    }
}

int main() 
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);  
#endif
    std::cout << "【 数据与算法模块测试 】" << std::endl;
    TestLoadMaze20();
    TestHelperFunctions();
    TestErrorHandling();
    TestRandomMap();
    TestDijkstraCost();
    TestDijkstraEdgeCases();
    TestMonsterStep();

    if (g_failCount == 0) 
    {
        std::cout << "All DataAndAlgorithm tests passed." << std::endl;
        return 0;
    }
    std::cout << g_failCount << " DataAndAlgorithm tests failed." << std::endl;
    return 1;
}
