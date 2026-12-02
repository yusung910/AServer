#include "pch.h"
#include "BufferReader.h"

BufferReader::BufferReader()
{
}

BufferReader::BufferReader(BYTE* pBuffer, uint32 iSize, uint32 iPos)
    :m_pBuffer(pBuffer), m_iSize(iSize), m_iPos(iPos)
{
}

BufferReader::~BufferReader()
{
}

bool BufferReader::Peek(void* pDest, uint32 iLen)
{
    if (FreeSize() < iLen)
        return false;
    ::memcpy(pDest, &m_pBuffer[m_iPos], iLen);
    return true;
}

bool BufferReader::Read(void* pDest, uint32 iLen)
{
    if (Peek(pDest, iLen) == false)
        return false;

    m_iPos += iLen;
    return true;
}
