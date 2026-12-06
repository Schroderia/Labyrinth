#include "MapManager.h"

#include <fstream>    
#include <iostream>   
#include <random>      

namespace MapManager {  // 地图管理模块

// 判断坐标是否在地图范围内
bool IsInside(const GameData& game, int x, int y) {
    return x >= 0 && y >= 0 && x < game.cols && y < game.rows;
}

// 判断某格是否可通行（在范围内且不是墙）
bool IsWalkableAt(const GameData& game, int x, int y) {
    if (!IsInside(game, x, y)) return false;   // 越界不可走
    return game.map[y][x] != TILE_WALL;        // 墙不可走
}

// 在地图上查找指定地块，找到返回坐标，没找到返回 {-1,-1}
Pos FindTile(const GameData& game, int tile) {
    for (int y = 0; y < game.rows; ++y) {              // 逐行扫描
        for (int x = 0; x < game.cols; ++x) {          // 逐列扫描
            if (game.map[y][x] == tile) return {x, y}; // 命中就返回
        }
    }
    return {-1, -1};  // 没找到
}

// 从 txt 文件读取地图，成功返回 true
bool LoadMapFile(GameData& game, const std::string& path) {
    std::ifstream fin(path);              // 打开文件
    if (!fin) {                           // 打开失败
        std::cout << "[Map] Cannot open file: " << path << std::endl;
        return false;
    }

    // 第一行：行数 列数
    int rows = 0, cols = 0;
    if (!(fin >> rows >> cols) || rows < 3 || cols < 3 || rows > 50 || cols > 50) {
        // 读取失败或尺寸超出 3~50 的合法范围
        std::cout << "[Map] Invalid size in first line: " << path << std::endl;
        return false;
    }

    // 后面依次是每一格的地块类型
    std::vector<std::vector<int>> map(rows, std::vector<int>(cols, TILE_FLOOR)); // 先建二维容器
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            int value = 0;
            if (!(fin >> value) || value < TILE_END || value > TILE_LAVA) {
                // 读不到数字，或数值不在合法地块枚举范围内
                std::cout << "[Map] Bad value at row " << y + 1
                          << ", col " << x + 1 << " in " << path << std::endl;
                return false;
            }
            map[y][x] = value;  // 存入地图
        }
    }

    game.map = map;              // 写入全局数据
    game.rows = rows;            // 记录行数
    game.cols = cols;            // 记录列数
    game.randomMap = false;      // 标记为文件地图（非随机）

    game.startPos = FindTile(game, TILE_START);  // 找起点
    game.endPos = FindTile(game, TILE_END);      // 找终点
    if (game.startPos.x < 0 || game.endPos.x < 0) {
        // 起点或终点缺失，地图不合法
        std::cout << "[Map] Missing start(-1) or end(-2): " << path << std::endl;
        return false;
    }
    return true;  // 加载成功
}

// 递归回溯法（DFS）挖迷宫通道
// 逻辑格子 (cx,cy) 对应地图坐标 (2*cx+1, 2*cy+1)
static void CarveMaze(std::vector<std::vector<int>>& map, int cellsX, int cellsY,
                      std::mt19937& rng) {
    std::vector<std::vector<bool>> visited(cellsY, std::vector<bool>(cellsX, false)); // 访问标记
    std::vector<Pos> stack;  // 栈，存逻辑格子坐标，模拟递归

    visited[0][0] = true;              // 起点标记已访问
    map[1][1] = TILE_FLOOR;            // 把起点挖成通道
    stack.push_back({0, 0});           // 起点入栈

    const int dcx[4] = {1, -1, 0, 0};  // 四个方向的 x 偏移
    const int dcy[4] = {0, 0, 1, -1};  // 四个方向的 y 偏移

    while (!stack.empty()) {           // 栈空则挖完
        Pos cur = stack.back();        // 取栈顶为当前位置

        // 收集当前格子还没访问过的邻居
        std::vector<Pos> neighbors;
        for (int k = 0; k < 4; ++k) {
            int nx = cur.x + dcx[k];   // 邻居逻辑坐标
            int ny = cur.y + dcy[k];
            if (nx < 0 || nx >= cellsX || ny < 0 || ny >= cellsY) continue; // 越界跳过
            if (!visited[ny][nx]) neighbors.push_back({nx, ny});            // 未访问则收集
        }

        if (neighbors.empty()) {
            stack.pop_back();  // 四面都走过了，回溯
            continue;
        }

        std::uniform_int_distribution<int> pick(0, (int)neighbors.size() - 1);
        Pos next = neighbors[pick(rng)];       // 随机挑一个邻居
        visited[next.y][next.x] = true;        // 标记已访问

        // 打通两格中间的墙
        int wallX = 2 * cur.x + 1 + (next.x - cur.x);  // 中间墙的 x
        int wallY = 2 * cur.y + 1 + (next.y - cur.y);  // 中间墙的 y
        map[wallY][wallX] = TILE_FLOOR;                // 挖开墙
        map[2 * next.y + 1][2 * next.x + 1] = TILE_FLOOR;  // 挖开目标格

        stack.push_back(next);  // 新格子入栈，继续向前挖
    }
}

// 检查 (blockX,blockY) 变熔岩后，起点是否仍能到达所有其它通道
static bool ReachableWithoutLava(const std::vector<std::vector<int>>& map, int rows, int cols,
                                 Pos start, int blockX, int blockY) {
    std::vector<std::vector<bool>> seen(rows, std::vector<bool>(cols, false)); // 可达标记
    std::vector<Pos> stack;
    seen[start.y][start.x] = true;   // 起点已访问
    stack.push_back(start);          // 起点入栈

    const int dx[4] = {1, -1, 0, 0};  // 四方向 x 偏移
    const int dy[4] = {0, 0, 1, -1};  // 四方向 y 偏移

    while (!stack.empty()) {         // DFS 遍历
        Pos cur = stack.back();
        stack.pop_back();
        for (int k = 0; k < 4; ++k) {
            int nx = cur.x + dx[k];  // 邻居坐标
            int ny = cur.y + dy[k];
            if (nx < 0 || ny < 0 || nx >= cols || ny >= rows) continue;   // 越界跳过
            if (seen[ny][nx]) continue;                                    // 已访问跳过
            if (map[ny][nx] == TILE_WALL || map[ny][nx] == TILE_LAVA) continue; // 墙和熔岩不可走
            if (nx == blockX && ny == blockY) continue;  // 新熔岩格也当不可走
            seen[ny][nx] = true;                         // 标记可达
            stack.push_back({nx, ny});                   // 入栈继续
        }
    }

    // 检查所有通道是否都被访问到
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            if (map[y][x] == TILE_WALL || map[y][x] == TILE_LAVA) continue; // 非通道不管
            if (x == blockX && y == blockY) continue;                        // 待测格跳过
            if (!seen[y][x]) return false;  // 有格子走不到，说明会堵路
        }
    }
    return true;  // 全部可达，可以放熔岩
}

// 生成随机迷宫地图
void GenerateRandomMap(GameData& game, int rows, int cols) {
    std::mt19937 rng(std::random_device{}());          // 随机数引擎
    std::uniform_int_distribution<int> percent(0, 99); // 0~99 百分比随机数

    // 第一步：整张地图先全部设为墙
    std::vector<std::vector<int>> map(rows, std::vector<int>(cols, TILE_WALL));

    // 第二步：递归回溯法挖出迷宫通道
    int cellsX = (cols - 1) / 2;  // 逻辑格子列数
    int cellsY = (rows - 1) / 2;  // 逻辑格子行数
    Pos start = {1, 1};           // 起点固定在左上角
    Pos end;                      // 终点
    if (cellsX >= 2 && cellsY >= 2) {
        CarveMaze(map, cellsX, cellsY, rng);                    // 挖迷宫
        end = {2 * (cellsX - 1) + 1, 2 * (cellsY - 1) + 1};     // 终点在右下角
    } else {
        // 尺寸太小挖不了迷宫，兜底：中间全铺空地
        for (int y = 1; y < rows - 1; ++y) {
            for (int x = 1; x < cols - 1; ++x) map[y][x] = TILE_FLOOR;
        }
        end = {cols - 2, rows - 2};  // 终点放右下角
    }

    // 第三步：随机打通部分内墙，制造环路，路线选择更多
    for (int y = 1; y < rows - 1; ++y) {
        for (int x = 1; x < cols - 1; ++x) {
            if (map[y][x] != TILE_WALL) continue;  // 只看墙
            bool betweenFloors =                   // 判断是否两侧都是通道
                (map[y][x - 1] != TILE_WALL && map[y][x + 1] != TILE_WALL) ||
                (map[y - 1][x] != TILE_WALL && map[y + 1][x] != TILE_WALL);
            if (betweenFloors && percent(rng) < 12) {
                map[y][x] = TILE_FLOOR;  // 12% 概率打通
            }
        }
    }

    // 第四步：确定起点和终点
    map[start.y][start.x] = TILE_START;  // 标记起点
    map[end.y][end.x] = TILE_END;        // 标记终点

    // 第五步：随机撒熔岩，但只放在"拿掉也不影响连通"的格子上
    // 保证熔岩只是风险捷径，不会造成必须踩两次的死路
    for (int y = 1; y < rows - 1; ++y) {
        for (int x = 1; x < cols - 1; ++x) {
            if (map[y][x] != TILE_FLOOR) continue;   // 只在空地上放
            if (percent(rng) >= 30) continue;        // 30% 概率尝试
            if (!ReachableWithoutLava(map, rows, cols, start, x, y)) continue; // 会堵路就跳过
            map[y][x] = TILE_LAVA;                   // 确认安全后放熔岩
        }
    }

    // 第六步：剩余通道随机铺草地
    for (int y = 1; y < rows - 1; ++y) {
        for (int x = 1; x < cols - 1; ++x) {
            if (map[y][x] != TILE_FLOOR) continue;   // 只看空地
            if (percent(rng) < 18) map[y][x] = TILE_GRASS;  // 18% 概率变草地
        }
    }

    game.map = map;              // 写入全局数据
    game.rows = rows;            // 记录行数
    game.cols = cols;            // 记录列数
    game.startPos = start;       // 记录起点
    game.endPos = end;           // 记录终点
    game.randomMap = true;       // 标记为随机地图
}

}  
