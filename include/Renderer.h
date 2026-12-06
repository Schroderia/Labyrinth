#pragma once

#include <string>

#include "GameData.h"

namespace Renderer 
{
    void InitWindow(const char* title);
    
    // loadAssets
    bool LoadAssets(std::string& assetDir);
    void UnloadAssets();

    void ApplyMapSize(const GameData& game);
    void DrawMenu();
    void DrawGame(const GameData& game);
    void DrawWin(const GameData& game);
    void DrawLose(const GameData& game);
} 
