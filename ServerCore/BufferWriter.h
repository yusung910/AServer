#pragma once
class BufferWriter
{
public:
    BufferWriter();
    BufferWriter(BYTE* pBuffer, uint32 iSize, uint32 iPos = 0);
    ~BufferWriter();

    BYTE* Buffer() { return m_pBuffer; }
    uint32 Size() { return m_iSize; }
    uint32 WriteSize() { return m_iPos; }
    uint32 FreeSize() { return m_iSize - m_iPos; }


    template<typename T>
    bool Write(T* pSrc) { return Write(pSrc, sizeof(T)); };
    bool Write(void* pSrc, uint32 iLen);

    template<typename T>
    T* Reserve(uint16 iCount = 1);

    template<typename T>
    BufferWriter& operator << (T&& Src);

private:
    BYTE* m_pBuffer = nullptr;
    uint32 m_iSize = 0;
    uint32 m_iPos = 0;
};

template<typename T>
T* BufferWriter::Reserve(uint16 iCount)
{
    if (FreeSize() < sizeof(T) * iCount)
        return nullptr;

    T* pRet = reinterpret_cast<T*>(&m_pBuffer[m_iPos]);
    m_iPos += (sizeof(T) * iCount);

    return pRet;
}

template<typename T>
inline BufferWriter& BufferWriter::operator<<(T&& Src)
{
    using DataType = std::remove_reference_t<T>;
    *reinterpret_cast<DataType*>(&m_pBuffer[m_iPos]) = std::forward<DataType>(Src);
    m_iPos += sizeof(T);
    return *this;
}
