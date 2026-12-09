// 控制与调度模块测试
#include "../include/GameController.h"

#include <cmath>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

#include "../include/MapManager.h"
#include "../include/PathFinder.h"

static int g_failCount = 0;

static void Check(bool condition, const char* name) 
{
    if (condition) 
    {
        std::cout << "[PASS] " << name << std::endl;
    } else 
    {
        std::cout << "[FAIL] " << name << std::endl;
        g_failCount++;
    }
}

static GameData LoadTestGame() 
{
    GameData g;
    MapManager::LoadMapFile(g, "main/assets/maze20.txt");
    return g;
}

static void TestStartGame() 
{
    std::cout << "--- 1. 开始StartGame ---" << std::endl;

    GameData g = LoadTestGame();
    GameController::StartGame(g);

    Check(g.state == GameState::PLAYING, "StartGame: 进入游戏状态");
    Check(g.player.x == g.startPos.x && g.player.y == g.startPos.y,
          "StartGame: 玩家站在起点");
    Check(g.playerDir == Direction::DOWN && g.slimeDir == Direction::DOWN,
          "StartGame: 朝向重置为向下");
    Check(g.health == INITIAL_HEALTH && g.health == 3, "StartGame: 初始生命值 = 3");
    Check(g.lavaCount == 0, "StartGame: 熔岩计数清零");
    Check(!g.showPath && g.hintPath.empty(), "StartGame: 路径提示关闭");

    Check((int)g.potions.size() == POTION_COUNT, "StartGame: 本局生成 3 瓶药水");
    bool onFloorOrGrass = true, notOnSlime = true;
    for (Pos p : g.potions) 
    {
        int t = g.map[p.y][p.x];
        if (t != TILE_FLOOR && t != TILE_GRASS) onFloorOrGrass = false;
        if (p.x == g.slime.x && p.y == g.slime.y) notOnSlime = false;
    }
    Check(onFloorOrGrass, "StartGame: 药水都刷在地板/草地上");
    Check(notOnSlime, "StartGame: 药水不和史莱姆重叠");

    Check(!(g.slime.x == g.player.x && g.slime.y == g.player.y),
          "StartGame: 史莱姆不站在玩家身上");
    Check(PathFinder::ShortestPath(g.map, g.slime, g.player).found,
          "StartGame: 史莱姆能找到通往玩家的路径");
}

static void TestRefreshHint() 
{
    std::cout << "--- 2. 路径提示RefreshHint ---" << std::endl;

    GameData g = LoadTestGame();
    GameController::StartGame(g);

    g.showPath = false;
    GameController::RefreshHint(g);
    Check(g.hintPath.empty(), "RefreshHint: 提示关闭时不产生路线");

    g.showPath = true;
    GameController::RefreshHint(g);
    Check(!g.hintPath.empty(), "RefreshHint: 提示打开时能算出路线");
    if (g.hintPath.empty()) return;

    Check(g.hintPath.front().x == g.player.x && g.hintPath.front().y == g.player.y,
          "RefreshHint: 路线从玩家当前位置出发");
    Check(g.hintPath.back().x == g.endPos.x && g.hintPath.back().y == g.endPos.y,
          "RefreshHint: 路线终点是迷宫出口");

    bool noLava = true, adjacent = true;
    for (size_t i = 0; i < g.hintPath.size(); ++i) 
    {
        Pos p = g.hintPath[i];
        if (g.map[p.y][p.x] == TILE_LAVA) noLava = false;
        if (i > 0) 
        {
            Pos q = g.hintPath[i - 1];
            if (std::abs(p.x - q.x) + std::abs(p.y - q.y) != 1) adjacent = false;
        }
    }
    Check(noLava, "RefreshHint: 提示路线不踩熔岩");
    Check(adjacent, "RefreshHint: 提示路线不出斜步、不跳格");
}

static void TestHandleInputScheduling() 
{
    std::cout << "--- 3. 输入调度 HandleInput ---" << std::endl;

    GameData g = LoadTestGame();
    GameController::StartGame(g);

    g.playerMoveTimer = 0.0f;
    GameController::HandleInput(g, 0.016f);
    Check(g.playerMoveTimer >= PLAYER_STEP_TIME,
          "HandleInput: 松开方向键后计时器回满，下次按下立即走");

    // 受伤红屏
    g.damageFlash = 0.3f;
    GameController::HandleInput(g, 0.1f);
    Check(g.damageFlash < 0.3f && g.damageFlash >= 0.0f,
          "HandleInput: 受伤红屏随时间逐渐消退");

    Check(g.player.x == g.startPos.x && g.player.y == g.startPos.y,
          "HandleInput: 没有按键时玩家原地不动");
}

static void TestWin() 
{
    std::cout << "--- 4. 胜利判定 ---" << std::endl;

    GameData g = LoadTestGame();
    GameController::StartGame(g);
    g.player = g.endPos;
    GameController::CheckGameOver(g);

    Check(g.state == GameState::WIN, "CheckGameOver: 到达终点格子即获胜");
}

static void TestLavaDeath() 
{
    std::cout << "--- 5. 熔岩判负 ---" << std::endl;

    GameData g = LoadTestGame();
    GameController::StartGame(g);

    g.lavaCount = 1;
    GameController::CheckGameOver(g);
    Check(g.state == GameState::PLAYING, "CheckGameOver: 只踩一次熔岩不判负");

    g.lavaCount = 2;
    GameController::CheckGameOver(g);
    Check(g.state == GameState::LOSE, "CheckGameOver: 第二次踩熔岩判负");
}

static void TestSlimeHit() 
{
    std::cout << "--- 6. 史莱姆接触扣血 ---" << std::endl;

    GameData g = LoadTestGame();
    GameController::StartGame(g);

    g.slime = g.player;  // 模拟被追上
    GameController::CheckGameOver(g);

    Check(g.health == INITIAL_HEALTH - SLIME_DAMAGE,
          "CheckGameOver: 被史莱姆碰到扣 2 点生命（3 -> 1）");
    Check(g.state == GameState::PLAYING, "CheckGameOver: 还有生命时游戏继续");
    Check(!(g.slime.x == g.player.x && g.slime.y == g.player.y),
          "CheckGameOver: 史莱姆被重新放到远处");
    Check(g.damageFlash > 0.0f, "CheckGameOver: 触发受伤红屏效果");

    Check(PathFinder::ShortestPath(g.map, g.slime, g.player).found,
          "CheckGameOver: 重生的史莱姆仍能追到玩家");

    g.health = 1;
    g.slime = g.player;
    GameController::CheckGameOver(g);
    Check(g.health == 0, "CheckGameOver: 生命值最低扣到 0");
    Check(g.state == GameState::LOSE, "CheckGameOver: 生命值归零判负");
}

static void TestUpdateSlime() 
{
    std::cout << "--- 7. 怪物调度 UpdateSlime ---" << std::endl;

    GameData g = LoadTestGame();
    GameController::StartGame(g);

    Pos old = g.slime;
    Pos expected = PathFinder::NextMonsterStep(g.map, g.slime, g.player);

    GameController::UpdateSlime(g, SLIME_STEP_TIME * 0.5f);
    Check(g.slime.x == old.x && g.slime.y == old.y,
          "UpdateSlime: 计时未满时原地不动");

    GameController::UpdateSlime(g, SLIME_STEP_TIME * 0.6f);
    Check(g.slime.x == expected.x && g.slime.y == expected.y,
          "UpdateSlime: 计时满后沿最短路径走一步");
    Check(g.map[g.slime.y][g.slime.x] != TILE_WALL,
          "UpdateSlime: 史莱姆不会走进墙里");
    Check(g.slimeMoveTimer < SLIME_STEP_TIME, "UpdateSlime: 走完后计时器清零重新计时");

    int oldSteps = (int)PathFinder::ShortestPath(g.map, old, g.player).path.size() - 1;
    int newSteps = (int)PathFinder::ShortestPath(g.map, g.slime, g.player).path.size() - 1;
    Check(newSteps == oldSteps - 1, "UpdateSlime: 每一步都沿最短路径向玩家前进");
}

int main() 
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);  
#endif
    std::cout << "【 控制与调度模块测试 】" << std::endl;
    TestStartGame();
    TestRefreshHint();
    TestHandleInputScheduling();
    TestWin();
    TestLavaDeath();
    TestSlimeHit();
    TestUpdateSlime();

    if (g_failCount == 0) 
    {
        std::cout << "All Controller tests passed." << std::endl;
        return 0;
    }
    std::cout << g_failCount << " Controller tests failed." << std::endl;
    return 1;
}
