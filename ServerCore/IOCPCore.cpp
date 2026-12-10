#include "pch.h"
#include "IOCPCore.h"
#include "IOCPEvent.h"

IOCPCore::IOCPCore()
{
    m_hIocpHandle = CreateIoCompletionPort(INVALID_HANDLE_VALUE, 0, 0, 0);
    ASSERT_CRASH(m_hIocpHandle != INVALID_HANDLE_VALUE);
}

IOCPCore::~IOCPCore()
{
    ::CloseHandle(m_hIocpHandle);
}

bool IOCPCore::Register(IOCPObjectRef pIocpObject)
{
    return ::CreateIoCompletionPort(pIocpObject->GetHandle(), m_hIocpHandle, /*key*/0, 0);
}

bool IOCPCore::Dispatch(uint32 iTimoutMS)
{
    DWORD iNumOfBytes = 0;
    ULONG_PTR iKey = 0;

    IOCPEvent* pIocpEvent = nullptr;

    if (::GetQueuedCompletionStatus(m_hIocpHandle, OUT & iNumOfBytes, OUT & iKey, OUT reinterpret_cast<LPOVERLAPPED*>(&pIocpEvent), iTimoutMS))
    {
        IOCPObjectRef pIocpObject = pIocpEvent->m_pOwner;
        pIocpObject->Dispatch(pIocpEvent, iNumOfBytes);
    }
    else
    {
        int32 iErrCode = ::WSAGetLastError();
        

        switch (iErrCode)
        {
        case WAIT_TIMEOUT:
            return false;
        default:
            if(pIocpEvent != nullptr)
            {
                IOCPObjectRef pIocpObject = pIocpEvent->m_pOwner;
                pIocpEvent->m_eEventType = EventType::Error;
                pIocpObject->Dispatch(pIocpEvent, iNumOfBytes);
            }
            // TODO : 로그 생성
            break;
        }
    }

    return true;
}

