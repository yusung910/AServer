#pragma once

//----------------------------------------------------------
// Buffer Reader
//----------------------------------------------------------

//
class BufferReader
{
public:
    BufferReader();
    BufferReader(BYTE* pBuffer, uint32 iSize, uint32 iPos = 0);
    ~BufferReader();

    BYTE* Buffer() { return m_pBuffer; }
    uint32 Size() { return m_iSize; }
    uint32 ReadSize() { return m_iPos; }
    uint32 FreeSize() { return m_iSize - m_iPos; }

    template<typename T>
    bool Peek(T* pDest) { return Peek(pDest, sizeof(T)); }
    bool Peek(void* pDest, uint32 iLen);

    template<typename T>
    bool Read(T* pDest) { return Read(pDest, sizeof(T)); };

    bool Read(void* pDest, uint32 iLen);

    template<typename T>
    BufferReader& operator >> (OUT T& Dest);

private:
    BYTE* m_pBuffer = nullptr;
    uint32 m_iSize = 0;
    uint32 m_iPos = 0;

};

template<typename T>
BufferReader& BufferReader::operator>>(OUT T& Dest)
{
    Dest = *reinterpret_cast<T*>(&m_pBuffer[m_iPos]);
    m_iPos += sizeof(T);
    return *this;
}
