#include "Renderer.h"

#include <string>

#include "raylib.h"

namespace Renderer 
{

    static const int TILE_SIZE = 40;   // 每个格子显示的像素大小
    static const int HUD_HEIGHT = 36;  // 顶部信息栏高度
    static const int MIN_WIDTH = 640;  // 窗口最小宽度

    static Texture2D texWall, texFloor, texGrass, texLava;
    static Texture2D texStart, texEnd, texPlayer, texSlime;
    static Texture2D texHeart, texPotion;

    static void DrawTextureScaled(Texture2D tex, float x, float y, float width, float height) 
    {
        Rectangle source = {0.0f, 0.0f, (float)tex.width, (float)tex.height};
        Rectangle dest = {x, y, width, height};
        DrawTexturePro(tex, source, dest, {0.0f, 0.0f}, 0.0f, WHITE);
    }

    static void DrawCellTexture(Texture2D tex, int col, int row, int originX, int originY, float destWidth, float destHeight) 
    {
        DrawTextureScaled(tex,
                      originX + col * TILE_SIZE + (TILE_SIZE - destWidth) / 2.0f,
                      originY + row * TILE_SIZE + (TILE_SIZE - destHeight) / 2.0f,
                      destWidth, destHeight);
    }

    static void DrawSprite(Texture2D tex, int col, int row, Direction dir,int originX, int originY) 
    {
        float frameWidth = (float)tex.width / 3.0f;
        float frameHeight = (float)tex.height / 4.0f;

        Rectangle source = 
        {
            frameWidth,                             
            frameHeight * static_cast<int>(dir),    
            frameWidth,
            frameHeight
        };
        Rectangle dest = {
            (float)(originX + col * TILE_SIZE),
            (float)(originY + row * TILE_SIZE),
            (float)TILE_SIZE,
            (float)TILE_SIZE
        };
        DrawTexturePro(tex, source, dest, {0.0f, 0.0f}, 0.0f, WHITE);
    }

    static int MapOriginX(const GameData& game) 
    {
        return (GetScreenWidth() - (game.cols - 1) * TILE_SIZE) / 2;
    }

    void InitWindow(const char* title) 
    {
    ::InitWindow(800, 600, title);  
    SetTargetFPS(60);
    }

    bool LoadAssets(std::string& assetDir) 
    {
        const std::string candidates[] = {
            "main/assets/", "assets/", "../main/assets/", "../assets/"
        };
        for (const std::string& dir : candidates) 
        {
            if (FileExists((dir + "wall.png").c_str())) 
            {
                assetDir = dir;
                break;
            }
        }
        if (assetDir.empty()) return false;

        texWall   = LoadTexture((assetDir + "wall.png").c_str());
        texFloor  = LoadTexture((assetDir + "floor.png").c_str());
        texGrass  = LoadTexture((assetDir + "grass.png").c_str());
        texLava   = LoadTexture((assetDir + "lava.png").c_str());
        texStart  = LoadTexture((assetDir + "start.png").c_str());
        texEnd    = LoadTexture((assetDir + "end.png").c_str());
        texPlayer = LoadTexture((assetDir + "character.png").c_str());
        texSlime  = LoadTexture((assetDir + "slime.png").c_str());
        texHeart  = LoadTexture((assetDir + "heart.png").c_str());
        texPotion = LoadTexture((assetDir + "potion.png").c_str());
        return true;
    }

    void UnloadAssets() 
    {
        UnloadTexture(texWall);
        UnloadTexture(texFloor);
        UnloadTexture(texGrass);
        UnloadTexture(texLava);
        UnloadTexture(texStart);
        UnloadTexture(texEnd);
        UnloadTexture(texPlayer);
        UnloadTexture(texSlime);
        UnloadTexture(texHeart);
        UnloadTexture(texPotion);
    }

    void ApplyMapSize(const GameData& game) 
    {
        int width = (game.cols - 1) * TILE_SIZE;
        if (width < MIN_WIDTH) width = MIN_WIDTH;
        int height = (game.rows - 1) * TILE_SIZE + HUD_HEIGHT;
        SetWindowSize(width, height);
    }

    void DrawMenu() 
    {
        int w = GetScreenWidth();
        int h = GetScreenHeight();

        const char* title = "MAZE GAME";
        DrawText(title, (w - MeasureText(title, 50)) / 2, h / 2 - 170, 50, DARKBLUE);

        const char* lines[] = 
        {
        "SPACE : start game",
        "G : generate a random maze",
        "",
        "Move: arrow keys / WASD    Path hint: P",
        "Grass slows you down. Lava kills on the 2nd step!",
        "Potions heal +1 HP (max 3). A slime hit costs 2 HP."
        };
        int y = h / 2 - 60;
        for (const char* line : lines) 
        {
            DrawText(line, (w - MeasureText(line, 20)) / 2, y, 20, DARKGRAY);
            y += 30;
        }
    }

    void DrawGame(const GameData& game) 
    {
        int originX = MapOriginX(game);
        int originY = HUD_HEIGHT;

        for (int y = 0; y < game.rows - 1; ++y) 
        {
            for (int x = 0; x < game.cols - 1; ++x) 
            {
                switch (game.map[y][x]) 
                {
                    case TILE_WALL:  DrawCellTexture(texWall, x, y, originX, originY, TILE_SIZE, TILE_SIZE); break;
                    case TILE_GRASS: DrawCellTexture(texGrass, x, y, originX, originY, TILE_SIZE, TILE_SIZE); break;
                    case TILE_LAVA:  DrawCellTexture(texLava, x, y, originX, originY, TILE_SIZE, TILE_SIZE); break;
                    case TILE_START: DrawCellTexture(texStart, x, y, originX, originY, TILE_SIZE, TILE_SIZE); break;
                    case TILE_END:   DrawCellTexture(texEnd, x, y, originX, originY, TILE_SIZE, TILE_SIZE); break;
                    default:         DrawCellTexture(texFloor, x, y, originX, originY, TILE_SIZE, TILE_SIZE); break;
                }
            }
        }

        for (size_t i = 1; i < game.hintPath.size(); ++i) 
        {
            float cx = originX + game.hintPath[i].x * TILE_SIZE + TILE_SIZE / 2.0f;
            float cy = originY + game.hintPath[i].y * TILE_SIZE + TILE_SIZE / 2.0f;
            DrawCircle((int)cx, (int)cy, TILE_SIZE * 0.18f, Color{255, 200, 0, 190});
        }

        // 药水
        for (Pos p : game.potions) 
        {
            DrawCellTexture(texPotion, p.x, p.y, originX, originY,
                        TILE_SIZE * 0.72f, TILE_SIZE * 0.72f);
        }

        // 怪物和人物
        DrawSprite(texSlime, game.slime.x, game.slime.y, game.slimeDir, originX, originY);
        DrawSprite(texPlayer, game.player.x, game.player.y, game.playerDir, originX, originY);

        // 顶部信息栏
        DrawRectangle(0, 0, GetScreenWidth(), HUD_HEIGHT, Color{30, 30, 30, 255});
        DrawText("Arrows/WASD: move   P: path hint   R: restart", 8, 10, 16, LIGHTGRAY);

        std::string status = "Lava: " + std::to_string(game.lavaCount) + "/2   Hint: " +
                         (game.showPath ? "ON" : "OFF");
        int statusWidth = MeasureText(status.c_str(), 16);
        int statusX = GetScreenWidth() - statusWidth - 8;
        DrawText(status.c_str(), statusX, 10, 16,
             game.lavaCount > 0 ? ORANGE : LIGHTGRAY);

        // 生命值
        int iconSize = 18;
        float heartHeight = iconSize * (float)texHeart.height / (float)texHeart.width;
        int heartX = statusX - game.health * (iconSize + 2) - 12;
        for (int i = 0; i < game.health; ++i) 
        {
            DrawTextureScaled(texHeart, (float)(heartX + i * (iconSize + 2)),
                          (HUD_HEIGHT - heartHeight) / 2.0f,
                          (float)iconSize, heartHeight);
        }

        // 已经踩过一次熔岩时警告
        if (game.lavaCount == 1) 
        {
            const char* warning = "Careful! The next lava step will kill you!";
            int tw = MeasureText(warning, 18);
            int wx = (GetScreenWidth() - tw) / 2;
            int wy = HUD_HEIGHT + (game.rows - 1) * TILE_SIZE - 30;
            DrawRectangle(wx - 6, wy - 4, tw + 12, 26, Color{0, 0, 0, 160});
            DrawText(warning, wx, wy, 18, RED);
        }

        // 被怪物碰到
        if (game.damageFlash > 0.0f) 
        {
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{255, 0, 0, 90});
        }
    }

    // 胜利 / 失败的画面
    static void DrawEndOverlay(const GameData& game, const char* title, Color titleColor, const char* subtitle) 
    {
        DrawGame(game);

        int w = GetScreenWidth();
        int h = GetScreenHeight();
        DrawRectangle(0, 0, w, h, Color{0, 0, 0, 150});

        DrawText(title, (w - MeasureText(title, 50)) / 2, h / 2 - 80, 50, titleColor);
        DrawText(subtitle, (w - MeasureText(subtitle, 20)) / 2, h / 2 - 10, 20, RAYWHITE);

        const char* tip = "Press R to restart    M to menu";
        DrawText(tip, (w - MeasureText(tip, 20)) / 2, h / 2 + 40, 20, LIGHTGRAY);
    }

    void DrawWin(const GameData& game) 
    {
        DrawEndOverlay(game, "YOU WIN!", GOLD, "You reached the exit.");
    }

    void DrawLose(const GameData& game) 
    {
        const char* reason = game.lavaCount >= 2 ? "You stepped on lava twice!" : "The slime caught you!";
        DrawEndOverlay(game, "GAME OVER", RED, reason);
    }

}  
