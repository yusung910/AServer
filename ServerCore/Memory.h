#pragma once
#include "Allocator.h"

class MemoryPool;

//----------------------------------
// Memory Manager
//----------------------------------
class MemoryManager
{
    enum
    {
        // -> 1024까지 32 단위, -> 2048까지 128 단위, ->4096까지 256단위
        POOL_COUNT = (1024 / 32) + (1024 / 128) + (2048 / 256),
        MAX_ALLOC_SIZE = 4096
    };

public:
    MemoryManager();
    ~MemoryManager();

    void* Allocate(int32 iSize);
    void Release(void* pPtr);

public:
    std::vector<MemoryPool*> m_vPools;

    //메모리 크기 <> 풀
    // O(1) 빠르게 찾기 위한 테이블
    MemoryPool* m_arrPoolTable[MAX_ALLOC_SIZE + 1];

};

template<typename Type, typename... Args>
//보편 참조형 변수를 인자값으로 전달받아
//lvalue, rvalue 상관 없이 사용 할 수 있도록 함
Type* xnew(Args&&... ArgList)
{
    //메모리만 할당
    Type* pMemory = static_cast<Type*>(PullAllocator::Alloc(sizeof(Type)));

    // placement new
    // 메모리 위에 객체 생성자 요청
    new(pMemory)Type(std::forward<Args>(ArgList)...);

    return pMemory;
}

template<typename Type>
void xdelete(Type* pObj)
{
    pObj->~Type();
    PullAllocator::Release(pObj);
}

template<typename Type, typename... Args>
std::shared_ptr<Type> MakeShared(Args&&... ArgList)
{
    return std::shared_ptr<Type>{ xnew<Type>(std::forward<Args>(ArgList)...), xdelete<Type> };
}