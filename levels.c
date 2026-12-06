#include "levels.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static float RandRange(float minV, float maxV) {
    return minV + ((float)rand() / (float)RAND_MAX) * (maxV - minV);
}

static void AddTruck(LevelData* lvl, float x, float y, float z, float vz, int behavior, float phase) {
    if (lvl->truckCount >= MAX_TRUCKS) return;
    Truck* t = &lvl->trucks[lvl->truckCount++];
    t->x = x;
    t->y = 0.0f; // Жестко ставим на землю, чтобы не было летающих фур
    t->z = z;
    t->vx = 0.0f;
    t->vy = 0.0f;
    t->vz = vz;
    t->baseVz = vz;
    t->targetX = x;
    t->width = 2.6f;
    t->height = 2.8f;
    t->length = 8.5f;
    t->active = 1;
    t->behavior = behavior;
    t->phase = phase;
    t->steerTimer = RandRange(0.5f, 2.5f);
    t->rotZ = 0.0f;
    t->rotX = 0.0f;
}

static void AddObstacle(LevelData* lvl, float x, float y, float z, float w, float h, float d, int type, float speed, float range) {
    if (lvl->obsCount >= MAX_OBSTACLES) return;
    Obstacle* o = &lvl->obstacles[lvl->obsCount++];
    o->x = x; o->y = y; o->z = z;
    o->w = w; o->h = h; o->d = d;
    o->type = type;
    o->moveSpeed = speed;
    o->moveRange = range;
    o->baseVal = (type == 1) ? x : y;
}

void LoadLevel(int levelIndex, LevelData* lvl) {
    if (levelIndex < 0) levelIndex = 0;
    if (levelIndex >= TOTAL_LEVELS) levelIndex = TOTAL_LEVELS - 1;

    srand(1337 + levelIndex * 79);

    lvl->truckCount = 0;
    lvl->obsCount = 0;

    int world = levelIndex / 10;
    int sub = (levelIndex % 10) + 1;
    lvl->theme = (WorldTheme)world;
    lvl->worldNum = world + 1;
    lvl->subNum = sub;
    lvl->goalY = 0.0f;

    if (world == WORLD_DESERT) {
        sprintf(lvl->name, "DESERT %d:%d", lvl->worldNum, sub);
    } else if (world == WORLD_FOREST) {
        sprintf(lvl->name, "FOREST %d:%d", lvl->worldNum, sub);
    } else {
        sprintf(lvl->name, "WINTER %d:%d", lvl->worldNum, sub);
    }

    // Стартовый грузовик прямо под игроком
    AddTruck(lvl, 0.0f, 0.0f, 0.0f, -15.0f, 0, 0.0f);

    if (world == WORLD_DESERT) {
        lvl->goalZ = -145.0f - sub * 16.0f;
        int rows = 11 + sub;
        for (int i = 1; i <= rows; i++) {
            float z = -i * 13.5f;
            float lane = ((i % 3) - 1) * 4.2f + RandRange(-1.0f, 1.0f);
            AddTruck(lvl, lane, 0.0f, z, -15.5f - RandRange(0.0f, 2.5f), 0, (float)i);

            if (sub >= 3 && i % 2 == 0) {
                float lane2 = (lane > 0) ? lane - 4.5f : lane + 4.5f;
                AddTruck(lvl, lane2, 0.0f, z - RandRange(1.0f, 4.0f), -16.0f, 0, (float)i * 0.5f);
            }
            if (sub >= 7 && i % 4 == 0) {
                // Встречная фура для создания аварий
                AddTruck(lvl, RandRange(-3.0f, 3.0f), 0.0f, z - 18.0f, 11.0f, 1, 0.0f);
            }

            // Колонны и арки каньона
            if (i % 3 == 0) {
                float colX = (i % 6 == 0) ? -6.5f : 6.5f;
                AddObstacle(lvl, colX, 0.0f, z - 4.0f, 2.6f, 14.0f, 2.6f, 0, 0, 0);
                if (sub >= 4) {
                    AddObstacle(lvl, 0.0f, 11.5f, z - 4.0f, 18.0f, 2.0f, 2.6f, 2, 0, 0);
                }
            }
        }
    } else if (world == WORLD_FOREST) {
        lvl->goalZ = -160.0f - sub * 17.0f;
        int rows = 12 + sub;
        for (int i = 1; i <= rows; i++) {
            float z = -i * 14.0f;
            float lane = sinf(i * 0.9f) * 5.2f;
            // Все фуры теперь едут по земле, без зависания в воздухе!
            AddTruck(lvl, lane, 0.0f, z, -16.5f - RandRange(0.0f, 3.0f), 0, (float)i);

            if (i % 2 == 1) {
                float lane2 = -lane * 0.8f;
                AddTruck(lvl, lane2, 0.0f, z - 2.5f, -17.0f, 0, (float)i);
            }

            // Деревья на трассе (фуры при задевании будут отлетать!)
            if (i % 3 == 0) {
                float treeX = (i % 2 == 0) ? -4.8f : 4.8f;
                AddObstacle(lvl, treeX, 0.0f, z - 5.0f, 2.2f, 16.0f, 2.2f, 0, 0, 0);
            }
            if (sub >= 4 && i % 4 == 0) {
                AddObstacle(lvl, 0.0f, 0.6f, z - 7.0f, 14.0f, 1.4f, 1.4f, 1, 2.2f, 4.5f);
            }
        }
    } else {
        lvl->goalZ = -175.0f - sub * 18.0f;
        int rows = 13 + sub;
        for (int i = 1; i <= rows; i++) {
            float z = -i * 14.5f;
            float lane = ((i % 4) - 1.5f) * 3.8f;
            int beh = (sub >= 5 && i % 4 == 0) ? 2 : 0;
            AddTruck(lvl, lane, 0.0f, z, -18.0f - RandRange(0.0f, 3.0f), beh, (float)i * 0.8f);

            if (i % 2 == 0) {
                AddTruck(lvl, -lane, 0.0f, z - 3.0f, -18.5f, 0, (float)i);
            }
            if (i % 3 == 0) {
                AddObstacle(lvl, -7.2f, 0.0f, z, 3.2f, 15.0f, 3.2f, 0, 0, 0);
                AddObstacle(lvl,  7.2f, 0.0f, z, 3.2f, 15.0f, 3.2f, 0, 0, 0);
            }
        }
    }
}
