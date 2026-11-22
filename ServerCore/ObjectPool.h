#pragma once
#include "Types.h"
#include "MemoryPool.h"

template<typename T>
class ObjectPool
{
public:
    template<typename... Args>
    static T* Pop(Args&&... args)
    {
#ifdef _STOMP
        MemoryHeader* ptr = reinterpret_cast<MemoryHeader*>(StompAllocator::Alloc(s_allocSize));
        T* memory = static_cast<T*>(MemoryHeader::AttachHeader(s_memoryPool.Pop(), s_allocSize));
#else
        T* memory = static_cast<T*>(MemoryHeader::AttachHeader(s_memoryPool.Pop(), s_allocSize));
#endif

        new(memory)T(std::forward<Args>(args)...);
        return memory;
    }

    static void Push(T* obj)
    {
        obj->~T();
        
#ifdef _STOMP
        StompAllocator::Release(MemoryHeader::DetachHeader(obj));
#else
        s_memoryPool.Push(MemoryHeader::DetachHeader(obj));
#endif

    }

    template<typename... Args>
    static std::shared_ptr<T> MakeShared(Args&&... args)
    {
        std::shared_ptr<T> ptr = { Pop(std::forward<Args>(args)...), Push };
        return ptr;
    }
private:
    static int32 s_allocSize;
    static MemoryPool s_memoryPool;

};

template<typename Type>
int32 ObjectPool<Type>::s_allocSize = sizeof(Type) + sizeof(MemoryHeader);

template<typename Type>
MemoryPool ObjectPool<Type>::s_memoryPool{ s_allocSize };

