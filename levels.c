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
    t->y = 0.0f;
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

    float baseSpeed = -15.0f - (world * 1.2f) - (sub * 0.25f);

    // СТАРТОВАЯ ГРУППА: фура под игроком + две фуры сразу рядом с ней (слева и спереди-справа)
    AddTruck(lvl,  0.0f, 0.0f,  0.0f, baseSpeed, 0, 0.0f);
    AddTruck(lvl, -3.4f, 0.0f, -3.5f, baseSpeed, 0, 0.4f);
    AddTruck(lvl,  3.4f, 0.0f, -6.5f, baseSpeed, 0, 0.8f);

    if (world == WORLD_DESERT) {
        lvl->goalZ = -135.0f - sub * 14.0f;
        int rows = 13 + sub;
        for (int i = 1; i <= rows; i++) {
            // Плотный интервал 10.2м (при длине фуры 8.5м зазор всего ~1.7м)
            float z = -5.0f - i * 10.2f;
            float lane = ((i % 3) - 1) * 3.6f + RandRange(-0.8f, 0.8f);
            AddTruck(lvl, lane, 0.0f, z, baseSpeed - RandRange(0.0f, 1.5f), 0, (float)i);

            if (i % 2 == 0) {
                float lane2 = (lane > 0) ? lane - 3.8f : lane + 3.8f;
                AddTruck(lvl, lane2, 0.0f, z - RandRange(1.5f, 4.0f), baseSpeed, 0, (float)i * 0.5f);
            }
            if (sub >= 7 && i % 5 == 0) {
                AddTruck(lvl, RandRange(-2.5f, 2.5f), 0.0f, z - 16.0f, 10.0f, 1, 0.0f);
            }

            if (i % 4 == 0) {
                float colX = (i % 8 == 0) ? -6.8f : 6.8f;
                AddObstacle(lvl, colX, 0.0f, z - 4.0f, 2.5f, 14.0f, 2.5f, 0, 0, 0);
                if (sub >= 4) {
                    AddObstacle(lvl, 0.0f, 11.5f, z - 4.0f, 18.0f, 2.0f, 2.5f, 2, 0, 0);
                }
            }
        }
    } else if (world == WORLD_FOREST) {
        lvl->goalZ = -145.0f - sub * 15.0f;
        int rows = 14 + sub;
        for (int i = 1; i <= rows; i++) {
            float z = -5.0f - i * 10.4f;
            float lane = sinf(i * 0.85f) * 4.5f;
            AddTruck(lvl, lane, 0.0f, z, baseSpeed - RandRange(0.0f, 1.8f), 0, (float)i);

            if (i % 2 == 1) {
                float lane2 = (lane > 0) ? lane - 3.9f : lane + 3.9f;
                AddTruck(lvl, lane2, 0.0f, z - 2.5f, baseSpeed, 0, (float)i);
            }

            if (i % 4 == 0) {
                float treeX = (i % 8 == 0) ? -5.2f : 5.2f;
                AddObstacle(lvl, treeX, 0.0f, z - 5.0f, 2.0f, 16.0f, 2.0f, 0, 0, 0);
            }
            if (sub >= 4 && i % 5 == 0) {
                AddObstacle(lvl, 0.0f, 0.6f, z - 6.0f, 14.0f, 1.4f, 1.4f, 1, 2.0f, 4.2f);
            }
        }
    } else {
        lvl->goalZ = -155.0f - sub * 16.0f;
        int rows = 15 + sub;
        for (int i = 1; i <= rows; i++) {
            float z = -5.0f - i * 10.5f;
            float lane = ((i % 4) - 1.5f) * 3.4f;
            int beh = (sub >= 5 && i % 4 == 0) ? 2 : 0;
            AddTruck(lvl, lane, 0.0f, z, baseSpeed - RandRange(0.0f, 2.0f), beh, (float)i * 0.8f);

            if (i % 2 == 0) {
                float lane2 = (lane > 0) ? lane - 3.7f : lane + 3.7f;
                AddTruck(lvl, lane2, 0.0f, z - 3.0f, baseSpeed, 0, (float)i);
            }
            if (i % 4 == 0) {
                AddObstacle(lvl, -7.2f, 0.0f, z, 3.0f, 15.0f, 3.0f, 0, 0, 0);
                AddObstacle(lvl,  7.2f, 0.0f, z, 3.0f, 15.0f, 3.0f, 0, 0, 0);
            }
        }
    }
}
