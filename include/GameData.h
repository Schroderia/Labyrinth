#pragma once

#include <string>
#include <vector>


const int TILE_END   = -2;  
const int TILE_START = -1; 
const int TILE_FLOOR = 0;   
const int TILE_WALL  = 1;  
const int TILE_GRASS = 2;  
const int TILE_LAVA  = 3;   

const float PLAYER_STEP_TIME = 0.15f;
const float GRASS_SLOW_FACTOR = 3.0f;
const float SLIME_STEP_TIME = 0.8f;

const int INITIAL_HEALTH = 3; 
const int MAX_HEALTH = 3;     
const int POTION_HEAL = 1;  
const int SLIME_DAMAGE = 2; 
const int POTION_COUNT = 3;

enum class GameState { MENU, PLAYING, WIN, LOSE };

enum class Direction { DOWN = 0, LEFT = 1, RIGHT = 2, UP = 3 };

struct Pos {
    int x = 0;
    int y = 0;
};

inline bool operator==(const Pos& a, const Pos& b) { return a.x == b.x && a.y == b.y; }
inline bool operator!=(const Pos& a, const Pos& b) { return !(a == b); }

struct GameData {
    GameState state = GameState::MENU;

    std::vector<std::vector<int>> map; 
    int rows = 0;
    int cols = 0;

    Pos startPos;
    Pos endPos; 
    Pos player;
    Pos slime;  

    Direction playerDir = Direction::DOWN;
    Direction slimeDir = Direction::DOWN;

    float playerMoveTimer = 0.0f;
    float slimeMoveTimer = 0.0f; 

    int lavaCount = 0;
    int health = INITIAL_HEALTH;
    std::vector<Pos> potions; 
    float damageFlash = 0.0f;

    bool showPath = false;
    std::vector<Pos> hintPath;

    bool randomMap = false;
    std::string assetDir;
};