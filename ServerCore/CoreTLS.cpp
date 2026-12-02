#include "pch.h"
#include "CoreTLS.h"

thread_local uint32 l_iThreadID = 0;
thread_local uint64 l_i64EndTickCount = 0;
thread_local std::stack<int32> l_stkLockStack;
thread_local SendBufferChunkRef l_pSendBufferChunk;
thread_local TaskQueue* l_pCurrentTaskQueue = nullptr;