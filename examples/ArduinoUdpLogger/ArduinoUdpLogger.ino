#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>

#include <cms/util/log/async_logger.h>
#include <cms/util/log/tee_sink.h>
#include <cms/util/platform/arduino_millis_clock.h>
#include <cms/util/platform/arduino_serial_sink.h>
#include <cms/util/platform/arduino_udp_sink.h>
#include <cms/util/sync/null_mutex.h>

namespace {

constexpr std::uint16_t localPort = 40000;
constexpr std::uint16_t remotePort = 40001;
constexpr const char* ssid = "YOUR_SSID";
constexpr const char* password = "YOUR_PASSWORD";
bool ready = false;

WiFiUDP udp;
IPAddress remoteAddress(192, 168, 0, 10);

using SerialSink = cms::util::platform::ArduinoSerialSink<HardwareSerial>;
using UdpSink = cms::util::platform::ArduinoUdpSink<WiFiUDP, IPAddress>;
using OutputSink = cms::util::log::TeeSink<SerialSink, UdpSink>;
// setup/loop 단일-thread 예제이므로 NullMutex를 사용한다.
using Logger = cms::util::log::AsyncLogger<
    128,
    8,
    cms::util::platform::ArduinoMillisClock,
    OutputSink,
    cms::util::sync::NullMutex>;

Logger logger{
    cms::util::platform::ArduinoMillisClock{},
    OutputSink{SerialSink{Serial}, UdpSink{udp, remoteAddress, remotePort}}};

} // namespace

void setup() {
    Serial.begin(115200);

    // 예제의 수신 주소와 WiFi 설정을 자신의 환경에 맞춘다.
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    const unsigned long started = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (static_cast<unsigned long>(millis() - started) >= 15000) {
            Serial.println("WiFi connection timed out");
            return;
        }
        delay(100);
    }
    // ArduinoUdpSink는 begin/stop을 호출하지 않으므로 UDP 수명도 여기서 관리한다.
    if (!udp.begin(localPort)) {
        Serial.println("UDP begin failed");
        return;
    }

    const auto logStatus = logger.log(cms::util::log::Level::info, "Serial and UDP ready");
    if (logStatus != cms::util::Status::ok) {
        Serial.println("log enqueue failed");
        return;
    }

    const auto outputStatus = logger.drainOne();
    if (outputStatus != cms::util::Status::ok) {
        Serial.println("log output failed");
    }
    ready = true;
}

void loop() {
    if (!ready) { delay(100); return; }
    static unsigned long last = 0;
    if (static_cast<unsigned long>(millis() - last) >= 5000) {
        last = millis();
        if (logger.log(cms::util::log::Level::info, "heartbeat") != cms::util::Status::ok)
            Serial.println("log enqueue failed");
    }
    const auto status = logger.drainOne();
    if (status != cms::util::Status::ok && status != cms::util::Status::out_of_range)
        Serial.println("log output failed");
    delay(10);
}
