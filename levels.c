#include "levels.h"
#include <stdio.h>
#include <math.h>

static void AddTruck(LevelData* lvl, float x, float y, float z, float vz, int behavior, float phase) {
    if (lvl->truckCount >= MAX_TRUCKS) return;
    Truck* t = &lvl->trucks[lvl->truckCount++];
    t->x = x; t->y = y; t->z = z;
    t->vx = 0.0f; t->vy = 0.0f; t->vz = vz;
    t->width = 2.6f;
    t->height = 2.8f;
    t->length = 8.5f;
    t->active = 1;
    t->behavior = behavior;
    t->phase = phase;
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

    lvl->truckCount = 0;
    lvl->obsCount = 0;

    int world = levelIndex / 10;
    int sub = (levelIndex % 10) + 1;
    lvl->theme = (WorldTheme)world;
    lvl->goalY = 0.0f;

    if (world == WORLD_DESERT) {
        sprintf(lvl->name, "WORLD 1: DESERT - %d", sub);
    } else if (world == WORLD_FOREST) {
        sprintf(lvl->name, "WORLD 2: FOREST - %d", sub);
    } else {
        sprintf(lvl->name, "WORLD 3: WINTER - %d", sub);
    }

    // Стартовый грузовик прямо под игроком
    AddTruck(lvl, 0.0f, 0.0f, 0.0f, -14.0f, 0, 0.0f);

    if (world == WORLD_DESERT) {
        // МИР 1: ПУСТЫНЯ (Каньоны, арки, встречные фуры как на Desert 8)
        lvl->goalZ = -130.0f - sub * 15.0f;
        int rows = 10 + sub;
        for (int i = 1; i <= rows; i++) {
            float z = -i * 13.5f;
            float lane = ((i % 3) - 1) * 3.8f;
            if (sub >= 4 && i % 2 == 0) {
                AddTruck(lvl, -3.5f, 0.0f, z, -15.0f, 0, 0);
                AddTruck(lvl,  3.5f, 0.0f, z - 2.0f, -15.0f, 0, 0);
            } else if (sub == 8 && i % 3 == 0) {
                // Отсылка к Desert 8: встречный грузовик
                AddTruck(lvl, lane, 0.0f, z - 20.0f, 12.0f, 1, 0);
            } else {
                AddTruck(lvl, lane, 0.0f, z, -14.5f - (sub * 0.3f), 0, 0);
            }
            // Песчаные арки и колонны по бокам
            if (i % 4 == 0) {
                AddObstacle(lvl, -9.0f, 0.0f, z, 3.0f, 14.0f, 3.0f, 0, 0, 0);
                AddObstacle(lvl,  9.0f, 0.0f, z, 3.0f, 14.0f, 3.0f, 0, 0, 0);
                if (sub >= 3) {
                    AddObstacle(lvl, 0.0f, 11.0f, z, 21.0f, 2.0f, 3.0f, 2, 0, 0);
                }
            }
        }
    } else if (world == WORLD_FOREST) {
        // МИР 2: ЛЕС (Парящие грузовики как на Forest 3, деревья, катящиеся бревна)
        lvl->goalZ = -150.0f - sub * 16.0f;
        int rows = 11 + sub;
        for (int i = 1; i <= rows; i++) {
            float z = -i * 14.0f;
            float lane = sinf(i * 1.1f) * 5.0f;
            if (sub == 3 || (sub >= 6 && i % 3 == 0)) {
                // Отсылка к Forest 3: антигравитационные парящие фуры
                AddTruck(lvl, lane, 2.5f + (i % 2) * 1.5f, z, -4.0f, 3, (float)i);
            } else {
                AddTruck(lvl, lane, 0.0f, z, -16.0f - (sub * 0.3f), 0, 0);
            }
            // Деревья и препятствия на трассе
            if (i % 3 == 0) {
                float treeX = (lane > 0) ? -4.5f : 4.5f;
                AddObstacle(lvl, treeX, 0.0f, z, 2.2f, 16.0f, 2.2f, 0, 0, 0);
            }
            if (sub >= 5 && i % 4 == 0) {
                // Поперечное бревно
                AddObstacle(lvl, 0.0f, 0.5f, z - 6.0f, 14.0f, 1.4f, 1.4f, 1, 2.5f, 4.0f);
            }
        }
    } else {
        // МИР 3: ЗИМА (Ледяные трамплины, подпрыгивающие на бревнах фуры как на Winter 8)
        lvl->goalZ = -165.0f - sub * 18.0f;
        int rows = 12 + sub;
        for (int i = 1; i <= rows; i++) {
            float z = -i * 14.5f;
            float lane = ((i % 4) - 1.5f) * 3.5f;
            if (sub == 8 || (sub >= 4 && i % 2 == 0)) {
                // Отсылка к Winter 8: фуры подпрыгивают на волнах/бревнах
                AddTruck(lvl, lane, 0.0f, z, -17.0f, 2, (float)i * 0.9f);
            } else {
                AddTruck(lvl, lane, 0.0f, z, -17.5f - (sub * 0.35f), 0, 0);
            }
            if (i % 3 == 0) {
                // Ледяные скалы
                AddObstacle(lvl, -8.5f, 0.0f, z, 4.0f, 15.0f, 4.0f, 0, 0, 0);
                AddObstacle(lvl,  8.5f, 0.0f, z, 4.0f, 15.0f, 4.0f, 0, 0, 0);
            }
        }
    }
}
