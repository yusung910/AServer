#pragma once
#include <mutex>
#include <atomic>
//타입 선언
using BYTE = unsigned char;
using int8 = __int8;
using int16 = __int16;
using int32 = __int32;
using int64 = __int64;

using uint8 = unsigned __int8;
using uint16 = unsigned __int16;
using uint32 = unsigned __int32;
using uint64 = unsigned __int64;

//----------------- 편의성
template<typename T>
using Atomic = std::atomic<T>;
using Mutex = std::mutex;
using CondVar = std::condition_variable;
using UniqueLock = std::unique_lock<std::mutex>;
using LockGuard = std::lock_guard<std::mutex>;

//shared_ptr
#define USING_SHARED_PTR(NAME) using NAME##Ref = std::shared_ptr<class NAME>;

USING_SHARED_PTR(IOCPCore);
USING_SHARED_PTR(IOCPObject);
USING_SHARED_PTR(Session);
USING_SHARED_PTR(PacketSession);
USING_SHARED_PTR(Listener);
USING_SHARED_PTR(ServerService);
USING_SHARED_PTR(ClientService);
USING_SHARED_PTR(SendBuffer);
USING_SHARED_PTR(SendBufferChunk);
USING_SHARED_PTR(Task);
USING_SHARED_PTR(TaskQueue);
USING_SHARED_PTR(DBTask);
USING_SHARED_PTR(DBTaskQueue);

#define SIZE16(val) static_cast<int16>(sizeof(val));
#define SIZE32(val) static_cast<int32>(sizeof(val));
#define LEN16(arr) static_cast<int16>(sizeof(arr)/sizeof(arr[0]))
#define LEN32(arr) static_cast<int32>(sizeof(arr)/sizeof(arr[0]))

#ifdef _DEBUG
#define _STOMP
#endif // _DEBUG




template<typename SPType>
using DBRow = typename SPType::RowType;