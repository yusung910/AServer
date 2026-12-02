#pragma once
#include "Types.h"
#include "MemoryPool.h"

template<typename T>
class ObjectPool
{
public:
    template<typename... Args>
    static T* Pop(Args&&... ArgList)
    {
#ifdef _STOMP
        MemoryHeader* pcPtr = reinterpret_cast<MemoryHeader*>(StompAllocator::Alloc(s_iAllocSize));
        T* pMemory = static_cast<T*>(MemoryHeader::AttachHeader(s_cMemoryPool.Pop(), s_iAllocSize));
#else
        T* pMemory = static_cast<T*>(MemoryHeader::AttachHeader(s_cMemoryPool.Pop(), s_iAllocSize));
#endif

        new(pMemory)T(std::forward<Args>(ArgList)...);
        return pMemory;
    }

    static void Push(T* pObj)
    {
        pObj->~T();
        
#ifdef _STOMP
        StompAllocator::Release(MemoryHeader::DetachHeader(pObj));
#else
        s_cMemoryPool.Push(MemoryHeader::DetachHeader(pObj));
#endif

    }

    template<typename... Args>
    static std::shared_ptr<T> MakeShared(Args&&... ArgList)
    {
        std::shared_ptr<T> pPtr = { Pop(std::forward<Args>(ArgList)...), Push };
        return pPtr;
    }
private:
    static int32 s_iAllocSize;
    static MemoryPool s_cMemoryPool;

};

template<typename Type>
int32 ObjectPool<Type>::s_iAllocSize = sizeof(Type) + sizeof(MemoryHeader);

template<typename Type>
MemoryPool ObjectPool<Type>::s_cMemoryPool{ s_iAllocSize };

