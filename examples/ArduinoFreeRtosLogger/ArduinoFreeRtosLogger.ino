// ESP32의 여러 task에서 고정 큐에 기록하고 loop 한 곳에서만 Serial로 출력한다.
// ISR에서는 호출하지 않으며 runtime 설정은 producer를 시작하기 전에 끝낸다.
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <cms/util/log/async_logger.h>
#include <cms/util/log/level_filter.h>
#include <cms/util/log/runtime_ansi_formatter.h>
#include <cms/util/platform/arduino_millis_clock.h>
#include <cms/util/platform/arduino_serial_sink.h>
#include <cms/util/platform/freertos_static_mutex.h>
#include <cms/util/sync/mutex_ref.h>

namespace {
cms::util::platform::FreeRtosStaticMutex queueMutex;
using Mutex = cms::util::sync::MutexRef<cms::util::platform::FreeRtosStaticMutex>;
using Sink = cms::util::platform::ArduinoSerialSink<HardwareSerial>;
using Logger = cms::util::log::AsyncLogger<
    96, 8, cms::util::platform::ArduinoMillisClock, Sink, Mutex,
    cms::util::log::RuntimeAnsiFormatter, cms::util::log::RuntimeLevelFilter>;
Logger logger{cms::util::platform::ArduinoMillisClock{}, Sink{Serial}, Mutex{queueMutex}};
StaticTask_t producerTaskStorage;
StackType_t producerStack[2048];
std::atomic<unsigned> enqueueFailures{0};
bool ready = false;

// 인수는 사용하지 않는다. Serial이나 formatter를 건드리지 않고 enqueue만 한다.
void producer(void*) {
    for (;;) {
        if (logger.log(cms::util::log::Level::info, "task heartbeat") != cms::util::Status::ok)
            enqueueFailures.fetch_add(1, std::memory_order_relaxed);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
}

void setup() {
    Serial.begin(115200);
    logger.setMinLevel(cms::util::log::Level::info);
    logger.setUseColor(true);
    // ESP32 port의 stack depth는 byte 단위다. stack과 task metadata를 직접 소유한다.
    const auto task = xTaskCreateStatic(producer, "log-producer", sizeof(producerStack),
        nullptr, 1, producerStack, &producerTaskStorage);
    if (task == nullptr) {
        Serial.println("producer task creation failed");
        return;
    }
    ready = true;
}

void loop() {
    if (!ready) { delay(100); return; }
    static unsigned long last = 0;
    if (static_cast<unsigned long>(millis() - last) >= 2000) {
        last = millis();
        if (logger.log(cms::util::log::Level::info, "loop heartbeat") != cms::util::Status::ok)
            enqueueFailures.fetch_add(1, std::memory_order_relaxed);
        Serial.printf("enqueue failures=%u\n", enqueueFailures.load(std::memory_order_relaxed));
    }
    // 한 번의 loop에서 출력 수를 제한해 다른 application 작업으로 돌아간다.
    for (unsigned budget = 0; budget < 4; ++budget) {
        const auto status = logger.drainOne();
        if (status == cms::util::Status::out_of_range) break;
        if (status != cms::util::Status::ok) { Serial.println("log output failed"); break; }
    }
    delay(10);
}
