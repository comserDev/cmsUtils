# cmsUtils

`cmsUtils`는 embedded와 Host 환경에서 함께 사용할 수 있는 C++17 범용 유틸리티
라이브러리다. 고정 용량을 사용하는 deterministic/zero-heap 경로와 동적 메모리를
사용하는 Host 편의 기능을 구분해 제공한다.

## 주요 기능

- `StringView`, `StringBuffer`, `StaticString<N>`과 UTF-8/format/parse 알고리즘
- `ByteView`, `ByteBuffer`, `StaticByteBuffer<N>`
- 범위 검사를 수행하는 big-endian `BinaryReader`와 `BinaryWriter`
- one-shot/incremental CRC-32/ISO-HDLC, SHA-256, HMAC-SHA256, DJB2
- fixed-capacity `StaticQueue`와 synchronization wrapper
- queue, clock, formatter, sink를 조합하는 `AsyncLogger`
- `StdQueueAsyncLogger`, `StdFileSink` 같은 명시적 Host 편의 기능
- `Document` 기반 INI와 Host/ESP32 파일 adapter
- Arduino, FreeRTOS, standard-library platform adapter

Generic API는 `cms::util` namespace와 `include/cms/util` public header 아래에 있다.

cmsUtils는 C++17 이상을 요구한다. Production public API는 C++20 전용 type이나 기능을
요구하지 않는다. C++17, C++20, C++23에서 테스트되었으며 같은 API와 동작을 유지한다. UTF-8 `u8`
literal은 C++17의 `char`와 C++20의 `char8_t`가 다르다. `StringView`는 `char` byte view이므로
C++20/23의 `u8` 배열은 예제처럼 명시적인 pointer+byte 길이로 연결한다.

## 빠른 시작

### Fixed-capacity string

```cpp
#include <cms/util/static_string.h>

cms::util::StaticString<32> message;
if (message.assign("temperature=").status == cms::util::Status::ok) {
    (void)message.append("25.0");
}
```

`StaticString<32>`의 32 bytes에는 terminating NUL이 포함된다. 기본 assign/append는
전체 결과가 들어가지 않으면 destination을 바꾸지 않는 방식으로 동작한다.

### Big-endian binary encoding과 CRC

```cpp
#include <cstdint>

#include <cms/util/binary_reader.h>
#include <cms/util/binary_writer.h>
#include <cms/util/crc32.h>
#include <cms/util/static_byte_buffer.h>

cms::util::StaticByteBuffer<16> frame;
cms::util::BinaryWriter writer(frame.buffer());

if (writer.writeUint16BigEndian(0x1234) == cms::util::Status::ok
    && writer.writeUint32BigEndian(0x89ABCDEFU) == cms::util::Status::ok) {
    const std::uint32_t checksum = cms::util::crc32::isoHdlc(frame.view());
    // frame.view()와 checksum 사용
}
```

Binary API는 byte 단위로 조합하므로 host endian과 alignment에 의존하지 않는다. 공간이나 입력이
부족하면 buffer와 cursor를 변경하지 않는다. TLV, frame schema, message ID, session, ACK 같은
protocol 의미는 application에 남긴다.

### Fixed-capacity queue

`StaticQueue<T, Capacity>` is a fixed-capacity, zero-heap FIFO. It provides
`size()`, `capacity()`, `empty()`, `full()`, `front()`, `at()`, `push()`,
`pushOverwrite()`, `emplace()`, `pop()`, and `clear()`. `at(0)` identifies the
same oldest element as `front()`. Each `at(index)` follows FIFO logical order,
not a physical ring-storage index, and returns `nullptr` when out of range.
Both mutable and const `front()`/`at()` overloads return pointers valid until
that element is removed by `pop()` or `clear()`, the queue is destroyed, or a
full-queue `pushOverwrite()` replaces the oldest element.

```cpp
#include <cms/util/static_queue.h>

cms::util::StaticQueue<int, 4> queue;
if (queue.push(42) == cms::util::Status::ok) {
    if (const int* value = queue.front()) {
        consume(*value);
        (void)queue.pop();
    }
}
```

Full queue의 기본 동작은 `Status::no_space`이며 FIFO는 바뀌지 않는다. Oldest 교체가 필요한
경우에만 `pushOverwrite()`를 명시적으로 사용한다.

## 메모리 및 실행 자원

Deterministic component는 runtime heap allocation이나 Host 전용 의존성을 사용하지 않는다.
여기에는 fixed byte/string/queue storage, binary reader/writer, CRC와 범용 알고리즘이 포함된다.

`StdQueueAsyncLogger`, `StdMutex`, `StdFileSink`, `SystemClock` 같은 Host/platform component는
선택한 backend의 메모리 할당, exception, OS/runtime 규칙을 따른다. 따라서 라이브러리 전체가
항상 zero-heap이라고 일반화할 수 없다.

## 설치와 빌드

### CMake

```cmake
add_subdirectory(cmsUtils)
target_link_libraries(my_target PRIVATE cms::utils)
```

설치된 package를 사용할 때도 `find_package(cmsUtils CONFIG REQUIRED)` 뒤 같은 target을 link한다.

### PlatformIO / ESP32

```ini
lib_deps =
    https://github.com/comserDev/cmsUtils.git

build_unflags =
    -std=gnu++11
    -std=c++11

build_flags =
    -std=gnu++17
    -finput-charset=UTF-8
    -fexec-charset=UTF-8
```

CI는 GCC, Clang, MSVC와 ESP32 빌드 경로를 확인한다.

## 빌드와 예제 실행

저장소 루트에서 실행한다. CMake 3.20 이상과 C++17 compiler가 필요하다.

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_CXX_STANDARD=17 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

예제만 실행하려면 CTest에 `-R cms.example`을 추가한다. Host·ESP32 실행 예제와
예상 출력은 [examples/README.md](examples/README.md), compiler·설치·검사 옵션은
[빌드 안내](docs/BUILDING.md)를 참고한다.

## 문서

- [폴더·파일·클래스 구조 안내](docs/STRUCTURE.md)
- [빌드·예제·검증 안내](docs/BUILDING.md)
- [실행 예제 목록](examples/README.md)
- [API 레퍼런스](docs/API_REFERENCE.md)
- [사용 예제](docs/EXAMPLES.md)
- [Binary utilities 계약](docs/BINARY_UTILITIES.md)
- [Crypto](docs/CRYPTO.md)
- [DJB2 문서](docs/DJB2_HASH.md)
- [INI 문서](docs/INI.md)

## 라이선스

MIT License

Maintainer: comser.dev

Repository: <https://github.com/comserDev/cmsUtils>
