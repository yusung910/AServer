#include "pch.h"
#include "BufferWriter.h"

BufferWriter::BufferWriter()
{
}

BufferWriter::BufferWriter(BYTE* pBuffer, uint32 iSize, uint32 iPos)
    :m_pBuffer(pBuffer), m_iSize(iSize), m_iPos(iPos)
{
}

BufferWriter::~BufferWriter()
{
}

bool BufferWriter::Write(void* pSrc, uint32 iLen)
{
    if (FreeSize() < iLen)
        return false;

    ::memcpy(&m_pBuffer[m_iPos], pSrc, iLen);

    m_iPos += iLen;

    return true;
}
