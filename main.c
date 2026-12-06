#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "levels.h"

PSP_MODULE_INFO("ClustertruckPSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define BUF_WIDTH  512
#define SCR_WIDTH  480
#define SCR_HEIGHT 272

static unsigned int __attribute__((aligned(16))) list[262144];

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

typedef struct {
    unsigned int color;
    short x, y, z;
    short pad;
} Vertex2D;

typedef enum {
    STATE_MENU = 0,
    STATE_PLAYING = 1,
    STATE_DEAD = 2,
    STATE_COMPLETE = 3
} GameState;

static float RandFloat(float minV, float maxV) {
    return minV + ((float)rand() / (float)RAND_MAX) * (maxV - minV);
}

static void DrawBox(float cx, float cy, float cz, float w, float h, float d, unsigned int colTop, unsigned int colSide, unsigned int colFront) {
    float hw = w * 0.5f;
    float hh = h * 0.5f;
    float hd = d * 0.5f;

    Vertex* v = (Vertex*)sceGuGetMemory(36 * sizeof(Vertex));

    float x0 = cx - hw, x1 = cx + hw;
    float y0 = cy - hh, y1 = cy + hh;
    float z0 = cz - hd, z1 = cz + hd;

    v[0] = (Vertex){colTop, x0, y1, z1}; v[1] = (Vertex){colTop, x1, y1, z1}; v[2] = (Vertex){colTop, x1, y1, z0};
    v[3] = (Vertex){colTop, x0, y1, z1}; v[4] = (Vertex){colTop, x1, y1, z0}; v[5] = (Vertex){colTop, x0, y1, z0};

    v[6] = (Vertex){colSide, x0, y0, z0}; v[7] = (Vertex){colSide, x1, y0, z0}; v[8] = (Vertex){colSide, x1, y0, z1};
    v[9] = (Vertex){colSide, x0, y0, z0}; v[10] = (Vertex){colSide, x1, y0, z1}; v[11] = (Vertex){colSide, x0, y0, z1};

    v[12] = (Vertex){colFront, x0, y0, z0}; v[13] = (Vertex){colFront, x0, y1, z0}; v[14] = (Vertex){colFront, x1, y1, z0};
    v[15] = (Vertex){colFront, x0, y0, z0}; v[16] = (Vertex){colFront, x1, y1, z0}; v[17] = (Vertex){colFront, x1, y0, z0};

    v[18] = (Vertex){colFront, x1, y0, z1}; v[19] = (Vertex){colFront, x1, y1, z1}; v[20] = (Vertex){colFront, x0, y1, z1};
    v[21] = (Vertex){colFront, x1, y0, z1}; v[22] = (Vertex){colFront, x0, y1, z1}; v[23] = (Vertex){colFront, x0, y0, z1};

    v[24] = (Vertex){colSide, x0, y0, z1}; v[25] = (Vertex){colSide, x0, y1, z1}; v[26] = (Vertex){colSide, x0, y1, z0};
    v[27] = (Vertex){colSide, x0, y0, z1}; v[28] = (Vertex){colSide, x0, y1, z0}; v[29] = (Vertex){colSide, x0, y0, z0};

    v[30] = (Vertex){colSide, x1, y0, z0}; v[31] = (Vertex){colSide, x1, y1, z0}; v[32] = (Vertex){colSide, x1, y1, z1};
    v[33] = (Vertex){colSide, x1, y0, z0}; v[34] = (Vertex){colSide, x1, y1, z1}; v[35] = (Vertex){colSide, x1, y0, z1};

    sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, 36, 0, v);
}

static void DrawRect2D(int x, int y, int w, int h, unsigned int color) {
    Vertex2D* v = (Vertex2D*)sceGuGetMemory(2 * sizeof(Vertex2D));
    v[0].color = color;
    v[0].x = (short)x;
    v[0].y = (short)y;
    v[0].z = 0;

    v[1].color = color;
    v[1].x = (short)(x + w);
    v[1].y = (short)(y + h);
    v[1].z = 0;

    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, v);
}

static void DrawDetailedTruck(const Truck* t) {
    sceGumPushMatrix();
    ScePspFVector3 pos = { t->x, t->y, t->z };
    sceGumTranslate(&pos);

    if (t->behavior == 1) {
        sceGumRotateY(3.14159f);
    }
    if (fabsf(t->rotZ) > 0.001f) sceGumRotateZ(t->rotZ);
    if (fabsf(t->rotX) > 0.001f) sceGumRotateX(t->rotX);

    // 1. Белый полуприцеп (разбит на 2 секции для идеального клиппинга)
    DrawBox(0.0f, 1.85f,  2.1f, 2.55f, 1.95f, 3.1f, 0xFFFFFFFF, 0xFFDCDCDC, 0xFFE8E8E8);
    DrawBox(0.0f, 1.85f, -1.0f, 2.55f, 1.95f, 3.1f, 0xFFFFFFFF, 0xFFDCDCDC, 0xFFE8E8E8);

    // Сине-голубая полоса по бортам прицепа
    DrawBox(0.0f, 1.05f,  0.55f, 2.60f, 0.25f, 6.25f, 0xFFD08020, 0xFFB06010, 0xFF904000);

    // 2. Рама шасси
    DrawBox(0.0f, 0.72f, 0.0f, 2.1f, 0.30f, 8.2f, 0xFF404040, 0xFF282828, 0xFF303030);

    // 3. Кабина тягача
    DrawBox(0.0f, 1.75f, -3.45f, 2.45f, 1.85f, 1.75f, 0xFFF5F5F5, 0xFFD0D0D0, 0xFFE0E0E0);
    DrawBox(0.0f, 1.05f, -4.25f, 2.48f, 0.65f, 0.55f, 0xFFCCCCCC, 0xFF999999, 0xFF333333);
    // Лобовое и боковые стекла
    DrawBox(0.0f, 1.95f, -4.34f, 2.15f, 0.75f, 0.08f, 0xFF553311, 0xFF442211, 0xFF663311);
    DrawBox(0.0f, 1.95f, -3.35f, 2.49f, 0.68f, 0.95f, 0xFF553311, 0xFF442211, 0xFF553311);

    // 4. 6 колес
    float wheelZ[3] = { -3.5f, 1.6f, 2.9f };
    for (int i = 0; i < 3; i++) {
        DrawBox(-1.15f, 0.45f, wheelZ[i], 0.38f, 0.90f, 0.90f, 0xFF1A1A1A, 0xFF111111, 0xFF222222);
        DrawBox( 1.15f, 0.45f, wheelZ[i], 0.38f, 0.90f, 0.90f, 0xFF1A1A1A, 0xFF111111, 0xFF222222);
    }

    sceGumPopMatrix();
}

static void DrawGroundTiled(WorldTheme theme, float playerZ) {
    unsigned int groundCol1, groundCol2;
    if (theme == WORLD_DESERT) {
        groundCol1 = 0xFF4AA8F2;
        groundCol2 = 0xFF409CE6;
    } else if (theme == WORLD_FOREST) {
        groundCol1 = 0xFF55B868;
        groundCol2 = 0xFF4AA85C;
    } else {
        groundCol1 = 0xFFFFEED8;
        groundCol2 = 0xFFF2DEC4;
    }

    float startZ = floorf(playerZ / 20.0f) * 20.0f + 40.0f;
    for (int i = 0; i < 16; i++) {
        float z = startZ - i * 20.0f;
        unsigned int col = (i % 2 == 0) ? groundCol1 : groundCol2;
        DrawBox(0.0f, -0.5f, z, 140.0f, 1.0f, 20.0f, col, col, col);
    }
}

static void DrawGoalGate(float z, float y) {
    // Красная черта финиша на дороге и ворота GOAL
    DrawBox( 0.0f, 0.02f, z, 28.0f, 0.05f, 1.6f, 0xFF2222FF, 0xFF2222FF, 0xFF2222FF);
    DrawBox(-9.0f, y + 6.0f, z, 1.2f, 12.0f, 1.2f, 0xFF2222DD, 0xFF1111AA, 0xFF2222CC);
    DrawBox( 9.0f, y + 6.0f, z, 1.2f, 12.0f, 1.2f, 0xFF2222DD, 0xFF1111AA, 0xFF2222CC);
    DrawBox( 0.0f, y + 11.5f, z, 19.2f, 2.0f, 1.4f, 0xFF3333FF, 0xFF1111BB, 0xFF2222EE);
    DrawBox( 0.0f, y + 5.5f, z, 16.8f, 11.0f, 0.3f, 0x442222FF, 0x442222FF, 0x442222FF);
}

static int exit_callback(int arg1, int arg2, void *common) {
    sceKernelExitGame();
    return 0;
}

static int CallbackThread(SceSize args, void *argp) {
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

static void SetupCallbacks(void) {
    int thid = sceKernelCreateThread("update_thread", CallbackThread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);
}

int main(void) {
    SetupCallbacks();
    pspDebugScreenInit();

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void*)0, BUF_WIDTH);
    sceGuDispBuffer(SCR_WIDTH, SCR_HEIGHT, (void*)(BUF_WIDTH * SCR_HEIGHT * 4), BUF_WIDTH);
    sceGuDepthBuffer((void*)(BUF_WIDTH * SCR_HEIGHT * 8), BUF_WIDTH);

    sceGuOffset(2048 - (SCR_WIDTH / 2), 2048 - (SCR_HEIGHT / 2));
    sceGuViewport(2048, 2048, SCR_WIDTH, SCR_HEIGHT);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCR_WIDTH, SCR_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuFrontFace(GU_CW);
    sceGuShadeModel(GU_SMOOTH);
    sceGuEnable(GU_CULL_FACE);
    sceGuEnable(GU_CLIP_PLANES);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);

    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    int currentLevel = 0;
    GameState state = STATE_MENU;
    int completeChoice = 2; // 0: MAIN MENU, 1: REPLAY LEVEL, 2: NEXT LEVEL
    LevelData lvl;
    LoadLevel(currentLevel, &lvl);

    float px = 0.0f, py = 4.6f, pz = 0.0f;
    float vx = 0.0f, vy = 0.0f, vz = 0.0f;
    float yaw = 0.0f, pitch = -0.06f, roll = 0.0f;
    int onGround = 0;
    float worldTime = 0.0f;

    // Параметры Слоу-мо (кнопка Кружок, максимум 5 секунд)
    int slowMoActive = 0;
    float slowMoEnergy = 5.0f; // 5.0 секунд

    // Счетчики для экрана победы
    int airJumps = 0;
    float levelTimer = 0.0f;
    int finalScore = 0;
    int trickScore = 0;

    // Таймер защиты от случайного нажатия в первые 0.35 сек после смерти
    float deadTimer = 0.0f;

    SceCtrlData pad, oldPad;
    memset(&oldPad, 0, sizeof(oldPad));

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        unsigned int pressed = pad.Buttons & ~oldPad.Buttons;
        oldPad = pad;

        const float rawDt = 1.0f / 60.0f;

        if (state == STATE_MENU) {
            if (pressed & PSP_CTRL_RIGHT) {
                currentLevel = (currentLevel + 1) % TOTAL_LEVELS;
                LoadLevel(currentLevel, &lvl);
            }
            if (pressed & PSP_CTRL_LEFT) {
                currentLevel = (currentLevel - 1 + TOTAL_LEVELS) % TOTAL_LEVELS;
                LoadLevel(currentLevel, &lvl);
            }
            if (pressed & PSP_CTRL_UP) {
                currentLevel = (currentLevel + 10) % TOTAL_LEVELS;
                LoadLevel(currentLevel, &lvl);
            }
            if (pressed & PSP_CTRL_DOWN) {
                currentLevel = (currentLevel - 10 + TOTAL_LEVELS) % TOTAL_LEVELS;
                LoadLevel(currentLevel, &lvl);
            }
            if (pressed & (PSP_CTRL_CROSS | PSP_CTRL_START)) {
                LoadLevel(currentLevel, &lvl);
                px = 0.0f; py = 4.6f; pz = 0.0f;
                vx = 0.0f; vy = 0.0f; vz = 0.0f;
                yaw = 0.0f; pitch = -0.06f; roll = 0.0f;
                slowMoActive = 0; slowMoEnergy = 5.0f;
                airJumps = 0; levelTimer = 0.0f;
                state = STATE_PLAYING;
            }
        }
        else if (state == STATE_DEAD) {
            deadTimer += rawDt;
            // Эффект "мыльного" трясущегося экрана смерти (как на фото 1)
            if (deadTimer > 0.35f && pressed != 0) {
LoadLevel(currentLevel, &lvl);
px = 0.0f; py = 4.6f; pz = 0.0f;
vx = 0.0f; vy = 0.0f; vz = 0.0f;
yaw = 0.0f; pitch = -0.06f; roll = 0.0f;
slowMoActive = 0; slowMoEnergy = 5.0f;
airJumps = 0; levelTimer = 0.0f;
state = STATE_PLAYING;
}
}
else if (state == STATE_COMPLETE) {
if (pressed & PSP_CTRL_LEFT) {
completeChoice = (completeChoice + 2) % 3;
}
if (pressed & PSP_CTRL_RIGHT) {
completeChoice = (completeChoice + 1) % 3;
}
if (pressed & PSP_CTRL_CROSS) {
if (completeChoice == 0) {
state = STATE_MENU;
} else if (completeChoice == 1) {
LoadLevel(currentLevel, &lvl);
px = 0.0f; py = 4.6f; pz = 0.0f;
vx = 0.0f; vy = 0.0f; vz = 0.0f;
yaw = 0.0f; pitch = -0.06f; roll = 0.0f;
slowMoActive = 0; slowMoEnergy = 5.0f;
airJumps = 0; levelTimer = 0.0f;
state = STATE_PLAYING;
} else {
currentLevel = (currentLevel + 1) % TOTAL_LEVELS;
LoadLevel(currentLevel, &lvl);
px = 0.0f; py = 4.6f; pz = 0.0f;
vx = 0.0f; vy = 0.0f; vz = 0.0f;
yaw = 0.0f; pitch = -0.06f; roll = 0.0f;
slowMoActive = 0; slowMoEnergy = 5.0f;
airJumps = 0; levelTimer = 0.0f;
state = STATE_PLAYING;
}
}
}
else if (state == STATE_PLAYING) {
if (pressed & PSP_CTRL_SELECT) {
state = STATE_MENU;
}
if (pressed & PSP_CTRL_TRIANGLE) {
LoadLevel(currentLevel, &lvl);
px = 0.0f; py = 4.6f; pz = 0.0f;
vx = 0.0f; vy = 0.0f; vz = 0.0f;
yaw = 0.0f; pitch = -0.06f; roll = 0.0f;
slowMoActive = 0; slowMoEnergy = 5.0f;
}
// Переключение Слоу-мо по кнопке Кружок (O) на 5 секунд
if (pressed & PSP_CTRL_CIRCLE) {
if (slowMoActive) {
slowMoActive = 0;
} else if (slowMoEnergy > 0.25f) {
slowMoActive = 1;
}
}
float timeScale = 1.0f;
if (slowMoActive) {
timeScale = 0.32f;
slowMoEnergy -= rawDt; // Расход 5-секундного таймера в реальном времени
if (slowMoEnergy <= 0.0f) {
slowMoEnergy = 0.0f;
slowMoActive = 0;
}
} else {
slowMoEnergy += rawDt * 0.4f; // Плавное восстановление
if (slowMoEnergy > 5.0f) slowMoEnergy = 5.0f;
}
float dt = rawDt * timeScale;
worldTime += dt;
levelTimer += rawDt;
// Поворот камеры ТОЛЬКО на кнопки L и R
float turnSpeed = 2.4f * rawDt;
if (pad.Buttons & PSP_CTRL_LTRIGGER) yaw += turnSpeed;
if (pad.Buttons & PSP_CTRL_RTRIGGER) yaw -= turnSpeed;
// Движение стиком
float ax = ((int)pad.Lx - 128) / 128.0f;
float ay = ((int)pad.Ly - 128) / 128.0f;
if (fabsf(ax) < 0.16f) ax = 0.0f;
if (fabsf(ay) < 0.16f) ay = 0.0f;
float forwardX = -sinf(yaw);
float forwardZ = -cosf(yaw);
float rightX   =  cosf(yaw);
float rightZ   = -sinf(yaw);
float moveSpeed = 17.5f;
float wishVx = (forwardX * (-ay) + rightX * ax) * moveSpeed;
float wishVz = (forwardZ * (-ay) + rightZ * ax) * moveSpeed;
float accel = onGround ? 14.0f : 7.5f;
vx += (wishVx - vx) * accel * dt;
vz += (wishVz - vz) * accel * dt;
// Высокий прыжок как в оригинальном Clustertruck
if ((pressed & PSP_CTRL_CROSS) && onGround) {
vy = 19.5f;
onGround = 0;
airJumps++;
}
// Гравитация игрока
vy -= 34.0f * dt;
px += vx * dt;
py += vy * dt;
pz += vz * dt;
// Обновление физики и рандомного движения фур
for (int i = 0; i < lvl.truckCount; i++) {
Truck* t = &lvl.trucks[i];
// Рандомное смещение к соседним фурам + стремление ехать к финишу (красной черте)
t->steerTimer -= dt;
if (t->steerTimer <= 0.0f) {
t->steerTimer = RandFloat(0.6f, 1.8f);
// Ищем ближайшую фуру по Z, чтобы периодически сближаться с ней
float nearestX = RandFloat(-5.5f, 5.5f);
float bestDist = 999.0f;
for (int j = 0; j < lvl.truckCount; j++) {
if (i == j) continue;
float dz = fabsf(lvl.trucks[j].z - t->z);
if (dz < 14.0f && dz < bestDist) {
bestDist = dz;
// Сближаемся почти вплотную (оставляя небольшой зазор или сталкиваясь)
nearestX = lvl.trucks[j].x + ((lvl.trucks[j].x > t->x) ? -2.4f : 2.4f);
}
}
t->targetX = nearestX;
if (t->targetX < -7.5f) t->targetX = -7.5f;
if (t->targetX >  7.5f) t->targetX =  7.5f;
}
// Плавное руление к targetX
float steerForce = (t->targetX - t->x) * 2.2f;
t->vx += (steerForce - t->vx) * 3.0f * dt;
// Стремление возвращаться к крейсерской скорости к финишу
t->vz += (t->baseVz - t->vz) * 1.5f * dt;
// Гравитация для фур (исправляет зависание в воздухе!)
if (t->behavior == 2) {
// Волна на зимних уровнях
t->y = fabsf(sinf(worldTime * 2.6f + t->phase)) * 2.2f;
} else {
t->vy -= 28.0f * dt;
t->y += t->vy * dt;
if (t->y <= 0.0f) {
t->y = 0.0f;
t->vy = 0.0f;
t->rotZ *= 0.85f;
t->rotX *= 0.85f;
}
}
t->x += t->vx * dt;
t->z += t->vz * dt;
// Столкновения фуры с препятствиями окружения (фура отлетает!)
for (int oIdx = 0; oIdx < lvl.obsCount; oIdx++) {
Obstacle* o = &lvl.obstacles[oIdx];
if (o->type == 2) continue; // Арка высоко сверху
if (fabsf(t->x - o->x) < (t->width * 0.5f + o->w * 0.5f) &&
fabsf(t->z - o->z) < (t->length * 0.5f + o->d * 0.5f) &&
t->y < o->y + o->h) {
float pushDir = (t->x >= o->x) ? 1.0f : -1.0f;
t->vx = pushDir * RandFloat(9.0f, 15.0f);
t->vy = RandFloat(7.5f, 12.5f); // Фуру подбрасывает в воздух!
t->vz *= 0.5f;
t->rotZ = -pushDir * 0.35f;
t->rotX = 0.22f;
}
}
}
// Столкновения фур друг с другом (отскок и подлет)
for (int i = 0; i < lvl.truckCount; i++) {
for (int j = i + 1; j < lvl.truckCount; j++) {
Truck* a = &lvl.trucks[i];
Truck* b = &lvl.trucks[j];
float dx = a->x - b->x;
float dy = a->y - b->y;
float dz = a->z - b->z;
if (fabsf(dx) < 2.55f && fabsf(dz) < 8.2f && fabsf(dy) < 2.6f) {
float dirX = (dx >= 0.0f) ? 1.0f : -1.0f;
float overlapX = 2.6f - fabsf(dx);
a->x += dirX * overlapX * 0.5f;
b->x -= dirX * overlapX * 0.5f;
// Если столкновение жесткое или встречное — фуры отлетают
float relV = fabsf(a->vx - b->vx) + fabsf(a->vz - b->vz);
if (relV > 6.5f) {
a->vx += dirX * RandFloat(6.0f, 11.0f);
b->vx -= dirX * RandFloat(6.0f, 11.0f);
a->vy = RandFloat(5.0f, 10.5f);
b->vy = RandFloat(4.0f, 9.0f);
a->rotZ = -dirX * 0.28f;
b->rotZ =  dirX * 0.28f;
} else {
a->vx += dirX * 3.5f;
b->vx -= dirX * 3.5f;
}
}
}
}
// Проверка приземления игрока на крыши фур
onGround = 0;
float carriedVx = 0.0f, carriedVz = 0.0f;
for (int i = 0; i < lvl.truckCount; i++) {
Truck* t = &lvl.trucks[i];
float roofY = t->y + 2.82f;
float halfW = t->width * 0.56f;
float halfL = t->length * 0.53f;
if (fabsf(px - t->x) <= halfW && fabsf(pz - t->z) <= halfL) {
if (py - 1.7f <= roofY + 0.45f && py - 1.7f >= roofY - 1.2f && vy <= 1.0f) {
py = roofY + 1.7f;
vy = (t->vy > 0.0f) ? t->vy : 0.0f;
onGround = 1;
carriedVx = t->vx;
carriedVz = t->vz;
}
}
}
if (onGround) {
px += carriedVx * dt;
pz += carriedVz * dt;
}
// Обновление препятствий и проверка смерти игрока от удара о препятствие
for (int i = 0; i < lvl.obsCount; i++) {
Obstacle* o = &lvl.obstacles[i];
if (o->type == 1) {
o->x = o->baseVal + sinf(worldTime * o->moveSpeed) * o->moveRange;
}
if (fabsf(px - o->x) < (o->w * 0.5f + 0.38f) &&
fabsf(pz - o->z) < (o->d * 0.5f + 0.38f) &&
(py - 1.5f) < (o->y + o->h) && py > o->y) {
state = STATE_DEAD;
deadTimer = 0.0f;
roll = 0.45f; // Камера заваливается набок при смерти
}
}
// Смерть при касании земли ("Пол — это лава")
if (py <= 1.75f) {
py = 1.75f;
state = STATE_DEAD;
deadTimer = 0.0f;
roll = -0.45f;
}
// Победа при пересечении красной черты финиша
if (pz <= lvl.goalZ) {
trickScore = airJumps * 150 + (slowMoActive ? 200 : 0);
int timeBonus = (int)((45.0f - levelTimer) * 40.0f);
if (timeBonus < 100) timeBonus = 100;
finalScore = trickScore + timeBonus;
completeChoice = 2; // По умолчанию выделено NEXT LEVEL
state = STATE_COMPLETE;
}
}
// === ОТРИСОВКА КАДРА ===
unsigned int skyColor = 0xFFFFD8A8;
if (lvl.theme == WORLD_DESERT) skyColor = 0xFFBCE6FF;
else if (lvl.theme == WORLD_FOREST) skyColor = 0xFFE8F5D8;
else skyColor = 0xFFFFE8D0;
sceGuStart(GU_DIRECT, list);
sceGuClearColor(skyColor);
sceGuClearDepth(0);
sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
sceGumMatrixMode(GU_PROJECTION);
sceGumLoadIdentity();
sceGumPerspective(68.0f, 16.0f / 9.0f, 0.4f, 220.0f);
sceGumMatrixMode(GU_VIEW);
sceGumLoadIdentity();
if (state == STATE_MENU) {
ScePspFVector3 eye = { 18.0f, 22.0f, 16.0f };
ScePspFVector3 center = { 0.0f, 0.0f, -25.0f };
ScePspFVector3 up = { 0.0f, 1.0f, 0.0f };
sceGumLookAt(&eye, &center, &up);
} else {
// При смерти слегка смещаем камеру (эффект "мыльного" раздвоения)
float blurJitterX = (state == STATE_DEAD) ? sinf(deadTimer * 25.0f) * 0.14f : 0.0f;
float blurJitterY = (state == STATE_DEAD) ? cosf(deadTimer * 21.0f) * 0.09f : 0.0f;
ScePspFVector3 eye = { px + blurJitterX, py + blurJitterY, pz };
ScePspFVector3 center = {
px - sinf(yaw) * cosf(pitch),
py + sinf(pitch),
pz - cosf(yaw) * cosf(pitch)
};
ScePspFVector3 up = { sinf(roll), cosf(roll), 0.0f };
sceGumLookAt(&eye, &center, &up);
}
sceGumMatrixMode(GU_MODEL);
sceGumLoadIdentity();
DrawGroundTiled(lvl.theme, (state == STATE_MENU) ? -20.0f : pz);
for (int i = 0; i < lvl.truckCount; i++) {
if (state != STATE_MENU && lvl.trucks[i].z > pz + 25.0f) continue;
if (state != STATE_MENU && lvl.trucks[i].z < pz - 200.0f) continue;
DrawDetailedTruck(&lvl.trucks[i]);
}
for (int i = 0; i < lvl.obsCount; i++) {
Obstacle* o = &lvl.obstacles[i];
unsigned int cTop = 0xFFCCCCCC, cSide = 0xFF999999;
if (lvl.theme == WORLD_DESERT) { cTop = 0xFF90D4F8; cSide = 0xFF70B4D8; }
else if (lvl.theme == WORLD_FOREST) { cTop = 0xFF285588; cSide = 0xFF1E4068; }
else { cTop = 0xFFFFFFFF; cSide = 0xFFD8E8F8; }
DrawBox(o->x, o->y + o->h * 0.5f, o->z, o->w, o->h, o->d, cTop, cSide, cSide);
}
DrawGoalGate(lvl.goalZ, lvl.goalY);
// === 2D ОВЕРЛЕИ ДЛЯ ЭКРАНА СМЕРТИ, ПОБЕДЫ И СЛОУ-МО ===
sceGuDisable(GU_DEPTH_TEST);
if (state == STATE_PLAYING && slowMoActive) {
// Визуальный эффект слоу-мо + полоска оставшихся 5 секунд внизу экрана
DrawRect2D(0, 0, SCR_WIDTH, SCR_HEIGHT, 0x28FF9933);
int barW = (int)((slowMoEnergy / 5.0f) * 160.0f);
DrawRect2D(160, 256, 160, 6, 0x66000000);
DrawRect2D(160, 256, barW, 6, 0xFFFFCC44);
}
else if (state == STATE_DEAD) {
// Многослойная "мыльная" дымка поверх кадра (имитация Depth-of-Field blur на PSP)
DrawRect2D(0, 0, SCR_WIDTH, SCR_HEIGHT, 0x78C8C0C0);
DrawRect2D(0, 0, SCR_WIDTH, 48, 0x44111122);
DrawRect2D(0, SCR_HEIGHT - 48, SCR_WIDTH, 48, 0x44111122);
}
else if (state == STATE_COMPLETE) {
// Светлый экран после прохождения уровня (как на фото 3)
DrawRect2D(0, 0, SCR_WIDTH, SCR_HEIGHT, 0xF2EFEFEF);
DrawRect2D(110, 175, 260, 2, 0xFF333333);
DrawRect2D(110, 205, 260, 2, 0xFF333333);
}
sceGuEnable(GU_DEPTH_TEST);
sceGuFinish();
sceGuSync(0, 0);
// === ТЕКСТОВЫЕ ЭКРАНЫ (В ИГРЕ НАДПИСЕЙ ВВЕРХУ БОЛЬШЕ НЕТ!) ===
pspDebugScreenSetOffset(0);
if (state == STATE_MENU) {
pspDebugScreenSetTextColor(0xFFFFFFFF);
pspDebugScreenSetXY(2, 1);
pspDebugScreenPrintf("=== CLUSTERTRUCK PSP ===");
pspDebugScreenSetXY(2, 3);
pspDebugScreenPrintf("LEVEL: %s (%d / 30)", lvl.name, currentLevel + 1);
pspDebugScreenSetXY(2, 5);
pspDebugScreenPrintf("[LEFT/RIGHT] Level   [UP/DOWN] World");
pspDebugScreenSetXY(2, 6);
pspDebugScreenPrintf("[X] Start   [L/R] Look   [O] Slow-Mo (5s)");
}
else if (state == STATE_DEAD) {
// Красная надпись LEVEL FAILED как в оригинале
pspDebugScreenSetTextColor(0xFF2222EE); // Ярко-красный (ABGR)
pspDebugScreenSetXY(24, 13);
pspDebugScreenPrintf("LEVEL FAILED");
pspDebugScreenSetXY(18, 18);
pspDebugScreenPrintf("PRESS ANY KEY TO RESTART");
pspDebugScreenSetTextColor(0xFFFFFFFF);
}
else if (state == STATE_COMPLETE) {
// Светлый минималистичный экран победы как на 3-м фото
pspDebugScreenSetTextColor(0xFF222222);
pspDebugScreenSetXY(19, 5);
pspDebugScreenPrintf("LEVEL %d:%d COMPLETE", lvl.worldNum, lvl.subNum);
pspDebugScreenSetXY(21, 11);
pspDebugScreenPrintf("TRICKS      %d", trickScore);
pspDebugScreenSetXY(20, 16);
pspDebugScreenPrintf("FINAL SCORE: %d", finalScore);
pspDebugScreenSetXY(12, 20);
pspDebugScreenPrintf("%sMAIN MENU   %sREPLAY LEVEL   %sNEXT LEVEL",
(completeChoice == 0) ? ">" : " ",
(completeChoice == 1) ? ">" : " ",
(completeChoice == 2) ? ">" : " ");
pspDebugScreenSetTextColor(0xFFFFFFFF);
}
sceDisplayWaitVblankStart();
sceGuSwapBuffers();
}
sceGuTerm();
sceKernelExitGame();
return 0;
}
