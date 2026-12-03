# cmsUtils 구조와 파일 안내

이 문서는 폴더와 파일의 역할, 주요 클래스의 관계, 사용자가 조합할 부분을 설명한다.
정확한 함수 서명과 상태 코드는 [API 레퍼런스](API_REFERENCE.md), 사용 흐름은
[예제 안내](EXAMPLES.md), 실제 빌드 명령은 [빌드·검증 안내](BUILDING.md)를 따른다.

## 처음 읽는 순서

1. [README](../README.md)에서 지원 환경과 메모리 사용 방식을 확인한다.
2. 이 문서에서 필요한 기능의 헤더와 소유권을 찾는다.
3. [실행 예제](../examples/README.md)를 빌드하고 입력·출력을 확인한다.
4. 상세 계약은 API 레퍼런스와 기능별 문서를 읽는다.

이름이 비슷해도 저장소 소유 여부가 다르다. `StringView`·`ByteView`는 읽기 전용 참조,
`StringBuffer`·`ByteBuffer`는 caller의 저장소와 크기 변수를 공유하는 수정용 참조다.
`StaticString`·`StaticByteBuffer`·`StaticQueue`는 객체 안에 저장소를 직접 가진다.
뷰와 버퍼는 원본보다 오래 사용할 수 없으며, 비동기 작업에 넘길 때는 별도 소유 저장소로 복사해야 한다.

## 폴더 지도

| 경로 | 역할과 읽는 시점 |
|---|---|
| [`include/cms/util/`](../include/cms/util/) | 애플리케이션이 include하는 공개 API. 문자열·바이트·컨테이너의 시작점이다. |
| [`include/cms/util/crypto/`](../include/cms/util/crypto/) | SHA-256·HMAC·digest 비교. 키 저장이나 인증 세션은 포함하지 않는다. |
| [`include/cms/util/hash/`](../include/cms/util/hash/) | 비암호학적 DJB2 해시. 태그 분류 같은 byte 해시 용도다. |
| [`include/cms/util/ini/`](../include/cms/util/ini/) | 동적 메모리 기반 INI 문서와 Host/ESP32 파일 입출력 경계다. |
| [`include/cms/util/log/`](../include/cms/util/log/) | 로그 레코드·큐 정책·formatter·sink 조합 API다. |
| [`include/cms/util/sync/`](../include/cms/util/sync/) | 플랫폼과 독립적인 lock·mutex 참조·동기화 큐다. |
| [`include/cms/util/platform/`](../include/cms/util/platform/) | 표준 라이브러리, Arduino, FreeRTOS에 의존하는 adapter다. |
| [`include/cms/util/detail/`](../include/cms/util/detail/) | 작은 인덱스 타입과 UTF-8 decoder 내부 구현이다. 사용자 include 대상이 아니다. |
| [`include/cms/util/log/detail/`](../include/cms/util/log/detail/) | 공통 로거 알고리즘과 큐 backend 구현이다. 공개 확장 인터페이스가 아니다. |
| [`src/`](../src/) | 헤더만으로 끝나지 않는 문자열·숫자·UTF-8 알고리즘 구현이다. 빌드한 라이브러리와 링크한다. |
| [`src/crypto/`](../src/crypto/) | 암호 계산 구현과 비공개 SHA-256 상태다. |
| [`src/ini/`](../src/ini/) | INI 파서·인덱스·직렬화와 Host 파일 구현이다. |
| [`src/log/`](../src/log/) | plain·ANSI·styled·UTC 시각 포맷 구현이다. |
| [`examples/`](../examples/) | 사용자에게 보여 주는 실행 가능한 Host/ESP32 프로그램이다. |
| [`docs/`](./) | 사용자 안내서와 API·기능별 계약 문서다. |
| [`cmake/`](../cmake/) | 설치 후 `find_package(cmsUtils)`를 지원하는 package 설정이다. |
| [`ci/esp32-smoke/`](../ci/esp32-smoke/) | ESP32 SDK에서 여러 공개 API가 함께 컴파일되는지 확인하는 프로젝트다. 실기기 동작 검사는 아니다. |
| [`tests/unit/`](../tests/unit/) | 결과·상태 보존·경계 조건·소유권을 검사한다. |
| [`tests/compile/`](../tests/compile/) | 헤더 단독 include, 타입·메서드 존재, noexcept 등 컴파일 계약을 검사한다. |
| [`tests/fakes/arduino/`](../tests/fakes/arduino/) | Host 테스트용 `millis()` 대체다. 실제 Arduino 동작을 보증하지 않는다. |
| [`tests/fakes/freertos/`](../tests/fakes/freertos/) | Host에서 mutex adapter의 API 호출을 검사하는 대체 헤더다. 스케줄러나 경쟁 상태를 재현하지 않는다. |
| [`tests/package_consumer/`](../tests/package_consumer/) | 설치된 package를 외부 프로젝트처럼 사용하는 최소 소비자다. |
| [`tests/support/`](../tests/support/) | 공통 검사 매크로와 검사 실패 자체를 검증하는 harness다. |
| [`.github/workflows/`](../.github/workflows/) | Host compiler·표준·테스트와 ESP32 빌드 작업 정의다. |

의존성은 플랫폼 adapter → 범용 utility → 결과 타입·view 방향이다. 범용 buffer나 queue가
Arduino·FreeRTOS·파일 시스템을 알아야 하는 구조로 확장하지 않는다.

## 루트와 빌드 파일

| 파일 | 역할 |
|---|---|
| [`CMakeLists.txt`](../CMakeLists.txt) | `cms_utils` 정적 라이브러리, `cms::utils` alias, 설치·export·검사 옵션을 정의한다. |
| [`library.json`](../library.json) | PlatformIO의 패키지 정보와 Arduino/ESP32 빌드 플래그다. Host CMake 설정과 별개다. |
| [`cmake/cmsUtilsConfig.cmake.in`](../cmake/cmsUtilsConfig.cmake.in) | 설치한 `cms::utils` target을 불러오는 설정 템플릿이다. |
| [`AGENTS.md`](../AGENTS.md) | 기여 시 지킬 소유권·메모리·API·검증 규칙이다. 사용자 API 설명을 대신하지 않는다. |
| [`CHANGELOG.md`](../CHANGELOG.md) | 사용자에게 영향을 주는 변경을 요약한다. |
| [`LICENSE`](../LICENSE) | MIT 라이선스 원문이다. |
| [`.gitignore`](../.gitignore) | 재생성 가능한 빌드·도구 산출물을 저장소에서 제외한다. |
| [`.gitattributes`](../.gitattributes) | 저장소 줄바꿈 처리 규칙이다. |

## 문자열·바이트·숫자 공개 파일

| 헤더 | 주요 타입·함수와 책임 |
|---|---|
| [`status.h`](../include/cms/util/status.h) | `Status`, `WriteResult`, `ParseResult<T>`. 성공 여부·기록량·필요량·소비 길이를 전달한다. 실패를 예외 대신 명시적으로 처리할 때 사용한다. |
| [`string_view.h`](../include/cms/util/string_view.h) | `StringView`. NUL 종료가 필요 없는 읽기 전용 byte 문자열 참조다. UTF-8 유효성은 보장하지 않는다. 배열 생성자는 첫 NUL까지, pointer+길이 생성자는 지정 길이를 사용한다. |
| [`string_buffer.h`](../include/cms/util/string_buffer.h) | `StringBuffer`. caller-owned 문자 저장소와 size를 공유한다. capacity는 종료 NUL을 포함하고, raw editing 뒤에는 `commit()`으로 size와 NUL을 맞춘다. |
| [`static_string.h`](../include/cms/util/static_string.h) | `StaticString<N>`. NUL을 포함한 N바이트를 직접 소유한다. 기본 assign/append는 전체가 들어갈 때만 쓰고, `Truncated` API는 byte 단위 부분 쓰기를 허용한다. |
| [`string_ops.h`](../include/cms/util/string_ops.h) | `string` 함수 모음. byte 비교·ASCII 대소문자 비교·검색·trim·split·복사·치환이다. split 결과는 원본을 참조하며, replaceAll은 source/output이 겹치면 안 된다. |
| [`utf8.h`](../include/cms/util/utf8.h) | `utf8::DecodeResult`와 decode/validate/count/trim/substring/sanitize. code point를 다루며 사용자 눈에 보이는 글자 묶음인 grapheme cluster를 세지 않는다. |
| [`format.h`](../include/cms/util/format.h) | `format`의 정수·고정 소수점 쓰기와 append. caller buffer를 사용하고 공간 부족 시 기존 값을 유지한다. |
| [`parse.h`](../include/cms/util/parse.h) | `parse`의 unsigned/signed integer와 fixed decimal 읽기. 숫자 접두사 성공을 허용하므로 전체 입력 검증에는 `consumed`도 확인한다. 포트 번호 같은 업무 범위는 caller가 검사한다. |
| [`byte_view.h`](../include/cms/util/byte_view.h) | `ByteView`. embedded NUL을 포함한 byte 구간 참조다. 부분 구간은 `subview()`로 얻고, 원본 수명을 유지한다. |
| [`byte_buffer.h`](../include/cms/util/byte_buffer.h) | `ByteBuffer`. 저장소와 size를 빌려 binary payload를 작성한다. 문자열과 달리 종료 NUL 공간을 예약하지 않는다. |
| [`static_byte_buffer.h`](../include/cms/util/static_byte_buffer.h) | `StaticByteBuffer<N>`. N바이트 전체를 payload로 쓸 수 있는 owning buffer다. `buffer()`는 이 객체의 size도 갱신한다. |
| [`binary_reader.h`](../include/cms/util/binary_reader.h) | `BinaryReader`. byte 구간에서 big-endian 정수·부분 view를 순서대로 읽는다. 부족하면 cursor와 출력 인수를 유지한다. |
| [`binary_writer.h`](../include/cms/util/binary_writer.h) | `BinaryWriter`. buffer의 현재 끝부터 big-endian 정수·byte를 쓴다. 각 호출은 실패 시 payload와 size를 유지하지만 여러 호출 전체의 transaction은 caller가 구성한다. |
| [`crc32.h`](../include/cms/util/crc32.h) | `crc32::IsoHdlc`와 `isoHdlc()`. 전송 오류 검출용 CRC를 한 번 또는 조각별로 계산한다. 체크섬 필드를 제외할지 0으로 넣을지는 wire 규격이 결정한다. |
| [`static_queue.h`](../include/cms/util/static_queue.h) | `StaticQueue<T, N>`. raw storage에 실제 원소만 생성하는 고정 용량 FIFO 링버퍼다. 자동 동기화는 없고, full 거부와 명시적 oldest overwrite를 구분한다. |

`StringBuffer` 복사본은 같은 저장소와 size를 공유한다. `StaticString` 복사는 자체 저장소에
내용을 복사한다. `StaticQueue`는 복사·이동을 지원하지 않으며 제거할 때 원소 lifetime이 끝난다.
`front()`·`at()` pointer는 해당 원소가 제거되거나 덮어써지기 전까지만 쓴다.

### 알고리즘 구현 파일

| 파일 | 구현하는 부분 |
|---|---|
| [`src/string_ops.cpp`](../src/string_ops.cpp) | byte 비교·검색·분할·겹침을 지원하는 복사와 두 단계 replaceAll이다. |
| [`src/utf8.cpp`](../src/utf8.cpp) | 전체 UTF-8 검증·code point 처리·Unicode whitespace trim과 sanitize다. |
| [`src/format.cpp`](../src/format.cpp) | 정수 magnitude와 소수점 표현을 임시 저장소에 완성한 뒤 결과 buffer에 반영한다. |
| [`src/parse.cpp`](../src/parse.cpp) | 숫자 문법·부호·16진수 접두사·overflow·소비 길이를 처리한다. |
| [`detail/utf8_decoder.h`](../include/cms/util/detail/utf8_decoder.h) | 공통 UTF-8 decoder다. 잘못된 sequence는 한 byte를 소비하며 상위 UTF-8 함수가 오류 정책을 정한다. |
| [`detail/small_index.h`](../include/cms/util/detail/small_index.h) | `small_index_t`로 큐 metadata에 필요한 범위를 표현하는 unsigned 타입을 선택한다. ABI나 크기를 caller에게 보장하는 API는 아니다. |

## 암호와 해시

| 파일 | 역할과 경계 |
|---|---|
| [`crypto/sha256.h`](../include/cms/util/crypto/sha256.h) | `Sha256DigestSize`, `sha256()`. 입력 전체를 raw 32바이트 digest로 계산한다. |
| [`crypto/hmac_sha256.h`](../include/cms/util/crypto/hmac_sha256.h) | `hmacSha256()`. key와 message로 raw MAC을 계산한다. key 관리와 nonce·transcript 구성은 애플리케이션이 맡는다. |
| [`crypto/constant_time.h`](../include/cms/util/crypto/constant_time.h) | `constantTimeEqual()`. 같은 길이의 모든 byte를 비교한다. 길이 차이는 즉시 반환하며 모든 compiler/CPU에서 동일 실행 시간을 보증하지 않는다. |
| [`hash/djb2.h`](../include/cms/util/hash/djb2.h) | `Djb2`, `djb2()`. 32비트 비암호학적 byte 해시다. 인증·보안 무결성 용도로 쓰지 않는다. |
| [`src/crypto/sha256.cpp`](../src/crypto/sha256.cpp) | block 확장·압축·padding·digest 출력과 공개 one-shot 진입점이다. |
| [`src/crypto/hmac_sha256.cpp`](../src/crypto/hmac_sha256.cpp) | 긴 key 축약과 inner/outer hash 계산이다. |
| [`src/crypto/constant_time.cpp`](../src/crypto/constant_time.cpp) | byte 차이를 누적해 일치 여부를 계산한다. |
| [`src/crypto/sha256_detail.h`](../src/crypto/sha256_detail.h) | 비공개 `Sha256Context`와 initialize/update/finalize다. 공개 streaming API가 아니다. |

이 계산들은 고정 크기 임시 stack storage를 사용한다. 결과 digest는 caller가 소유한다.
자세한 제한은 [CRYPTO.md](CRYPTO.md), 비교를 포함한 실행 흐름은
[인증 예제](../examples/hmac_verify.cpp)를 참고한다.

## 동기화

| 헤더 | 주요 클래스와 사용 조건 |
|---|---|
| [`sync/lock_guard.h`](../include/cms/util/sync/lock_guard.h) | `LockGuard<Mutex>`. 이미 존재하는 mutex를 lock하고 scope 종료 시 unlock한다. mutex를 소유하지 않는다. |
| [`sync/mutex_ref.h`](../include/cms/util/sync/mutex_ref.h) | `MutexRef<Mutex>`. 이동할 수 없는 외부 mutex를 값으로 전달하는 참조 adapter다. 참조 대상은 logger/wrapper보다 오래 살아야 한다. |
| [`sync/null_mutex.h`](../include/cms/util/sync/null_mutex.h) | `NullMutex`. lock/unlock이 아무 일도 하지 않는다. 단일 실행 문맥에서만 선택한다. |
| [`sync/synchronized_queue.h`](../include/cms/util/sync/synchronized_queue.h) | `SynchronizedQueue<Queue, Mutex>`. 큐와 mutex를 값으로 가진다. `consumeFront()` callback 중에도 lock을 유지하므로 callback에서 같은 큐에 재진입하거나 긴 I/O를 하지 않는다. |

## 로깅

### 클래스 관계와 처리 흐름

```text
producer → level filter → Clock → owning StaticRecord → Queue
                                                        ↓ drainOne
                                           copy/pop under Mutex
                                                        ↓ unlock
                                                    Formatter
                                                        ↓
                                                       Sink
```

`AsyncLogger`는 스스로 task·thread를 만들지 않는다. 애플리케이션이 producer와 drain 루프를
운영하고 객체 수명을 관리한다. 큐 mutex는 formatter·sink·Clock 전체를 보호하지 않는다.
Clock의 동시 호출 안전성, runtime setter와 producer/consumer 사이 동기화는 별도로 판단한다.

| 헤더 | 주요 타입·역할 |
|---|---|
| [`log/level.h`](../include/cms/util/log/level.h) | `Level`: trace/debug/info/warning/error/critical 등급이다. |
| [`log/clock.h`](../include/cms/util/log/clock.h) | `Timestamp`는 64비트 unsigned ms 값이다. epoch는 Clock이 정하며 이 파일은 구체적인 시계 객체를 만들지 않는다. |
| [`log/record.h`](../include/cms/util/log/record.h) | `Record`는 message view, `StaticRecord<N>`은 message storage를 소유한다. 큐에 보관할 때 후자를 사용한다. |
| [`log/sink.h`](../include/cms/util/log/sink.h) | `Status write(StringView)` 계약을 설명한다. 구체적인 base class는 없고, 전달된 view는 write 호출 중에만 유효하다. |
| [`log/formatter.h`](../include/cms/util/log/formatter.h) | `PlainFormatter`, `format()`, `levelName()`. timestamp·등급·본문·줄바꿈을 만든다. |
| [`log/ansi_formatter.h`](../include/cms/util/log/ansi_formatter.h) | `AnsiFormatter`, `formatAnsi()`. 등급에 ANSI 색상을 넣는다. |
| [`log/runtime_ansi_formatter.h`](../include/cms/util/log/runtime_ansi_formatter.h) | `RuntimeAnsiFormatter`. runtime 상태에 따라 plain/ANSI 출력을 선택한다. |
| [`log/styled_ansi_formatter.h`](../include/cms/util/log/styled_ansi_formatter.h) | `StyledAnsiFormatter`, `RuntimeStyledAnsiFormatter`, `formatStyledAnsi()`. 등급 외에 본문 태그·keyword를 강조하므로 출력이 확장될 수 있다. |
| [`log/utc_offset_formatter.h`](../include/cms/util/log/utc_offset_formatter.h) | `UtcOffsetFormatter<Formatter>`, `formatUtcOffsetTimestamp()`. Unix ms와 지정 offset으로 시각을 표시한다. uptime Clock에 적용하지 않는다. |
| [`log/level_filter.h`](../include/cms/util/log/level_filter.h) | `NoLevelFilter`, `RuntimeLevelFilter`. runtime 최소 등급과 활성 상태를 관리하며 enqueue 시점에 적용된다. |
| [`log/full_queue_policy.h`](../include/cms/util/log/full_queue_policy.h) | `RejectOnFull`, `OverwriteOldestOnFull`. full 거부 또는 oldest 제거를 선택한다. |
| [`log/async_logger.h`](../include/cms/util/log/async_logger.h) | `AsyncLogger<...>`. fixed-capacity queue를 사용하는 공개 alias다. 고정 message 크기와 queue 개수를 template 인수로 지정한다. |
| [`log/std_queue_async_logger.h`](../include/cms/util/log/std_queue_async_logger.h) | `StdQueueAsyncLogger<...>`. 동적 `std::queue`를 사용하는 Host 선택 경로다. bounded full/overwrite 정책은 없다. |
| [`log/printf_log.h`](../include/cms/util/log/printf_log.h) | `logf()`. printf 규칙으로 message를 만든다. capacity 초과 시 잘라 넣지 않고 `no_space`로 거부한다. libc 자원 사용 규칙을 따른다. |
| [`log/tee_sink.h`](../include/cms/util/log/tee_sink.h) | `TeeSink<A, B>`. 두 sink를 값으로 소유한다. Status 실패여도 다른 sink를 호출하지만 exception이면 이후 호출을 보장하지 않는다. 출력 rollback은 없다. |

### 저장·시간·실패 처리에서 주의할 점

- 큐는 **출력 대기 버퍼**다. `drainOne()`에서 제거된 로그를 보관하는 이력 저장소가 아니다.
  최근 로그가 필요하면 sink에서 별도 fixed-capacity 저장소에 복사하고 조회 정책을 구현한다.
- `drainOne()`은 제거한 뒤 format/write한다. formatter나 sink 실패 시 자동 재시도·재삽입이 없다.
- message capacity에는 NUL이 포함된다. `AsyncLogger<256, 20, ...>`은 최대 255바이트 message를
  20개 보관한다. 레코드 metadata·alignment·mutex·sink 자원까지 포함한 RAM 크기는 별도다.
- styled formatter의 내부 line storage는 현재 `4 * MessageBytes + 40`바이트다. drain의 local
  레코드·line, formatter 임시 저장소, sink callback 저장소가 stack에서 겹칠 수 있다.
  zero-heap은 stack 사용이 작다는 뜻이 아니며 실기기 stack 여유를 확인한다.
- `StaticString::appendTruncated()`는 byte 단위다. UTF-8 로그를 중간에서 자르면 후속 검증에
  실패할 수 있다. 문자 경계는 `utf8::decodeNext()` 등으로 결정하고 그 prefix를 기록한다.
- clock timestamp는 enqueue 시점에 잡는다. sink가 출력 시각을 다시 읽어 덮으면 발생 시각을 잃는다.
  색상과 UTC offset은 format 시점 상태이므로 이후 변경이 대기 중인 로그에도 적용된다.

### 로거 내부 구현 파일

| 파일 | 책임 |
|---|---|
| [`log/detail/async_logger_core.h`](../include/cms/util/log/detail/async_logger_core.h) | `BasicAsyncLogger`와 policy 저장소·출력 크기 계산. 필터·Clock·큐·formatter·sink 순서를 묶는다. |
| [`log/detail/static_queue_backend.h`](../include/cms/util/log/detail/static_queue_backend.h) | 고정 큐의 enqueue·overwrite·pop과 lock 처리를 공통 알고리즘에 맞춘다. |
| [`log/detail/std_queue_backend.h`](../include/cms/util/log/detail/std_queue_backend.h) | `std::queue` enqueue/pop과 lock 처리를 맞추고 underlying exception을 숨기지 않는다. |
| [`src/log/formatter.cpp`](../src/log/formatter.cpp) | plain line과 등급 이름을 생성한다. |
| [`src/log/ansi_formatter.cpp`](../src/log/ansi_formatter.cpp) | ANSI 등급 색상과 reset을 넣는다. |
| [`src/log/styled_ansi_formatter.cpp`](../src/log/styled_ansi_formatter.cpp) | 태그·keyword별 확장 크기를 먼저 계산한 뒤 styled message를 생성한다. |
| [`src/log/utc_offset_formatter.cpp`](../src/log/utc_offset_formatter.cpp) | 하루 안의 초와 fixed UTC offset을 계산해 `HH:MM:SS`를 만든다. |

## 플랫폼 adapter

| 헤더 | 주요 클래스와 자원·수명 |
|---|---|
| [`platform/std_mutex.h`](../include/cms/util/platform/std_mutex.h) | `StdMutex`. 표준 `std::mutex`를 소유한다. Host runtime 계약을 따른다. |
| [`platform/freertos_static_mutex.h`](../include/cms/util/platform/freertos_static_mutex.h) | `FreeRtosStaticMutex`. 객체 안의 정적 semaphore storage를 사용한다. 일반 task용 blocking mutex이며 ISR에서 호출하지 않는다. |
| [`platform/steady_clock.h`](../include/cms/util/platform/steady_clock.h) | `SteadyClock`. 단조 상대 시각이다. Unix wall clock이 아니다. |
| [`platform/system_clock.h`](../include/cms/util/platform/system_clock.h) | `SystemClock`. 지원 Host의 Unix epoch ms를 반환하며 timezone을 적용하지 않는다. |
| [`platform/arduino_millis_clock.h`](../include/cms/util/platform/arduino_millis_clock.h) | `ArduinoMillisClock`. `millis()`를 64비트로 넓힐 뿐 rollover를 연장하지 않는다. |
| [`platform/stdout_sink.h`](../include/cms/util/platform/stdout_sink.h) | `StdoutSink`. 길이 기반 stdout write. stdio 실패를 Status로 전달한다. |
| [`platform/std_file_sink.h`](../include/cms/util/platform/std_file_sink.h) | `StdFileSink`, `FileOpenMode`. `FILE*`를 소유하며 open/write/flush/close의 결과를 구분한다. write 성공이 영속 저장 완료를 보장하지는 않는다. |
| [`platform/arduino_serial_sink.h`](../include/cms/util/platform/arduino_serial_sink.h) | `ArduinoSerialSink<Serial>`. 이미 초기화된 Serial-like 객체를 빌린다. source 객체가 더 오래 살아야 한다. |
| [`platform/arduino_udp_sink.h`](../include/cms/util/platform/arduino_udp_sink.h) | `ArduinoUdpSink<Udp, Address>`. UDP 객체는 빌리고 주소는 값으로 보관한다. 네트워크 연결·begin/stop은 caller 책임이고 한 write가 한 datagram이다. |

## INI 문서와 프록시

| 파일 | 주요 클래스·역할 |
|---|---|
| [`ini/document.h`](../include/cms/util/ini/document.h) | `Document`, `TextMode`, Host/ESP32 load/save 선언과 4개 프록시를 제공한다. 문서는 문자열·줄 배열·lookup index를 소유하며 동적 메모리를 사용한다. |
| [`ini/file.h`](../include/cms/util/ini/file.h) | Host 파일 함수와 문서 API를 사용하는 진입 헤더다. |
| [`ini/arduino_file.h`](../include/cms/util/ini/arduino_file.h) | `fs::FS`의 load/save 정의다. caller가 mount한 LittleFS/SPIFFS/SD 등을 사용하며 mount·format을 수행하지 않는다. |
| [`src/ini/document.cpp`](../src/ini/document.cpp) | 줄 parsing·lookup index·중복 key 처리·입력 검증·프록시·원문 직렬화다. |
| [`src/ini/file.cpp`](../src/ini/file.cpp) | Host stream 기반 파일 읽기·쓰기다. Arduino build에서는 Host 구현을 제외한다. |

`SectionProxy`는 수정 가능한 section 접근점, `ConstSectionProxy`는 읽기 전용 접근점이다.
`ValueProxy`는 문자열 대입을 `setValue()`로 연결하고, `ConstValueProxy`는 조회만 한다.
프록시는 Document와 section/key 이름을 보관하므로 다른 key 삽입으로 dangling되지는 않지만
Document보다 오래 살 수 없다. `auto value = config["s"]["k"]`는 문자열 snapshot이 아닌
프록시다. 문자열 복사본은 `.get()`이나 명시적인 `std::string` 변환으로 얻는다.

프록시끼리 대입하면 값이 복사되고 대상 key는 바뀌지 않는다. 오류 처리가 필요한 수정은
Status를 돌려주는 `setValue()`를 사용한다. 줄바꿈·잘못된 이름 거부와 mode별 whitespace,
load/save의 제한은 [INI.md](INI.md)에 정리되어 있다. 파일 저장은 전원 차단에 안전한
transactional journal이나 NVS 대체 기능이 아니다.

## 테스트와 CI를 읽는 방법

`tests/unit/test_<기능>.cpp`는 해당 기능의 행동 검증, `tests/compile/test_<기능>_header.cpp`는
그 공개 헤더를 단독 include할 수 있는지 검사한다. `*_contract.cpp`는 컴파일 계약이다.
예를 들어 `test_parse.cpp`는 부호·prefix·overflow·소비 길이,
`test_static_queue.cpp`는 순환·full·move-only 원소·lifetime을 검사한다.

로그 검사는 `test_async_logger*.cpp`의 기본·overwrite·runtime 등급·색상·styled 조합,
`test_log_record.cpp`·`test_log_formatter.cpp`의 레코드·포맷,
`test_sink_contract.cpp`·`test_std_file_sink.cpp`의 I/O 결과로 나뉜다.
`test_embedded_adapters.cpp`는 fake SDK를 통한 호출 계약이며 실기기 검사가 아니다.
`test_binary_utilities.cpp`·`test_sha256.cpp`·`test_hmac_sha256.cpp`·`test_constant_time.cpp`는
byte 경계·알려진 계산 결과·출력 상태 보존을 확인한다.
`test_ini_document.cpp`는 파일 왕복·원문 보존·문자 인코딩·입력 거부·프록시 동작을 확인한다.

[`tests/CMakeLists.txt`](../tests/CMakeLists.txt)가 테스트와 예제 실행을 등록한다.
[`tests/support/test.h`](../tests/support/test.h)는 검사를 세고 실패를 exit code로 전달하며,
[`test_harness_probe.cpp`](../tests/support/test_harness_probe.cpp)는 실패·0개 검사 탐지를 확인한다.
[`tests/package_consumer/main.cpp`](../tests/package_consumer/main.cpp)와
[`CMakeLists.txt`](../tests/package_consumer/CMakeLists.txt)는 설치 package 소비 경로다.
`.github/workflows/ci.yml`의 ESP32 작업은 컴파일 검증이며 Wi-Fi 송수신·센서 ISR 지연·stack
high-water·전원 차단 복구를 측정하지 않는다.

## 무엇을 어디에 추가할까

| 필요한 기능 | 추가할 위치와 경계 |
|---|---|
| 범용 byte/문자열 알고리즘 | 공개 헤더와 `src/`, 동작 검사와 단독 헤더 검사. protocol 의미는 넣지 않는다. |
| 새 출력 장치 | `platform/` sink 또는 애플리케이션 소유 sink. logger에 장치별 setter를 넣지 않는다. |
| 최근 로그 이력·앱 조회 | 애플리케이션의 owning history 저장소와 sink. 대기 큐와 별도로 설계한다. |
| BLE/Wi-Fi 프레임·ACK·인증 세션 | 사용하는 제품의 protocol 계층. utility에는 endian/CRC/HMAC 같은 primitive를 둔다. |
| ISR 신호 수신 | 제품의 ISR-safe 경로. 일반 task용 mutex logger를 ISR에 연결하지 않는다. |

## 문서 역할

| 문서 | 포함하는 내용 |
|---|---|
| [STRUCTURE.md](STRUCTURE.md) | 파일·클래스·폴더를 찾는 지도와 설계 경계 |
| [API_REFERENCE.md](API_REFERENCE.md) | 공개 함수 서명과 호출 계약 |
| [EXAMPLES.md](EXAMPLES.md) | 기능별 짧은 사용 조각과 실행 예제 연결 |
| [BUILDING.md](BUILDING.md) | 설치·Host/ESP32 빌드·예제·검사 명령 |
| [BINARY_UTILITIES.md](BINARY_UTILITIES.md) | byte/endian/CRC의 공통 계약 |
| [CRYPTO.md](CRYPTO.md) | 암호 primitive의 지원 범위와 제한 |
| [DJB2_HASH.md](DJB2_HASH.md) | DJB2 규칙과 사용 범위 |
| [INI.md](INI.md) | INI parsing·mode·원문 보존·파일 adapter·프록시 |
