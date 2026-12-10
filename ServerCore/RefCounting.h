#pragma once

//---------------------------------
// RefCountable
//---------------------------------
class RefCountable
{
public:
    RefCountable() : m_iRefCount(1) {}
    virtual ~RefCountable() {};

    int32 GetRefCount() { return m_iRefCount; }
    int32 AddRef() { return ++m_iRefCount; }

    int32 ReleaseRef()
    {
        int32 iRefCount = --m_iRefCount;
        if (iRefCount == 0)
        {
            delete this;
        }

        return iRefCount;
    }

protected:
    std::atomic<int32> m_iRefCount;
};


//---------------------------------
// SharedPtr
//---------------------------------
template<typename T>
class TSharedPtr
{
public:
    TSharedPtr() {}
    TSharedPtr(T* pPtr) { Set(pPtr); }

    // 복사
    TSharedPtr(const TSharedPtr& cRhs) { Set(cRhs.m_pPtr); }
    // 이동
    TSharedPtr(TSharedPtr&& cRhs) { m_pPtr = cRhs.m_pPtr; cRhs.m_pPtr = nullptr; }
    // 상속 관계 복사
    template<typename U>
    TSharedPtr(const TSharedPtr<U>& cRhs) { Set(static_cast<T*>(cRhs.m_pPtr)); }

    ~TSharedPtr() { Release(); }

public:
    //------------------------------------------------
    //operator
    //------------------------------------------------
    
    //복사 연산자
    TSharedPtr& operator=(const TSharedPtr& cRhs)
    {
        if (m_pPtr != cRhs.m_pPtr)
        {
            Release();
            Set(cRhs.m_pPtr);
        }
        return *this;
    }

    // 이동 연산자
    TSharedPtr& operator=(TSharedPtr&& cRhs)
    {
        Release();
        m_pPtr = cRhs.m_pPtr;
        cRhs.m_pPtr = nullptr;
        return *this;
    }

    bool operator==(const TSharedPtr& cRhs) const { return m_pPtr == cRhs.m_pPtr; }
    bool operator==(T* pRhs) const { return m_pPtr == pRhs.m_pPtr; }
    bool operator!=(const TSharedPtr& cRhs) const { return m_pPtr != cRhs.m_pPtr; }
    bool operator!=(T* pRhs) const { return m_pPtr != pRhs.m_pPtr; }
    bool operator<(const TSharedPtr& cRhs) const { return m_pPtr < cRhs.m_pPtr; }

    T* operator*() { return m_pPtr; }
    const T* operator*() const { return m_pPtr; }
    operator T* () const { return m_pPtr; }
    const T* operator->() const { return m_pPtr; }
    T* operator->() { return m_pPtr; }

    bool IsNull() { return m_pPtr == nullptr; }

private:
    inline void Set(T* pPtr)
    {
        m_pPtr = pPtr;
        if (pPtr)
            pPtr->AddRef();
    }

    inline void Release()
    {
        if (m_pPtr != nullptr)
        {
            m_pPtr->ReleaseRef();
            m_pPtr = nullptr;
        }
    }

private:
    T* m_pPtr = nullptr;
};

