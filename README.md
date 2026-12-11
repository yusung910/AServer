# AServer

> C++20 / IOCP 기반 게임 서버 프레임워크와 이를 사용한 GameServer
> <!-- TODO: 한 줄 소개 (예: "동시 접속 N명에서 p99 X ms를 유지하는 IOCP 게임 서버") -->

<!-- TODO: 데모 GIF 또는 스크린샷 (DummyClient 다수 접속 + 채팅 브로드캐스트 화면) -->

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
| 메모리 | 크기별 MemoryPool, ObjectPool, STL 커스텀 Allocator |
| 동기화 | Reader-Writer Lock, DeadLockProfiler (Debug 빌드에서 락 순서 사이클 탐지) |
| 작업 처리 | TaskQueue 기반 액터 모델, TaskTimer, GlobalTaskQueue |
| DB | ODBC ConnectionPool, DBManager(전용 스레드), 비동기 `RequestDB<SP>` |
| 기타 | XmlParser 설정 로딩, 순서가 보장된 graceful shutdown |

### GameServer
- 로그인 (계정 조회 / 신규 계정 생성, 비동기 DB)
- 로비 입장 및 채팅 브로드캐스트
- <!-- TODO: 추가 컨텐츠 -->

### Tools
- **PacketGenerator** : `.proto` → 패킷 ID / 핸들러 코드 자동 생성 (Python + Jinja2)
- **ProcedureGenerator** : DB 스키마 XML → 저장 프로시저 바인딩 코드(`GenProcedures.h`) 자동 생성

---

## 아키텍처

<!-- TODO: 다이어그램 이미지 (docs/ 폴더에 두고 링크) -->

### 스레드 모델
<!-- TODO: IOCP 워커 N개 / DB 스레드 / 콘솔 입력 스레드 역할 설명 -->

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
├─ ServerCore/      # 네트워크, 메모리, 락, Task, DB 공용 라이브러리 (static lib)
├─ Common/          # Protobuf 정의(.proto) 및 생성 코드 (static lib)
├─ GameServer/      # 게임 서버 실행 파일 (Login, Lobby, PlayerSession ...)
│   └─ Config/      # DBConfig.example.xml, Account.xml(DB 스키마)
├─ DummyClient/     # 테스트/부하용 더미 클라이언트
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

### DB 설정
1. `GameServer/Config/DBConfig.example.xml`을 `DBConfig.xml`로 복사
2. 접속 정보(Driver, DBName, UID, PWD, IP, PORT) 입력
   - `DBConfig.xml`은 `.gitignore`에 등록되어 있으므로 커밋되지 않습니다.
3. <!-- TODO: DB/테이블 생성 방법 (Account.xml 기반 자동 동기화 여부) -->

### 코드 생성
```bat
Tools\PacketGenerator\GeneratePacket.bat
Tools\ProcedureGenerator\GenerateProcedure.bat
```

### 실행
1. `GameServer.exe` 실행 (기본 포트 7878)
2. `DummyClient.exe` 실행 <!-- TODO: 접속 IP/접속 수 설정 방법 -->
3. 서버 콘솔에 `exit` 입력 시 정상 종료

---

## 성능 테스트

<!-- TODO: Release x64 빌드 기준으로 측정 -->

### 테스트 환경
| 항목 | 값 |
|---|---|
| CPU / RAM | |
| 서버 워커 스레드 | |
| 빌드 | Release x64 |

### 결과
| 동시 접속 | CPU | 메모리 | 초당 패킷 수 | 평균 지연 | p99 지연 |
|---|---|---|---|---|---|
| 1,000 | | | | | |
| 3,000 | | | | | |
| 5,000 | | | | | |

### 개선 전/후 비교
<!-- TODO: 예) MemoryPool 적용 전후, SendBuffer 청크 풀링 전후 -->

---

## 트러블슈팅

<!-- 각 사례를 "문제 → 원인 → 해결 → 배운 점" 형식으로 작성 -->

### 1. <!-- TODO: 예) 원격 배포 환경에서 서버 시작 직후 크래시(0xC0000005) -->
- **문제** :
- **원인** :
- **해결** :

### 2. <!-- TODO: 예) x86 빌드에서 Protobuf 링크 에러 66건 -->
- **문제** :
- **원인** :
- **해결** :

---

## 향후 계획
- [ ] 크래시 덤프 (MiniDumpWriteDump)
- [ ] 파일 로거 / 로그 레벨
- [ ] 로그인 비밀번호 검증
- [ ] 게임 입장(EnterGame) 및 필드 이동 동기화
- [ ] DummyClient 부하 테스트 시나리오
