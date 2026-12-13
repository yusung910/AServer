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

### 1차 부하 테스트: 채팅 전체 브로드캐스트 (Debug)

로비의 모든 접속자가 1초에 1번 채팅을 보내고, 서버가 그 채팅을 로비 전원에게 전달하는 시나리오입니다.
접속자가 N명이면 서버는 1초에 N × N건을 보내야 합니다.

| 동시 접속 | 서버 CPU<br>(전원 접속 구간 평균) | 서버 메모리<br>(60초 후) | 필요한 전달 수<br>(초당) | 실제 수신<br>(초당, 60초 시점) | 평균 지연<br>(60초 시점) |
|---:|---:|---:|---:|---:|---:|
| 1,000 | 42.7 % | 1,233 MB | 1,000,000 | 25,496 | 56.8 초 |
| 3,000 | 86.5 % | 3,598 MB | 9,000,000 | 113,879 | 55.3 초 |
| 5,000 | 82.7 % | 5,815 MB | 25,000,000 | 110,776 | 55.4 초 |

- 측정: 접속 후 60초, 접속 속도 초당 500명, Debug 빌드(Stomp Allocator 켜짐)
- CPU와 메모리는 서버의 `Monitor_*.csv`, 수신량과 지연은 DummyClient의 `Dummy_*.csv` 기준
- 메모리는 프로세스 전용 커밋 메모리(Private Bytes)
- 3,000명 이상에서는 서버 PC 전체 CPU가 100 %에 도달

**Debug vs Release 서버 비교**

같은 시나리오를 Release 서버로 다시 측정했습니다. (클라이언트는 두 경우 모두 Debug 빌드)

| 동시 접속 | 서버 CPU 평균<br>Debug → Release | 서버 CPU 최대<br>Debug → Release | 시스템 CPU 최대<br>Debug → Release | 서버 메모리 (60초 후)<br>Debug → Release |
|---:|---:|---:|---:|---:|
| 1,000 | 42.7 → 43.9 % | 47.2 → 57.6 % | 89.0 → 88.5 % | 1,233 → 1,238 MB |
| 3,000 | 86.5 → **47.4 %** | 97.5 → 53.2 % | 100 → 82.7 % | 3,598 → 3,534 MB |
| 5,000 | 82.7 → **51.2 %** | 92.0 → 58.4 % | 100 → 85.2 % | 5,815 → 5,625 MB |

- 3,000명 이상에서 Release 서버의 CPU 사용률이 Debug의 약 55 ~ 60 % 수준으로 줄었고, 서버 PC 전체 CPU도 100 %에 닿지 않았습니다.
- 1,000명에서는 차이가 없었습니다. 두 빌드 모두 이 구간에서는 CPU가 아닌 다른 곳에서 막혀 있었다는 뜻입니다.
- 메모리와 지연(60초 시점 약 57초)은 Release에서도 거의 같았습니다. 포화의 원인이 빌드 구성이 아니라 브로드캐스트 구조라는 근거입니다.
- Release 서버에서는 3,000명 이상의 수신량이 초당 약 2만 건으로 오히려 낮게 측정되었습니다. 서버 CPU에 여유가 있는 상태라 클라이언트(Debug 빌드) 또는 네트워크 병목으로 보고, Release 클라이언트로 재측정할 예정입니다.

**분석**

- **1,000명부터 처리량이 포화되었습니다.** 실제 전달량이 필요량의 2.5 % 이하에 그쳤고, 3,000명 이상에서는 초당 약 11만 건에서 더 늘지 않았습니다.
- **지연이 시간에 비례해 쌓였습니다.** 1초 시점 약 0.1초였던 평균 지연이 60초 시점 약 55초까지 늘었습니다. 보내지 못한 채팅이 송신 큐에 계속 쌓였다는 뜻입니다.
- **메모리도 같은 이유로 계속 늘었습니다.** 60초 동안 접속자 수에 비례해 1.2 ~ 5.8 GB까지 증가했습니다. 송신 큐에 상한이 없어 밀린 패킷이 그대로 메모리에 남았습니다. Release 서버에서도 같은 양만큼 늘어, 빌드 구성과 무관한 현상임을 확인했습니다.
- **원인은 브로드캐스트 구조입니다.** 서버 성능을 올리기 전에, 전달 범위를 줄이는(N × N을 피하는) 설계가 먼저 필요합니다.

**개선 방향**

- 로비를 채널로 나누거나 주변 유저에게만 전달(AOI)해 전달 수 자체를 줄임
- 세션별 송신 큐에 상한을 두고, 넘으면 오래된 패킷을 버리거나 접속을 정리
- 같은 틱의 브로드캐스트를 묶어 한 번에 전송

<br>

### 2차 부하 테스트: Ping 에코 (Release)

각 접속자가 1초에 1번 Ping을 보내고, 서버가 보낸 사람에게만 응답하는 시나리오입니다.
부하가 접속자 수에 정비례하므로 서버 자체의 처리 능력(수신 → 파싱 → 핸들러 → 송신)을 측정합니다.

| 동시 접속 | 서버 CPU<br>평균 / 최대 | 시스템 CPU<br>평균 | 서버 메모리 | 송신 / 수신<br>(초당) | RTT 평균 | RTT p50 | RTT p99 | RTT 최대 |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 14.4 / 26.6 % | 20.8 % | 749 MB | 1,000 / 991 | 1.43 ms | 1.30 ms | 3.60 ms | 15.7 ms |
| 3,000 | 39.3 / 53.3 % | 55.1 % | 2,092 MB | 3,000 / 3,023 | 2.61 ms | 2.30 ms | 7.90 ms | 22.3 ms |
| 5,000 | 58.4 / 65.3 % | 80.5 % | 3,437 MB | 5,000 / 5,023 | 5.12 ms | 5.00 ms | 13.5 ms | 24.3 ms |

- 측정: 접속 후 60초, 접속 속도 초당 500명, 서버 Release 빌드, 클라이언트는 별도 PC
- CPU와 메모리는 전원 접속 구간 기준, RTT는 60초 전체 집계(`DummySummary_*.csv`)
- 송신 / 수신은 60초 시점 1초 값이며, 60초 누적 기준 응답 누락은 1,000명 19건, 3,000명 25건, 5,000명 28건(대부분 측정 종료 시점에 응답 대기 중이던 패킷)

**분석**

- **5,000명까지 모든 Ping에 응답했고, p99 지연은 13.5 ms였습니다.** 접속자가 늘어도 지연이 쌓이지 않아, 이 부하에서는 서버가 포화되지 않았습니다.
- **CPU는 접속자 수에 거의 정비례했습니다.** 1,000명당 서버 CPU 약 12 %(4코어 N100 기준)를 사용했습니다. 5,000명에서 서버 PC 전체 CPU가 80 %이므로, 이 PC에서는 6,000명 전후가 한계로 예상됩니다.
- **메모리는 접속 직후 증가한 뒤 측정 내내 일정했습니다.** 접속자 1명당 약 0.67 MB로, 대부분 세션별 RecvBuffer(64 KB × 10 = 640 KB)입니다. 세션이 모두 끊긴 뒤에는 88 MB로 돌아와 누수는 없었습니다.
- 1차(Chat) 테스트에서 지연과 메모리가 계속 늘어난 것과 비교하면, **그 포화가 서버 처리 능력이 아니라 브로드캐스트 구조 때문**이었다는 것이 확인됩니다.

**개선 여지**

- 세션당 RecvBuffer 640 KB는 패킷 크기에 비해 큽니다. 버퍼 크기를 줄이면 5,000명 기준 약 3 GB를 절약할 수 있습니다.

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

---

## 향후 계획

- [x] 크래시 덤프 (MiniDumpWriteDump + WER LocalDumps / ProcDump 병행)
- [x] 프로세스 CPU / 메모리 모니터링
- [x] 모니터링 값 CSV 기록 (서버 `Monitor_*.csv`, 클라이언트 `Dummy_*.csv`)
- [x] Release 빌드 Ping 모드 1,000 / 3,000 / 5,000 동시 접속 부하 테스트
- [ ] 세션별 RecvBuffer 크기 축소 (현재 640 KB)
- [ ] 채팅 전달 범위 축소 (채널 분할 / AOI)
- [ ] 세션별 송신 큐 상한
- [ ] 설정 파일 경로를 exe 기준으로 해석
- [ ] 파일 로거 / 로그 레벨
- [ ] 로그인 비밀번호 검증
- [ ] 게임 입장(EnterGame) 및 필드 이동 동기화
- [ ] GameServer 전역 객체 정리 (GameGlobal / GameServerApp 분리)
