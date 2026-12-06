#include "GameController.h"

#include <algorithm>   
#include <cmath>        
#include <random>       
#include <vector>     

#include "MapManager.h"  
#include "PathFinder.h"  
#include "raylib.h"      

namespace GameController {  // 游戏逻辑控制模块

// 在离玩家较远的可走格子里随机放一只怪物
static void PlaceSlime(GameData& game) {
    std::mt19937 rng(std::random_device{}());              // 随机数引擎
    std::uniform_int_distribution<int> colDist(1, game.cols - 2);  // 随机列（避开边缘）
    std::uniform_int_distribution<int> rowDist(1, game.rows - 2);  // 随机行（避开边缘）

    // 收集所有可以放怪物的格子
    std::vector<Pos> candidates;
    for (int y = 1; y < game.rows - 1; ++y) {             // 遍历地图每一行
        for (int x = 1; x < game.cols - 1; ++x) {         // 遍历地图每一列
            int tile = game.map[y][x];                     // 取出当前格子类型
            if (tile == TILE_WALL || tile == TILE_START || tile == TILE_END) continue;  // 墙、起点、终点不能放
            if (x == game.player.x && y == game.player.y) continue;  // 玩家脚下不能放
            candidates.push_back({x, y});                  // 加入候选列表
        }
    }
    if (candidates.empty()) {                              // 一个候选格子都没有
        game.slime = game.player;                          // 只能把怪物放在玩家身上
        return;
    }

    // 随机尝试 100 次，找一个离玩家足够远、且能走到玩家的格子
    for (int attempt = 0; attempt < 100; ++attempt) {
        Pos p = {colDist(rng), rowDist(rng)};              // 随机取一个坐标
        if (game.map[p.y][p.x] == TILE_WALL) continue;     // 是墙就重来
        if (p.x == game.player.x && p.y == game.player.y) continue;  // 是玩家位置就重来
        int manhattan = std::abs(p.x - game.player.x) + std::abs(p.y - game.player.y);  // 算曼哈顿距离
        if (manhattan < (game.rows + game.cols) / 4) continue;  // 离玩家太近就重来
        if (PathFinder::ShortestPath(game.map, p, game.player).found) {  // 能寻路到玩家
            game.slime = p;                                // 放怪成功
            return;
        }
    }

    // 随机没找到，退而求其次：选第一个能走到玩家的候选格子
    for (Pos p : candidates) {
        if (PathFinder::ShortestPath(game.map, p, game.player).found) {
            game.slime = p;                                // 放怪成功
            return;
        }
    }
    game.slime = candidates[0];                            // 实在不行就放第一个候选格
}

// 在普通地面或草地上随机放 3 瓶药水（每局只生成一次）
static void PlacePotions(GameData& game) {
    std::mt19937 rng(std::random_device{}());              // 随机数引擎

    std::vector<Pos> candidates;                           // 候选格子列表
    for (int y = 0; y < game.rows; ++y) {                  // 遍历每一行
        for (int x = 0; x < game.cols; ++x) {              // 遍历每一列
            int tile = game.map[y][x];                     // 取出格子类型
            if (tile != TILE_FLOOR && tile != TILE_GRASS) continue;  // 只允许地板或草地
            if (x == game.slime.x && y == game.slime.y) continue;    // 不放在怪物脚下
            candidates.push_back({x, y});                  // 加入候选列表
        }
    }

    std::shuffle(candidates.begin(), candidates.end(), rng);  // 随机打乱候选列表
    game.potions.clear();                                  // 清空旧药水
    for (int i = 0; i < POTION_COUNT && i < (int)candidates.size(); ++i) {  // 最多放 POTION_COUNT 瓶
        game.potions.push_back(candidates[i]);             // 依次取出放药水
    }
}

// 开始新一局游戏，重置所有状态
void StartGame(GameData& game) {
    game.player = game.startPos;                           // 玩家回到起点
    game.playerDir = Direction::DOWN;                      // 玩家初始朝下
    game.slimeDir = Direction::DOWN;                       // 怪物初始朝下
    game.lavaCount = 0;                                    // 熔岩踩中次数清零
    game.health = INITIAL_HEALTH;                          // 血量重置为初始值
    game.damageFlash = 0.0f;                               // 受伤红屏效果清零
    game.showPath = false;                                 // 关闭路径提示
    game.hintPath.clear();                                 // 清空提示路径
    game.playerMoveTimer = PLAYER_STEP_TIME * GRASS_SLOW_FACTOR;  // 移动计时器给满，让第一次按键立刻走
    game.slimeMoveTimer = 0.0f;                            // 怪物移动计时器清零
    PlaceSlime(game);                                      // 放置怪物
    PlacePotions(game);                                    // 放置药水
    game.state = GameState::PLAYING;                       // 切换到游戏进行中状态
}

// 处理玩家输入与移动
void HandleInput(GameData& game, float dt) {
    if (game.damageFlash > 0.0f) game.damageFlash -= dt;   // 受伤红屏效果随时间减弱

    if (IsKeyPressed(KEY_P)) {                             // 按下 P 键
        game.showPath = !game.showPath;                    // 切换路径提示开关
        RefreshHint(game);                                 // 重新计算提示路径
    }

    int dx = 0, dy = 0;                                    // 移动方向偏移量
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W))         dy = -1;    // 上
    else if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S))  dy = 1;     // 下
    else if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A))  dx = -1;    // 左
    else if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) dx = 1;     // 右

    // 按下方向键就转身（即使前方是墙也转）
    if (dy == -1)      game.playerDir = Direction::UP;     // 朝上
    else if (dy == 1)  game.playerDir = Direction::DOWN;   // 朝下
    else if (dx == -1) game.playerDir = Direction::LEFT;   // 朝左
    else if (dx == 1)  game.playerDir = Direction::RIGHT;  // 朝右

    float interval = PLAYER_STEP_TIME;                     // 走一步需要的默认时间
    if (game.map[game.player.y][game.player.x] == TILE_GRASS) {  // 站在草地上
        interval *= GRASS_SLOW_FACTOR;                     // 移动时间变长（速度变慢）
    }

    if (dx == 0 && dy == 0) {                              // 没有按任何方向键
        game.playerMoveTimer = interval;                   // 计时器给满，下次按键立刻响应
        return;
    }

    game.playerMoveTimer += dt;                            // 累加移动计时器
    if (game.playerMoveTimer < interval) return;           // 时间没到，还不能走
    game.playerMoveTimer = 0.0f;                           // 计时器清零，准备走一步

    int nx = game.player.x + dx;                           // 计算目标位置 x
    int ny = game.player.y + dy;                           // 计算目标位置 y
    if (!MapManager::IsWalkableAt(game, nx, ny)) return;   // 目标不可走（撞墙）就停下

    game.player = {nx, ny};                                // 更新玩家位置

    if (game.map[ny][nx] == TILE_LAVA) {                   // 踩到了熔岩
        game.lavaCount++;                                  // 熔岩踩中次数加一
    }

    // 检查是否踩到药水
    for (size_t i = 0; i < game.potions.size(); ++i) {
        if (game.potions[i].x == nx && game.potions[i].y == ny) {  // 位置和药水重合
            if (game.health < MAX_HEALTH) {                // 血量没满才加血
                game.health += POTION_HEAL;                // 恢复血量
            }
            game.potions.erase(game.potions.begin() + (int)i);  // 药水被喝掉，从列表移除
            break;                                         // 一次只喝一瓶
        }
    }

    if (game.showPath) {                                   // 如果开着路径提示
        RefreshHint(game);                                 // 玩家移动后重新算路径
    }
}

// 更新怪物（史莱姆）移动
void UpdateSlime(GameData& game, float dt) {
    game.slimeMoveTimer += dt;                             // 累加怪物移动计时器
    if (game.slimeMoveTimer < SLIME_STEP_TIME) return;     // 时间没到，不能动

    game.slimeMoveTimer = 0.0f;                            // 计时器清零
    Pos next = PathFinder::NextMonsterStep(game.map, game.slime, game.player);  // 让寻路模块算出怪物下一步走哪

    // 根据移动方向更新怪物朝向
    if (next.y < game.slime.y)      game.slimeDir = Direction::UP;     // 向上走
    else if (next.y > game.slime.y) game.slimeDir = Direction::DOWN;   // 向下走
    else if (next.x < game.slime.x) game.slimeDir = Direction::LEFT;   // 向左走
    else if (next.x > game.slime.x) game.slimeDir = Direction::RIGHT;  // 向右走

    game.slime = next;                                     // 更新怪物位置
}

// 检查游戏是否结束（胜利或失败）
void CheckGameOver(GameData& game) {
    // 怪物和玩家在同一格：被碰到了
    if (game.player.x == game.slime.x && game.player.y == game.slime.y) {
        game.health -= SLIME_DAMAGE;                       // 扣血
        game.damageFlash = 0.3f;                           // 触发受伤红屏效果
        if (game.health <= 0) {                            // 血量归零
            game.health = 0;                               // 防止血量为负
            game.state = GameState::LOSE;                  // 游戏失败
            return;
        }
        PlaceSlime(game);                                  // 没死就把怪物重新放到远处
    }

    // 玩家走到终点
    if (game.map[game.player.y][game.player.x] == TILE_END) {
        game.state = GameState::WIN;                       // 游戏胜利
        return;
    }

    // 熔岩踩了两次
    if (game.lavaCount >= 2) {
        game.state = GameState::LOSE;                      // 游戏失败
    }
}

// 重新计算路径提示
void RefreshHint(GameData& game) {
    game.hintPath.clear();                                 // 先清空旧路径
    if (!game.showPath) return;                            // 提示没开就不用算

    // 复制一份地图，把熔岩当墙，找一条完全不踩熔岩的路线
    std::vector<std::vector<int>> safeMap = game.map;
    for (int y = 0; y < game.rows; ++y) {
        for (int x = 0; x < game.cols; ++x) {
            if (safeMap[y][x] == TILE_LAVA) safeMap[y][x] = TILE_WALL;  // 熔岩变墙
        }
    }
    safeMap[game.player.y][game.player.x] = TILE_FLOOR;    // 玩家正站在熔岩上时也能出提示

    PathResult result = PathFinder::ShortestPath(safeMap, game.player, game.endPos);  // 找安全路径
    if (!result.found) {
        // 安全路径找不到（必须踩熔岩），退回普通最短路径
        result = PathFinder::ShortestPath(game.map, game.player, game.endPos);
    }
    if (result.found) {
        game.hintPath = result.path;                       // 保存路径用于绘制
    }
}

}  // namespace GameController
