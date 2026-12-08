#pragma once

extern class ThreadManager* g_pThreadManager;
extern class MemoryManager* g_pMemoryManager;
extern class SendBufferManager* g_pSendBufferManager;
extern class GlobalTaskQueue* g_pGlobalTaskQueue;
extern class TaskTimer* g_pTaskTimer;

extern class DeadLockProfiler* g_pDeadLockProfiler;
extern class ConsoleLog* g_pConsoleLog;

class DBManager;
extern Map<int32, DBManager*>* g_mapDBManager;

DBManager* GetDBManager(DBType eType);
bool PushDBTask(DBType eType, uint64 i64Key, DBTaskRef pTask);