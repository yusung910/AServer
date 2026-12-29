#pragma once
#define WIN32_LEAN_AND_MEAN             // 거의 사용되지 않는 내용을 Windows 헤더에서 제외합니다.

#ifdef _DEBUG
#pragma comment(lib, "ServerCore\\Debug\\ServerCore.lib")
#pragma comment(lib, "Common\\Debug\\Common.lib")
#pragma comment(lib, "Protobuf\\Debug\\libprotobufd.lib")
#else
#pragma comment(lib, "ServerCore\\Release\\ServerCore.lib")
#pragma comment(lib, "Common\\Release\\Common.lib")
#pragma comment(lib, "Protobuf\\Release\\libprotobuf.lib")
#endif // _DEBUG

#include "Protocol.pb.h"
#include "Struct.pb.h"
#include "Enum.pb.h"
#include "CorePCH.h"
#include "GenProcedures.h"
#include "Global.h"
#include "CommonStruct.h"

USING_SHARED_PTR(Login)
USING_SHARED_PTR(Lobby)
USING_SHARED_PTR(Zone)
USING_SHARED_PTR(Chat)
USING_SHARED_PTR(PC)
USING_SHARED_PTR(PlayerSession)
USING_SHARED_PTR(PlayerSessionManager)
