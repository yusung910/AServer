# AServer

> C++20 / IOCP 기반 게임 서버 프레임워크(ServerCore)와 이를 사용한 GameServer, 부하 테스트용 DummyClient
>
> 원격 테스트 서버에서만 재현되는 크래시를 덤프 분석으로 추적해 메모리 할당기 버그 2건을 찾아 수정했습니다. ([트러블슈팅](#트러블슈팅))

<!-- TODO: 데모 GIF 또는 스크린샷 (DummyClient 통계 화면 + 서버 [Monitor] 출력) -->

## 목차
- [주요 기능](#주요-기능)
- [아키텍처](#아키텍처)
- [프로젝트 구조](#프로젝트-구조)
- [빌드 및 실행](#빌드-및-실행)
- [성능 테스트](#성능-테스트)
- [트러블슈팅](#트러블슈팅)
- [향후 계획](#향후-계획)

---

## 주요 기능

### ServerCore (네트워크/공용 라이브러리)
| 분류 | 내용 |
|---|---|
| 네트워크 | IOCP 기반 비동기 I/O (AcceptEx / ConnectEx / DisconnectEx), Session / Service / Listener |
| 버퍼 | RecvBuffer, SendBuffer 청크 풀링 |
| 메모리 | 크기별 MemoryPool(SList), ObjectPool, STL 커스텀 Allocator, Debug 빌드 전용 Stomp Allocator(해제 후 접근 즉시 탐지) |
| 동기화 | Reader-Writer Lock, DeadLockProfiler (Debug 빌드에서 락 순서 사이클 탐지) |
| 작업 처리 | TaskQueue 기반 액터 모델, TaskTimer, GlobalTaskQueue |
| DB | ODBC ConnectionPool, DBManager(전용 스레드), 비동기 `RequestDB<SP>`, XML 스키마 기반 테이블/프로시저 자동 동기화(DBSynchronizer) |
| 장애 대응 | 크래시 덤프(`CrashDump`), 프로세스 CPU/메모리 모니터(`ProcessMonitor`) |
| 기타 | XmlParser 설정 로딩, 순서가 보장된 graceful shutdown |

### GameServer
- 로그인 (계정 조회 / 신규 계정 생성, 비동기 DB)
- 로비 입장 및 채팅 브로드캐스트
- Ping 에코 (부하 테스트 RTT 측정용)
- 1초 주기 자원 모니터링 출력 (세션 수, CPU, 메모리, 핸들 수)

### DummyClient (부하 테스트 도구)
- XML 설정으로 접속 수, 초당 접속 속도(Ramp), 송신 주기, 측정 시간, 모드(Ping / Chat) 지정
- 10ms 틱 루프에서 세션을 슬롯으로 나눠 송신 부하를 고르게 분산
- 0.1ms 단위 RTT 히스토그램으로 평균 / p50 / p99 / 최대 지연 집계

### Tools
- **PacketGenerator** : `.proto` → 패킷 ID / 핸들러 코드 자동 생성 (Python + Jinja2)
- **ProcedureGenerator** : DB 스키마 XML → 저장 프로시저 바인딩 코드(`GenProcedures.h`) 자동 생성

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
|---|---|---|
| IOCP 워커 | 5 | 완료 통지 처리(10ms 대기), TaskTimer 예약 작업 배분, GlobalTaskQueue 실행. 틱당 64ms 예산 |
| DB 스레드 | `DBConfig.xml`의 `ThreadCount` | DBTaskQueue의 쿼리 실행, 결과를 요청한 TaskQueue로 되돌림 |
| 메인 | 1 | 종료 요청 대기, 1초마다 `ProcessMonitor` 출력 |
| 입력 | 1 | 콘솔 `exit` 명령 처리 |

### 패킷 처리 흐름
```
Client ─▶ IOCP Recv ─▶ PacketSession::OnRecv ─▶ PacketHandler(패킷 ID 테이블)
       ─▶ Handle_XXX ─▶ TaskQueue(Login/Lobby).DoAsync ─▶ 로직 실행 ─▶ Send
```

### 비동기 DB 흐름
```
Login::OnCSLoginReq ─▶ RequestDB<SP::GetAccount> ─▶ DBTaskQueue ─▶ DB 스레드에서 실행
                    ─▶ 결과 콜백을 요청한 TaskQueue로 되돌림 ─▶ Login::OnGetAccountResult
```
<!-- TODO: 왜 이런 구조를 택했는지 (세션이 아닌 세션 ID 전달, 콜백 소유자 = 액터 등) -->

### 크래시 덤프
| 설계 | 이유 |
|---|---|
| `main` 이전(전역 객체 생성자)에서 `SetUnhandledExceptionFilter` 설치 | 설정 파일 파싱처럼 `main` 초반에 나는 크래시도 기록 |
| 덤프는 별도 스레드에서 `MiniDumpWriteDump` | 스택 오버플로로 죽은 스레드에는 덤프를 쓸 스택이 없음 |
| invalid parameter / pure call / abort 처리기 등록 | 기본 필터를 거치지 않고 끝나는 CRT 에러도 기록 |
| 동시에 여러 스레드가 죽으면 첫 스레드만 기록 | IOCP 워커가 같은 버그로 함께 죽는 경우 대비 |
| 기록 후 `TerminateProcess` | 깨진 상태에서 `ExitProcess`가 멈춰 포트를 계속 잡는 것을 방지 |
| 운영 서버는 WER LocalDumps, 재현 테스트는 ProcDump 병행 | 힙 손상, fast fail처럼 프로세스 내부 덤프가 실패하는 크래시 대비 |

### 종료 순서 (Graceful Shutdown)
1. `exit` 입력 / Ctrl+C → 신규 접속 차단 (`CloseService`)
2. 세션 정리 대기 (최대 5초)
3. 남은 DB 작업 처리 후 DB 스레드 종료
4. 로직 워커 종료 및 Join
5. 순환 참조 해제

---

## 프로젝트 구조
```
AServer
├─ ServerCore/      # 네트워크, 메모리, 락, Task, DB, 덤프/모니터링 공용 라이브러리 (static lib)
├─ Common/          # Protobuf 정의(.proto) 및 생성 코드 (static lib)
├─ GameServer/      # 게임 서버 실행 파일 (Login, Lobby, PlayerSession ...)
│   └─ Config/      # DBConfig.example.xml, Account.xml(DB 스키마)
├─ DummyClient/     # 부하 테스트 클라이언트 (DummyConfig.xml, DummyStats)
├─ Tools/
│   ├─ PacketGenerator/
│   └─ ProcedureGenerator/
└─ Libraries/       # 외부 라이브러리 (Protobuf 헤더/lib)
```

---

## 빌드 및 실행

### 요구 사항
- Windows 10/11, Visual Studio 2026 (v145 툴셋), C++20
- 플랫폼 **x64** 전용 (Protobuf lib가 x64로만 제공됨)
- Protobuf 3.17.3 (`Libraries/`에 포함)
- MS SQL Server + ODBC Driver 17 for SQL Server
- Python 3 + Jinja2 (코드 생성기 사용 시)

### 빌드
1. `AServer.slnx`를 열고 솔루션 플랫폼을 **x64**로 선택
2. 빌드 순서: ServerCore → Common → GameServer / DummyClient
3. 성능 측정은 **Release** 빌드로 합니다. Debug 빌드는 Stomp Allocator와 DeadLockProfiler가 켜져 있어 CPU와 메모리 수치가 실제보다 크게 나옵니다.

### DB 설정
1. `GameServer/Config/DBConfig.example.xml`을 `DBConfig.xml`로 복사
2. 접속 정보(Driver, DBName, UID, PWD, IP, PORT)와 스키마 파일(`DBSchemaFile`) 입력
   - `DBConfig.xml`은 `.gitignore`에 등록되어 있으므로 커밋되지 않습니다.
3. 서버 시작 시 `DBSchemaFile`(예: `Account.xml`)을 읽어 테이블, 인덱스, 프로시저를 DB와 자동 동기화합니다.

### 코드 생성
```bat
Tools\PacketGenerator\GeneratePacket.bat
Tools\ProcedureGenerator\GenerateProcedure.bat
```

### 실행
1. `GameServer.exe` 실행 (기본 포트 7878)
2. `DummyClient.exe` 실행. 설정은 exe 옆의 `DummyConfig.xml`에서 `IsUse="true"`인 항목을 사용합니다.
   ```xml
   <DummyConfig IsUse="true" IP="127.0.0.1" Port="7878" ClientCount="100" RampPerSec="500"
                DurationSec="60" IntervalMs="1000" ThreadCount="4" Mode="Ping"/>
   ```
3. 서버 콘솔에 `exit` 입력 시 정상 종료
4. 크래시가 나면 exe 옆 `Dump\` 폴더에 `<프로그램>_<날짜>_<시각>_<PID>.dmp`가 생성됩니다. (디버거를 붙인 상태에서는 생성되지 않음)

---

## 성능 테스트

### 기능 검증 (Debug x64, 로컬 루프백)
| 항목 | 값 |
|---|---|
| 조건 | 더미 100명, 1초에 1회 Ping, 60초 |
| 송신 / 수신 | 5,936 / 5,935 (차이 1건은 측정 종료 시점에 응답 대기 중이던 패킷) |
| RTT 평균 / p50 / p99 / 최대 | 0.23 / 0.30 / 0.80 / 3.20 ms |

### 부하 테스트 (Release x64)
<!-- TODO: GameServer의 최대 세션 수(현재 100)를 올린 뒤 측정 -->

#### 테스트 환경
| 항목 | 값 |
|---|---|
| 서버 | Windows Server 2019 <!-- TODO: CPU / RAM --> |
| 클라이언트 | 별도 PC에서 DummyClient 실행 <!-- TODO: CPU / RAM --> |
| 서버 워커 스레드 | IOCP 워커 5 + DB 스레드 <!-- TODO: N --> |
| 빌드 | Release x64 |

#### 결과
CPU와 메모리는 서버의 `[Monitor]` 출력 기준입니다. 메모리는 프로세스 전용 커밋 메모리(Private Bytes)입니다.

| 동시 접속 | CPU | 메모리 | 초당 패킷 수 | 평균 지연 | p99 지연 |
|---|---|---|---|---|---|
| 1,000 | | | | | |
| 3,000 | | | | | |
| 5,000 | | | | | |

### 개선 전/후 비교
<!-- TODO: 예) MemoryPool 적용 전후, SendBuffer 청크 풀링 전후 -->

---

## 트러블슈팅

### 1. 원격 테스트 서버에서만 부하 테스트 약 5초 만에 서버 크래시
- **문제** : 로컬에서는 60초 테스트가 정상인데, 원격 서버(Windows Server 2019)에서만 더미 100명 접속 약 5초 후 서버가 종료됨. 이벤트 로그에는 `ntdll.dll` 안의 `0xC0000005`만 남고 덤프가 없음.
- **추적** :
  1. 크래시 덤프 장치(`CrashDump`) 구현. 프로세스 내부 덤프는 힙이 깨진 크래시에서 실패할 수 있어 원격 서버에 ProcDump를 붙여 전체 메모리 덤프(233 MB) 확보.
  2. WinDbg가 없는 환경이라 `dbghelp.dll`로 덤프를 읽는 분석 스크립트를 작성해 원격 빌드의 pdb로 콜스택 확인 → `ObjectPool<Task>::Push` → `operator delete`에서 쓰기 접근 위반.
  3. 덤프의 메모리 정보 목록에서 크래시 주소가 속한 약 1.1 MB 구역이 **FREE**(OS에 반납된 상태)임을 확인. 주변에는 64 KB 간격의 4 KB 페이지가 줄지어 있음(버려진 Stomp 페이지).
- **원인** : Debug 전용 `_STOMP` 모드에서 `ObjectPool::Pop`은 메모리 풀(CRT 힙)에서 객체를 만들고, `Push`는 그 주소를 `StompAllocator::Release`(`VirtualFree`)로 해제했음. 대부분은 조용히 실패하지만, 객체가 힙이 새로 받은 구역의 첫 페이지에 놓이면 `VirtualFree`가 성공해 **CRT 힙 구역이 통째로 사라짐**. 힙 배치는 OS마다 달라 원격 환경에서만, 로그인이 몰려 힙이 커지는 시점에 드러남.
- **해결** : 할당과 해제 경로를 일치시키고, `VirtualFree` 반환값을 `ASSERT_CRASH`로 검사, `_STOMP`는 Debug 빌드에서만 켜지도록 제한.
- **배운 점** : 터진 곳(`ntdll`)과 원인은 다를 수 있음. 시스템 호출의 실패를 검사하지 않으면 버그가 엉뚱한 시점과 위치에서 드러남.

### 2. 반환값 검사를 넣자 드러난 Stomp 해제 주소 오류
- **문제** : 1번 수정 후 DummyClient가 세션을 정리할 때마다 `StompAllocator::Release`의 `ASSERT_CRASH`에서 크래시.
- **원인** : `MemoryManager::Release`가 할당받은 주소(헤더)가 아니라 헤더 뒤의 사용자 포인터를 해제함. RecvBuffer(64 KB × 10 = 정확히 160페이지)는 헤더가 첫 페이지의 마지막 16바이트에 놓여 사용자 포인터가 다음 페이지로 넘어가고, 페이지 단위로 내림한 주소가 할당 시작 주소와 달라져 `VirtualFree`가 항상 실패. 그동안 세션 하나당 약 640 KB가 조용히 새고 있었음.
- **해결** : `StompAllocator::Release(pcHeader)`로 할당받은 주소를 그대로 반납.

### 3. 프로세스 종료 시점 크래시 (thread_local 소멸 순서)
- **문제** : DummyClient가 테스트를 마치고 종료할 때마다 크래시.
- **원인** : MSVC는 종료 시 메인 스레드의 `thread_local` 변수를 전역 객체보다 먼저 소멸시킴. 전역 객체 소멸자(`~CoreGlobal`)에서 `TaskTimer::Clear()`가 락을 잡을 때, DeadLockProfiler가 이미 소멸된 `thread_local` 락 스택에 접근.
- **해결** : 소멸자에서 DeadLockProfiler를 가장 먼저 해제해, 이후의 정리 작업은 프로파일러를 거치지 않도록 함.

### 4. 원격 배포 환경에서 서버 시작 직후 크래시 (0xC0000005)
- **문제** : Jenkins로 배포한 원격 PC에서 서버가 시작하자마자 크래시.
- **원인** : 배포 스크립트가 exe/dll/pdb만 복사해 `DBConfig.xml`, `Account.xml`이 없었고, 작업 스케줄러로 실행하면 작업 디렉터리가 Visual Studio와 달라 상대 경로로 설정 파일을 찾지 못함.
- **해결** : <!-- TODO: 적용한 방법 (배포 시 설정 XML 포함, exe 기준 경로 해석 등) -->

---

## 향후 계획
- [x] 크래시 덤프 (MiniDumpWriteDump + WER LocalDumps / ProcDump 병행)
- [x] 프로세스 CPU / 메모리 모니터링
- [ ] 모니터링 값 CSV 기록 (DummyClient RTT 로그와 시간축 맞춰 그래프화)
- [ ] Release 빌드 1,000 / 3,000 / 5,000 동시 접속 부하 테스트
- [ ] 설정 파일 경로를 exe 기준으로 해석
- [ ] 파일 로거 / 로그 레벨
- [ ] 로그인 비밀번호 검증
- [ ] 게임 입장(EnterGame) 및 필드 이동 동기화
- [ ] GameServer 전역 객체 정리 (GameGlobal / GameServerApp 분리)
