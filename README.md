<div align="center">

# AServer

**C++20 / IOCP 기반 게임 서버 프레임워크**

ServerCore 라이브러리 · GameServer · 부하 테스트용 DummyClient

<br>

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-IOCP-0078D6?logo=windows&logoColor=white)
![MSSQL](https://img.shields.io/badge/MS%20SQL-ODBC-CC2927?logo=microsoftsqlserver&logoColor=white)
![Protobuf](https://img.shields.io/badge/Protobuf-3.17-4285F4)

</div>

<br>

<!-- TODO: 데모 GIF 또는 스크린샷 (DummyClient 통계 화면 + 서버 [Monitor] 출력) -->

## 한눈에 보기

| | |
|---|---|
| **네트워크** | IOCP 비동기 I/O, 세션/서비스 구조, Protobuf 패킷 + 코드 자동 생성 |
| **동시성** | TaskQueue 기반 액터 모델, 전용 DB 스레드와 비동기 DB 요청 |
| **메모리** | 크기별 메모리 풀, 오브젝트 풀, Debug 전용 Stomp Allocator |
| **안정성** | 크래시 덤프, CPU/메모리 모니터링, 순서가 보장된 종료 처리 |
| **검증** | 자체 부하 테스트 도구(RTT p50/p99 측정) |
| **트러블슈팅** | 원격 서버에서만 나는 크래시를 덤프 분석으로 추적해 메모리 할당기 버그 2건 수정 → [자세히](#트러블슈팅) |

<br>

## 목차

1. [주요 기능](#주요-기능)
2. [아키텍처](#아키텍처)
3. [프로젝트 구조](#프로젝트-구조)
4. [빌드 및 실행](#빌드-및-실행)
5. [성능 테스트](#성능-테스트)
6. [트러블슈팅](#트러블슈팅)
7. [향후 계획](#향후-계획)

<br>

---

## 주요 기능

### ServerCore

네트워크, 메모리, 동시성, DB 처리를 담당하는 공용 static 라이브러리입니다.

| 분류 | 내용 |
|---|---|
| 네트워크 | IOCP 비동기 I/O (AcceptEx / ConnectEx / DisconnectEx)<br>Session / Service / Listener |
| 버퍼 | RecvBuffer, SendBuffer 청크 풀링 |
| 메모리 | 크기별 MemoryPool(SList), ObjectPool, STL 커스텀 Allocator<br>Debug 전용 Stomp Allocator (해제된 메모리 접근 즉시 탐지) |
| 동기화 | Reader-Writer Lock<br>DeadLockProfiler (Debug 빌드에서 락 순서 사이클 탐지) |
| 작업 처리 | TaskQueue 기반 액터 모델, TaskTimer, GlobalTaskQueue |
| DB | ODBC ConnectionPool, DBManager(전용 스레드), 비동기 `RequestDB<SP>`<br>XML 스키마 기반 테이블/프로시저 자동 동기화 |
| 장애 대응 | 크래시 덤프(`CrashDump`), CPU/메모리 모니터(`ProcessMonitor`) |
| 기타 | XML 설정 로딩, 순서가 보장된 graceful shutdown |

<br>

### GameServer

- 로그인: 계정 조회 / 신규 계정 생성 (비동기 DB)
- 로비 입장 및 채팅 브로드캐스트
- Ping 에코 (부하 테스트 RTT 측정용)
- 1초 주기 자원 모니터링 (세션 수, CPU, 메모리, 핸들 수)

<br>

### DummyClient (부하 테스트 도구)

- XML 설정으로 접속 수, 초당 접속 속도, 송신 주기, 측정 시간, 모드(Ping / Chat) 지정
- 10ms 틱 루프에서 세션을 슬롯으로 나눠 송신 부하를 고르게 분산
- 0.1ms 단위 RTT 히스토그램으로 평균 / p50 / p99 / 최대 지연 집계

<br>

### Tools

| 도구 | 역할 |
|---|---|
| PacketGenerator | `.proto` → 패킷 ID / 핸들러 코드 자동 생성 (Python + Jinja2) |
| ProcedureGenerator | DB 스키마 XML → 저장 프로시저 바인딩 코드(`GenProcedures.h`) 자동 생성 |

<br>

---

## 아키텍처

### 스레드 모델

```mermaid
flowchart LR
    C[클라이언트] -- TCP --> IOCP[(IOCP 완료 포트)]
    IOCP --> W["IOCP 워커 ×5<br/>Dispatch → 예약 작업 → GlobalTaskQueue"]
    W -- DoAsync --> Q["TaskQueue 액터<br/>Login / Lobby"]
    Q -- RequestDB --> D["DB 스레드 ×N<br/>(DBConfig ThreadCount)"]
    D -- 결과 콜백 --> Q
    M["메인 스레드<br/>종료 대기 + 1초 모니터링"]
    I["입력 스레드<br/>exit 명령"] -.-> M
```

| 스레드 | 수 | 역할 |
|---|:---:|---|
| IOCP 워커 | 5 | 완료 통지 처리(10ms 대기), 예약 작업 배분, GlobalTaskQueue 실행<br>틱당 64ms 예산 |
| DB 스레드 | N | 쿼리 실행 후 결과를 요청한 TaskQueue로 되돌림<br>N = `DBConfig.xml`의 `ThreadCount` |
| 메인 | 1 | 종료 요청 대기, 1초마다 모니터링 출력 |
| 입력 | 1 | 콘솔 `exit` 명령 처리 |

<br>

### 패킷 처리 흐름

```
Client ─▶ IOCP Recv ─▶ PacketSession::OnRecv ─▶ PacketHandler (패킷 ID 테이블)
       ─▶ Handle_XXX ─▶ TaskQueue(Login/Lobby).DoAsync ─▶ 로직 실행 ─▶ Send
```

<br>

### 비동기 DB 흐름

```
Login::OnCSLoginReq ─▶ RequestDB<SP::GetAccount> ─▶ DBTaskQueue ─▶ DB 스레드에서 실행
                    ─▶ 결과 콜백을 요청한 TaskQueue로 되돌림 ─▶ Login::OnGetAccountResult
```

<!-- TODO: 왜 이런 구조를 택했는지 (세션이 아닌 세션 ID 전달, 콜백 소유자 = 액터 등) -->

<br>

### 크래시 덤프

| 설계 | 이유 |
|---|---|
| `main` 이전(전역 객체 생성자)에서 필터 설치 | `main` 초반(설정 파일 파싱 등)의 크래시도 기록 |
| 덤프는 별도 스레드에서 기록 | 스택 오버플로로 죽은 스레드에는 덤프를 쓸 스택이 없음 |
| invalid parameter / pure call / abort 처리기 등록 | 기본 필터를 거치지 않는 CRT 에러도 기록 |
| 여러 스레드가 동시에 죽으면 첫 스레드만 기록 | IOCP 워커가 같은 버그로 함께 죽는 경우 대비 |
| 기록 후 `TerminateProcess` | 깨진 상태에서 종료 절차가 멈춰 포트를 계속 잡는 것을 방지 |
| WER LocalDumps / ProcDump 병행 | 힙 손상처럼 프로세스 내부 덤프가 실패하는 크래시 대비 |

<br>

### 종료 순서 (Graceful Shutdown)

1. `exit` 입력 / Ctrl+C → 신규 접속 차단 (`CloseService`)
2. 세션 정리 대기 (최대 5초)
3. 남은 DB 작업 처리 후 DB 스레드 종료
4. 로직 워커 종료 및 Join
5. 순환 참조 해제

<br>

---

## 프로젝트 구조

```
AServer
├─ ServerCore/        네트워크, 메모리, 락, Task, DB, 덤프/모니터링 (static lib)
├─ Common/            Protobuf 정의(.proto) 및 생성 코드 (static lib)
├─ GameServer/        게임 서버 (Login, Lobby, PlayerSession ...)
│   └─ Config/        DBConfig.example.xml, Account.xml (DB 스키마)
├─ DummyClient/       부하 테스트 클라이언트 (DummyConfig.xml, DummyStats)
├─ Tools/
│   ├─ PacketGenerator/
│   └─ ProcedureGenerator/
└─ Libraries/         외부 라이브러리 (Protobuf 헤더/lib)
```

<br>

---

## 빌드 및 실행

### 요구 사항

| 항목 | 버전 |
|---|---|
| OS | Windows 10 / 11 |
| IDE | Visual Studio 2026 (v145 툴셋), C++20 |
| 플랫폼 | **x64 전용** (Protobuf lib가 x64로만 제공됨) |
| Protobuf | 3.17.3 (`Libraries/`에 포함) |
| DB | MS SQL Server + ODBC Driver 17 for SQL Server |
| 코드 생성기 | Python 3 + Jinja2 |

<br>

### 빌드

1. `AServer.slnx`를 열고 솔루션 플랫폼을 **x64**로 선택
2. 빌드 순서: ServerCore → Common → GameServer / DummyClient

> [!NOTE]
> 성능 측정은 **Release** 빌드로 합니다.
> Debug 빌드는 Stomp Allocator와 DeadLockProfiler가 켜져 있어 CPU와 메모리 수치가 실제보다 크게 나옵니다.

<br>

### DB 설정

1. `GameServer/Config/DBConfig.example.xml`을 `DBConfig.xml`로 복사
2. 접속 정보(Driver, DBName, UID, PWD, IP, PORT)와 스키마 파일(`DBSchemaFile`) 입력
3. 서버를 시작하면 스키마 파일(예: `Account.xml`)을 읽어 테이블, 인덱스, 프로시저를 DB와 자동 동기화

> [!IMPORTANT]
> `DBConfig.xml`에는 DB 비밀번호가 들어가므로 `.gitignore`에 등록되어 있습니다.

<br>

### 코드 생성

```bat
Tools\PacketGenerator\GeneratePacket.bat
Tools\ProcedureGenerator\GenerateProcedure.bat
```

<br>

### 실행

1. `GameServer.exe` 실행 (기본 포트 7878)
2. `DummyClient.exe` 실행
   - exe 옆 `DummyConfig.xml`에서 `IsUse="true"`인 설정을 사용합니다.

   ```xml
   <DummyConfig IsUse="true" IP="127.0.0.1" Port="7878" ClientCount="100" RampPerSec="500"
                DurationSec="60" IntervalMs="1000" ThreadCount="4" Mode="Ping"/>
   ```

3. 서버 콘솔에 `exit`를 입력하면 정상 종료

> [!TIP]
> 크래시가 나면 exe 옆 `Dump\` 폴더에 `<프로그램>_<날짜>_<시각>_<PID>.dmp`가 생성됩니다.
> 디버거를 붙인 상태에서는 생성되지 않습니다.

<br>

---

## 성능 테스트

### 기능 검증 (Debug x64, 로컬 루프백)

| 항목 | 값 |
|---|---|
| 조건 | 더미 100명, 1초에 1회 Ping, 60초 |
| 송신 / 수신 | 5,936 / 5,935 |
| RTT 평균 | 0.23 ms |
| RTT p50 / p99 | 0.30 ms / 0.80 ms |
| RTT 최대 | 3.20 ms |

송신과 수신의 차이 1건은 측정 종료 시점에 응답을 기다리던 패킷입니다.

<br>

### 테스트 환경

| 항목 | 값 |
|---|---|
| 서버 OS | Windows Server 2019 Datacenter (1809, 빌드 17763) |
| 서버 CPU | Intel N100 (4코어 4스레드) |
| 서버 RAM | 16 GB |
| DB | MS SQL Server, 게임 서버와 같은 PC에서 실행 |
| 클라이언트 | 별도 PC에서 DummyClient 실행 <!-- TODO: CPU / RAM --> |
| 서버 스레드 | IOCP 워커 5 + DB 스레드 <!-- TODO: N --> |

<br>

### 부하 테스트 (Release x64)

| 시나리오 | 내용 | 서버가 처리할 양 | 보는 것 |
|---|---|---|---|
| Ping 에코 | 접속자마다 주기적으로 Ping, 서버는 보낸 사람에게만 응답 | 접속자 수에 비례 (N) | 서버 처리 능력, RTT |
| Chat 브로드캐스트 | 접속자마다 주기적으로 채팅, 서버는 로비 전원에게 전달 | 접속자 수의 제곱 (N × N) | 브로드캐스트 구조의 한계 |

- 서버와 DummyClient 모두 Release x64, 각각 별도 PC
- 접속 속도 초당 500명, 접속 후 60초 측정
- RTT는 클라이언트 `DummySummary_*.csv`(60초 전체 집계), CPU와 메모리는 서버 `Monitor_*.csv`(전원 접속 구간 평균)

<br>

#### Ping 에코

| 동시 접속 | 송신 주기 | 초당 요청 | 송신 / 수신 (60초 누적) | RTT 평균 | RTT p50 | RTT p99 | RTT 최대 |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 1초 | 1,000 | 58,990 / 58,980 | 0.78 ms | 0.80 ms | 2.10 ms | 17.3 ms |
| 1,000 | 3초 | 333 | 19,672 / 19,668 | 0.57 ms | 0.60 ms | 1.60 ms | 13.4 ms |
| 3,000 | 3초 | 1,000 | 56,991 / 56,981 | 0.77 ms | 0.70 ms | 1.90 ms | 15.1 ms |
| 5,000 | 3초 | 1,667 | 91,537 / 91,526 | 0.96 ms | 0.90 ms | 2.50 ms | 17.3 ms |

<!-- TODO: Ping 테스트 시간대의 서버 Monitor CSV가 없어 CPU / 메모리 미기재 -->

- **5,000명 동시 접속에서도 p99 2.5 ms**로, 접속자가 늘어도 지연이 거의 늘지 않았습니다.
- 송신과 수신의 차이(4 ~ 11건)는 측정 종료 시점에 응답을 기다리던 패킷입니다.

<br>

#### Chat 브로드캐스트

| 동시 접속 | 송신 주기 | 필요한 전달 수 (초당) | 실제 수신 (초당, 15 ~ 60초 평균) | 평균 지연 (10초 → 60초) | 서버 CPU 평균 | 서버 PC 전체 CPU | 서버 메모리 |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 3초 | 333,333 | 210,876 | 3.8 → 23.5 초 | - | - | - |
| 3,000 | 3초 | 3,000,000 | 212,616 | 6.4 → 51.7 초 | 30.6 % | 59.2 % | 1,980 MB |
| 5,000 | 3초 | 8,333,333 | 182,081 | 6.6 → 52.4 초 | 28.6 % | 59.0 % | 4,064 MB |

<!-- 1,000명은 서버 Monitor CSV 없음 -->

**분석**

- **접속자 수와 관계없이 초당 약 18만 ~ 21만 건에서 전달량이 멈췄습니다.** 1,000명에서도 필요량의 63 %에 그쳐 지연이 계속 쌓였습니다.
- **서버 CPU는 접속자 수와 관계없이 약 30 %로 일정했습니다.** 4코어 N100에서 코어 1개를 꽉 쓰는 수준입니다. 채팅 한 건을 전원에게 뿌리는 작업이 `Lobby` TaskQueue(액터) 하나에서 **한 스레드로 직렬 처리**되기 때문입니다.
- **서버 메모리는 거의 늘지 않았습니다**(60초 동안 약 16 MB). 처리하지 못한 채팅은 서버 메모리가 아니라 Lobby 작업 큐와 TCP 버퍼 쪽에서 밀렸습니다.
- 메모리 대부분은 접속자 1명당 약 0.65 MB인 세션별 RecvBuffer(64 KB × 10)입니다.

**개선 방향**

- 로비를 채널로 나누거나 주변 유저에게만 전달(AOI)해 **N × N 자체를 줄임**
- 브로드캐스트를 여러 스레드로 나눠 처리 (세션 묶음별 분할)
- 같은 틱의 채팅을 묶어 한 번에 전송
- 세션별 RecvBuffer 크기 축소 (현재 640 KB)

<br>

### 개선 전/후 비교

<!-- TODO: 예) MemoryPool 적용 전후, SendBuffer 청크 풀링 전후 -->

<br>

---

## 트러블슈팅

| # | 문제 | 원인 |
|:---:|---|---|
| 1 | 원격 서버에서만 부하 테스트 약 5초 만에 크래시 | 오브젝트 풀이 CRT 힙 메모리를 `VirtualFree`로 해제 |
| 2 | 1번 수정 후 세션 정리 시 크래시 | Stomp Allocator 해제 주소 계산 오류 |
| 3 | 프로세스 종료 시점 크래시 | `thread_local`과 전역 객체의 소멸 순서 |
| 4 | 원격 배포 직후 크래시 | 설정 파일 누락, 작업 디렉터리 차이 |
| 5 | 부하 테스트 중 약 20초 만에 전원 수신 중단 | 에러 처리 경로의 문자열 버그 + 서버 NIC 리셋 |

<br>

### 1. 원격 서버에서만 부하 테스트 약 5초 만에 크래시

**문제**

로컬에서는 60초 테스트가 정상인데, 원격 서버(Windows Server 2019)에서만 더미 100명 접속 약 5초 후 서버가 종료되었습니다.
이벤트 로그에는 `ntdll.dll` 안의 `0xC0000005`만 남았고 덤프는 없었습니다.

**추적**

1. 크래시 덤프 장치(`CrashDump`)를 구현했습니다.
   프로세스 내부 덤프는 힙이 깨진 크래시에서 실패할 수 있어, 원격 서버에 ProcDump를 붙여 전체 메모리 덤프(233 MB)를 확보했습니다.
2. WinDbg가 없는 환경이라 `dbghelp.dll`로 덤프를 읽는 분석 스크립트를 작성했습니다.
   원격 빌드의 pdb로 콜스택을 확인하니 `ObjectPool<Task>::Push` → `operator delete`에서 쓰기 접근 위반이 났습니다.
3. 덤프의 메모리 정보에서 크래시 주소가 속한 약 1.1 MB 구역이 **FREE**(OS에 반납된 상태)였습니다.
   주변에는 64 KB 간격으로 4 KB 페이지가 줄지어 있었습니다(버려진 Stomp 페이지).

**원인**

Debug 전용 `_STOMP` 모드에서 할당과 해제가 서로 다른 방식을 쓰고 있었습니다.

- `ObjectPool::Pop`: 메모리 풀(CRT 힙)에서 객체 생성
- `ObjectPool::Push`: 그 주소를 `StompAllocator::Release`(`VirtualFree`)로 해제

대부분은 `VirtualFree`가 조용히 실패하고 끝납니다.
그런데 객체가 힙이 새로 받은 구역의 첫 페이지에 놓이면 `VirtualFree`가 성공해 **CRT 힙 구역이 통째로 사라집니다.**
힙 배치는 OS마다 달라서, 원격 환경에서 로그인이 몰려 힙이 커지는 시점에만 드러났습니다.

**해결**

- 할당과 해제 경로를 일치시킴
- `VirtualFree` 반환값을 `ASSERT_CRASH`로 검사
- `_STOMP`는 Debug 빌드에서만 켜지도록 제한

**배운 점**

- 터진 곳(`ntdll`)과 원인은 다를 수 있습니다.
- 시스템 호출의 실패를 검사하지 않으면 버그가 엉뚱한 시점과 위치에서 드러납니다.

<br>

### 2. 반환값 검사를 넣자 드러난 Stomp 해제 주소 오류

**문제**

1번 수정 후 DummyClient가 세션을 정리할 때마다 `StompAllocator::Release`의 `ASSERT_CRASH`에서 크래시가 났습니다.

**원인**

`MemoryManager::Release`가 할당받은 주소(헤더)가 아니라, 헤더 뒤의 사용자 포인터를 해제하고 있었습니다.

| 값 | 계산 |
|---|---|
| RecvBuffer 크기 | 64 KB × 10 = 정확히 160페이지 |
| 헤더 위치 | 첫 페이지의 마지막 32바이트 (헤더 크기 32바이트) |
| 사용자 포인터 | 다음 페이지로 넘어감 → 페이지 단위로 내린 주소가 할당 시작 주소와 다름 |
| 결과 | `VirtualFree`가 항상 실패, 세션 하나당 약 640 KB 누수 |

반환값을 검사하지 않던 동안에는 조용히 새고 있었습니다.

**해결**

`StompAllocator::Release(pcHeader)`로 할당받은 주소를 그대로 반납했습니다.

<br>

### 3. 프로세스 종료 시점 크래시

**문제**

DummyClient가 테스트를 마치고 종료할 때마다 크래시가 났습니다.

**원인**

MSVC는 프로세스 종료 시 메인 스레드의 `thread_local` 변수를 전역 객체보다 먼저 소멸시킵니다.
전역 객체 소멸자(`~CoreGlobal`)에서 `TaskTimer::Clear()`가 락을 잡을 때, DeadLockProfiler가 이미 소멸된 `thread_local` 락 스택에 접근했습니다.

**해결**

소멸자에서 DeadLockProfiler를 가장 먼저 해제해, 이후 정리 작업은 프로파일러를 거치지 않도록 했습니다.

<br>

### 4. 원격 배포 직후 크래시

**문제**

Jenkins로 배포한 원격 PC에서 서버가 시작하자마자 `0xC0000005`로 크래시가 났습니다.

**원인**

- 배포 스크립트가 exe / dll / pdb만 복사해 `DBConfig.xml`, `Account.xml`이 없었습니다.
- 작업 스케줄러로 실행하면 작업 디렉터리가 Visual Studio와 달라, 상대 경로로 설정 파일을 찾지 못했습니다.

**해결**

<!-- TODO: 적용한 방법 (배포 시 설정 XML 포함, exe 기준 경로 해석 등) -->

<br>

### 5. 부하 테스트 중 약 20초 만에 전원 수신 중단

**문제**

Release 빌드 Chat 테스트(3,000명)에서 20 ~ 30초쯤 **모든 클라이언트의 수신이 동시에 0**이 되었고, 약 18초 뒤 접속이 한꺼번에 끊겼습니다.
5회 중 5회 재현되었고, 덤프는 남지 않았습니다.

**추적**

1. 처음에는 크래시를 의심했지만, 서버 `Monitor_*.csv`를 보니 중단 중에도 **서버 프로세스는 살아 있었고 세션 3,000개를 그대로 유지**하고 있었습니다.
2. 같은 시점에 서버 PC 전체 CPU에서 서버 프로세스 바깥의 몫(NIC 인터럽트, 커널 네트워크 처리)이 사라졌습니다. 패킷이 아예 오가지 않았다는 뜻입니다.
3. 클라이언트와 서버 어느 쪽도 끊는 코드를 실행하지 않았는데, 약 18초 뒤 **양쪽이 동시에** 접속을 잃었습니다. Windows TCP 재전송 한도(0.3초부터 두 배씩 5회, 약 19초)와 일치합니다.
4. 서버 PC 시스템 이벤트 로그에서 NIC 리셋 기록을 찾았습니다.
   > 네트워크 인터페이스 "Realtek PCIe GBE Family Controller #2"의 다시 설정을 시작했습니다. … 이유: The network driver detected that its hardware has stopped responding to commands. 이 네트워크 인터페이스는 마지막으로 초기화된 이후 5번 다시 설정되었습니다.

   리셋 횟수 5회는 수신 중단 횟수 5회와 일치합니다.
5. 송신 에러 처리 경로인 `Session::HandleError`에서 문자열 버그를 발견했습니다.

**원인**

- 서버 NIC가 응답을 멈추고 드라이버가 리셋하는 동안 네트워크가 끊겼고, 그 사이 TCP 재전송 한도를 넘겨 모든 연결이 끊겼습니다.
- `HandleError`는 에러 코드를 문자열에 붙이려다 **포인터 덧셈**을 하고 있었습니다.

```cpp
Disconnect(L"HandleError : " + iErrorCode);                                // 문자열 시작에서 iErrorCode 글자 뒤의 메모리를 가리킴
Disconnect((L"HandleError : " + std::to_wstring(iErrorCode)).c_str());     // 수정
```

  송신 에러(예: 10055)가 나면 문자열에서 수만 바이트 떨어진 엉뚱한 메모리를 문자열로 읽습니다.

**해결**

- `HandleError`를 수정한 뒤 같은 조건(3,000명, 5,000명)에서 중단이 재현되지 않았습니다.
- 서버 NIC 리셋은 OS 이벤트 로그에서 직접 확인된 현상이라, 랜카드 절전 기능(EEE / Green Ethernet)과 Large Send Offload 끄기, 드라이버 교체를 함께 점검 대상으로 남겼습니다.

**배운 점**

- 크래시처럼 보여도 프로세스가 살아 있었는지부터 확인해야 합니다. 서버 · 클라이언트 · OS 로그를 시간순으로 맞추자 원인 범위가 프로그램 바깥까지 넓어졌습니다.
- 접속이 양쪽에서 동시에, 일정한 시간 뒤에 끊기면 TCP 재전송 타임아웃을 의심할 수 있습니다.
- 평소에는 실행되지 않는 에러 처리 코드에 숨은 버그는 고부하 상황에서만 드러납니다.

<br>

---

## 향후 계획

- [x] 크래시 덤프 (MiniDumpWriteDump + WER LocalDumps / ProcDump 병행)
- [x] 프로세스 CPU / 메모리 모니터링
- [x] 모니터링 값 CSV 기록 (서버 `Monitor_*.csv`, 클라이언트 `Dummy_*.csv`)
- [x] Release 빌드 Ping / Chat 1,000 / 3,000 / 5,000 동시 접속 부하 테스트
- [ ] 브로드캐스트 병렬 처리, 세션별 RecvBuffer 크기 축소
- [ ] 채팅 전달 범위 축소 (채널 분할 / AOI)
- [ ] 세션별 송신 큐 상한
- [ ] 설정 파일 경로를 exe 기준으로 해석
- [ ] 파일 로거 / 로그 레벨
- [ ] 로그인 비밀번호 검증
- [ ] 게임 입장(EnterGame) 및 필드 이동 동기화
- [ ] GameServer 전역 객체 정리 (GameGlobal / GameServerApp 분리)
