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

// Генератор параллелепипеда со статическим буфером в display list (без тряски и утечек)
static void DrawBox(float cx, float cy, float cz, float w, float h, float d, unsigned int colTop, unsigned int colSide, unsigned int colFront) {
    float hw = w * 0.5f;
    float hh = h * 0.5f;
    float hd = d * 0.5f;

    Vertex* v = (Vertex*)sceGuGetMemory(36 * sizeof(Vertex));

    float x0 = cx - hw, x1 = cx + hw;
    float y0 = cy - hh, y1 = cy + hh;
    float z0 = cz - hd, z1 = cz + hd;

    // Верх (Top)
    v[0] = (Vertex){colTop, x0, y1, z1}; v[1] = (Vertex){colTop, x1, y1, z1}; v[2] = (Vertex){colTop, x1, y1, z0};
    v[3] = (Vertex){colTop, x0, y1, z1}; v[4] = (Vertex){colTop, x1, y1, z0}; v[5] = (Vertex){colTop, x0, y1, z0};

    // Низ (Bottom)
    v[6] = (Vertex){colSide, x0, y0, z0}; v[7] = (Vertex){colSide, x1, y0, z0}; v[8] = (Vertex){colSide, x1, y0, z1};
    v[9] = (Vertex){colSide, x0, y0, z0}; v[10] = (Vertex){colSide, x1, y0, z1}; v[11] = (Vertex){colSide, x0, y0, z1};

    // Перед (Front -Z)
    v[12] = (Vertex){colFront, x0, y0, z0}; v[13] = (Vertex){colFront, x0, y1, z0}; v[14] = (Vertex){colFront, x1, y1, z0};
    v[15] = (Vertex){colFront, x0, y0, z0}; v[16] = (Vertex){colFront, x1, y1, z0}; v[17] = (Vertex){colFront, x1, y0, z0};

    // Зад (Back +Z)
    v[18] = (Vertex){colFront, x1, y0, z1}; v[19] = (Vertex){colFront, x1, y1, z1}; v[20] = (Vertex){colFront, x0, y1, z1};
    v[21] = (Vertex){colFront, x1, y0, z1}; v[22] = (Vertex){colFront, x0, y1, z1}; v[23] = (Vertex){colFront, x0, y0, z1};

    // Лево (Left -X)
    v[24] = (Vertex){colSide, x0, y0, z1}; v[25] = (Vertex){colSide, x0, y1, z1}; v[26] = (Vertex){colSide, x0, y1, z0};
    v[27] = (Vertex){colSide, x0, y0, z1}; v[28] = (Vertex){colSide, x0, y1, z0}; v[29] = (Vertex){colSide, x0, y0, z0};

    // Право (Right +X)
    v[30] = (Vertex){colSide, x1, y0, z0}; v[31] = (Vertex){colSide, x1, y1, z0}; v[32] = (Vertex){colSide, x1, y1, z1};
    v[33] = (Vertex){colSide, x1, y0, z0}; v[34] = (Vertex){colSide, x1, y1, z1}; v[35] = (Vertex){colSide, x1, y0, z1};

    sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, 36, 0, v);
}

// Детализированная модель грузовика в стиле Clustertruck (тягач + прицеп + колеса + стекло)
static void DrawDetailedTruck(const Truck* t) {
    sceGumPushMatrix();
    ScePspFVector3 pos = { t->x, t->y, t->z };
    sceGumTranslate(&pos);

    if (t->behavior == 1) {
        // Разворот на 180 градусов для встречных фур
        sceGumRotateY(3.14159f);
    }

    // 1. Белый полуприцеп (разбит на 2 секции для идеального клиппинга вблизи камеры)
    DrawBox(0.0f, 1.85f,  2.1f, 2.55f, 1.95f, 3.1f, 0xFFFFFFFF, 0xFFDCDCDC, 0xFFE8E8E8);
    DrawBox(0.0f, 1.85f, -1.0f, 2.55f, 1.95f, 3.1f, 0xFFFFFFFF, 0xFFDCDCDC, 0xFFE8E8E8);

    // Фирменная сине-голубая полоса по бортам прицепа (как на скриншоте)
    DrawBox(0.0f, 1.05f,  0.55f, 2.60f, 0.25f, 6.25f, 0xFFD08020, 0xFFB06010, 0xFF904000);

    // 2. Рама шасси (темно-серая)
    DrawBox(0.0f, 0.72f, 0.0f, 2.1f, 0.30f, 8.2f, 0xFF404040, 0xFF282828, 0xFF303030);

    // 3. Кабина тягача (спереди, -Z)
    DrawBox(0.0f, 1.75f, -3.45f, 2.45f, 1.85f, 1.75f, 0xFFF5F5F5, 0xFFD0D0D0, 0xFFE0E0E0);
    // Капот / передний бампер
    DrawBox(0.0f, 1.05f, -4.25f, 2.48f, 0.65f, 0.55f, 0xFFCCCCCC, 0xFF999999, 0xFF333333);
    // Лобовое стекло (темно-синее тонированное)
    DrawBox(0.0f, 1.95f, -4.34f, 2.15f, 0.75f, 0.08f, 0xFF553311, 0xFF442211, 0xFF663311);
    // Боковые стекла кабины
    DrawBox(0.0f, 1.95f, -3.35f, 2.49f, 0.68f, 0.95f, 0xFF553311, 0xFF442211, 0xFF553311);

    // 4. 6 колес (черные шины + серые диски)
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
        groundCol1 = 0xFF4AA8F2; // Теплый песок (ABGR)
        groundCol2 = 0xFF409CE6;
    } else if (theme == WORLD_FOREST) {
        groundCol1 = 0xFF55B868; // Лесная трава
        groundCol2 = 0xFF4AA85C;
    } else {
        groundCol1 = 0xFFFFEED8; // Снег
        groundCol2 = 0xFFF2DEC4;
    }

    // Разбиваем землю на тайлы вокруг игрока, чтобы избежать искажений перспективных текстур/вершин
    float startZ = floorf(playerZ / 20.0f) * 20.0f + 40.0f;
    for (int i = 0; i < 16; i++) {
        float z = startZ - i * 20.0f;
        unsigned int col = (i % 2 == 0) ? groundCol1 : groundCol2;
        DrawBox(0.0f, -0.5f, z, 140.0f, 1.0f, 20.0f, col, col, col);
    }
}

static void DrawGoalGate(float z, float y) {
    // Красные финишные ворота с баннером GOAL как в оригинале
    DrawBox(-7.0f, y + 6.0f, z, 1.2f, 12.0f, 1.2f, 0xFF2222DD, 0xFF1111AA, 0xFF2222CC);
    DrawBox( 7.0f, y + 6.0f, z, 1.2f, 12.0f, 1.2f, 0xFF2222DD, 0xFF1111AA, 0xFF2222CC);
    DrawBox( 0.0f, y + 11.5f, z, 15.2f, 2.0f, 1.4f, 0xFF3333FF, 0xFF1111BB, 0xFF2222EE);
    // Полупрозрачная финишная зона
    DrawBox( 0.0f, y + 5.5f, z, 12.8f, 11.0f, 0.4f, 0x552222FF, 0x552222FF, 0x552222FF);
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

    // Инициализация PSP GU (стабильный рендер без мерцания и отсечения)
    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void*)0, BUF_WIDTH);
    sceGuDispBuffer(SCR_WIDTH, SCR_HEIGHT, (void*)(BUF_WIDTH * SCR_HEIGHT * 4), BUF_WIDTH);
    sceGuDepthBuffer((void*)(BUF_WIDTH * SCR_HEIGHT * 8), BUF_WIDTH);

    // КЛЮЧЕВАЯ НАСТРОЙКА СТАБИЛЬНОСТИ КАМЕРЫ НА PSP:
    // Смещение координат в центр 4096x4096 буфера предотвращает исчезновение полигонов у краев экрана
    sceGuOffset(2048 - (SCR_WIDTH / 2), 2048 - (SCR_HEIGHT / 2));
    sceGuViewport(2048, 2048, SCR_WIDTH, SCR_HEIGHT);

    // Инвертированный буфер глубины (65535 = near, 0 = far) дает максимальную точность Z на PSP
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
    int inMenu = 1;
    LevelData lvl;
    LoadLevel(currentLevel, &lvl);

    // Параметры игрока (вид от первого лица)
    float px = 0.0f, py = 4.6f, pz = 0.0f;
    float vx = 0.0f, vy = 0.0f, vz = 0.0f;
    float yaw = 0.0f, pitch = -0.08f;
    int onGround = 0;
    float timeAcc = 0.0f;
    int statusTimer = 0;
    char statusMsg[64] = "";

    SceCtrlData pad, oldPad;
    memset(&oldPad, 0, sizeof(oldPad));

    while (1) {
        sceCtrlReadBufferPositive(&pad, 1);
        unsigned int pressed = pad.Buttons & ~oldPad.Buttons;
        oldPad = pad;

        const float dt = 1.0f / 60.0f;
        timeAcc += dt;

        if (inMenu) {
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
                yaw = 0.0f; pitch = -0.08f;
                inMenu = 0;
            }
        } else {
            if (pressed & PSP_CTRL_SELECT) {
                inMenu = 1;
            }
            if (pressed & PSP_CTRL_TRIANGLE) {
                // Мгновенный рестарт уровня (как клавиша R в оригинале)
                LoadLevel(currentLevel, &lvl);
                px = 0.0f; py = 4.6f; pz = 0.0f;
                vx = 0.0f; vy = 0.0f; vz = 0.0f;
            }

            // Поворот камеры (Кнопки Square/Circle/Triangle/Cross или L/R)
            float turnSpeed = 2.3f * dt;
if (pad.Buttons & PSP_CTRL_SQUARE) yaw += turnSpeed;
if (pad.Buttons & PSP_CTRL_CIRCLE) yaw -= turnSpeed;
if (pad.Buttons & PSP_CTRL_LTRIGGER) yaw += turnSpeed * 0.8f;
if (pad.Buttons & PSP_CTRL_RTRIGGER) yaw -= turnSpeed * 0.8f;
// Движение аналоговым стиком (с мертвой зоной для исключения дрифта)
float ax = ((int)pad.Lx - 128) / 128.0f;
float ay = ((int)pad.Ly - 128) / 128.0f;
if (fabsf(ax) < 0.18f) ax = 0.0f;
if (fabsf(ay) < 0.18f) ay = 0.0f;
float forwardX = -sinf(yaw);
float forwardZ = -cosf(yaw);
float rightX   =  cosf(yaw);
float rightZ   = -sinf(yaw);
float moveSpeed = 16.0f;
float wishVx = (forwardX * (-ay) + rightX * ax) * moveSpeed;
float wishVz = (forwardZ * (-ay) + rightZ * ax) * moveSpeed;
// Плавное ускорение в воздухе и на крышах
float accel = onGround ? 12.0f : 5.0f;
vx += (wishVx - vx) * accel * dt;
vz += (wishVz - vz) * accel * dt;
// Прыжок (Крестик или Вверх)
if ((pressed & PSP_CTRL_CROSS) && onGround) {
vy = 13.5f;
onGround = 0;
}
// Гравитация
vy -= 30.0f * dt;
px += vx * dt;
py += vy * dt;
pz += vz * dt;
// Обновление грузовиков
onGround = 0;
float carriedVx = 0.0f, carriedVz = 0.0f;
for (int i = 0; i < lvl.truckCount; i++) {
Truck* t = &lvl.trucks[i];
t->z += t->vz * dt;
if (t->behavior == 2) {
// Волновое подпрыгивание (Winter)
t->y = fabsf(sinf(timeAcc * 2.5f + t->phase)) * 2.5f;
} else if (t->behavior == 3) {
// Легкое покачивание парящих фур (Forest)
t->y = 2.5f + sinf(timeAcc * 1.8f + t->phase) * 0.4f;
}
// Проверка приземления на крышу грузовика (высота крыши = t->y + 2.82f)
float roofY = t->y + 2.82f;
float halfW = t->width * 0.55f;
float halfL = t->length * 0.52f;
if (fabsf(px - t->x) <= halfW && fabsf(pz - t->z) <= halfL) {
if (py - 1.7f <= roofY + 0.35f && py - 1.7f >= roofY - 1.1f && vy <= 0.5f) {
py = roofY + 1.7f;
vy = 0.0f;
onGround = 1;
carriedVz = t->vz;
}
}
}
if (onGround) {
pz += carriedVz * dt;
}
// Движение препятствий (бревна)
for (int i = 0; i < lvl.obsCount; i++) {
Obstacle* o = &lvl.obstacles[i];
if (o->type == 1) {
o->x = o->baseVal + sinf(timeAcc * o->moveSpeed) * o->moveRange;
}
// Столкновение с препятствием
if (fabsf(px - o->x) < (o->w * 0.5f + 0.4f) &&
fabsf(pz - o->z) < (o->d * 0.5f + 0.4f) &&
(py - 1.6f) < (o->y + o->h) && py > o->y) {
// Смерть при ударе о препятствие
LoadLevel(currentLevel, &lvl);
px = 0.0f; py = 4.6f; pz = 0.0f;
vx = 0.0f; vy = 0.0f; vz = 0.0f;
sprintf(statusMsg, "CRASHED! RETRYING...");
statusTimer = 90;
}
}
// Правило "Пол — это лава" (касание земли = рестарт)
if (py <= 1.75f) {
LoadLevel(currentLevel, &lvl);
px = 0.0f; py = 4.6f; pz = 0.0f;
vx = 0.0f; vy = 0.0f; vz = 0.0f;
sprintf(statusMsg, "THE FLOOR IS LAVA!");
statusTimer = 90;
}
// Проверка финиша
if (pz <= lvl.goalZ) {
currentLevel = (currentLevel + 1) % TOTAL_LEVELS;
LoadLevel(currentLevel, &lvl);
px = 0.0f; py = 4.6f; pz = 0.0f;
vx = 0.0f; vy = 0.0f; vz = 0.0f;
sprintf(statusMsg, "LEVEL CLEARED!");
statusTimer = 120;
}
}
// Цвет неба по теме мира
unsigned int skyColor = 0xFFFFD8A8; // Ясное небо (ABGR)
if (lvl.theme == WORLD_DESERT) skyColor = 0xFFBCE6FF;
else if (lvl.theme == WORLD_FOREST) skyColor = 0xFFE8F5D8;
else skyColor = 0xFFFFE8D0;
sceGuStart(GU_DIRECT, list);
sceGuClearColor(skyColor);
sceGuClearDepth(0);
sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
// Настройка проекции (Near = 0.4f, Far = 220.0f — оптимально для точности Z-буфера PSP)
sceGumMatrixMode(GU_PROJECTION);
sceGumLoadIdentity();
sceGumPerspective(68.0f, 16.0f / 9.0f, 0.4f, 220.0f);
sceGumMatrixMode(GU_VIEW);
sceGumLoadIdentity();
if (inMenu) {
// Изометрический обзор уровня как на экране выбора мира в оригинале
ScePspFVector3 eye = { 18.0f, 22.0f, 16.0f };
ScePspFVector3 center = { 0.0f, 0.0f, -25.0f };
ScePspFVector3 up = { 0.0f, 1.0f, 0.0f };
sceGumLookAt(&eye, &center, &up);
} else {
// Камера от первого лица с легким наклоном при движении
ScePspFVector3 eye = { px, py, pz };
ScePspFVector3 center = {
px - sinf(yaw) * cosf(pitch),
py + sinf(pitch),
pz - cosf(yaw) * cosf(pitch)
};
ScePspFVector3 up = { 0.0f, 1.0f, 0.0f };
sceGumLookAt(&eye, &center, &up);
}
sceGumMatrixMode(GU_MODEL);
sceGumLoadIdentity();
// Отрисовка земли
DrawGroundTiled(lvl.theme, inMenu ? -20.0f : pz);
// Отрисовка грузовиков
for (int i = 0; i < lvl.truckCount; i++) {
// Отсекаем только совсем далекие грузовики позади камеры
if (!inMenu && lvl.trucks[i].z > pz + 25.0f) continue;
if (!inMenu && lvl.trucks[i].z < pz - 200.0f) continue;
DrawDetailedTruck(&lvl.trucks[i]);
}
// Отрисовка препятствий
for (int i = 0; i < lvl.obsCount; i++) {
Obstacle* o = &lvl.obstacles[i];
unsigned int cTop = 0xFFCCCCCC, cSide = 0xFF999999;
if (lvl.theme == WORLD_DESERT) { cTop = 0xFF90D4F8; cSide = 0xFF70B4D8; }
else if (lvl.theme == WORLD_FOREST) { cTop = 0xFF285588; cSide = 0xFF1E4068; }
else { cTop = 0xFFFFFFFF; cSide = 0xFFD8E8F8; }
DrawBox(o->x, o->y + o->h * 0.5f, o->z, o->w, o->h, o->d, cTop, cSide, cSide);
}
// Отрисовка финишных ворот
DrawGoalGate(lvl.goalZ, lvl.goalY);
sceGuFinish();
sceGuSync(0, 0);
// Текстовый HUD поверх кадра
pspDebugScreenSetOffset(0);
pspDebugScreenSetXY(2, 1);
if (inMenu) {
pspDebugScreenPrintf("=== CLUSTERTRUCK PSP DEMAKE ===");
pspDebugScreenSetXY(2, 3);
pspDebugScreenPrintf("SELECTED: %s (%d / 30)", lvl.name, currentLevel + 1);
pspDebugScreenSetXY(2, 5);
pspDebugScreenPrintf("[LEFT/RIGHT] Level   [UP/DOWN] World");
pspDebugScreenSetXY(2, 6);
pspDebugScreenPrintf("[CROSS / START] Play Level");
} else {
pspDebugScreenPrintf("%s | DIST TO GOAL: %.0fm", lvl.name, fabsf(pz - lvl.goalZ));
pspDebugScreenSetXY(2, 2);
pspDebugScreenPrintf("[X] Jump  [Square/Circle] Look  [Triangle] Retry  [Select] Menu");
if (statusTimer > 0) {
statusTimer--;
pspDebugScreenSetXY(18, 15);
pspDebugScreenPrintf("%s", statusMsg);
}
}
sceDisplayWaitVblankStart();
sceGuSwapBuffers();
}
sceGuTerm();
sceKernelExitGame();
return 0;
}