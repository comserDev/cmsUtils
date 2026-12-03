# 빌드·예제·검증 안내

폴더·파일·클래스의 역할은 [구조 안내](STRUCTURE.md), 실행 예제의 목적은
[examples/README.md](../examples/README.md)를 먼저 확인한다.

## Host 준비

- CMake 3.20 이상과 C++17을 지원하는 compiler가 필요하다.
- GCC·Clang·MSVC를 사용할 수 있다. Windows의 MSVC 명령은 Visual Studio 개발자 터미널에서 실행한다.
- Ninja를 선택하려면 설치된 Ninja가 필요하다. 기본 generator도 사용할 수 있다.
- 소스와 주석은 UTF-8이다. GCC/Clang은 UTF-8 source 환경, MSVC는 프로젝트의 UTF-8 source 옵션을 사용한다.

저장소 루트에서 다음을 실행한다. `BUILD_TESTING=ON`은 테스트와 실행 예제를 함께 만든다.

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_CXX_STANDARD=17 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

`--config Release`와 `-C Release`는 Visual Studio 같은 multi-config generator에 필요하다.
Ninja/Make 같은 single-config generator의 build type은 configure 시 `CMAKE_BUILD_TYPE`으로 선택한다.

실행 예제만 확인하려면 다음을 실행한다. 예제는 정상·실패 경로를 검사하고 잘못된 결과이면
0이 아닌 exit code를 반환한다. `EXAMPLES.md`의 의사 함수가 들어간 짧은 조각과 구분한다.

```sh
ctest --test-dir build -C Release -R cms.example --output-on-failure
```

C++20·23 확인에는 각각 다른 build 폴더를 사용한다.

```sh
cmake -S . -B build-cpp20 -DCMAKE_CXX_STANDARD=20 -DCMAKE_BUILD_TYPE=Release
cmake --build build-cpp20 --config Release --parallel
ctest --test-dir build-cpp20 -C Release --output-on-failure
```

C++23은 `build-cpp23`, `-DCMAKE_CXX_STANDARD=23`으로 바꾼다. compiler 자체가 해당 표준을 지원해야 한다.

## 다른 프로젝트에서 사용

```cmake
add_subdirectory(path/to/cmsUtils)
target_link_libraries(my_target PRIVATE cms::utils)
```

라이브러리만 만들 때는 configure에 `-DBUILD_TESTING=OFF`를 전달한다. 설치 package는 다음과 같다.

```sh
cmake --install build --config Release --prefix install
```

소비자 프로젝트에서는 설치 경로를 `CMAKE_PREFIX_PATH`로 전달하고 다음을 사용한다.

```cmake
find_package(cmsUtils CONFIG REQUIRED)
target_link_libraries(my_target PRIVATE cms::utils)
```

## ESP32 예제

PlatformIO Core와 ESP32 개발 보드가 필요하다. 아래 명령은 컴파일만 하며 장치에 업로드하지 않는다.
각 예제의 `platformio.ini`는 저장소 루트 라이브러리를 `symlink://../..`로 참조한다.

```sh
pio run --project-dir examples/ArduinoFreeRtosLogger --environment esp32dev
pio run --project-dir examples/ArduinoUdpLogger --environment esp32dev
```

FreeRTOS 예제는 정적 task·mutex와 여러 producer, 단일 loop consumer를 보여 준다.
UDP 예제는 스케치의 SSID·암호·수신 주소·port를 자신의 환경에 맞춰야 한다.
Wi-Fi 연결 실패와 UDP 초기화 실패는 setup에서 출력한다. 연결 성공만으로 수신기가
datagram을 받았다는 사실까지 확인되는 것은 아니므로 Serial과 수신 프로그램을 함께 확인한다.

`ci/esp32-smoke`는 여러 API를 함께 컴파일하는 검사 프로젝트다. 파일시스템 mount나
실제 통신 확인을 포함한 실행 예제를 대신하지 않는다.

## 추가 검증과 한계

- GCC/Clang의 ASan은 `-DCMS_ENABLE_ADDRESS_SANITIZER=ON`, UBSan은
  `-DCMS_ENABLE_UNDEFINED_SANITIZER=ON`으로 별도 build 폴더에 구성한다.
- MSVC ASan은 Visual Studio 개발자 환경에서 실행한다. runtime DLL을 저장소에 복사하지 않는다.
- exception/RTTI 없이 확인하려면 GCC/Clang configure에
  `-DCMAKE_CXX_FLAGS="-fno-exceptions -fno-rtti"`를 전달한다.
- CI는 Host 테스트와 실행 예제, ESP32 smoke·예제를 빌드한다. 무선 송수신·RTOS 부하·
  ISR 지연·stack high-water·전원 차단 안정성은 실기기에서 별도로 확인한다.
- `build*`·`.pio`는 재생성 가능한 산출물이다. source·테스트 fixture와 구분한다.
