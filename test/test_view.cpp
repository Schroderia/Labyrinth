// 视图与渲染模块测试：
#include <iostream>
#include <string>

#include "GameController.h"
#include "GameData.h"
#include "MapManager.h"
#include "Renderer.h"
#include "raylib.h"

#ifdef _WIN32
extern "C" int __stdcall SetConsoleOutputCP(unsigned int codePage);
#endif

static int g_failCount = 0;

static void Check(bool condition, const std::string& name) {
    if (condition) {
        std::cout << "[PASS] " << name << std::endl;
    } else {
        std::cout << "[FAIL] " << name << std::endl;
        g_failCount++;
    }
}

// 渲染指定界面一帧
static void RenderAndCheck(const GameData& game, GameState screen, const char* name) 
{
    for (int i = 0; i < 5; ++i) 
    {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        EndDrawing();
    }

    RenderTexture2D canvas = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());
    BeginTextureMode(canvas);
    ClearBackground(RAYWHITE);
    switch (screen) 
    {
        case GameState::MENU:    Renderer::DrawMenu(); break;
        case GameState::PLAYING: Renderer::DrawGame(game); break;
        case GameState::WIN:     Renderer::DrawWin(game); break;
        case GameState::LOSE:    Renderer::DrawLose(game); break;
    }
    EndTextureMode();

    Image image = LoadImageFromTexture(canvas.texture);
    UnloadRenderTexture(canvas);

    int w = image.width;
    int h = image.height;
    bool sizeOK = (image.data != nullptr) && w == GetScreenWidth() && h == GetScreenHeight();
    Check(sizeOK, std::string(name) + ": 渲染结果尺寸正确");
    if (!sizeOK) 
    {
        UnloadImage(image);
        return;
    }

    // 统计接近纯黑的像素比例：黑屏或渲染失败时这个比例会非常高
    Color* pixels = LoadImageColors(image);
    long total = (long)w * h;
    long dark = 0;
    for (long i = 0; i < total; ++i) {
        if ((int)pixels[i].r + pixels[i].g + pixels[i].b < 30) ++dark;
    }
    UnloadImageColors(pixels);
    UnloadImage(image);

    double darkPercent = 100.0 * dark / total;
    std::cout << "       " << name << ": " << w << "x" << h
              << ", 近黑像素 " << darkPercent << "%" << std::endl;
    Check(darkPercent < 5.0, std::string(name) + ": 画面有内容（近黑像素 < 5%）");
}

int main() 
{
#ifdef _WIN32
    SetConsoleOutputCP(65001); 
#endif
    std::cout << "【 视图与渲染模块测试 】" << std::endl;

    GameData game;
    SetConfigFlags(FLAG_WINDOW_HIDDEN);  // 隐藏窗口：测试时不再闪出窗口
    Renderer::InitWindow("Maze Game - View Test");
    Check(true, "InitWindow: 游戏窗口创建成功（隐藏模式）");

    Check(Renderer::LoadAssets(game.assetDir), "LoadAssets: 全部贴图资源加载成功");

    // 先按真实游戏的流程加载地图、调整窗口大小
    Check(MapManager::LoadMapFile(game, game.assetDir + "maze20.txt"),
          "LoadMapFile: 固定地图加载成功");
    Renderer::ApplyMapSize(game);
    PollInputEvents();
    Check(GetScreenWidth() == 760 && GetScreenHeight() == 796,
          "ApplyMapSize: 20x20 地图窗口为 760x796（19 圈可见格子 + 36px HUD）");

    std::cout << "--- 开始菜单 ---" << std::endl;
    RenderAndCheck(game, GameState::MENU, "01_menu 开始菜单");

    std::cout << "--- 固定地图开局 ---" << std::endl;
    GameController::StartGame(game);
    RenderAndCheck(game, GameState::PLAYING, "02_playing 固定地图开局");

    std::cout << "--- 路径提示 ---" << std::endl;
    game.showPath = true;
    GameController::RefreshHint(game);
    RenderAndCheck(game, GameState::PLAYING, "03_hint 路径提示");

    std::cout << "--- 第一次踩熔岩警告 ---" << std::endl;
    game.lavaCount = 1;
    game.health = 2;
    RenderAndCheck(game, GameState::PLAYING, "04_lava 熔岩警告");

    std::cout << "--- 受伤红屏 ---" << std::endl;
    game.damageFlash = 0.3f;
    RenderAndCheck(game, GameState::PLAYING, "05_flash 受伤红屏");
    game.damageFlash = 0.0f;

    std::cout << "--- 胜利界面 ---" << std::endl;
    game.showPath = false;
    game.hintPath.clear();
    game.lavaCount = 0;
    game.health = MAX_HEALTH;
    game.player = game.endPos;
    RenderAndCheck(game, GameState::WIN, "06_win 胜利界面");

    std::cout << "--- 失败界面（熔岩） ---" << std::endl;
    game.lavaCount = 2;
    RenderAndCheck(game, GameState::LOSE, "07_lose 失败-熔岩");

    std::cout << "--- 失败界面（史莱姆） ---" << std::endl;
    game.lavaCount = 0;
    RenderAndCheck(game, GameState::LOSE, "08_lose 失败-史莱姆");

    std::cout << "--- 随机迷宫 ---" << std::endl;
    MapManager::GenerateRandomMap(game, 20, 20);
    Renderer::ApplyMapSize(game);
    PollInputEvents();
    GameController::StartGame(game);
    RenderAndCheck(game, GameState::PLAYING, "09_random 随机迷宫");

    Renderer::UnloadAssets();
    CloseWindow();

    if (g_failCount == 0) 
    {
        std::cout << "All ViewAndRender tests passed." << std::endl;
        return 0;
    }
    std::cout << g_failCount << " ViewAndRender tests failed." << std::endl;
    return 1;
}
