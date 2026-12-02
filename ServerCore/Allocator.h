#pragma once
//--------------------------------
// Base Allocater
//--------------------------------
class BaseAllocator
{
public:
    static void* Alloc(int32 iSize);
    static void Release(void* pPtr);
};


//--------------------------------
// Stomp Allocator
//--------------------------------
class StompAllocator
{
    enum { PAGE_SIZE = 0x1000 };  //4byte
public:
    static void* Alloc(int32 iSize);
    static void Release(void* pPtr);
};

//--------------------------------
// Puul Allocator
//--------------------------------
class PullAllocator
{
public:
    static void* Alloc(int32 iSize);
    static void Release(void* pPtr);
};



//--------------------------------
// STL Allocator
//--------------------------------
template<typename T>
class STLAllocator
{
public:
    using value_type = T;
    STLAllocator() {};

    template<typename Other>
    STLAllocator(const STLAllocator<Other>&) { };

    T* allocate(size_t iCount)
    {
        const int32 iSize = static_cast<int32>(iCount * sizeof(T));
        return static_cast<T*>(PullAllocator::Alloc(iSize));
    }

    void deallocate(T* pPtr, size_t iCount)
    {
        PullAllocator::Release(pPtr);
    }


};