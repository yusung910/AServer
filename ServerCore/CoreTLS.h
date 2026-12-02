#pragma once
#include <stack>
extern thread_local uint32 l_iThreadID;
extern thread_local uint64 l_i64EndTickCount;
extern thread_local std::stack<int32> l_stkLockStack;
extern thread_local SendBufferChunkRef l_pSendBufferChunk;
extern thread_local TaskQueue* l_pCurrentTaskQueue;
