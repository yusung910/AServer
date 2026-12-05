#pragma once

extern class ThreadManager* g_pThreadManager;
extern class MemoryManager* g_pMemoryManager;
extern class SendBufferManager* g_pSendBufferManager;
extern class GlobalTaskQueue* g_pGlobalTaskQueue;
extern class TaskTimer* g_pTaskTimer;

extern class DeadLockProfiler* g_pDeadLockProfiler;
extern class ConsoleLog* g_pConsoleLog;
extern DBManager* g_mapDBManager[(int32)DBType::MAX];