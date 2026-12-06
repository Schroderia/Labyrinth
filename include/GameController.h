#pragma once

#include "GameData.h"

namespace GameController {

// 开始一局新游戏（重置小人、怪物、计时器和各种计数）
void StartGame(GameData& game);

// 处理玩家输入（方向键移动、路径提示开关）
void HandleInput(GameData& game, float dt);

// 怪物沿最短路径向小人移动
void UpdateSlime(GameData& game, float dt);

// 判断胜利 / 失败
void CheckGameOver(GameData& game);

// 重新计算路径提示
void RefreshHint(GameData& game);

}  // namespace GameController
