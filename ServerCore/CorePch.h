#pragma once

#include "Types.h"
#include "DefineEnum.h"
#include "Container.h"
#include "CoreMacro.h"
#include "CoreTLS.h"
#include "CoreGlobal.h"

#include <chrono>

#include <windows.h>
#include <iostream>


//Network
#include <Winsock2.h>
#include <mswsock.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

//순서 유의
//이건 굳이..
//using namespace std;
#include "Lock.h"
#include "ObjectPool.h"
#include "TypeCast.h"
#include "Memory.h"
#include "SendBuffer.h"
#include "Session.h"
#include "TaskQueue.h"
#include "ConsoleLog.h"
#include "DBBind.h"
#include "FileUtils.h"
#include "DBConnectionPool.h"
#include "DBManager.h"
#include "DBRequest.h"

#include "StringUtils.h"