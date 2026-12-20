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

## 한눈에 보기

| 항목 | 내용 |
|---|---|
| **네트워크** | IOCP 비동기 I/O, Session / Service 구조, Protobuf 패킷 및 코드 자동 생성 |
| **동시성** | TaskQueue 기반 액터 모델, 전용 DB 스레드, 비동기 DB 요청 |
| **메모리** | 크기별 메모리 풀, 오브젝트 풀, Debug 전용 Stomp Allocator |
| **안정성** | 크래시 덤프, CPU / 메모리 모니터링, 단계별 종료 처리 |
| **검증** | 자체 부하 테스트 도구 (RTT p50 / p99 측정) |
| **성능** | Release 기준 5,000명 동시 접속 Ping p99 2.5 ms, 서버 CPU 3.7 %<br>Chat 브로드캐스트 병렬화로 3,000명 처리량 8.7배 |
| **트러블슈팅** | 장애 6건 추적: 덤프 분석 기반 메모리 할당기 버그 2건, 고부하 네트워크 중단 등 → [상세](#트러블슈팅) |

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

- 네트워크, 메모리, 동시성, DB 공용 static 라이브러리

| 분류 | 내용 |
|---|---|
| 네트워크 | IOCP 비동기 I/O (AcceptEx / ConnectEx / DisconnectEx)<br>Session / Service / Listener |
| 버퍼 | RecvBuffer, SendBuffer 청크 풀링 |
| 메모리 | 크기별 MemoryPool (SList), ObjectPool, STL 커스텀 Allocator<br>Debug 전용 Stomp Allocator (해제 메모리 접근 즉시 탐지) |
| 동기화 | Reader-Writer Lock<br>DeadLockProfiler (Debug 전용, 락 순서 사이클 탐지) |
| 작업 처리 | TaskQueue 기반 액터 모델, TaskTimer, GlobalTaskQueue |
| DB | ODBC ConnectionPool, DBManager (전용 스레드), 비동기 `RequestDB<SP>`<br>XML 스키마 기반 테이블 / 프로시저 자동 동기화 |
| 장애 대응 | 크래시 덤프 (`CrashDump`), CPU / 메모리 모니터 (`ProcessMonitor`) |
| 기타 | XML 설정 로딩, 단계별 graceful shutdown |

<br>

### GameServer

- 로그인: 계정 조회 / 신규 계정 생성 (비동기 DB)
- 로비 입장, 채팅 브로드캐스트
- Ping 에코 (RTT 측정용)
- 1초 주기 자원 모니터링 (세션 수, CPU, 메모리, 핸들 수), CSV 기록

<br>

### DummyClient (부하 테스트 도구)

- XML 설정: 접속 수, 초당 접속 수, 송신 주기, 측정 시간, 모드 (Ping / Chat)
- 10ms 틱 루프, 세션 슬롯 분할로 송신 부하 균등 분산
- 0.1ms 단위 RTT 히스토그램: 평균 / p50 / p99 / 최대 집계
- 초당 통계 및 요약 CSV 기록

<br>

### Tools

| 도구 | 역할 |
|---|---|
| PacketGenerator | `.proto` → 패킷 ID / 핸들러 코드 자동 생성 (Python + Jinja2) |
| ProcedureGenerator | DB 스키마 XML → 저장 프로시저 바인딩 코드 (`GenProcedures.h`) 자동 생성 |

<br>

---

## 아키텍처

### 스레드 모델

```mermaid
flowchart LR
    C[클라이언트] -- TCP --> IOCP[(IOCP 완료 포트)]
    IOCP --> W["IOCP 워커 ×코어 수<br/>Dispatch → 예약 작업 → GlobalTaskQueue"]
    subgraph A["TaskQueue 상속 액터 (DoAsync · RequestDB 공통)"]
        L["Login 액터"]
        B["Lobby 액터"]
        S["Chat 샤드 액터 ×코어 수<br/>담당 플레이어 Send"]
        L -- Enter --> B
        B -- Enter / Leave / BroadCast --> S
    end
    W -- DoAsync --> L
    W -- DoAsync --> B
    A -- RequestDB --> D["DB 스레드 ×N<br/>(DBConfig ThreadCount)"]
    D -- 결과 콜백<br/>요청한 액터 큐로 --> A
    M["메인 스레드<br/>종료 대기 + 1초 모니터링"]
    I["입력 스레드<br/>exit 명령"] -.-> M
```

| 스레드 | 수 | 역할 |
|---|:---:|---|
| IOCP 워커 | 코어 수 | 완료 통지 처리 (10ms 대기), 예약 작업 배분, GlobalTaskQueue 실행<br>틱당 64ms 예산 |
| DB 스레드 | N | 쿼리 실행, 결과를 요청 TaskQueue로 반환<br>N = `DBConfig.xml`의 `ThreadCount` |
| 메인 | 1 | 종료 요청 대기, 1초 주기 모니터링 |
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
                    ─▶ 결과 콜백을 요청한 TaskQueue로 반환 ─▶ Login::OnGetAccountResult
```

<br>

### 크래시 덤프

| 설계 | 목적 |
|---|---|
| `main` 이전 (전역 객체 생성자) 필터 설치 | 설정 파일 파싱 등 초기화 단계 크래시 기록 |
| 별도 스레드에서 덤프 기록 | 스택 오버플로 시 스택 부족 대응 |
| invalid parameter / pure call / abort 처리기 등록 | 기본 필터를 거치지 않는 CRT 에러 기록 |
| 동시 크래시 시 첫 스레드만 기록 | 다수 IOCP 워커 동시 크래시 대응 |
| 기록 후 `TerminateProcess` | 손상 상태에서 종료 절차 정지 및 포트 점유 방지 |
| ProcDump 병행 | 힙 손상 등 프로세스 내부 덤프 실패 대응 |

<br>

### 종료 순서 (Graceful Shutdown)

1. `exit` 입력 / Ctrl+C → 신규 접속 차단 (`CloseService`)
2. 세션 정리 대기 (최대 5초)
3. 잔여 DB 작업 처리, DB 스레드 종료
4. 로직 워커 종료 및 Join
5. 순환 참조 해제

<br>

---

## 프로젝트 구조

```
AServer
├─ ServerCore/        네트워크, 메모리, 락, Task, DB, 덤프 / 모니터링 (static lib)
├─ Common/            Protobuf 정의 (.proto) 및 생성 코드 (static lib)
├─ GameServer/        게임 서버 (Login, Lobby, PlayerSession ...)
│   └─ Config/        DBConfig.example.xml, Account.xml (DB 스키마)
├─ DummyClient/       부하 테스트 클라이언트 (DummyConfig.xml, DummyStats)
├─ Tools/
│   ├─ PacketGenerator/
│   └─ ProcedureGenerator/
└─ Libraries/         외부 라이브러리 (Protobuf 헤더 / lib)
```

<br>

---

## 빌드 및 실행

### 요구 사항

| 항목 | 버전 |
|---|---|
| OS | Windows 10 / 11 |
| IDE | Visual Studio 2026 (v145 툴셋), C++20 |
| 플랫폼 | **x64 전용** (Protobuf lib x64 only) |
| Protobuf | 3.17.3 (`Libraries/` 포함) |
| DB | MS SQL Server + ODBC Driver 17 for SQL Server |
| 코드 생성기 | Python 3 + Jinja2 |

<br>

### 빌드

1. `AServer.slnx` 열기, 솔루션 플랫폼 **x64** 선택
2. 빌드 순서: ServerCore → Common → GameServer / DummyClient

> [!NOTE]
> - 성능 측정: **Release** 빌드 기준
> - Debug 빌드: Stomp Allocator, DeadLockProfiler 활성화로 CPU / 메모리 수치 증가

<br>

### DB 설정

1. `GameServer/Config/DBConfig.example.xml` → `DBConfig.xml` 복사
2. 접속 정보 (Driver, DBName, UID, PWD, IP, PORT), 스키마 파일 (`DBSchemaFile`) 입력
3. 서버 시작 시 스키마 파일 (예: `Account.xml`) 기준 테이블 / 인덱스 / 프로시저 자동 동기화

> [!IMPORTANT]
> `DBConfig.xml`: DB 비밀번호 포함, `.gitignore` 등록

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
   - exe 경로의 `DummyConfig.xml` 중 `IsUse="true"` 설정 사용

   ```xml
   <DummyConfig IsUse="true" IP="127.0.0.1" Port="7878" ClientCount="100" RampPerSec="500"
                DurationSec="60" IntervalMs="1000" ThreadCount="4" Mode="Ping"/>
   ```

3. 서버 콘솔 `exit` 입력 → 정상 종료

> [!TIP]
> - 크래시 덤프: exe 경로의 `Dump\<프로그램>_<날짜>_<시각>_<PID>.dmp`
> - 디버거 연결 상태에서는 미생성

<br>

---

## 성능 테스트

### 기능 검증 (Debug x64, 로컬 루프백)

| 항목 | 값 |
|---|---|
| 조건 | 더미 100명, 1초 주기 Ping, 60초 |
| 송신 / 수신 | 5,936 / 5,935 (차이 1건: 측정 종료 시점 응답 대기) |
| RTT 평균 | 0.23 ms |
| RTT p50 / p99 | 0.30 ms / 0.80 ms |
| RTT 최대 | 3.20 ms |

<br>

### 테스트 환경

| 항목 | 값 |
|---|---|
| 서버 OS | Windows Server 2019 Datacenter (1809, 빌드 17763) |
| 서버 CPU | Intel N100 (4코어 4스레드) |
| 서버 RAM | 16 GB |
| DB | MS SQL Server, 게임 서버와 동일 PC |
| 클라이언트 | 별도 PC, DummyClient |

<br>

### 부하 테스트 (Release x64)

| 시나리오 | 내용 | 서버 처리량 | 측정 목적 |
|---|---|---|---|
| Ping 에코 | 주기적 Ping, 송신자에게만 응답 | N (접속자 수 비례) | 서버 처리 능력, RTT |
| Chat 브로드캐스트 | 주기적 채팅, 로비 전원에게 전달 | N × N | 브로드캐스트 구조 한계 |

- 서버 / DummyClient: Release x64, 별도 PC
- 초당 접속 500명, 접속 후 60초 측정
- RTT: 클라이언트 `DummySummary_*.csv` (60초 전체 집계)
- CPU / 메모리: 서버 `Monitor_*.csv` (전원 접속 구간 평균)

<br>

#### Ping 에코

| 동시 접속 | 송신 주기 | 초당 요청 | 서버 CPU<br>평균 / 최대 | 서버 PC<br>전체 CPU | 서버 메모리 | RTT 평균 | RTT p50 | RTT p99 | RTT 최대 |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 1초 | 1,000 | 2.1 / 4.2 % | 9.5 % | 702 MB | 0.78 ms | 0.80 ms | 2.10 ms | 17.3 ms |
| 1,000 | 3초 | 333 | 1.2 / 6.9 % | 4.7 % | 710 MB | 0.57 ms | 0.60 ms | 1.60 ms | 13.4 ms |
| 3,000 | 3초 | 1,000 | 2.7 / 19.7 % | 10.8 % | 1,968 MB | 0.77 ms | 0.70 ms | 1.90 ms | 15.1 ms |
| 5,000 | 3초 | 1,667 | 3.7 / 10.7 % | 15.2 % | 3,390 MB | 0.96 ms | 0.90 ms | 2.50 ms | 17.3 ms |

- 5,000명 동시 접속: p99 2.5 ms, 서버 CPU 3.7 %
- 접속자 증가 대비 지연 / CPU 증가 미미
- 요청 대비 응답 누락 4 ~ 11건 (측정 종료 시점 응답 대기)
- 메모리: 접속 완료 후 일정, 대부분 세션별 RecvBuffer (64 KB × 10 = 640 KB)

<br>

#### Chat 브로드캐스트

> 아래 측정에 사용한 코드: [portfolio-v1.0.0](https://github.com/yusung910/AServer/tree/portfolio-v1.0.0)
> 현재 `main`은 채팅을 Zone 구조로 옮기는 작업을 진행 중입니다.

**개선 전: Lobby 액터 단일 스레드 브로드캐스트** (IOCP 워커 5)

| 동시 접속 | 송신 주기 | 필요 전달 수<br>(초당) | 실제 수신<br>(초당, 15 ~ 60초 평균) | 평균 지연<br>(10초 → 60초) | 서버 CPU<br>평균 | 서버 PC<br>전체 CPU | 서버 메모리 |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 3초 | 333,333 | 210,876 | 3.8 → 23.5 초 | 32.1 % | 48.5 % | 750 MB |
| 3,000 | 3초 | 3,000,000 | 212,616 | 6.4 → 51.7 초 | 30.6 % | 59.2 % | 1,980 MB |
| 5,000 | 3초 | 8,333,333 | 182,081 | 6.6 → 52.4 초 | 28.6 % | 59.0 % | 4,064 MB |

- 처리량 상한: 접속자 수와 무관하게 초당 약 18만 ~ 21만 건
- 1,000명 기준 필요량의 63 % 처리, 지연 지속 누적
- 서버 CPU: 접속자 수와 무관하게 약 30 % (4코어 중 1코어 포화)
- 병목: 채팅 1건당 전원 `Session::Send`를 `Lobby` 액터 단일 스레드에서 직렬 실행

<br>

**개선: Chat 샤드 액터 기반 브로드캐스트 병렬화**

```
[개선 전]  Lobby 액터 (1스레드) ─▶ 전원 Send

[개선 후]  Lobby 액터 ─▶ SendBuffer 1회 생성 ─┬▶ Chat 샤드 0 ─▶ 담당 플레이어 Send  (워커 A)
                                            ├▶ Chat 샤드 1 ─▶ 담당 플레이어 Send  (워커 B)
                                            └▶ ...         (샤드 수 = CPU 코어 수)
```

- 플레이어를 세션 ID 기준으로 Chat 샤드 액터에 고정 배정
- Lobby는 패킷 1회 생성 후 각 샤드에 전송 작업만 위임 → 유휴 IOCP 워커가 샤드별 병렬 실행
- 즉시 전송 유지 (틱 단위 묶음 전송 미사용)
- 플레이어별 샤드 고정 → 수신자 기준 채팅 순서 보장
- 샤드 수 / IOCP 워커 수: `ThreadManager::GetCoreCount()` (논리 코어 수) 공통 사용
- 샤드 상태는 샤드 액터 내부에서만 접근 → 추가 락 없음

<br>

**개선 후 결과** (IOCP 워커 4, Chat 샤드 4)

| 동시 접속 | 송신 주기 | 필요 전달 수<br>(초당) | 실제 수신<br>(초당, 15 ~ 60초 평균) | 평균 지연<br>(10초 → 60초) | RTT p99 | 서버 CPU<br>평균 | 서버 PC<br>전체 CPU | 서버 메모리 |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 3초 | 333,333 | **332,630** | **37 → 42 ms** | 75.5 ms | 31.4 % | 46.5 % | 704 MB |
| 3,000 | 3초 | 3,000,000 | **1,854,151** | 1.5 → 19.6 초 | - | 85.7 % | 98.3 % | 2,022 → 4,263 MB |
| 5,000 | 3초 | 8,333,333 | 1,421,513 | 1.7 → 36.1 초 | - | 57.2 % | 65.4 % | 최대 11.4 GB |

<br>

**개선 전 / 후 비교**

| 동시 접속 | 항목 | 개선 전 | 개선 후 | 변화 |
|---:|---|---:|---:|---|
| 1,000 | 처리율 (실제 / 필요) | 63 % | **100 %** | 병목 해소 |
| 1,000 | 60초 시점 평균 지연 | 23.5 초 | **42 ms** | 지연 누적 제거 |
| 3,000 | 실제 수신 (초당) | 21.3만 | **185.4만** | **8.7배** |
| 3,000 | 60초 시점 평균 지연 | 51.7 초 | 19.6 초 | 감소, 지연 누적은 남음 |
| 3,000 | 서버 CPU | 30.6 % (1.2코어) | 85.7 % (3.4코어) | 멀티코어 활용 |

- 동일 장비, 동일 부하 조건에서 비교 (IOCP 워커 수는 5 → 4로 변경)
- 5,000명은 과부하로 비교에서 제외 (아래 "과부하 시 확인된 문제" 참고)

**분석**

- 1,000명: 필요량 전량 처리, 60초 동안 지연 약 40 ms 유지
- 1,000명 서버 CPU 동일 수준 (32.1 → 31.4 %), 단일 코어 대기열 해소로 처리량 1.6배
- 3,000명: 처리량 8.7배, 서버 PC 전체 CPU 98 % → 병목이 서버 코드에서 장비 CPU · 네트워크로 이동
- 3,000명 전송량: 초당 185만 건 × 약 54바이트 ≈ 800 Mbps → 1 GbE 실사용 한계 (약 940 Mbps) 근접
- 추가 처리량 확보 수단: CPU / NIC 사양 상향 또는 전달 범위 축소 (채널 / AOI)

**과부하 (5,000명) 시 확인된 문제**

- 서버 메모리 2분 만에 11.4 GB (서버 RAM 16 GB): 세션별 송신 큐 상한 부재로 미전송 패킷 무제한 적체
- 로그인 지연 (접속 4,850 중 로그인 4,498), 접속 실패 150건: 워커가 브로드캐스트에 점유되어 Login / DB 콜백 처리 지연
- 테스트 종료 후 약 1분 30초간 세션 잔류: 적체된 송신 처리 후에야 세션 정리
- 후속 과제: 세션별 송신 큐 상한 (백프레셔), 초과 시 패킷 폐기 또는 연결 종료

**향후 개선 방향**

- 채널 분할 / AOI 기반 전달 범위 축소 (N × N 감소)
- 세션별 송신 큐 상한
- 세션별 RecvBuffer 축소 (현재 640 KB)

<br>

---

## 트러블슈팅

| # | 문제 | 원인 |
|:---:|---|---|
| 1 | 원격 서버 한정, 부하 테스트 약 5초 후 크래시 | 오브젝트 풀의 CRT 힙 메모리 `VirtualFree` 해제 |
| 2 | 1번 수정 후 세션 정리 시 크래시 | Stomp Allocator 해제 주소 오류 |
| 3 | 프로세스 종료 시 크래시 | `thread_local`과 전역 객체 소멸 순서 |
| 4 | 원격 배포 직후 크래시 | 설정 파일 누락, 작업 디렉터리 차이 |
| 5 | 부하 테스트 중 전원 수신 중단 | 서버 NIC 리셋 (조사 중 에러 처리 경로 문자열 버그 별도 발견) |
| 6 | Release 빌드 전용 시작 크래시 | 전역 객체 정적 초기화 순서 |

<br>

### 1. 원격 서버 한정, 부하 테스트 약 5초 후 크래시

**문제**

- 로컬 60초 테스트 정상, 원격 서버 (Windows Server 2019)에서만 더미 100명 접속 약 5초 후 종료
- 이벤트 로그: `ntdll.dll` 내부 `0xC0000005`, 덤프 없음

**추적**

1. 크래시 덤프 (`CrashDump`) 구현, 원격 서버 ProcDump로 전체 메모리 덤프 (233 MB) 확보
2. 원격 빌드 pdb로 콜스택 확인: `ObjectPool<Task>::Push` → `operator delete` 쓰기 접근 위반
3. 덤프 메모리 정보 확인: 크래시 주소 포함 약 1.1 MB 구역 **FREE** (OS 반납 상태)
4. 주변 64 KB 간격 4 KB 페이지 다수 확인 (해제되지 않은 Stomp 페이지)

**원인**

- Debug 전용 `_STOMP` 모드의 할당 / 해제 경로 불일치
  - `ObjectPool::Pop`: 메모리 풀 (CRT 힙) 할당
  - `ObjectPool::Push`: `StompAllocator::Release` (`VirtualFree`) 해제
- 일반적으로 `VirtualFree` 실패로 종료
- 객체가 힙 신규 구역의 첫 페이지에 위치할 경우 `VirtualFree` 성공 → **CRT 힙 구역 전체 해제**
- OS별 힙 배치 차이로 원격 환경의 로그인 집중 구간에서만 발생

**해결**

- 할당 / 해제 경로 일치
- `VirtualFree` 반환값 `ASSERT_CRASH` 검사
- `_STOMP` Debug 빌드 한정

**교훈**

- 크래시 발생 위치 (`ntdll`)와 원인 위치의 불일치 가능성
- 시스템 호출 실패 미검사 시 다른 시점 / 위치에서 증상 발현

<br>

### 2. Stomp Allocator 해제 주소 오류

**문제**

- 1번 수정 후 DummyClient 세션 정리 시 `StompAllocator::Release`의 `ASSERT_CRASH` 발생

**원인**

- `MemoryManager::Release`에서 할당 주소 (헤더) 대신 헤더 뒤 사용자 포인터 해제

| 항목 | 값 |
|---|---|
| RecvBuffer 크기 | 64 KB × 10 = 160페이지 |
| 헤더 위치 | 첫 페이지 마지막 32바이트 (헤더 크기 32바이트) |
| 사용자 포인터 | 다음 페이지 시작 → 할당 시작 주소와 불일치 |
| 결과 | `VirtualFree` 항상 실패, 세션당 약 640 KB 누수 |

- 반환값 검사 추가 전까지 누수 미탐지

**해결**

- `StompAllocator::Release(pcHeader)`: 할당 주소 그대로 반납

<br>

### 3. 프로세스 종료 시 크래시

**문제**

- DummyClient 테스트 종료 시마다 크래시

**원인**

- MSVC: 프로세스 종료 시 메인 스레드 `thread_local` 변수를 전역 객체보다 먼저 소멸
- 전역 객체 소멸자 (`~CoreGlobal`) → `TaskTimer::Clear()` 락 획득 → DeadLockProfiler의 소멸된 `thread_local` 락 스택 접근

**해결**

- 소멸자에서 DeadLockProfiler 최우선 해제, 이후 정리 작업의 프로파일러 경유 차단

<br>

### 4. 원격 배포 직후 크래시

**문제**

- Jenkins 배포 원격 PC에서 서버 시작 직후 `0xC0000005` 크래시

**원인**

- 배포 스크립트의 exe / dll / pdb만 복사 → `DBConfig.xml`, `Account.xml` 누락
- 작업 스케줄러 실행 시 작업 디렉터리 차이 → 상대 경로 설정 파일 탐색 실패

<br>

### 5. 부하 테스트 중 전원 수신 중단

**문제**

- Release Chat 테스트 (3,000명) 20 ~ 30초 시점, **전 클라이언트 수신 동시 중단**
- 약 18초 후 전체 접속 동시 종료
- 5회 중 5회 재현, 덤프 없음

**추적**

1. 서버 `Monitor_*.csv` 확인: 중단 중 **서버 프로세스 정상 동작, 세션 3,000개 유지**
2. 동일 시점 서버 PC 전체 CPU 중 프로세스 외 부분 (NIC 인터럽트, 커널 네트워크 처리) 소멸 → 패킷 송수신 중단
3. 양측 모두 연결 종료 코드 미실행 상태에서 약 18초 후 동시 연결 종료
   - Windows TCP 재전송 한도 (0.3초부터 2배씩 5회, 약 19초)와 일치
4. 서버 PC 시스템 이벤트 로그의 NIC 리셋 기록
   > 네트워크 인터페이스 "Realtek PCIe GBE Family Controller #2"의 다시 설정을 시작했습니다. … 이유: The network driver detected that its hardware has stopped responding to commands. 이 네트워크 인터페이스는 마지막으로 초기화된 이후 5번 다시 설정되었습니다.

   - NIC 리셋 5회 = 수신 중단 5회
5. 송신 에러 처리 경로 `Session::HandleError`의 문자열 버그 발견

**직접 원인**

- 서버 NIC 무응답 및 드라이버 리셋 → 네트워크 단절 → TCP 재전송 한도 초과로 전체 연결 종료
- NIC가 무응답이 된 근본 원인은 미확인

**함께 발견한 코드 버그**

- `HandleError`의 문자열 결합 대신 **포인터 덧셈**

```cpp
Disconnect(L"HandleError : " + iErrorCode);                                // 문자열 시작 + iErrorCode 위치의 메모리 참조
Disconnect((L"HandleError : " + std::to_wstring(iErrorCode)).c_str());     // 수정
```

- 송신 에러 (예: 10055) 발생 시 문자열 범위 밖 메모리 참조

**조치 및 결과**

- `HandleError` 문자열 결합 수정
- 수정 후 3,000명, 5,000명 테스트에서 수신 중단 재현 없음 (문자열 버그와 NIC 리셋의 인과관계는 미확인)
- NIC 점검 항목 유지: 절전 기능 (EEE / Green Ethernet), Large Send Offload 비활성화, 드라이버 교체

**교훈**

- 크래시 의심 시 프로세스 생존 여부 우선 확인
- 서버 / 클라이언트 / OS 로그 시간축 정렬을 통한 프로그램 외부 원인 식별
- 양측 동시, 일정 시간 후 연결 종료 시 TCP 재전송 타임아웃 의심
- 에러 처리 경로의 잠복 버그는 고부하 상황에서만 발현

<br>

### 6. Release 빌드 전용 시작 크래시

**문제**

- Debug 빌드 정상, Release 빌드에서만 서버 시작 시 크래시

**원인**

- 전역 `SessionManager`의 map이 생성자에서 메모리 풀 할당 요청
- 메모리 풀 생성 전에 호출되어 `nullptr` 접근 (전역 객체 정적 초기화 순서)
- Debug 빌드는 해당 경로에서 풀 멤버에 접근하지 않아 문제가 드러나지 않음

**해결**

- 전역 객체의 정적 생성 제거, `main` 진입 후 명시적 생성으로 변경

<br>

---

## 향후 계획

- [x] 크래시 덤프 (MiniDumpWriteDump + WER LocalDumps / ProcDump 병행)
- [x] 프로세스 CPU / 메모리 모니터링
- [x] 모니터링 CSV 기록 (서버 `Monitor_*.csv`, 클라이언트 `Dummy_*.csv`)
- [x] Release 빌드 Ping / Chat 1,000 / 3,000 / 5,000명 부하 테스트
- [x] 브로드캐스트 병렬 처리 (Chat 샤드 액터)
- [ ] 세션별 RecvBuffer 축소
- [ ] 채팅 전달 범위 축소 (채널 분할 / AOI)
- [ ] 세션별 송신 큐 상한
- [ ] 설정 파일 경로 exe 기준 해석
- [ ] 파일 로거 / 로그 레벨
- [ ] 로그인 비밀번호 검증
- [ ] 게임 입장 (EnterGame) 및 필드 이동 동기화
- [ ] GameServer 전역 객체 정리 (GameGlobal / GameServerApp 분리)
