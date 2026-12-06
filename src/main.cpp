#include <iostream>
#include <string>
#include "raylib.h"
#include "GameController.h"
#include "GameData.h"
#include "MapManager.h"
#include "Renderer.h"

// 加载地图文件，失败则生成随机迷宫兜底
static void LoadMap(GameData& game, const std::string& path) 
{
    if (!MapManager::LoadMapFile(game, path)) {
        std::cout << "Fallback to a random maze." << std::endl;
        MapManager::GenerateRandomMap(game, 20, 20);
    }
    Renderer::ApplyMapSize(game);  // 地图尺寸变了，通知渲染层
}

int main() {
    GameData game;

    Renderer::InitWindow("Maze Game");

    // 资源目录缺失则无法运行，直接退出
    if (!Renderer::LoadAssets(game.assetDir))
    {
        std::cout << "Error: cannot find the assets folder." << std::endl;
        CloseWindow();
        system("pause");
        return 1;
    }

    LoadMap(game, game.assetDir + "maze20.txt");

    // 主循环：每帧 = 读输入 -> 更新逻辑 -> 绘制画面
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();  // 帧间隔，保证移动速度不受帧率影响

       // 逻辑更新
        switch (game.state) 
        {
            case GameState::MENU:  //主菜单
                if (IsKeyPressed(KEY_SPACE)) 
                {
                    GameController::StartGame(game);        // 按下空格键开始
                } else if (IsKeyPressed(KEY_G)) 
                
                {
                    MapManager::GenerateRandomMap(game, 20, 20);  // 随机新图
                    Renderer::ApplyMapSize(game);
                    GameController::StartGame(game);
                }
                break;

            case GameState::PLAYING:  // 游戏中
                if (IsKeyPressed(KEY_R)) 
                {
                    GameController::StartGame(game);  // R：重开
                    break;  // 本帧不再更新，避免重开当帧多余移动
                }
                GameController::HandleInput(game, dt);   // 玩家移动
                GameController::UpdateSlime(game, dt);   // 敌人移动
                GameController::CheckGameOver(game);     // 胜负判定
                break;

            case GameState::WIN:
            case GameState::LOSE:  // 结算画面
                if (IsKeyPressed(KEY_R)) 
                {
                    if (game.randomMap) 
                    {  // 随机图则每局重新生成
                        MapManager::GenerateRandomMap(game, game.rows, game.cols);
                        Renderer::ApplyMapSize(game);
                    }
                    GameController::StartGame(game);
                } else if (IsKeyPressed(KEY_M)) 
                {
                    game.state = GameState::MENU;  // 按M键返回主菜单
                }
                break;
        }

        //绘制背景
        BeginDrawing();
        ClearBackground(RAYWHITE);  //防止生成残影

        switch (game.state) {
            case GameState::MENU:    Renderer::DrawMenu();     break;
            case GameState::PLAYING: Renderer::DrawGame(game); break;
            case GameState::WIN:     Renderer::DrawWin(game);  break;
            case GameState::LOSE:    Renderer::DrawLose(game); break;
        }
        EndDrawing();
    }

    Renderer::UnloadAssets();  //释放资源
    CloseWindow();
    return 0;
}
