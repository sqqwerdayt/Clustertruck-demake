#ifndef LEVELS_H
#define LEVELS_H

#define MAX_TRUCKS 48
#define MAX_OBSTACLES 28
#define TOTAL_LEVELS 30

typedef enum {
    WORLD_DESERT = 0, // Уровни 1-10
    WORLD_FOREST = 1, // Уровни 11-20
    WORLD_WINTER = 2  // Уровни 21-30
} WorldTheme;

typedef struct {
    float x, y, z;
    float vx, vy, vz;
    float baseVz;
    float targetX;
    float width, height, length;
    int active;
    int behavior; // 0: обычный поток, 1: встречный, 2: волна/прыжок
    float phase;
    float steerTimer;
    float rotZ; // крен при столкновении
    float rotX; // тангаж при подлете
} Truck;

typedef struct {
    float x, y, z;
    float w, h, d;
    int type; // 0: колонна/дерево/скала, 1: катящееся бревно, 2: арка
    float moveSpeed;
    float moveRange;
    float baseVal;
} Obstacle;

typedef struct {
    WorldTheme theme;
    int worldNum;
    int subNum;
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
