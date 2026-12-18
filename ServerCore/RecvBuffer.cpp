#include "pch.h"
#include "RecvBuffer.h"

RecvBuffer::RecvBuffer(int32 iBufferSize) : m_iBufferSize(iBufferSize)
{
    m_iCapacity = iBufferSize * BUFFER_COUNT;
    m_vBuffer.resize(m_iCapacity);
}

RecvBuffer::~RecvBuffer()
{
}

void RecvBuffer::Clean()
{
    int32 iDataSize = DataSize();
    if (iDataSize == 0)
    {
        // write , read 커서가 동일한 위치일 경우 리셋
        m_iWritePos = m_iReadPos = 0;
    }
    else
    {
        // 여유 공간이 버퍼1개 크기 미만이면, 데이터를 앞으로 이동한다
        // 메모리 복사 비용을 줄이기 위함.
        if (FreeSize() < m_iBufferSize)
        {
            ::memmove(&m_vBuffer[0], &m_vBuffer[m_iReadPos], iDataSize);
            m_iReadPos = 0;
            m_iWritePos = iDataSize;
        }
    }

}

bool RecvBuffer::OnRead(int32 iNumOfBytes)
{
    if (iNumOfBytes > DataSize())
        return false;

    m_iReadPos += iNumOfBytes;

    return true;
}

bool RecvBuffer::OnWrite(int32 iNumOfBytes)
{
    if (iNumOfBytes > FreeSize())
        return false;

    m_iWritePos += iNumOfBytes;

    return true;
}
