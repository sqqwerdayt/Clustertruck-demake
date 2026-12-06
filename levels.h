#ifndef LEVELS_H
#define LEVELS_H

#define MAX_TRUCKS 48
#define MAX_OBSTACLES 24
#define TOTAL_LEVELS 30

typedef enum {
    WORLD_DESERT = 0, // Уровни 1-10
    WORLD_FOREST = 1, // Уровни 11-20
    WORLD_WINTER = 2  // Уровни 21-30
} WorldTheme;

typedef struct {
    float x, y, z;
    float vx, vy, vz;
    float width, height, length;
    int active;
    int behavior; // 0: прямо, 1: встречный, 2: волна/прыжок, 3: антигравитация
    float phase;
} Truck;

typedef struct {
    float x, y, z;
    float w, h, d;
    int type; // 0: колонна/скала, 1: бревно/каток, 2: арка/мост, 3: трамплин
    float moveSpeed;
    float moveRange;
    float baseVal;
} Obstacle;

typedef struct {
    WorldTheme theme;
    char name[32];
    float goalZ;
    float goalY;
    int truckCount;
    Truck trucks[MAX_TRUCKS];
    int obsCount;
    Obstacle obstacles[MAX_OBSTACLES];
} LevelData;

void LoadLevel(int levelIndex, LevelData* lvl);

#endif
