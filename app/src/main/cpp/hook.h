//
// Created by n on 29.08.2025.
//

#ifndef REE_V3_HOOK_H
#define REE_V3_HOOK_H

#endif //REE_V3_HOOK_H
#include "main.h"



extern JNIEnv* thread_env;
#define qword long long


uintptr_t (*CPlayerPool__GetPedById)(uintptr_t, int) = nullptr;
void (*old_CPedInflictDamage)(qword, qword, int, float, int, char) = nullptr;
void (*old_Begmon)() = nullptr;
void (*old_CPed_ProcessBuoyancyy)() = nullptr;
void (*old_Collision)() = nullptr;
void (*old_Collision2)() = nullptr;
void (*old_StopCamera)() = nullptr;
void (*old_SendOnFootSyncData)(qword) = nullptr;
void (*CPlayerPool_Delete)(long long, unsigned int) = nullptr;
void (*old_CAutomobile_ProcessBuoyancy)() = nullptr;
void (*old_CBike_ProcessBuoyancy)() = nullptr;
bool (*old_IsNitroActive)(void* vehicle) = nullptr;
void (*old_CVehicleInflictDamage)(qword this_, qword damagedBy, int weaponType, float damage, qword pos) = nullptr;
void (*old_CBike_VehicleDamage)(qword this_) = nullptr;
void (*old_Anti_shorst)() = nullptr;
void (*old_SetFOV)(float fov) = nullptr;
void (*old_DrawServerLogo)(void* this_ptr) = nullptr;


typedef void (*RakClient_Disconnect_t)(qword this_, unsigned int blockDuration, unsigned char orderingChannel);
static RakClient_Disconnect_t old_RakClient_Disconnect = nullptr;
static qword rakClientInstance = 0;

typedef bool (*InflictDamage_t)(qword this_, qword damagedBy, int method, float damage, int pedPiece, char direction);
void (*old_RakClient_Connect)(long long a1, char *a2, unsigned int a3, unsigned int a4, long long a5, unsigned int a6);
float (*FindGroundZ)(float, float) = nullptr;
bool CPedInfliDctamage(qword this_, qword damagedBy, int method, float damage, int pedPiece, char direction);
void (*old_CNetGame_Process)();
void (*old_ChatWindowInputHandler)(const char* input);
void (*old_OnJsonDataIncoming)(long long* a1, unsigned int guild, const char* json);
void (*AddChatMessage)(char* msg, ...);
void (*SendJsonData)(JNIEnv*, jclass, jint, jbyteArray);
//void (*old_WorldPlayerAdd)(RPCParameters* rpcParams);
//void (*old_WorldVichleAdd)(RPCParameters* rpcParams);
//void (*old_Disconnect)(RPCParameters* rpcParams);
//void (*Rpc_PlayerPoss_old)(RPCParameters* rpcParams);
//void (*ping)(RPCParameters* rpcParams);
//qword (*CPlayerPool_Delete)(long long a1, unsigned int);
qword (*CVehiclPool_Delete)(long long a1, unsigned int);
void (*old_Java_com_blackhub_bronline_game_core_JNILib_multiTouchEvent)(JNIEnv* env, jclass cls, int actionMasked, int pointerId, int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4);
char* (*SendChatMessage)(char*) = nullptr;