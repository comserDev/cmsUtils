# 실행 예제

각 Host 프로그램은 완전한 `main()`과 오류 처리를 포함한다. 결과가 예상과 다르면
0이 아닌 exit code를 반환하므로 [빌드·검증 안내](../docs/BUILDING.md)의 CTest 명령으로 실행할 수 있다.
[EXAMPLES.md](../docs/EXAMPLES.md)는 API별 짧은 조각을 설명하고, 이 폴더는 실제 실행 흐름을 보여 준다.

| 파일·target | 보여 주는 내용과 예상 결과 |
|---|---|
| [`main.cpp`](main.cpp), `cms_native_example` | 문자열 조립·포트 parsing·고정 큐 overwrite·stdout 로그. `device=cmsUtils`, `port=8080`, `queue front=20`과 로그 한 줄을 출력한다. |
| [`parse_validation.cpp`](parse_validation.cpp), `cms_example_parse_validation` | 숫자 prefix와 전체 입력 검증, 업무 범위, 명시적 trim, 16진수·부호·overflow·고정 소수점과 C++17/20/23 UTF-8 literal 경계. 성공 시 `parse validation: ok ...`를 출력한다. |
| [`binary_roundtrip.cpp`](binary_roundtrip.cpp), `cms_example_binary_roundtrip` | endian encode/decode, embedded NUL, CRC 필드 제외, 부족한 buffer·입력·변조 검사. 성공 시 `binary roundtrip: ok ...`를 출력한다. |
| [`hmac_verify.cpp`](hmac_verify.cpp), `cms_example_hmac_verify` | 알려진 HMAC 시험 벡터와 정상·변조·길이 불일치 검증. 성공 시 `HMAC verify: ok ...`를 출력하며 key/digest는 출력하지 않는다. |
| [`logger_lifecycle.cpp`](logger_lifecycle.cpp), `cms_example_logger_lifecycle` | application-owned Clock/sink state, UTF-8 message, queue full 거부, 발생 시각 보존, I/O 실패 후 자동 retry 없음. 성공 시 `logger lifecycle: ok ...`를 출력한다. |
| [`ArduinoFreeRtosLogger/ArduinoFreeRtosLogger.ino`](ArduinoFreeRtosLogger/ArduinoFreeRtosLogger.ino) | 정적 FreeRTOS task·mutex를 사용하는 producer와 loop의 producer, 단일 drain consumer. Serial로 task/loop 로그를 출력한다. |
| [`ArduinoUdpLogger/ArduinoUdpLogger.ino`](ArduinoUdpLogger/ArduinoUdpLogger.ino) | Wi-Fi 연결·UDP 초기화 후 Serial과 UDP에 같은 로그를 보낸다. SSID·암호·수신 주소를 수정하고 실제 수신을 확인한다. |

## 선택과 수명

Host의 `NullMutex` 예제는 단일 실행 문맥을 가정한다. 실제 multi-task 코드에는 적합한 mutex와
동시 호출에 안전한 Clock/sink가 필요하다. FreeRTOS 예제는 로그 설정을 producer 시작 전에
완료하고, Serial sink는 loop에서만 호출한다. ISR에서는 이 mutex와 logger를 사용하지 않는다.

`logger_lifecycle.cpp`의 sink는 전달받은 view를 자신의 `StaticString`에 즉시 복사한다.
실제 비동기 sink나 최근 로그 이력도 소유 저장소로 복사해야 한다. 예제의 `lastLine`은
최근 한 줄 snapshot이며 조회 가능한 전체 로그 이력 구현이 아니다.

## 시간과 메모리

`ArduinoMillisClock`은 uptime 계열이며 rollover를 연장하지 않는다. Unix 시각을 표시할 때는
Unix epoch를 제공하는 Clock과 `UtcOffsetFormatter`를 조합하고, 시간 동기화 정책은 제품에서 정한다.
큐는 출력 대기 저장소다. 저장한 timestamp를 sink의 출력 시각으로 교체하지 않는다.

고정 용량 storage와 zero-heap은 전체 stack 사용량이 작다는 뜻이 아니다. 레코드, formatter의
확장 line, sink 임시 저장소가 겹치는지 [구조 안내](../docs/STRUCTURE.md)의 로깅 절을 확인한다.
실기기에서는 task stack 여유와 queue overflow 빈도를 측정한다.
