#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <vector>
#include <algorithm>
#include <cmath>
#include <string>
#include <ctime>
#include <android/log.h>
#include <dlfcn.h>
#include <jni.h>
#include <pthread.h>
#include <cstring>
#include <fstream>
#include "main.h"
#include "MenuConfig.h"
#include "GuiUtils.h"
#include "BackgroundAnim.h"
#include "wLibs/Dobby/dobby.h"
#include "wLibs/res/alpha_icon_image.h"
#include "wLibs/ImGui/imgui.h"
#include "wLibs/ImGui/imgui_internal.h"
#include "wLibs/ImGui/backends/imgui_impl_opengl3.h"
#include "func/bools.h"
#include "setting.h"
#include "wLibs/Utils.h"
#include "IconText/IconMansory.h"
#include "IconText/font.h"
#include "IconText/icon_image.h"
#include "IconText/stb_image.h"
#include "obfuscate.h"
#include "hook.h"
#include "json.hpp"
#include "json_fwd.hpp"
#define LOG_TAG "MansoryCheat"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
qword (*FindPlayerPed)() = nullptr;
#define qword long long
JavaVM* g_JavaVM = nullptr;
JNIEnv* g_MainEnv = nullptr;
int glWidth = 0;
int glHeight = 0;
bool is_setup = false;
MenuState g_Menu;
float g_SaveTimer = 0.0f;
qword libaddr = 0;

char* (*old_SendChatMessage)(char*) = nullptr;
char* (*SendChatMessage)(char*) = nullptr;

bool g_IconTouchActive = false;
ImVec2 g_IconTouchStart;
ImVec2 g_IconPosStart;

static bool g_MenuToggleRequested = false;
static long long g_LastToggleCheck = 0;

static void CheckMenuToggle() {
    long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    if (now - g_LastToggleCheck < 200) return;
    g_LastToggleCheck = now;

    std::ifstream f("/data/local/tmp/mansory_toggle");
    if (f.good()) {
        int val = 0;
        f >> val;
        if (val == 1) {
            g_Menu.isOpen = !g_Menu.isOpen;
            LOGI("Menu toggled via file: %s", g_Menu.isOpen ? "open" : "closed");
            std::ofstream out("/data/local/tmp/mansory_toggle");
            out << "0";
        }
    }
    
    std::ifstream f2("/sdcard/mansory_toggle");
    if (f2.good()) {
        int val = 0;
        f2 >> val;
        if (val == 1) {
            g_Menu.isOpen = !g_Menu.isOpen;
            LOGI("Menu toggled via sdcard: %s", g_Menu.isOpen ? "open" : "closed");
            std::ofstream out("/sdcard/mansory_toggle");
            out << "0";
        }
    }
}

void (*old_Java_multiTouchEvent)(JNIEnv*, jclass, int, int, int, int, int, int, int, int) = nullptr;

ImColor topBarColors[] = {
        ImColor(0, 120, 255), ImColor(0, 140, 255), ImColor(0, 160, 255),
        ImColor(0, 180, 255), ImColor(0, 160, 255), ImColor(0, 130, 255),
};
const int colorCount = sizeof(topBarColors) / sizeof(topBarColors[0]);
float topBarTime = 0.0f;
int currentColorIndex = 0;
int nextColorIndex = 1;
float contentScrollY = 0.0f;
enum class Category { Player, Weapons, World, Lovlya, Settings };
Category currentCategory = Category::Player;

bool drawGridButtonStates[500] = { false };
GLuint icon_texture = 0;
bool icon_position_initialized = false;
bool fovSettingsOpen = false;
bool hitboxSettingsOpen = false;
bool fastTurnSettingsOpen = false;
bool timeSettingsOpen = false;
bool espSettingsOpen = false;
bool autoSendSettingsOpen = false;
bool floodSettingsOpen = false;
bool deleteSettingsOpen = false;
bool customSettingsOpen = false;
bool infoSettingsOpen = false;
bool showCoords = false;
bool showFPS = false;
bool showTimeEnabled = false;
bool hitboxEnabled = false;
bool speedEnabled = false;
bool fastTurnEnabled = false;
bool noFallEnabled = false;
bool bypassDamagePed = false;
bool begEnabled = false;
bool underwaterPed = false;
bool underwaterVch = false;
bool AntiEnabled = true;
bool infinite_nitro_enabled = false;
bool vehGodMode = false;
bool antiWoundEnabled = false;
bool optEnabled = false;
bool antiafkEnabled = false;
bool animationsEnabled = false;
bool afkGhost = false;
bool deleteMasterEnabled = false;
bool deletePlayersEnabled = true;
bool camfreeze = false;
bool auto_fishing_master = false;
bool auto_spawn_enabled = true;
bool auto_windows_enabled = true;
bool autoPipes = false;
bool autoWires = false;
bool autoSliderEnabled = false;
bool autoPravaEnabled = false;
bool autoReconnect = false;
bool autoGevent = false;
bool floodEnabled = false;
bool houseFloodActive = true;
bool GarageFloodActive = false;
bool collisionEnabled = false;
bool timeFreezeEnabled = false;
bool hideServerLogo = false;
bool nametagsEnabled = false;
bool infWindows = true;
bool connecttiserver = false;
bool hideIcon = false;
bool fovEnabled = false;

float fovValue = 70.0f;
float fastTurnSlider = 20.0f;
float silentAimFov = 300.0f;
float hitMultiply = 1.0f;
float espLineThickness = 2.0f;
ImVec4 espLineColor = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
int timeSliderDay = 6;
int autoSendSliderCount = 5;
float autoSendSliderDelay = 500.0f;
int customHour = 12;
int customMinute = 0;

float fpsDisplay = 0.0f;
static auto lastFpsTime = std::chrono::steady_clock::now();
static int fpsFrameCount = 0;

int current_time = 0;
qword current_time_ptr = 0;

// ============== НАЧАЛО ВСЕЙ ЗАЛУПЫ =========== //
struct RPCParameters {
    void* input;
    int numberOfBitsOfData;
    void* sender;
};

void ScrApplyPlayerAnimation_hook(RPCParameters* rpcParams);
void (*old_ScrApplyPlayerAnimation)(RPCParameters*) = nullptr;

void ScrApplyPlayerAnimation_hook(RPCParameters* rpcParams) {
    if (animationsEnabled) {
        return;
    }
    if (old_ScrApplyPlayerAnimation) {
        old_ScrApplyPlayerAnimation(rpcParams);
    }
}

void CPedInfliDamage(long long int this_, long long int damagedBy, int method, float damage,
                     int pedPiece, char direction) {
    if (bypassDamagePed) {
        return;
    }
    old_CPedInflictDamage(this_, damagedBy, method, damage, pedPiece, direction);
}


const float BIG_HEAD = 0.08f;
const float BIG_TORSO = 0.8f;
const float BIG_MID = 0.08f;
const float BIG_ARMS = 0.08f;
const float BIG_LEGS = 0.08f;

const float NORMAL_HEAD = 1.0f;
const float NORMAL_TORSO = 1.0f;
const float NORMAL_MID = 1.0f;
const float NORMAL_ARMS = 1.0f;
const float NORMAL_LEGS = 1.0f;

float currentHead = BIG_HEAD;
float currentTorso1 = BIG_TORSO;
float currentTorso2 = BIG_TORSO;
float currentMid = BIG_MID;
float currentLeftArm = BIG_ARMS;
float currentRightArm = BIG_ARMS;
float currentLeftLeg1 = BIG_LEGS;
float currentRightLeg1 = BIG_LEGS;
float currentLeftLeg2 = BIG_LEGS;
float currentRightLeg2 = BIG_LEGS;

#define HEAD_OFFSET         0x1A22F28
#define TORSO1_OFFSET       (HEAD_OFFSET + 0x20)
#define TORSO2_OFFSET       (TORSO1_OFFSET + 0x20)
#define MID_OFFSET          (TORSO2_OFFSET + 0x20)
#define LEFTARM_OFFSET      (MID_OFFSET + 0x20)
#define RIGHTARM_OFFSET     (LEFTARM_OFFSET + 0x20)
#define LEFTLEG1_OFFSET     (RIGHTARM_OFFSET + 0x20)
#define RIGHTLEG1_OFFSET    (LEFTLEG1_OFFSET + 0x20)
#define LEFTLEG2_OFFSET     (RIGHTLEG1_OFFSET + 0x20)
#define RIGHTLEG2_OFFSET    (LEFTLEG2_OFFSET + 0x20)


void ApplyHitboxSettings() {
    if (!libaddr || !hitboxEnabled) return;

    uintptr_t base = libaddr + 0x1A22F28;
    if (base < libaddr || base > libaddr + 0x10000000) return;

    *(float*)(base + 0x00) = currentHead;
    *(float*)(base + 0x20) = currentTorso1;
    *(float*)(base + 0x40) = currentTorso2;
    *(float*)(base + 0x60) = currentMid;
    *(float*)(base + 0x80) = currentLeftArm;
    *(float*)(base + 0xA0) = currentRightArm;
    *(float*)(base + 0xC0) = currentLeftLeg1;
    *(float*)(base + 0xE0) = currentRightLeg1;
    *(float*)(base + 0x100) = currentLeftLeg2;
    *(float*)(base + 0x120) = currentRightLeg2;
}

bool waitingForIdInput = false;

void TeleportToPlayerById(int playerId) {
    if (!FindPlayerPed || !CPlayerPool__GetPedById) return;
    if (playerId < 0 || playerId > 1000) return;

    uintptr_t localped = FindPlayerPed();
    if (!localped) return;

    uintptr_t playerPool = *(uintptr_t*)(libaddr + 0x021C5030);
    if (!playerPool) return;

    uintptr_t player = CPlayerPool__GetPedById(playerPool, playerId);
    if (!player) return;

    *(float*)(localped + 0x34) = *(float*)(player + 0x34);
    *(float*)(localped + 0x38) = *(float*)(player + 0x38);
    *(float*)(localped + 0x40) = *(float*)(player + 0x40);
    *(int*)(localped + 0x58) = 1;
}

void ShowPlayerList() {
    if (!AddChatMessage || !FindPlayerPed || !CPlayerPool__GetPedById) return;

    uintptr_t localped = FindPlayerPed();
    if (!localped) return;

    uintptr_t playerPool = *(uintptr_t*)(libaddr + 0x021C5030);
    if (!playerPool) return;

    float localX = *(float*)(localped + 0x34);
    float localY = *(float*)(localped + 0x38);
    float localZ = *(float*)(localped + 0x40);

    AddChatMessage(OBFUSCATE("Список игроков (ID: Расстояние)"));
    int count = 0;

    for (int i = 0; i < 500; i++) {
        uintptr_t player = CPlayerPool__GetPedById(playerPool, i);
        if (!player || player == localped) continue;

        float x = *(float*)(player + 0x34);
        float y = *(float*)(player + 0x38);
        float z = *(float*)(player + 0x40);

        float dist = sqrt(pow(localX - x, 2) + pow(localY - y, 2) + pow(localZ - z, 2));

        if (dist <= 80.0f) {
            AddChatMessage(OBFUSCATE("{ffffff}ID %d: %.1f м"), i, dist);
            count++;
        }
    }

    if (count == 0) {
        AddChatMessage(OBFUSCATE("{FF0000}Нет игроков рядом"));
    } else {
        AddChatMessage(OBFUSCATE("{00FF00}Найдено: %d"), count);
        AddChatMessage(OBFUSCATE("{FFFFFF}Введите ID в чат для телепорта"));
        waitingForIdInput = true;
    }
}

// =============== ESP =============== //

int espLineType = 0;

bool bESP = false;

int screenWidth = 0;
int screenHeight = 0;

bool (*CSprite__CalcScreenCoors)(float*, float*, float*, float*, bool) = nullptr;
uintptr_t (*GetAtPlayer)(uintptr_t, uint16_t) = nullptr;


void DrawESPLines() {
    if (!bESP) return;

    if (!CSprite__CalcScreenCoors) {
        uintptr_t addr = libaddr + 0x1277AD4;
        if (addr > libaddr && addr < libaddr + 0x10000000) {
            CSprite__CalcScreenCoors = (bool (*)(float *, float *, float *, float *, bool)) addr;
        }
    }
    if (!GetAtPlayer) {
        uintptr_t addr = libaddr + 0x116A178;
        if (addr > libaddr && addr < libaddr + 0x10000000) {
            GetAtPlayer = (uintptr_t (*)(uintptr_t, uint16_t)) addr;
        }
    }
    if (!CSprite__CalcScreenCoors || !GetAtPlayer) return;

    uintptr_t local = FindPlayerPed ? FindPlayerPed() : 0;
    if (!local) return;

    ImVec2 startPoint = ImVec2(screenWidth / 2, screenHeight / 2);

    ImGui::GetForegroundDrawList()->AddLine(
            ImVec2(screenWidth / 2 - 15, screenHeight / 2),
            ImVec2(screenWidth / 2 + 15, screenHeight / 2),
            IM_COL32(255, 255, 255, 255), 2.0f
    );
    ImGui::GetForegroundDrawList()->AddLine(
            ImVec2(screenWidth / 2, screenHeight / 2 - 15),
            ImVec2(screenWidth / 2, screenHeight / 2 + 15),
            IM_COL32(255, 255, 255, 255), 2.0f
    );

    uintptr_t playerPool = *(uintptr_t *) (libaddr + 0x021C5030);
    if (!playerPool) return;

    for (uint16_t i = 1; i < 1504; i++) {
        uintptr_t remotePlayer = GetAtPlayer(playerPool, i);
        if (!remotePlayer) continue;

        uintptr_t ped = *(uintptr_t *) (remotePlayer + 0x8);
        if (!ped || ped == local) continue;

        float remotePos[3] = {
                *(float *) (ped + 0x38),
                *(float *) (ped + 0x3C),
                *(float *) (ped + 0x40)
        };

        if (remotePos[0] == 0.0f && remotePos[1] == 0.0f && remotePos[2] == 0.0f) continue;

        float remoteScreen[3];
        if (!CSprite__CalcScreenCoors(remotePos, remoteScreen, nullptr, nullptr, false)) continue;

        if (remoteScreen[2] < 1.0f) continue;

        if (remoteScreen[0] > 0 && remoteScreen[0] < screenWidth &&
            remoteScreen[1] > 0 && remoteScreen[1] < screenHeight) {

            ImGui::GetForegroundDrawList()->AddLine(
                    startPoint,
                    ImVec2(remoteScreen[0], remoteScreen[1]),
                    ImGui::ColorConvertFloat4ToU32(espLineColor),
                    espLineThickness
            );

            ImGui::GetForegroundDrawList()->AddCircleFilled(
                    ImVec2(remoteScreen[0], remoteScreen[1]),
                    5,
                    ImGui::ColorConvertFloat4ToU32(espLineColor)
            );
        }
    }
}

void hook_SetFOV(float fov) {
    if (fovEnabled) {
        fov = fovValue;
    }
    old_SetFOV(fov);
}

void DrawServerLogo_Hook(void* this_ptr) {
    if (hideServerLogo) {
        return;
    }
    if (old_DrawServerLogo) {
        old_DrawServerLogo(this_ptr);
    }
}

bool timeThreadRunning = true;
pthread_t timeThread;

void* TimeFreezeThread(void*) {
    while (timeThreadRunning) {
        if (timeFreezeEnabled && libaddr) {
            uintptr_t fn = libaddr + 0xBCBAD4;
            if (fn) {
                ((void(*)(unsigned char, unsigned char))(fn))(customHour, customMinute);
            }
        }
        usleep(100000);
    }
    return NULL;
}

void SetVisualMoney(long long amount) {
    if (amount < 0) amount = 0;
    uintptr_t ped = FindPlayerPed ? FindPlayerPed() : 0;
    if (!ped) return;
    if (!libaddr) return;
    uintptr_t fn = libaddr + 0x1215664;
    if (!fn) return;
    uintptr_t playerInfo = ((uintptr_t(*)(uintptr_t))(fn))(ped);
    if (!playerInfo) return;
    *(long long*)(playerInfo + 0x58) = amount;
    *(int*)(ped + 0x58) = 1;
    if (AddChatMessage) {
        AddChatMessage(OBFUSCATE("{ffffff}Деньги установлены: {FFDD00}%lld"), amount);
    }
}

void ChatWindowInputHandler(const char* input) {
    if (!strcmp(input, OBFUSCATE("/Mansory"))) {
        hideIcon = !hideIcon;
        return;
    }

    if (waitingForIdInput) {
        int playerId = atoi(input);
        if (playerId >= 0 && playerId <= 1000) {
            TeleportToPlayerById(playerId);
            waitingForIdInput = false;
            AddChatMessage(OBFUSCATE("{00FF00}Телепорт к игроку ID %d выполнен"), playerId);
        } else {
            AddChatMessage(OBFUSCATE("{FF0000}Неверный ID. Введите число от 0 до 1300"));
            waitingForIdInput = false;
        }
        return;
    }

    if (strncmp(input, OBFUSCATE("/setmoney "), 10) == 0) {
        long long amount = atoll(input + 10);
        SetVisualMoney(amount);
        return;
    }

    old_ChatWindowInputHandler(input);
}

int lastHouseFloodTime = 0;
int lastGarageFloodTime = 0;

std::atomic<bool> bestflag{false};

extern "C" {
JNIEXPORT jint JNICALL
Java_com_blackhub_bronline_game_gui_brdialogwindow_BrDialogWindow_dismisschecker(JNIEnv* env, jclass cls) {
    return bestflag.load() ? 1 : 0;
}

JNIEXPORT jboolean JNICALL
Java_com_blackhub_bronline_game_gui_brdialogwindow_BrDialogWindow_check(JNIEnv* env, jclass clazz) {
    return !(floodEnabled && infWindows);
}
}

bool speedSettingsOpen = false;
float speedValue = 1.0f;
bool speedThreadRunning = true;
pthread_t speedThread;

void* SpeedThread(void*) {
    while (speedThreadRunning) {
        if (libaddr != 0 && speedEnabled) {
            uintptr_t addr = libaddr + 0x28AD0B4;
            if (addr) {
                *(float *)(addr) = speedValue;
            }
        }
        usleep(50000);
    }
    return NULL;
}

void StartSpeedThread() {
    pthread_create(&speedThread, NULL, SpeedThread, NULL);
}

void CPedInfliDamage(qword this_, qword damagedBy, int method, float damage, int pedPiece, char direction);

void Begmon() {
    if (begEnabled) {
        return;
    }
    old_Begmon();
}

void CPed_ProcessBuoyancy_Hook() {
    if (underwaterPed) {
        return;
    }
    old_CPed_ProcessBuoyancyy();
}

// ============== АВТО ЛОВЛЯ =========== //

JNIEnv* GetJNIEnv() {
    JNIEnv* env = nullptr;
    if (g_JavaVM->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
        g_JavaVM->AttachCurrentThread(&env, nullptr);
    }
    return env;
}

void (*old_DialogBoxRPC)(RPCParameters* rpcParams);
char autoSendSliderMsg[256] = "/buyhouse";

struct {
    bool enabled = false;
    int count = 5;
    int delay = 0;
    char msg[256] = "/buyhouse";
} AutoSend;

constexpr int PRAVA_TICKET_COUNT = 47;
static constexpr int kPravaAnswerByTicket[PRAVA_TICKET_COUNT + 1] = {
        -1,
        1, 3, 0, 2, 3, 0, 2, 1, 0, 3,
        0, 1, 3, 0, 0, 2, 3, 3, 0, 2,
        0, 0, 3, 2, 0, 1, 2, 2, 0, 3,
        1, 1, 2, 0, 3, 0, 3, 0, 2, 0,
        2, 1, 3, 2, 1, 0, 1,
};

void OnJsonDataIncoming(long long* a1, unsigned int guild, const char* json_str) {
    JNIEnv* env = GetJNIEnv();
    if (!env) {
        if (old_OnJsonDataIncoming) {
            old_OnJsonDataIncoming(a1, guild, json_str);
        }
        return;
    }

    if (autoPravaEnabled && guild == 37 && json_str) {
        int type = 0;
        int ticket = 0;
        int question = -1;

        const char* tPos = strstr(json_str, "\"t\":");
        if (tPos) type = atoi(tPos + 4);

        const char* bPos = strstr(json_str, "\"b\":");
        if (bPos) ticket = atoi(bPos + 4);

        const char* cqPos = strstr(json_str, "\"cq\":");
        if (cqPos) question = atoi(cqPos + 5);

        if (type == 3 && ticket >= 1 && ticket <= PRAVA_TICKET_COUNT) {
            const int answer = kPravaAnswerByTicket[ticket];

            char response[32];
            snprintf(response, sizeof(response), OBFUSCATE("{\"t\":3,\"cq\":%d}"), answer);

            JNIEnv* env = GetJNIEnv();
            if (env) {
                jbyteArray bytes = env->NewByteArray(strlen(response));
                env->SetByteArrayRegion(bytes, 0, strlen(response), (const jbyte*)response);
                SendJsonData(env, nullptr, 37, bytes);
                env->DeleteLocalRef(bytes);
            }
            return;
        }
    }

    if (autoPipes && guild == 8) {
        static jbyteArray baPipesOk = nullptr;
        static jbyteArray baPipesFail = nullptr;

        if (!baPipesOk && env) {
            const char* okJson = OBFUSCATE("{\"t\":0,\"r\":true}");
            jsize len = strlen(okJson);
            baPipesOk = env->NewByteArray(len);
            env->SetByteArrayRegion(baPipesOk, 0, len, (const jbyte*)okJson);
            baPipesOk = (jbyteArray)env->NewGlobalRef(baPipesOk);
        }

        if (!baPipesFail && env) {
            const char* failJson = OBFUSCATE("{\"t\":0,\"r\":false}");
            jsize len = strlen(failJson);
            baPipesFail = env->NewByteArray(len);
            env->SetByteArrayRegion(baPipesFail, 0, len, (const jbyte*)failJson);
            baPipesFail = (jbyteArray)env->NewGlobalRef(baPipesFail);
        }

        if (baPipesOk && baPipesFail) {
            SendJsonData(env, nullptr, 8, baPipesOk);
            SendJsonData(env, nullptr, 8, baPipesFail);
        }
        return;
    }

    if (autoWires && guild == 7) {
        static jbyteArray baWiresOk = nullptr;
        static jbyteArray baWiresFail = nullptr;

        if (!baWiresOk && env) {
            const char* okJson = OBFUSCATE("{\"t\":0,\"a\":5}");
            jsize len = strlen(okJson);
            baWiresOk = env->NewByteArray(len);
            env->SetByteArrayRegion(baWiresOk, 0, len, (const jbyte*)okJson);
            baWiresOk = (jbyteArray)env->NewGlobalRef(baWiresOk);
        }

        if (!baWiresFail && env) {
            const char* failJson = OBFUSCATE("{\"t\":0,\"a\":0}");
            jsize len = strlen(failJson);
            baWiresFail = env->NewByteArray(len);
            env->SetByteArrayRegion(baWiresFail, 0, len, (const jbyte*)failJson);
            baWiresFail = (jbyteArray)env->NewGlobalRef(baWiresFail);
        }

        if (baWiresOk && baWiresFail) {
            SendJsonData(env, nullptr, 7, baWiresOk);
            SendJsonData(env, nullptr, 7, baWiresFail);
        }
        return;
    }

    if (autoSliderEnabled) {
        const char *sliderJson = OBFUSCATE("{\"s\":1}");
        jsize length = strlen(sliderJson);
        jbyteArray byteArray = env->NewByteArray(length);
        env->SetByteArrayRegion(byteArray, 0, length, (const jbyte *) sliderJson);
        SendJsonData(env, nullptr, 31, byteArray);
        env->DeleteLocalRef(byteArray);
        return;
    }

    if (antiWoundEnabled && guild == 40) {
        JNIEnv* env = GetJNIEnv();
        if (env) {
            static jbyteArray cachedWoundArray = nullptr;
            if (!cachedWoundArray) {
                char* js = OBFUSCATE("{\"t\":2}");
                jsize length = strlen(js);
                cachedWoundArray = env->NewByteArray(length);
                env->SetByteArrayRegion(cachedWoundArray, 0, length, (const jbyte*)js);
                cachedWoundArray = (jbyteArray)env->NewGlobalRef(cachedWoundArray);
            }
            SendJsonData(env, nullptr, 40, cachedWoundArray);
        }
        return;
    }

    if (auto_fishing_master && auto_spawn_enabled && guild == 50) {
        static jbyteArray cachedFoByteArray = nullptr;
        if (!cachedFoByteArray && env) {
            const char* jsw = OBFUSCATE("{\"t\":2}");
            jsize length = strlen(jsw);
            cachedFoByteArray = env->NewByteArray(length);
            env->SetByteArrayRegion(cachedFoByteArray, 0, length, (const jbyte*)jsw);
            cachedFoByteArray = (jbyteArray)env->NewGlobalRef(cachedFoByteArray);
        }

        if (env && cachedFoByteArray) {
            SendJsonData(env, nullptr, 50, cachedFoByteArray);
            SendJsonData(env, nullptr, 50, cachedFoByteArray);
        }

        if (AutoSend.enabled) {
            char msg[256];
            strcpy(msg, autoSendSliderMsg);
            int count = autoSendSliderCount;
            int delay = (int)autoSendSliderDelay;
            AutoSend.enabled = false;

            std::thread([msg, count, delay]() {
                for (int i = 0; i < count; i++) {
                    SendChatMessage((char*)msg);
                    if (delay > 0) {
                        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
                    }
                }
                AddChatMessage(OBFUSCATE("{ffa500}[Mansory Holidolla] {ffffff}Отправлено %d сообщений!"), count);
            }).detach();
        }

        if (autosend.fastspawn) {
            int count = autoSendSliderCount;
            int delay = (int)autoSendSliderDelay;

            std::thread([count, delay]() {
                for (int i = 0; i < count; i++) {
                    SendChatMessage(OBFUSCATE("/buyhouse"));
                    if (delay > 0) {
                        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
                    }
                }
            }).detach();

            autosend.fastspawn = false;
        }
        return;
    }

    if (old_OnJsonDataIncoming) {
        old_OnJsonDataIncoming(a1, guild, json_str);
    }
}

void DialogBoxRPC(RPCParameters* rpcParams) {
    if (auto_fishing_master && auto_windows_enabled) {
        JNIEnv* env = GetJNIEnv();
        if (!env) {
            if (old_DialogBoxRPC) old_DialogBoxRPC(rpcParams);
            return;
        }

        static const char* windowJson = OBFUSCATE("{\"r\":1,\"i\":\"Тип:\",\"l\":0}");
        static jsize length = strlen(windowJson);
        static jbyteArray byteArray = nullptr;

        if (!byteArray && env) {
            byteArray = env->NewByteArray(length);
            env->SetByteArrayRegion(byteArray, 0, length, (const jbyte*)windowJson);
            byteArray = (jbyteArray)env->NewGlobalRef(byteArray);
        }

        if (byteArray) {
            SendJsonData(env, nullptr, 10, byteArray);
        }
        return;
    }

    if (old_DialogBoxRPC) {
        old_DialogBoxRPC(rpcParams);
    }
}

long long saved_a1 = 0;
char* saved_a2 = nullptr;
unsigned int saved_a3 = 0;
unsigned int saved_a4 = 0;
long long saved_a5 = 0;

void RakClient_Disconnect(qword this_, unsigned int blockDuration, unsigned char orderingChannel) {
    if (old_RakClient_Disconnect) {
        old_RakClient_Disconnect(this_, blockDuration, orderingChannel);
    }
}

void RakClient_Connect(long long a1, char* a2, unsigned int a3, unsigned int a4, long long a5, unsigned int a6) {
    rakClientInstance = a1;
    saved_a1 = a1;
    saved_a2 = a2;
    saved_a3 = a3;
    saved_a4 = a4;
    saved_a5 = a5;
    if (old_RakClient_Connect) {
        old_RakClient_Connect(a1, a2, a3, a4, a5, a6);
    }
}

void CallRakClientConnect() {
    if (old_RakClient_Connect != nullptr && saved_a1 != 0) {
        AddChatMessage(OBFUSCATE("{00FF00}[Mansory] {FFFFFF}Подключение к серверу..."));
        old_RakClient_Connect(saved_a1, saved_a2, saved_a3, saved_a4, saved_a5, 1);
        connecttiserver = false;
    }
}

void UpdateFastSpawn() {
    drawGridButtonStates[41] = AntiEnabled;

    if (connecttiserver) {
        CallRakClientConnect();
    }

    if (noFallEnabled && FindGroundZ) {
        uintptr_t ped = FindPlayerPed ? FindPlayerPed() : 0;
        if (ped) {
            float x = *(float*)(ped + 0x34);
            float y = *(float*)(ped + 0x38);
            float z = *(float*)(ped + 0x3C);
            float groundZ = FindGroundZ(x, y);

            if (z < groundZ) {
                *(float*)(ped + 0x3C) = groundZ;
                *(int*)(ped + 0x58) = 1;
            }
        }
    }

    if (hitboxEnabled) {
        ApplyHitboxSettings();
    }

    if (fastTurnEnabled && libaddr) {
        uintptr_t ped = FindPlayerPed ? FindPlayerPed() : 0;
        if (ped) *(float*)(ped + 0x498) = fastTurnSlider;
    }

    if (antiafkEnabled && SendChatMessage) {
        static int lastAFKTime = 0;
        static int afkCounter = 0;
        if (++afkCounter >= 18000) {
            afkCounter = 0;
            SendChatMessage(OBFUSCATE("/buygarage"));
        }
    }
}

void CollisionVoid() {
    if (collisionEnabled) return;
    old_Collision();
}
void CollisionVoid2() {
    if (collisionEnabled) return;
    old_Collision2();
}

void SendOnFootSyncData_Hook(qword a1) {
    if (afkGhost) return;
    if (old_SendOnFootSyncData) old_SendOnFootSyncData(a1);
}

void StopCamera() {
    if (camfreeze) return;
    old_StopCamera();
}

extern "C" JNIEXPORT void JNICALL
Java_com_blackhub_bronline_game_core_JNILib_networkConnectionChanged(
        JNIEnv* env,
        jclass clazz,
        jboolean isConnected) {
}

void CAutomobile_ProcessBuoyancy_Hook() {
    if (underwaterVch) {
        return;
    }
    if (old_CAutomobile_ProcessBuoyancy) {
        old_CAutomobile_ProcessBuoyancy();
    }
}

void CBike_ProcessBuoyancy_Hook() {
    if (underwaterVch) {
        return;
    }
    if (old_CBike_ProcessBuoyancy) {
        old_CBike_ProcessBuoyancy();
    }
}

bool hook_IsNitroActive(void* vehicle) {
    if (infinite_nitro_enabled) {
        return true;
    }
    return old_IsNitroActive(vehicle);
}

void CVehicleInfliDamage_Hook(qword this_, qword damagedBy, int weaponType, float damage, qword pos) {
    if (vehGodMode) {
        return;
    }
    old_CVehicleInflictDamage(this_, damagedBy, weaponType, damage, pos);
}

void CBike_VehicleDamage_New(qword this_) {
    if (vehGodMode) {
        return;
    }
    old_CBike_VehicleDamage(this_);
}

void anti_shorst2() {
    if (!AntiEnabled) {
        return;
    }
    old_Anti_shorst();
}

ImVec4 rgba(int r, int g, int b, int a = 255) {
    return ImVec4(r/255.f, g/255.f, b/255.f, a/255.f);
}

enum class ButtonResult { None, Clicked, SubMenu };

ButtonResult DrawModernButton(const char* label, bool& state, bool hasSubmenu,
                              float buttonWidth, float buttonHeight,
                              float sidePadding, float spacing,
                              int index, bool isLeft)
{
    if (isLeft)
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + sidePadding);
    else
        ImGui::SameLine(0.0f, spacing);

    ImGui::PushID(index);

    float gearSize = 60.0f;
    float gearPadding = 8.0f;
    float actualButtonWidth = hasSubmenu ? buttonWidth - gearSize - gearPadding : buttonWidth;

    ImVec2 btnSize(actualButtonWidth, buttonHeight);
    ImGui::InvisibleButton("##main_btn", btnSize);

    bool hovered = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 min = ImGui::GetItemRectMin();
    ImVec2 max = ImGui::GetItemRectMax();
    ButtonResult result = ButtonResult::None;

    if (ImGui::IsItemClicked() && !ImGui::IsMouseDragging(0, 10.0f)) {
        state = !state;
        result = ButtonResult::Clicked;
    }

    float rounding = 8.0f;
    ImU32 bgColor = state ? IM_COL32(0, 140, 255, 255) : IM_COL32(40, 40, 45, 255);

    if (hasSubmenu) {
        dl->AddRectFilled(min, max, bgColor, rounding, ImDrawFlags_RoundCornersLeft);
    } else {
        dl->AddRectFilled(min, max, bgColor, rounding);
    }

    ImVec2 textSize = ImGui::CalcTextSize(label);
    ImVec2 textPos(min.x + (actualButtonWidth - textSize.x) * 0.5f,
                   min.y + (buttonHeight - textSize.y) * 0.5f);
    dl->AddText(textPos, IM_COL32(255, 255, 255, 255), label);

    if (hasSubmenu) {
        ImGui::SameLine(0.0f, gearPadding);
        ImVec2 gearBtnSize(gearSize, buttonHeight);
        ImGui::InvisibleButton("##gear_btn", gearBtnSize);
        ImVec2 gearMin = ImGui::GetItemRectMin();
        ImVec2 gearMax = ImGui::GetItemRectMax();
        bool gearHovered = ImGui::IsItemHovered();
        ImU32 gearBgColor = gearHovered ? IM_COL32(0, 160, 255, 255) : IM_COL32(50, 50, 55, 255);
        dl->AddRectFilled(gearMin, gearMax, gearBgColor, rounding, ImDrawFlags_RoundCornersRight);

        ImVec2 gearIconSize = ImGui::CalcTextSize(ICON_MD_SETTINGS);
        dl->AddText(ImVec2(gearMin.x + (gearSize - gearIconSize.x) * 0.5f,
                           gearMin.y + (buttonHeight - gearIconSize.y) * 0.5f),
                    IM_COL32(255, 255, 255, 255), ICON_MD_SETTINGS);

        if (ImGui::IsItemClicked() && !ImGui::IsMouseDragging(0, 10.0f)) {
            result = ButtonResult::SubMenu;
        }

        if (gearHovered) {
            dl->AddRect(gearMin, gearMax, IM_COL32(255, 255, 255, 100), rounding, ImDrawFlags_RoundCornersRight, 2.0f);
        }
    }

    if (hovered && !hasSubmenu) {
        dl->AddRect(min, max, IM_COL32(255, 255, 255, 80), rounding, 0, 2.0f);
    }

    ImGui::PopID();
    if (!isLeft) ImGui::Dummy(ImVec2(0.0f, 7.0f));
    return result;
}

bool IsTouchInIconArea(float x, float y) {
    return (x >= g_Menu.iconPos.x && x <= g_Menu.iconPos.x + 190 &&
            y >= g_Menu.iconPos.y && y <= g_Menu.iconPos.y + 190);
}

bool IsTouchInMenuArea(float x, float y) {
    if (!g_Menu.isOpen) return IsTouchInIconArea(x, y);
    return (x >= g_Menu.menuPos.x && x <= g_Menu.menuPos.x + 1400.0f &&
            y >= g_Menu.menuPos.y && y <= g_Menu.menuPos.y + 850.0f);
}




bool blockCommandReceived = false;
std::string developerMessage;

void parsePastebinCommands(const std::string& input) {
    blockCommandReceived = false;
    developerMessage.clear();

    std::istringstream iss(input);
    std::vector<std::string> tokens;
    std::string token;
    bool inQuotes = false;
    char c;

    for (size_t i = 0; i < input.length(); ++i) {
        c = input[i];
        if (c == '"') {
            inQuotes = !inQuotes;
            token += c;
        } else if (c == ' ' && !inQuotes) {
            if (!token.empty()) {
                tokens.push_back(token);
                token.clear();
            }
        } else {
            token += c;
        }
    }
    if (!token.empty()) tokens.push_back(token);

    if (!tokens.empty()) {
        try {
            int commandCount = std::stoi(tokens[0]);
            size_t index = 1;

            for (int i = 0; i < commandCount && index < tokens.size(); ++i) {
                const std::string& cmd = tokens[index++];

                if (cmd == "/block") {
                    blockCommandReceived = true;
                } else if (cmd == "/off") {
                    blockCommandReceived = true;
                } else if (cmd == "/message" && index < tokens.size()) {
                    developerMessage = tokens[index++];
                    if (!developerMessage.empty()) {
                        if (developerMessage.front() == '"' && developerMessage.back() == '"') {
                            developerMessage = developerMessage.substr(1, developerMessage.size() - 2);
                        }
                    }
                }
            }
        } catch (...) {
        }
    }
}

bool block = false;

static size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* data) {
    size_t total_size = size * nmemb;
    data->append(static_cast<char*>(contents), total_size);
    return total_size;
}

std::mutex server_mutex;

void checkServerValue() {
    std::lock_guard<std::mutex> lock(server_mutex);

    CURL *curl = curl_easy_init();
    if (!curl) return;

    std::string readBuffer;
    const char *url = OBFUSCATE("https://pastebin.com/raw/ga1jYbJg");

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "Mozilla/5.0 (compatible; MyApp/1.0)");

    CURLcode res = curl_easy_perform(curl);

    if (res != CURLE_OK) {
        curl_easy_cleanup(curl);
        return;
    }

    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
    curl_easy_cleanup(curl);

    if (http_code != 200) return;

    readBuffer.erase(0, readBuffer.find_first_not_of(" \n\r\t"));
    readBuffer.erase(readBuffer.find_last_not_of(" \n\r\t") + 1);

    parsePastebinCommands(readBuffer);

    if (blockCommandReceived) {
        block = true;
    } else if (readBuffer == "block") {
        block = true;
    }
}

void* ServerCheckThread(void*) {
    while (true) {
        checkServerValue();

        if (block) {
            if (!developerMessage.empty()) {
                AddChatMessage(OBFUSCATE("{FF0000}%s"), developerMessage.c_str());
            }

            while (true) {
                sleep(1);
            }
        }

        sleep(5);
    }
    return nullptr;
}









extern "C"
JNIEXPORT void JNICALL Java_com_blackhub_bronline_game_core_JNILib_RenderFrame(JNIEnv* env, jobject thiz) {
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    glWidth = viewport[2];
    glHeight = viewport[3];

    if (glWidth <= 1 || glHeight <= 1) return;

    if (!is_setup) {
        ImGui::CreateContext();
        ImGui::GetStyle().ScrollbarSize = 20.0f;
        ImGui::GetStyle().ScrollbarRounding = 10.0f;
        ImGui::GetStyle().Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
        ImGui::GetStyle().Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.0f, 0.6f, 1.0f, 1.0f);
        ImGui::GetStyle().Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.2f, 0.7f, 1.0f, 1.0f);
        ImGui::GetStyle().Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.3f, 0.8f, 1.0f, 1.0f);
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = ImVec2((float)glWidth, (float)glHeight);

        ImFontConfig cfg;
        cfg.SizePixels = 33.0f;
        io.Fonts->AddFontFromFileTTF("/system/fonts/Roboto-Regular.ttf", 33.0f, &cfg, io.Fonts->GetGlyphRangesCyrillic());

        ImFontConfig iconCfg;
        iconCfg.MergeMode = true;
        iconCfg.PixelSnapH = true;
        static const ImWchar icon_ranges[] = {0xE000, 0xF8FF, 0};
        io.Fonts->AddFontFromMemoryTTF(material_icons_ttf, material_icons_ttf_size, 33.0f, &iconCfg, icon_ranges);

        const char* iconPath = "/storage/emulated/0/Android/data/a.mansoryholidolla/files/icon.png";
        std::ofstream outFile(iconPath, std::ios::binary);
        if (outFile.is_open()) {
            outFile.write(reinterpret_cast<char*>(icon_image.data()), icon_image.size());
            outFile.close();

            int w, h, c;
            unsigned char* data = stbi_load(iconPath, &w, &h, &c, 4);
            if (data) {
                glGenTextures(1, &icon_texture);
                glBindTexture(GL_TEXTURE_2D, icon_texture);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
                glBindTexture(GL_TEXTURE_2D, 0);
                stbi_image_free(data);
            }
        }

        g_Menu.menuPos = ImVec2(glWidth * 0.5f - 700.0f, glHeight * 0.5f - 425.0f);
        g_Menu.iconPos = ImVec2(glWidth - 200, 20);
        g_Menu.iconScale = 1.0f;
        g_Menu.menuScale = 1.0f;
        icon_position_initialized = false;

        ImGui_ImplOpenGL3_Init("#version 100");
        is_setup = true;
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)glWidth, (float)glHeight);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();

    CheckMenuToggle();

    if (showTimeEnabled) {
        time_t now = time(0);
        struct tm* t = localtime(&now);
        char timeBuf[32];
        strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", t);

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        float fontSize = 50.0f;
        ImVec2 textSize = ImGui::GetFont()->CalcTextSizeA(fontSize, 1000, 0, timeBuf);
        ImVec2 timePos = ImVec2(glWidth / 2 - textSize.x / 2, 30);

        dl->AddRectFilled(
                ImVec2(timePos.x - 20, timePos.y - 8),
                ImVec2(timePos.x + textSize.x + 20, timePos.y + 55),
                IM_COL32(17, 17, 17, 225), 15.0f
        );

        dl->AddRect(
                ImVec2(timePos.x - 20, timePos.y - 8),
                ImVec2(timePos.x + textSize.x + 20, timePos.y + 55),
                IM_COL32(0, 140, 255, 100), 15.0f, 0, 2.0f
        );

        dl->AddText(ImGui::GetFont(), fontSize, timePos, IM_COL32(255, 255, 255, 255), timeBuf);
    }

    if (showCoords) {
        uintptr_t localPed = FindPlayerPed();
        if (localPed) {
            float x = *(float*)(localPed + 0x34);
            float y = *(float*)(localPed + 0x38);
            float z = *(float*)(localPed + 0x40);

            char coordsText[128];
            snprintf(coordsText, sizeof(coordsText), "X: %.2f  Y: %.2f  Z: %.2f", x, y, z);

            ImDrawList* dl = ImGui::GetBackgroundDrawList();
            float fontSize = 40.0f;
            ImVec2 textSize = ImGui::GetFont()->CalcTextSizeA(fontSize, 1000, 0, coordsText);
            ImVec2 coordsPos = ImVec2(30, glHeight / 2);

            dl->AddRectFilled(
                    ImVec2(coordsPos.x - 15, coordsPos.y - 8),
                    ImVec2(coordsPos.x + textSize.x + 15, coordsPos.y + 50),
                    IM_COL32(17, 17, 17, 200), 12.0f
            );

            dl->AddText(ImGui::GetFont(), fontSize, coordsPos, IM_COL32(255, 255, 255, 255), coordsText);
        }
    }

    if (showFPS) {
        char fpsText[32];
        snprintf(fpsText, sizeof(fpsText), "FPS: %.0f", fpsDisplay);

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        float fontSize = 45.0f;
        ImVec2 textSize = ImGui::GetFont()->CalcTextSizeA(fontSize, 1000, 0, fpsText);
        ImVec2 fpsPos = ImVec2(glWidth - textSize.x - 30, glHeight / 2);

        dl->AddRectFilled(
                ImVec2(fpsPos.x - 20, fpsPos.y - 8),
                ImVec2(fpsPos.x + textSize.x + 20, fpsPos.y + 55),
                IM_COL32(17, 17, 17, 200), 12.0f
        );

        dl->AddText(ImGui::GetFont(), fontSize, fpsPos, IM_COL32(255, 255, 255, 255), fpsText);
    }

    fpsFrameCount++;
    auto now = std::chrono::steady_clock::now();
    float elapsed = std::chrono::duration<float>(now - lastFpsTime).count();
    if (elapsed >= 1.0f) {
        fpsDisplay = fpsFrameCount / elapsed;
        fpsFrameCount = 0;
        lastFpsTime = now;
    }

    screenWidth = glWidth;
    screenHeight = glHeight;
    DrawESPLines();
    UpdateFastSpawn();

    if (!hideIcon && !g_Menu.isOpen) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

        ImGui::SetNextWindowSize(ImVec2(190, 190));
        ImGui::SetNextWindowPos(g_Menu.iconPos, ImGuiCond_Always);

        ImGui::Begin("mod-icon", NULL,
                     ImGuiWindowFlags_NoTitleBar |
                     ImGuiWindowFlags_NoBackground |
                     ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);
        {
            if (icon_texture != 0) {
                float alpha = g_IconTouchActive ? 0.5f : 1.0f;
                ImGui::Image((void*)(intptr_t)icon_texture,
                             ImVec2(190, 190),
                             ImVec2(0,0), ImVec2(1,1),
                             ImColor(1.0f, 1.0f, 1.0f, alpha));
            }
            g_Menu.iconPos = ImGui::GetWindowPos();
        }
        ImGui::End();
        ImGui::PopStyleVar(2);

        ImVec2 mousePos = io.MousePos;
        if (mousePos.x > g_Menu.iconPos.x && mousePos.x < g_Menu.iconPos.x + 190 &&
            mousePos.y > g_Menu.iconPos.y && mousePos.y < g_Menu.iconPos.y + 190) {
            if (io.MouseDown[0] && !g_IconTouchActive) {
                g_IconTouchActive = true;
                g_IconTouchStart = mousePos;
                g_IconPosStart = g_Menu.iconPos;
            }
        }
        if (g_IconTouchActive) {
            if (io.MouseDown[0]) {
                g_Menu.iconPos.x = g_IconPosStart.x + (mousePos.x - g_IconTouchStart.x);
                g_Menu.iconPos.y = g_IconPosStart.y + (mousePos.y - g_IconTouchStart.y);
                g_Menu.iconPos.x = fmaxf(0, fminf(g_Menu.iconPos.x, glWidth - 190));
                g_Menu.iconPos.y = fmaxf(0, fminf(g_Menu.iconPos.y, glHeight - 190));
            } else {
                float dragDist = sqrtf(
                        (mousePos.x - g_IconTouchStart.x) * (mousePos.x - g_IconTouchStart.x) +
                        (mousePos.y - g_IconTouchStart.y) * (mousePos.y - g_IconTouchStart.y));
                if (dragDist < 15.0f) g_Menu.isOpen = true;
                g_IconTouchActive = false;
            }
        }
    }

    if (g_Menu.isOpen) {
        float menuW = 1400.0f;
        float menuH = 850.0f;
        float imageWidth = 420.0f;
        float imageHeight = 260.0f;
        float textAreaHeight = 70.0f;
        float padding = 10.0f;
        float topBarHeight = 10.0f;

        ImGui::SetNextWindowPos(g_Menu.menuPos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(menuW, menuH), ImGuiCond_Always);

        ImGui::PushStyleColor(ImGuiCol_WindowBg, rgba(17, 17, 17, 225));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 3.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);

        ImGui::Begin("RiiZee", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoDecoration);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 pos = ImGui::GetWindowPos();

        topBarTime += io.DeltaTime;
        if (topBarTime >= 2.0f) {
            topBarTime = 0.0f;
            currentColorIndex = nextColorIndex;
            nextColorIndex = (nextColorIndex + 1) % colorCount;
        }
        float t = topBarTime / 2.0f;
        ImColor from = topBarColors[currentColorIndex];
        ImColor to = topBarColors[nextColorIndex];
        ImU32 animColor = IM_COL32(
                (int)((from.Value.x * (1-t) + to.Value.x * t) * 255),
                (int)((from.Value.y * (1-t) + to.Value.y * t) * 255),
                (int)((from.Value.z * (1-t) + to.Value.z * t) * 255), 255);
        dl->AddRectFilled(ImVec2(pos.x, pos.y), ImVec2(pos.x + menuW, pos.y + topBarHeight), animColor);

        ImGui::SetCursorScreenPos(ImVec2(pos.x, pos.y));
        ImGui::InvisibleButton("##drag_menu", ImVec2(menuW - 150, 50));
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0)) {
            g_Menu.menuPos.x += io.MouseDelta.x;
            g_Menu.menuPos.y += io.MouseDelta.y;
        }

        ImGui::SetCursorPos(ImVec2(0, topBarHeight + padding + 20));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::BeginChild("ImageArea", ImVec2(imageWidth, imageHeight), true,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoDecoration);

        ImGui::InvisibleButton("##drag_image_area", ImVec2(imageWidth, imageHeight));
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0)) {
            g_Menu.menuPos.x += io.MouseDelta.x;
            g_Menu.menuPos.y += io.MouseDelta.y;
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();

        ImGui::SetCursorPos(ImVec2(0, imageHeight + 2 * padding + topBarHeight + 80));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::BeginChild("CategoryArea", ImVec2(imageWidth, menuH - imageHeight - 2 * padding - topBarHeight - 80), true,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoDecoration);

        auto drawCategoryButton = [&](const char* icon, const char* label, Category cat) {
            ImVec2 size = ImVec2(380, 80);
            bool isActive = (currentCategory == cat);
            ImColor bgColor = isActive ? ImColor(0, 150, 255, 255) : ImColor(50, 50, 50, 255);

            float centerX = (imageWidth - size.x) * 0.5f;
            ImGui::SetCursorPosX(centerX);

            ImGui::PushID((int)cat);
            if (ImGui::InvisibleButton("cat_btn", size)) {
                currentCategory = cat;
                fovSettingsOpen = false;
                hitboxSettingsOpen = false;
                fastTurnSettingsOpen = false;
                timeSettingsOpen = false;
                espSettingsOpen = false;
                autoSendSettingsOpen = false;
                speedSettingsOpen = false;
                floodSettingsOpen = false;
                deleteSettingsOpen = false;
                customSettingsOpen = false;
                infoSettingsOpen = false;
            }
            ImVec2 min = ImGui::GetItemRectMin();
            ImVec2 max = ImGui::GetItemRectMax();
            dl->AddRectFilled(min, max, bgColor, 6.0f);

            char buf[128];
            snprintf(buf, sizeof(buf), "%s %s", icon, label);
            ImVec2 ts = ImGui::CalcTextSize(buf);
            dl->AddText(ImVec2(min.x + (size.x - ts.x) * 0.5f, min.y + (size.y - ts.y) * 0.5f),
                        ImColor(255, 255, 255), buf);
            ImGui::PopID();
            ImGui::Dummy(ImVec2(0.0f, -9.0f));
        };

        drawCategoryButton(ICON_MD_ACCOUNT_CIRCLE, OBFUSCATE("Игра"), Category::Player);
        drawCategoryButton(ICON_MD_SPORTS_ESPORTS, OBFUSCATE("Ловля"), Category::Weapons);
        drawCategoryButton(ICON_MD_DIRECTIONS_CAR, OBFUSCATE("Транспорт"), Category::World);
        drawCategoryButton(ICON_MD_VISIBILITY, OBFUSCATE("Визуалы"), Category::Lovlya);
        drawCategoryButton(ICON_MD_SETTINGS, OBFUSCATE("Настройки"), Category::Settings);

        ImGui::EndChild();
        ImGui::PopStyleVar();

        ImGui::SetCursorPos(ImVec2(imageWidth + padding, topBarHeight + padding + 20));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, rgba(30, 30, 30, 255));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::BeginChild("TextArea", ImVec2(menuW - imageWidth - padding, textAreaHeight), true,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoDecoration);

        ImVec2 ap = ImGui::GetWindowPos();
        ImVec2 as = ImGui::GetWindowSize();

        char titleText[128];
        snprintf(titleText, sizeof(titleText), "Mansory Holidolla 5.8 | FPS: %.0f", fpsDisplay);
        dl->AddText(ImVec2(ap.x + 15.0f, ap.y + (as.y - ImGui::CalcTextSize(titleText).y) * 0.5f),
                    IM_COL32(255, 255, 255, 255), titleText);

        bool anySubmenu = fovSettingsOpen || hitboxSettingsOpen || fastTurnSettingsOpen ||
                          timeSettingsOpen || espSettingsOpen || autoSendSettingsOpen ||
                          speedSettingsOpen || floodSettingsOpen || deleteSettingsOpen ||
                          customSettingsOpen || infoSettingsOpen;

        if (anySubmenu) {
            const char* backText = OBFUSCATE("Назад");
            ImVec2 backSize = ImGui::CalcTextSize(backText);
            float backX = ap.x + as.x - backSize.x - 150.0f;
            float backY = ap.y + (as.y - backSize.y) * 0.5f;
            ImGui::SetCursorScreenPos(ImVec2(backX - 10.0f, backY - 5.0f));
            ImGui::PushID("back_button");
            if (ImGui::InvisibleButton("back", ImVec2(backSize.x + 20.0f, backSize.y + 10.0f))) {
                fovSettingsOpen = false;
                hitboxSettingsOpen = false;
                fastTurnSettingsOpen = false;
                timeSettingsOpen = false;
                espSettingsOpen = false;
                autoSendSettingsOpen = false;
                speedSettingsOpen = false;
                floodSettingsOpen = false;
                deleteSettingsOpen = false;
                customSettingsOpen = false;
                infoSettingsOpen = false;
            }
            ImGui::PopID();
            dl->AddText(ImVec2(backX, backY), IM_COL32(255, 255, 255, 255), backText);
        }

        const char* closeText = OBFUSCATE("Закрыть");
        ImVec2 cts = ImGui::CalcTextSize(closeText);
        float cx = ap.x + as.x - cts.x - 20.0f;
        float cy = ap.y + (as.y - cts.y) * 0.5f;
        ImGui::SetCursorScreenPos(ImVec2(cx - 10.0f, cy - 5.0f));
        ImGui::PushID("close_button");
        if (ImGui::InvisibleButton("close_menu", ImVec2(cts.x + 20.0f, cts.y + 10.0f))) {
            g_Menu.isOpen = false;
        }
        ImGui::PopID();
        dl->AddText(ImVec2(cx, cy), IM_COL32(255, 255, 255, 255), closeText);

        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor();

        ImGui::SetCursorPos(ImVec2(imageWidth + padding, textAreaHeight + 2 * padding + topBarHeight + 20));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, rgba(30, 30, 30, 255));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::BeginChild("ContentArea", ImVec2(menuW - imageWidth - padding, menuH - textAreaHeight - 2 * padding - topBarHeight - 20), true,
                          ImGuiWindowFlags_AlwaysVerticalScrollbar);

        float spacing = 30.0f;
        float sidePadding = 14.0f;
        float fullWidth = ImGui::GetContentRegionAvail().x;
        float buttonWidth = (fullWidth - spacing - sidePadding * 2.0f) / 2.0f;
        float buttonHeight = 90.0f;

        if (fovSettingsOpen) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ("Настройки FOV"));
            ImGui::Dummy(ImVec2(0, 20));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.22f, 0.22f, 0.26f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.25f, 0.25f, 0.3f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.2f, 0.5f, 1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(0.3f, 0.6f, 1.0f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 6.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 15));
            ImGui::PushItemWidth(780);
            int fovInt = (int)fovValue;
            if (ImGui::SliderInt("##fov_slider", &fovInt, 10, 170, "%d", ImGuiSliderFlags_AlwaysClamp)) {
                fovValue = (float)fovInt;
                fovEnabled = true;
            }
            ImGui::PopItemWidth();
            ImGui::PopStyleVar(3);
            ImGui::PopStyleColor(5);
            ImGui::Dummy(ImVec2(0, 8));
            ImGui::TextColored(ImVec4(0.3f, 0.6f, 1.0f, 1.0f), "FOV: %d", fovInt);
        } else if (hitboxSettingsOpen) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ("Настройки хитбоксов"));
            ImGui::Dummy(ImVec2(0, 20));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.2f, 0.5f, 1.0f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 6.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 15));
            ImGui::PushItemWidth(780);
            ImGui::SliderFloat("##hitbox_slider", &hitMultiply, 1.0f, 3.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
            ImGui::PopItemWidth();
            ImGui::PopStyleVar(3);
            ImGui::PopStyleColor(2);
            ImGui::Dummy(ImVec2(0, 8));
            ImGui::TextColored(ImVec4(0.3f, 0.6f, 1.0f, 1.0f), OBFUSCATE("Множитель: %.2f"), hitMultiply);
        } else if (fastTurnSettingsOpen) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ("Скорость поворота"));
            ImGui::Dummy(ImVec2(0, 20));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.2f, 0.5f, 1.0f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 6.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 15));
            ImGui::PushItemWidth(780);
            ImGui::SliderFloat("##fastturn_slider", &fastTurnSlider, 10.0f, 30.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
            ImGui::PopItemWidth();
            ImGui::PopStyleVar(3);
            ImGui::PopStyleColor(2);
        } else if (timeSettingsOpen) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ("Время суток"));
            ImGui::Dummy(ImVec2(0, 20));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.2f, 0.5f, 1.0f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 6.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 15));
            ImGui::PushItemWidth(780);

            if (ImGui::SliderInt("##time_slider", &timeSliderDay, 1, 12, "%d", ImGuiSliderFlags_AlwaysClamp)) {
                int hour = 0;
                switch (timeSliderDay) {
                    case 1: hour = 2; break;
                    case 2: hour = 4; break;
                    case 3: hour = 6; break;
                    case 4: hour = 8; break;
                    case 5: hour = 10; break;
                    case 6: hour = 12; break;
                    case 7: hour = 14; break;
                    case 8: hour = 16; break;
                    case 9: hour = 18; break;
                    case 10: hour = 20; break;
                    case 11: hour = 22; break;
                    case 12: hour = 0; break;
                }
                customHour = hour;
                customMinute = 0;
                timeFreezeEnabled = true;
                if (libaddr) {
                    uintptr_t fn = libaddr + 0xBCBAD4;
                    if (fn > libaddr && fn < libaddr + 0x10000000) {
                        ((void(*)(unsigned char, unsigned char))(fn))(hour, 0);
                    }
                }
            }

            ImGui::PopItemWidth();
            ImGui::PopStyleVar(3);
            ImGui::PopStyleColor(3);
            ImGui::Dummy(ImVec2(0, 5));
            const char* dayNames[] = {"", "02:00", "04:00", "06:00", "08:00", "10:00", "12:00",
                                      "14:00", "16:00", "18:00", "20:00", "22:00", "00:00"};
            ImGui::TextColored(ImVec4(0.3f, 0.6f, 1.0f, 1.0f), OBFUSCATE("Время: %s"), dayNames[timeSliderDay]);
        } else if (espSettingsOpen) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ("Настройки Линии"));
            ImGui::Dummy(ImVec2(0, 20));
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), ("Толщина линий:"));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.2f, 0.5f, 1.0f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 6.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 15));
            ImGui::PushItemWidth(780);
            ImGui::SliderFloat("##esp_thickness", &espLineThickness, 1.0f, 10.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
            ImGui::PopItemWidth();
            ImGui::PopStyleVar(3);
            ImGui::PopStyleColor(3);
            ImGui::Dummy(ImVec2(0, 5));
            ImGui::TextColored(ImVec4(0.3f, 0.6f, 1.0f, 1.0f), OBFUSCATE("Толщина: %.1f"), espLineThickness);
            ImGui::Dummy(ImVec2(0, 15));
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), ("Цвет линий:"));
            ImGui::SameLine();
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
            ImGui::ColorButton("##esp_color_btn", espLineColor, ImGuiColorEditFlags_NoBorder, ImVec2(50, 50));
            ImGui::PopStyleVar();
            if (ImGui::IsItemClicked()) {
                ImGui::OpenPopup("##esp_color_popup");
            }
            if (ImGui::BeginPopup("##esp_color_popup")) {
                ImGui::ColorPicker4("##esp_picker", (float *) &espLineColor,
                                    ImGuiColorEditFlags_NoSidePreview |
                                    ImGuiColorEditFlags_NoSmallPreview |
                                    ImGuiColorEditFlags_PickerHueBar);
                ImGui::EndPopup();
            }
        } else if (autoSendSettingsOpen) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ("Автоотправка"));
            ImGui::Dummy(ImVec2(0, 20));
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), ("Количество:"));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.2f, 0.5f, 1.0f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 6.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 15));
            ImGui::PushItemWidth(780);
            ImGui::SliderInt("##count_slider", &autoSendSliderCount, 1, 100, "%d", ImGuiSliderFlags_AlwaysClamp);
            ImGui::PopItemWidth();
            ImGui::PopStyleVar(3);
            ImGui::PopStyleColor(3);
            ImGui::Dummy(ImVec2(0, 5));
            ImGui::TextColored(ImVec4(0.3f, 0.6f, 1.0f, 1.0f), OBFUSCATE("Сообщений: %d"), autoSendSliderCount);
            ImGui::Dummy(ImVec2(0, 15));
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), ("Задержка:"));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.2f, 0.5f, 1.0f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 6.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 15));
            ImGui::PushItemWidth(780);
            ImGui::SliderFloat("##delay_slider", &autoSendSliderDelay, 0.0f, 1000.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp);
            ImGui::PopItemWidth();
            ImGui::PopStyleVar(3);
            ImGui::PopStyleColor(3);
            ImGui::Dummy(ImVec2(0, 5));
            ImGui::TextColored(ImVec4(0.3f, 0.6f, 1.0f, 1.0f), OBFUSCATE("Задержка: %.0f мс"), autoSendSliderDelay);
        } else if (speedSettingsOpen) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ("Настройки ускорения"));
            ImGui::Dummy(ImVec2(0, 20));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.18f, 0.18f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.2f, 0.5f, 1.0f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, 6.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 15));
            ImGui::PushItemWidth(780);
            float speedFloat = speedValue;
            if (ImGui::SliderFloat("##speed_slider", &speedFloat, 0.5f, 20.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
                speedValue = speedFloat;
                speedEnabled = true;
                if (libaddr != 0) {
                    uintptr_t addr = libaddr + 0x28AD0B4;
                    if (addr > libaddr && addr < libaddr + 0x10000000) {
                        *(float *) addr = speedValue;
                    }
                }
            }
            ImGui::PopItemWidth();
            ImGui::PopStyleVar(3);
            ImGui::PopStyleColor(3);
            ImGui::Dummy(ImVec2(0, 8));
            ImGui::TextColored(ImVec4(0.3f, 0.6f, 1.0f, 1.0f), OBFUSCATE("Скорость: %.2fx"), speedFloat);
        } else if (floodSettingsOpen) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ("Флудер"));
            ImGui::Dummy(ImVec2(0, 20));
            drawGridButtonStates[120] = houseFloodActive;
            if (DrawModernButton(OBFUSCATE("Флудер домов"), drawGridButtonStates[120], false, buttonWidth, buttonHeight, sidePadding, spacing, 120, true) == ButtonResult::Clicked) {
                houseFloodActive = drawGridButtonStates[120];
            }
            drawGridButtonStates[121] = GarageFloodActive;
            if (DrawModernButton(OBFUSCATE("Флудер гаражей"), drawGridButtonStates[121], false, buttonWidth, buttonHeight, sidePadding, spacing, 121, false) == ButtonResult::Clicked) {
                GarageFloodActive = drawGridButtonStates[121];
            }
            drawGridButtonStates[122] = infWindows;
            if (DrawModernButton(OBFUSCATE("Бесконечные окна"), drawGridButtonStates[122], false, buttonWidth, buttonHeight, sidePadding, spacing, 122, true) == ButtonResult::Clicked) {
                infWindows = drawGridButtonStates[122];
            }
        } else if (customSettingsOpen) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), ("Авто ловля"));
            ImGui::Dummy(ImVec2(0, 20));
            drawGridButtonStates[100] = auto_spawn_enabled;
            if (DrawModernButton(OBFUSCATE("Авто спавн"), drawGridButtonStates[100], false, buttonWidth, buttonHeight, sidePadding, spacing, 100, true) == ButtonResult::Clicked) {
                auto_spawn_enabled = drawGridButtonStates[100];
            }
            drawGridButtonStates[101] = auto_windows_enabled;
            if (DrawModernButton(OBFUSCATE("Авто окна"), drawGridButtonStates[101], false, buttonWidth, buttonHeight, sidePadding, spacing, 101, false) == ButtonResult::Clicked) {
                auto_windows_enabled = drawGridButtonStates[101];
            }
            drawGridButtonStates[102] = autosend.fastspawn;
            if (DrawModernButton(OBFUSCATE("Быстрый спавн"), drawGridButtonStates[102], false, buttonWidth, buttonHeight, sidePadding, spacing, 102, true) == ButtonResult::Clicked) {
                autosend.fastspawn = drawGridButtonStates[102];
            }
        } else {
            if (currentCategory == Category::Player) {
                ImGui::Dummy(ImVec2(0.0f, 10.0f));
                {
                    ImVec2 areaSize = ImGui::GetContentRegionAvail();
                    const char* centerText = OBFUSCATE("Общee");
                    ImVec2 textSize = ImGui::CalcTextSize(centerText);
                    ImGui::GetWindowDrawList()->AddText(
                            ImVec2(ImGui::GetCursorScreenPos().x + (areaSize.x - textSize.x) * 0.5f, ImGui::GetCursorScreenPos().y),
                            ImColor(255, 255, 255), centerText);
                    ImGui::Dummy(ImVec2(0.0f, 40.0f));
                }

                drawGridButtonStates[0] = false;
                if (DrawModernButton(OBFUSCATE("Подкинуть вверх"), drawGridButtonStates[0], false, buttonWidth, buttonHeight, sidePadding, spacing, 0, true) == ButtonResult::Clicked) {
                    uintptr_t localped = FindPlayerPed();
                    if (localped != 0) {
                        float z = *(float*)(localped + 0x40);
                        *(float*)(localped + 0x40) = z + 4.5f;
                        *(int*)(localped + 0x58) = 1;
                    }
                    drawGridButtonStates[0] = false;
                }

                drawGridButtonStates[1] = false;
                if (DrawModernButton(OBFUSCATE("Подкинуть вниз"), drawGridButtonStates[1], false, buttonWidth, buttonHeight, sidePadding, spacing, 1, false) == ButtonResult::Clicked) {
                    uintptr_t localped = FindPlayerPed();
                    if (localped != 0) {
                        float z = *(float*)(localped + 0x40);
                        *(float*)(localped + 0x40) = z - 4.5f;
                        *(int*)(localped + 0x58) = 1;
                    }
                    drawGridButtonStates[1] = false;
                }

                drawGridButtonStates[2] = animationsEnabled;
                if (DrawModernButton(OBFUSCATE("Откл анимации"), drawGridButtonStates[2], false, buttonWidth, buttonHeight, sidePadding, spacing, 2, true) == ButtonResult::Clicked) {
                    animationsEnabled = drawGridButtonStates[2];
                }

                drawGridButtonStates[3] = antiafkEnabled;
                if (DrawModernButton(OBFUSCATE("Анти афк"), drawGridButtonStates[3], false, buttonWidth, buttonHeight, sidePadding, spacing, 3, false) == ButtonResult::Clicked) {
                    antiafkEnabled = drawGridButtonStates[3];
                }

                drawGridButtonStates[4] = speedEnabled;
                ButtonResult speedResult = DrawModernButton(OBFUSCATE("Ускорения игры"), drawGridButtonStates[4], true, buttonWidth, buttonHeight, sidePadding, spacing, 4, true);
                if (speedResult == ButtonResult::Clicked) speedEnabled = drawGridButtonStates[4];
                if (speedResult == ButtonResult::SubMenu) speedSettingsOpen = !speedSettingsOpen;

                drawGridButtonStates[6] = noFallEnabled;
                if (DrawModernButton(OBFUSCATE("Не провалиться"), drawGridButtonStates[6], false, buttonWidth, buttonHeight, sidePadding, spacing, 6, false) == ButtonResult::Clicked) {
                    noFallEnabled = drawGridButtonStates[6];
                }

                ImGui::Dummy(ImVec2(0.0f, 20.0f));
                {
                    ImVec2 areaSize = ImGui::GetContentRegionAvail();
                    const char* centerText = OBFUSCATE("Персонаж");
                    ImVec2 textSize = ImGui::CalcTextSize(centerText);
                    ImGui::GetWindowDrawList()->AddText(
                            ImVec2(ImGui::GetCursorScreenPos().x + (areaSize.x - textSize.x) * 0.5f, ImGui::GetCursorScreenPos().y - 8.0f),
                            ImColor(255, 255, 255), centerText);
                    ImGui::Dummy(ImVec2(0.0f, 40.0f));
                }

                drawGridButtonStates[7] = bypassDamagePed;
                if (DrawModernButton(OBFUSCATE("Бессмертие от игры"), drawGridButtonStates[7], false, buttonWidth, buttonHeight, sidePadding, spacing, 7, true) == ButtonResult::Clicked) {
                    bypassDamagePed = drawGridButtonStates[7];
                }

                drawGridButtonStates[8] = begEnabled;
                if (DrawModernButton(OBFUSCATE("Бесконечный бег"), drawGridButtonStates[8], false, buttonWidth, buttonHeight, sidePadding, spacing, 8, false) == ButtonResult::Clicked) {
                    begEnabled = drawGridButtonStates[8];
                }

                drawGridButtonStates[9] = underwaterPed;
                if (DrawModernButton(OBFUSCATE("Ходьба под водой"), drawGridButtonStates[9], false, buttonWidth, buttonHeight, sidePadding, spacing, 9, true) == ButtonResult::Clicked) {
                    underwaterPed = drawGridButtonStates[9];
                }

                drawGridButtonStates[10] = false;
                if (DrawModernButton(OBFUSCATE("Умереть"), drawGridButtonStates[10], false, buttonWidth, buttonHeight, sidePadding, spacing, 10, false) == ButtonResult::Clicked) {
                    uintptr_t player = FindPlayerPed();
                    if (player) *(float*)(player + 0x468) = 0.0f;
                    drawGridButtonStates[10] = false;
                }

                drawGridButtonStates[11] = fastTurnEnabled;
                ButtonResult turnResult = DrawModernButton(OBFUSCATE("Скорость поворота"), drawGridButtonStates[11], true, buttonWidth, buttonHeight, sidePadding, spacing, 11, true);
                if (turnResult == ButtonResult::Clicked) {
                    fastTurnEnabled = drawGridButtonStates[11];
                    uintptr_t ped = FindPlayerPed();
                    if (ped) *(float*)(ped + 0x498) = fastTurnEnabled ? fastTurnSlider : 7.5f;
                }
                if (turnResult == ButtonResult::SubMenu) {
                    fastTurnSettingsOpen = !fastTurnSettingsOpen;
                }

                ImGui::Dummy(ImVec2(0.0f, 20.0f));
                {
                    ImVec2 areaSize = ImGui::GetContentRegionAvail();
                    const char* centerText = OBFUSCATE("Оружие");
                    ImVec2 textSize = ImGui::CalcTextSize(centerText);
                    ImGui::GetWindowDrawList()->AddText(
                            ImVec2(ImGui::GetCursorScreenPos().x + (areaSize.x - textSize.x) * 0.5f, ImGui::GetCursorScreenPos().y - 8.0f),
                            ImColor(255, 255, 255), centerText);
                    ImGui::Dummy(ImVec2(0.0f, 40.0f));
                }

                drawGridButtonStates[12] = hitboxEnabled;
                ButtonResult hitboxResult = DrawModernButton(OBFUSCATE("Хит боксы"), drawGridButtonStates[12], true, buttonWidth, buttonHeight, sidePadding, spacing, 12, true);
                if (hitboxResult == ButtonResult::Clicked) hitboxEnabled = drawGridButtonStates[12];
                if (hitboxResult == ButtonResult::SubMenu) hitboxSettingsOpen = !hitboxSettingsOpen;

                ImGui::Dummy(ImVec2(0.0f, 20.0f));
                {
                    ImVec2 areaSize = ImGui::GetContentRegionAvail();
                    const char* centerText = OBFUSCATE("Телепортация");
                    ImVec2 textSize = ImGui::CalcTextSize(centerText);
                    ImGui::GetWindowDrawList()->AddText(
                            ImVec2(ImGui::GetCursorScreenPos().x + (areaSize.x - textSize.x) * 0.5f, ImGui::GetCursorScreenPos().y - 8.0f),
                            ImColor(255, 255, 255), centerText);
                    ImGui::Dummy(ImVec2(0.0f, 40.0f));
                }

                drawGridButtonStates[13] = false;
                if (DrawModernButton(OBFUSCATE("Телепорт по ID"), drawGridButtonStates[13], false, buttonWidth, buttonHeight, sidePadding, spacing, 13, true) == ButtonResult::Clicked) {
                    ShowPlayerList();
                    drawGridButtonStates[13] = false;
                }

            } else if (currentCategory == Category::Weapons) {
                ImGui::Dummy(ImVec2(0.0f, 10.0f));
                {
                    ImVec2 areaSize = ImGui::GetContentRegionAvail();
                    const char* centerText = OBFUSCATE("Раздел ловля");
                    ImVec2 textSize = ImGui::CalcTextSize(centerText);
                    ImGui::GetWindowDrawList()->AddText(
                            ImVec2(ImGui::GetCursorScreenPos().x + (areaSize.x - textSize.x) * 0.5f, ImGui::GetCursorScreenPos().y),
                            ImColor(255, 255, 255), centerText);
                    ImGui::Dummy(ImVec2(0.0f, 40.0f));
                }

                drawGridButtonStates[20] = auto_fishing_master;
                auto res20 = DrawModernButton(OBFUSCATE("Авто ловля"), drawGridButtonStates[20], true, buttonWidth, buttonHeight, sidePadding, spacing, 20, true);
                if (res20 == ButtonResult::Clicked) auto_fishing_master = drawGridButtonStates[20];
                if (res20 == ButtonResult::SubMenu) customSettingsOpen = !customSettingsOpen;

                drawGridButtonStates[21] = AutoSend.enabled;
                auto res21 = DrawModernButton(OBFUSCATE("Автоотправка"), drawGridButtonStates[21], true, buttonWidth, buttonHeight, sidePadding, spacing, 21, false);
                if (res21 == ButtonResult::Clicked) AutoSend.enabled = drawGridButtonStates[21];
                if (res21 == ButtonResult::SubMenu) autoSendSettingsOpen = !autoSendSettingsOpen;

                drawGridButtonStates[22] = collisionEnabled;
                if (DrawModernButton(OBFUSCATE("Отключить коллизии"), drawGridButtonStates[22], false, buttonWidth, buttonHeight, sidePadding, spacing, 22, true) == ButtonResult::Clicked) {
                    collisionEnabled = drawGridButtonStates[22];
                }

                drawGridButtonStates[23] = camfreeze;
                if (DrawModernButton(OBFUSCATE("Заморозка камеры"), drawGridButtonStates[23], false, buttonWidth, buttonHeight, sidePadding, spacing, 23, false) == ButtonResult::Clicked) {
                    camfreeze = drawGridButtonStates[23];
                }

                drawGridButtonStates[24] = afkGhost;
                if (DrawModernButton(OBFUSCATE("Афк призрак"), drawGridButtonStates[24], false, buttonWidth, buttonHeight, sidePadding, spacing, 24, true) == ButtonResult::Clicked) {
                    afkGhost = drawGridButtonStates[24];
                }

                drawGridButtonStates[25] = antiWoundEnabled;
                if (DrawModernButton(OBFUSCATE("Анти ранения"), drawGridButtonStates[25], false, buttonWidth, buttonHeight, sidePadding, spacing, 25, false) == ButtonResult::Clicked) {
                    antiWoundEnabled = drawGridButtonStates[25];
                }

                drawGridButtonStates[26] = optEnabled;
                if (DrawModernButton(OBFUSCATE("Отключить рендер"), drawGridButtonStates[26], false, buttonWidth, buttonHeight, sidePadding, spacing, 26, true) == ButtonResult::Clicked) {
                    optEnabled = drawGridButtonStates[26];
                    if (libaddr) {
                        uintptr_t addr = libaddr + 0x1A2B7A8;
                        if (addr > libaddr && addr < libaddr + 0x10000000) {
                            *(float*)(addr) = optEnabled ? 0.0f : 1.0f;
                        }
                    }
                }

                drawGridButtonStates[27] = floodEnabled;
                auto res27 = DrawModernButton(OBFUSCATE("Флудер"), drawGridButtonStates[27], true, buttonWidth, buttonHeight, sidePadding, spacing, 27, false);
                if (res27 == ButtonResult::Clicked) floodEnabled = drawGridButtonStates[27];
                if (res27 == ButtonResult::SubMenu) floodSettingsOpen = !floodSettingsOpen;

                drawGridButtonStates[28] = false;
                if (DrawModernButton(OBFUSCATE("Подключение"), drawGridButtonStates[28], false, buttonWidth, buttonHeight, sidePadding, spacing, 28, true) == ButtonResult::Clicked) {
                    connecttiserver = true;
                    drawGridButtonStates[28] = false;
                }

            } else if (currentCategory == Category::World) {
                ImGui::Dummy(ImVec2(0.0f, 10.0f));
                {
                    ImVec2 areaSize = ImGui::GetContentRegionAvail();
                    const char* centerText = OBFUSCATE("Транспорт");
                    ImVec2 textSize = ImGui::CalcTextSize(centerText);
                    ImGui::GetWindowDrawList()->AddText(
                            ImVec2(ImGui::GetCursorScreenPos().x + (areaSize.x - textSize.x) * 0.5f, ImGui::GetCursorScreenPos().y),
                            ImColor(255, 255, 255), centerText);
                    ImGui::Dummy(ImVec2(0.0f, 40.0f));
                }

                drawGridButtonStates[40] = underwaterVch;
                if (DrawModernButton(OBFUSCATE("Езда под водой"), drawGridButtonStates[40], false, buttonWidth, buttonHeight, sidePadding, spacing, 40, true) == ButtonResult::Clicked) {
                    underwaterVch = drawGridButtonStates[40];
                }

                drawGridButtonStates[41] = AntiEnabled;
                if (DrawModernButton(OBFUSCATE("Анти штраф"), drawGridButtonStates[41], false, buttonWidth, buttonHeight, sidePadding, spacing, 41, false) == ButtonResult::Clicked) {
                    AntiEnabled = drawGridButtonStates[41];
                }

                drawGridButtonStates[42] = infinite_nitro_enabled;
                if (DrawModernButton(OBFUSCATE("Бесконечные нитро"), drawGridButtonStates[42], false, buttonWidth, buttonHeight, sidePadding, spacing, 42, true) == ButtonResult::Clicked) {
                    infinite_nitro_enabled = drawGridButtonStates[42];
                }

                drawGridButtonStates[43] = vehGodMode;
                if (DrawModernButton(OBFUSCATE("Бессмертие ТС"), drawGridButtonStates[43], false, buttonWidth, buttonHeight, sidePadding, spacing, 43, false) == ButtonResult::Clicked) {
                    vehGodMode = drawGridButtonStates[43];
                }

            } else if (currentCategory == Category::Lovlya) {
                ImGui::Dummy(ImVec2(0.0f, 10.0f));
                {
                    ImVec2 areaSize = ImGui::GetContentRegionAvail();
                    const char* centerText = OBFUSCATE("Визуалы");
                    ImVec2 textSize = ImGui::CalcTextSize(centerText);
                    ImGui::GetWindowDrawList()->AddText(
                            ImVec2(ImGui::GetCursorScreenPos().x + (areaSize.x - textSize.x) * 0.5f, ImGui::GetCursorScreenPos().y),
                            ImColor(255, 255, 255), centerText);
                    ImGui::Dummy(ImVec2(0.0f, 40.0f));
                }

                drawGridButtonStates[60] = showCoords;
                if (DrawModernButton(OBFUSCATE("Показать координаты"), drawGridButtonStates[60], false, buttonWidth, buttonHeight, sidePadding, spacing, 60, true) == ButtonResult::Clicked) {
                    showCoords = drawGridButtonStates[60];
                }

                drawGridButtonStates[61] = nametagsEnabled;
                if (DrawModernButton(OBFUSCATE("Увеличение ников"), drawGridButtonStates[61], false, buttonWidth, buttonHeight, sidePadding, spacing, 61, false) == ButtonResult::Clicked) {
                    nametagsEnabled = drawGridButtonStates[61];
                    if (libaddr) {
                        uintptr_t addr = libaddr + 0x2CD8B38;
                        if (addr > libaddr && addr < libaddr + 0x10000000) {
                            *(float *)(addr) = nametagsEnabled ? 20000.f : 20.f;
                        }
                    }
                }

                drawGridButtonStates[62] = false;
                if (DrawModernButton(OBFUSCATE("Выдать деньги"), drawGridButtonStates[62], false, buttonWidth, buttonHeight, sidePadding, spacing, 62, true) == ButtonResult::Clicked) {
                    AddChatMessage(OBFUSCATE("{ffffff}Введите сумму: /setmoney [сумма]"));
                    drawGridButtonStates[62] = false;
                }

                drawGridButtonStates[63] = fovEnabled;
                auto resFOV = DrawModernButton(OBFUSCATE("Изменить FOV"), drawGridButtonStates[63], true, buttonWidth, buttonHeight, sidePadding, spacing, 63, false);
                if (resFOV == ButtonResult::Clicked) fovEnabled = drawGridButtonStates[63];
                if (resFOV == ButtonResult::SubMenu) fovSettingsOpen = !fovSettingsOpen;

                drawGridButtonStates[64] = timeFreezeEnabled;
                auto resTime = DrawModernButton(OBFUSCATE("Изменить время"), drawGridButtonStates[64], true, buttonWidth, buttonHeight, sidePadding, spacing, 64, true);
                if (resTime == ButtonResult::Clicked) timeFreezeEnabled = drawGridButtonStates[64];
                if (resTime == ButtonResult::SubMenu) timeSettingsOpen = !timeSettingsOpen;

                drawGridButtonStates[65] = hideServerLogo;
                if (DrawModernButton(OBFUSCATE("Скрыть лого"), drawGridButtonStates[65], false, buttonWidth, buttonHeight, sidePadding, spacing, 65, false) == ButtonResult::Clicked) {
                    hideServerLogo = drawGridButtonStates[65];
                }

                drawGridButtonStates[66] = bESP;
                auto resESP = DrawModernButton(OBFUSCATE("Линии"), drawGridButtonStates[66], true, buttonWidth, buttonHeight, sidePadding, spacing, 66, true);
                if (resESP == ButtonResult::Clicked) bESP = drawGridButtonStates[66];
                if (resESP == ButtonResult::SubMenu) espSettingsOpen = !espSettingsOpen;

                drawGridButtonStates[67] = false;
                if (DrawModernButton(OBFUSCATE("Очистить чат"), drawGridButtonStates[67], false, buttonWidth, buttonHeight, sidePadding, spacing, 67, false) == ButtonResult::Clicked) {
                    if (libaddr) {
                        uintptr_t addr = libaddr + 0x122E5A0;
                        if (addr > libaddr && addr < libaddr + 0x10000000) {
                            ((void (*)()) (addr))();
                        }
                    }
                    drawGridButtonStates[67] = false;
                }

            } else if (currentCategory == Category::Settings) {
                ImGui::Dummy(ImVec2(0.0f, 10.0f));
                {
                    ImVec2 areaSize = ImGui::GetContentRegionAvail();
                    const char* centerText = OBFUSCATE("Настройки");
                    ImVec2 textSize = ImGui::CalcTextSize(centerText);
                    ImGui::GetWindowDrawList()->AddText(
                            ImVec2(ImGui::GetCursorScreenPos().x + (areaSize.x - textSize.x) * 0.5f, ImGui::GetCursorScreenPos().y),
                            ImColor(255, 255, 255), centerText);
                    ImGui::Dummy(ImVec2(0.0f, 40.0f));
                }

                drawGridButtonStates[80] = showTimeEnabled;
                if (DrawModernButton(OBFUSCATE("Показать время"), drawGridButtonStates[80], false, buttonWidth, buttonHeight, sidePadding, spacing, 80, true) == ButtonResult::Clicked) {
                    showTimeEnabled = drawGridButtonStates[80];
                }

                drawGridButtonStates[81] = autoSliderEnabled;
                if (DrawModernButton(OBFUSCATE("Авто ползунок"), drawGridButtonStates[81], false, buttonWidth, buttonHeight, sidePadding, spacing, 81, false) == ButtonResult::Clicked) {
                    autoSliderEnabled = drawGridButtonStates[81];
                }

                drawGridButtonStates[82] = autoPipes;
                if (DrawModernButton(OBFUSCATE("Авто трубы"), drawGridButtonStates[82], false, buttonWidth, buttonHeight, sidePadding, spacing, 82, true) == ButtonResult::Clicked) {
                    autoPipes = drawGridButtonStates[82];
                }

                drawGridButtonStates[83] = autoWires;
                if (DrawModernButton(OBFUSCATE("Авто проводка"), drawGridButtonStates[83], false, buttonWidth, buttonHeight, sidePadding, spacing, 83, false) == ButtonResult::Clicked) {
                    autoWires = drawGridButtonStates[83];
                }

                drawGridButtonStates[84] = autoPravaEnabled;
                if (DrawModernButton(OBFUSCATE("Авто школа"), drawGridButtonStates[84], false, buttonWidth, buttonHeight, sidePadding, spacing, 84, true) == ButtonResult::Clicked) {
                    autoPravaEnabled = drawGridButtonStates[84];
                }

                drawGridButtonStates[85] = showFPS;
                if (DrawModernButton(OBFUSCATE("Показать FPS"), drawGridButtonStates[85], false, buttonWidth, buttonHeight, sidePadding, spacing, 85, false) == ButtonResult::Clicked) {
                    showFPS = drawGridButtonStates[85];
                }
            }
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor();

        ImGui::End();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
    }

    if (showFPS && !g_Menu.isOpen) {
        char fpsText[32];
        snprintf(fpsText, sizeof(fpsText), "FPS: %.0f", fpsDisplay);
        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        dl->AddText(ImVec2(glWidth - 150, 30), IM_COL32(255, 255, 255, 255), fpsText);
    }

    ImGui::Render();
    glViewport(0, 0, glWidth, glHeight);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

extern "C"
JNIEXPORT void JNICALL Java_com_blackhub_bronline_game_core_JNILib_multiTouchEvent(
        JNIEnv* env, jclass cls, int action, int id, int x, int y,
        int x2, int y2, int x3, int y3) {

    if (!is_setup) {
        if (old_Java_multiTouchEvent) {
            old_Java_multiTouchEvent(env, cls, action, id, x, y, x2, y2, x3, y3);
        }
        return;
    }

    ImGuiIO& io = ImGui::GetIO();
    io.MousePos = ImVec2((float)x, (float)y);

    bool handled = false;

    bool touchInIcon = IsTouchInIconArea((float)x, (float)y);
    bool touchInMenu = IsTouchInMenuArea((float)x, (float)y);

    switch (action) {
        case 0: case 5:
            io.MouseDown[0] = true;
            if (touchInIcon || touchInMenu) {
                handled = true;
            }
            break;
        case 2:
            if (touchInIcon || touchInMenu) {
                handled = true;
            }
            break;
        case 1: case 6:
            io.MouseDown[0] = false;
            if (touchInIcon || touchInMenu) {
                handled = true;
            }
            break;
    }

    if (!handled) {
        if (old_Java_multiTouchEvent) {
            old_Java_multiTouchEvent(env, cls, action, id, x, y, x2, y2, x3, y3);
        }
    }
}

char* hooked_SendChatMessage(char* message) {
    if (message && strstr(message, "/mansory")) {
        LOGI("Chat command detected: %s", message);
        g_Menu.isOpen = !g_Menu.isOpen;
        LOGI("Menu toggled: %s", g_Menu.isOpen ? "open" : "closed");
        return nullptr;
    }
    if (old_SendChatMessage) {
        return old_SendChatMessage(message);
    }
    return nullptr;
}

#define HOOK_SAFE(addr, hook, old, name) \
    do { \
        if (addr) { \
            int r = DobbyHook((void*)(addr), (void*)(hook), (void**)(old)); \
            if (r != RS_SUCCESS) { \
                LOGE("Hook FAILED: %s at %p = %d", name, (void*)(addr), r); \
            } else { \
                LOGI("Hooked: %s at %p", name, (void*)(addr)); \
            } \
        } else { \
            LOGE("Hook SKIPPED: %s (addr=0)", name); \
        } \
    } while(0)

void hook_game_functions() {
    void* lib = dlopen("libblackrussia-client.so", RTLD_NOW);
    if (!lib) {
        LOGE("dlopen libblackrussia-client.so failed");
        return;
    }

    void* touchPtr = dlsym(lib, "Java_com_blackhub_bronline_game_core_JNILib_multiTouchEvent");
    if (!touchPtr) {
        LOGE("dlsym multiTouchEvent failed");
        dlclose(lib);
        return;
    }

    constexpr uintptr_t TOUCH_OFFSET = 0x12BE9AC;
    libaddr = (uintptr_t)touchPtr - TOUCH_OFFSET;
    LOGI("libaddr=%p touchPtr=%p", (void*)libaddr, touchPtr);

    if (libaddr == 0) {
        LOGE("Invalid libaddr");
        dlclose(lib);
        return;
    }

    uintptr_t findplayerped = libaddr + 0x00B85690;
    uintptr_t sendmessage = libaddr + 0x01745F64;
    uintptr_t addchatmessage = libaddr + 0x00BE4FFC;
    uintptr_t findgroundz = libaddr + 0x005B1338;
    uintptr_t global_playerpool = libaddr + 0x021C5030;

    AddChatMessage = (void(*)(char*,...))(addchatmessage);
    FindPlayerPed = (qword(*)())(findplayerped);
    SendChatMessage = (char*(*)(char*))(sendmessage);
    FindGroundZ = (float(*)(float,float))(findgroundz);

    HOOK_SAFE(sendmessage, (uintptr_t)hooked_SendChatMessage, (uintptr_t*)&old_SendChatMessage, "SendChatMessage");
    CPlayerPool__GetPedById = [](uintptr_t pool, int id) -> uintptr_t {
        if (!pool) return 0;
        uintptr_t* remotePtrs = (uintptr_t*)(pool + 0x04);
        if (id < 0 || id >= 1504) return 0;
        return remotePtrs[id];
    };

    current_time_ptr = 0;

    LOGI("Resolved: FindPlayerPed=%p SendChatMessage=%p AddChatMessage=%p FindGroundZ=%p PlayerPool=%p",
         (void*)findplayerped, (void*)sendmessage, (void*)addchatmessage, (void*)findgroundz, (void*)global_playerpool);

    dlclose(lib);
}

static void setup_touch_hook() {
    void* lib = dlopen("libblackrussia-client.so", RTLD_NOW);
    if (lib) {
        void* touchPtr = dlsym(lib, "Java_com_blackhub_bronline_game_core_JNILib_multiTouchEvent");
        if (touchPtr) {
            int r = DobbyHook(touchPtr, (void*)Java_com_blackhub_bronline_game_core_JNILib_multiTouchEvent,
                              (void**)&old_Java_multiTouchEvent);
            if (r == RS_SUCCESS) {
                LOGI("Touch hooked at %p", touchPtr);
            } else {
                LOGE("Touch hook failed: %d", r);
            }
        } else {
            LOGE("dlsym multiTouchEvent failed");
        }
        dlclose(lib);
    } else {
        LOGE("dlopen failed for touch hook");
    }
}

extern "C" {
JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    LOGI("JNI_OnLoad called (injected)");
    vm->GetEnv((void**)&g_MainEnv, JNI_VERSION_1_6);
    g_JavaVM = vm;

    hook_game_functions();
    setup_touch_hook();

    pthread_t checkThread;
    pthread_create(&checkThread, NULL, ServerCheckThread, NULL);
    pthread_detach(checkThread);

    pthread_create(&timeThread, NULL, TimeFreezeThread, NULL);
    pthread_create(&speedThread, NULL, SpeedThread, NULL);

    LOGI("JNI_OnLoad done");
    return JNI_VERSION_1_6;
}

JNIEXPORT void JNICALL Java_com_br_reev3_MenuPreviewActivity_nativeInit(JNIEnv* env, jclass cls, jint width, jint height) {
    LOGI("Preview nativeInit: %dx%d", width, height);
    glWidth = width;
    glHeight = height;
    
    if (!is_setup) {
        ImGui::CreateContext();
        ImGui::GetStyle().ScrollbarSize = 20.0f;
        ImGui::GetStyle().ScrollbarRounding = 10.0f;
        ImGui::GetStyle().Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
        ImGui::GetStyle().Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.0f, 0.6f, 1.0f, 1.0f);
        ImGui::GetStyle().Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.2f, 0.7f, 1.0f, 1.0f);
        ImGui::GetStyle().Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.3f, 0.8f, 1.0f, 1.0f);
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = ImVec2((float)glWidth, (float)glHeight);
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

        ImFontConfig cfg;
        cfg.SizePixels = 33.0f;
        io.Fonts->AddFontFromFileTTF("/system/fonts/Roboto-Regular.ttf", 33.0f, &cfg, io.Fonts->GetGlyphRangesCyrillic());

        ImFontConfig iconCfg;
        iconCfg.MergeMode = true;
        iconCfg.PixelSnapH = true;
        static const ImWchar icon_ranges[] = {0xE000, 0xF8FF, 0};
        io.Fonts->AddFontFromMemoryTTF(material_icons_ttf, material_icons_ttf_size, 33.0f, &iconCfg, icon_ranges);

        ImGui_ImplOpenGL3_Init("#version 100");
        is_setup = true;
    }
    g_Menu.isOpen = true;
    g_Menu.menuPos = ImVec2(glWidth * 0.5f - 700.0f, glHeight * 0.5f - 425.0f);
}

static void RenderMenu(int width, int height, ImGuiIO& io) {
    float menuW = 1400.0f;
    float menuH = 850.0f;
    float imageWidth = 420.0f;
    float imageHeight = 260.0f;
    float padding = 10.0f;
    float topBarHeight = 10.0f;

    ImGui::SetNextWindowPos(g_Menu.menuPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(menuW, menuH), ImGuiCond_Always);

    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.07f, 0.07f, 0.07f, 0.88f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 3.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);

    ImGui::Begin("RiiZee Preview", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoDecoration);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetWindowPos();

    static float topBarTime = 0.0f;
    static int currentColorIndex = 0;
    static int nextColorIndex = 1;
    const ImColor topBarColors[] = {
        ImColor(0, 150, 255, 255),
        ImColor(255, 0, 150, 255),
        ImColor(0, 255, 150, 255),
        ImColor(255, 150, 0, 255)
    };
    const int colorCount = 4;

    topBarTime += io.DeltaTime;
    if (topBarTime >= 2.0f) {
        topBarTime = 0.0f;
        currentColorIndex = nextColorIndex;
        nextColorIndex = (nextColorIndex + 1) % colorCount;
    }
    float t = topBarTime / 2.0f;
    ImColor from = topBarColors[currentColorIndex];
    ImColor to = topBarColors[nextColorIndex];
    ImU32 animColor = IM_COL32(
        (int)((from.Value.x * (1-t) + to.Value.x * t) * 255),
        (int)((from.Value.y * (1-t) + to.Value.y * t) * 255),
        (int)((from.Value.z * (1-t) + to.Value.z * t) * 255), 255);
    dl->AddRectFilled(ImVec2(pos.x, pos.y), ImVec2(pos.x + menuW, pos.y + topBarHeight), animColor);

    ImGui::SetCursorScreenPos(ImVec2(pos.x, pos.y));
    ImGui::InvisibleButton("##drag_menu", ImVec2(menuW - 150, 50));
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0)) {
        g_Menu.menuPos.x += io.MouseDelta.x;
        g_Menu.menuPos.y += io.MouseDelta.y;
    }

    ImGui::SetCursorPos(ImVec2(0, topBarHeight + padding + 20));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::BeginChild("ImageArea", ImVec2(imageWidth, imageHeight), true,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoDecoration);

    ImGui::Text("Mansory Cheat");
    ImGui::Text("Preview Mode");
    ImGui::Text("Not injected");

    ImGui::EndChild();
    ImGui::PopStyleVar();

    ImGui::SetCursorPos(ImVec2(0, imageHeight + 2 * padding + topBarHeight + 80));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::BeginChild("CategoryArea", ImVec2(imageWidth, menuH - imageHeight - 2 * padding - topBarHeight - 80), true,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoDecoration);

    ImGui::Text("Categories:");
    ImGui::BulletText("Player");
    ImGui::BulletText("Weapons");
    ImGui::BulletText("World");
    ImGui::BulletText("Visuals");
    ImGui::BulletText("Settings");

    ImGui::EndChild();
    ImGui::PopStyleVar();

    ImGui::SetCursorPos(ImVec2(imageWidth + padding, topBarHeight + padding + 20));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.12f, 0.12f, 0.12f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::BeginChild("TextArea", ImVec2(menuW - imageWidth - padding, menuH - topBarHeight - padding - 20), true,
                      ImGuiWindowFlags_NoScrollbar);

    ImGui::Text("Menu Preview Active");
    ImGui::Separator();
    ImGui::Text("This is a standalone preview.");
    ImGui::Text("Injection into com.br.top");
    ImGui::Text("is handled separately.");

    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    ImGui::End();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
}

JNIEXPORT void JNICALL Java_com_br_reev3_MenuPreviewActivity_nativeRender(JNIEnv* env, jclass cls) {
    if (glWidth <= 1 || glHeight <= 1) return;
    
    ImGui_ImplOpenGL3_NewFrame();
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)glWidth, (float)glHeight);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();

    if (g_Menu.isOpen) {
        RenderMenu(glWidth, glHeight, io);
    }

    ImGui::Render();
    glViewport(0, 0, glWidth, glHeight);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

JNIEXPORT void JNICALL Java_com_br_reev3_MenuPreviewActivity_nativeTouch(JNIEnv* env, jclass cls, jint action, jfloat x, jfloat y) {
    ImGuiIO& io = ImGui::GetIO();
    io.MousePos = ImVec2(x, y);
    
    switch (action) {
        case 0: io.MouseDown[0] = true; break;
        case 2: break;
        case 1: io.MouseDown[0] = false; break;
    }
}

JNIEXPORT void JNICALL Java_com_br_reev3_MenuPreviewActivity_nativeSetMenuOpen(JNIEnv* env, jclass cls, jboolean open) {
    g_Menu.isOpen = open;
}
}