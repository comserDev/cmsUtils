// 애플리케이션이 Clock·sink 상태의 수명과 drain 순서를 소유하는 최소 예제다.
// thread·파일·네트워크 없이 queue full, UTF-8, 발생 시각과 출력 실패를 확인한다.
#include <iostream>

#include <cms/util/log/async_logger.h>
#include <cms/util/log/styled_ansi_formatter.h>
#include <cms/util/static_string.h>
#include <cms/util/string_ops.h>
#include <cms/util/sync/null_mutex.h>
#include <cms/util/utf8.h>

namespace {
constexpr std::size_t messageStorageBytes = 64;
constexpr std::size_t lineStorageBytes = messageStorageBytes
    * cms::util::log::maxStyledMessageExpansionFactor
    + cms::util::log::styledFormattedStorageAdjustment;
struct ClockState { cms::util::log::Timestamp now = 1000; };
struct Clock {
    ClockState* state;
    cms::util::log::Timestamp nowMilliseconds() noexcept { return state->now; }
};
struct OutputState {
    cms::util::StaticString<lineStorageBytes> lastLine;
    std::size_t attempts = 0;
    bool fail = false;
};
struct Sink {
    OutputState* state;
    cms::util::Status write(cms::util::StringView line) noexcept {
        ++state->attempts;
        if (state->fail) return cms::util::Status::io_error;
        return state->lastLine.assign(line).status;
    }
};

// input 전체가 올바른 UTF-8일 때만 maximumBytes 이하의 마지막 문자 경계를 돌려준다.
bool prefixBytes(cms::util::StringView input, std::size_t maximumBytes, std::size_t& result) {
    std::size_t offset = 0;
    std::size_t prefix = 0;
    while (offset < input.size()) {
        const auto decoded = cms::util::utf8::decodeNext(input, offset);
        if (decoded.status != cms::util::Status::ok) return false;
        offset += decoded.bytes;
        if (offset <= maximumBytes) prefix = offset;
    }
    result = prefix;
    return true;
}
}

int main() {
    using cms::util::Status;
    using cms::util::log::Level;
    // state는 logger보다 먼저 생성하므로 logger보다 나중에 파괴된다.
    ClockState clock;
    OutputState output;
    using Logger = cms::util::log::AsyncLogger<
        messageStorageBytes, 2, Clock, Sink, cms::util::sync::NullMutex,
        cms::util::log::RuntimeStyledAnsiFormatter>;
    Logger logger{Clock{&clock}, Sink{&output}};
    logger.setUseColor(false);

    const auto& literal = u8"기록 시작";
    const cms::util::StringView message(reinterpret_cast<const char*>(literal), sizeof(literal) - 1);
    if (cms::util::utf8::validate(message) != Status::ok
        || logger.log(Level::info, message) != Status::ok) return 1;
    clock.now = 2000;
    if (logger.log(Level::warning, "second") != Status::ok
        || logger.log(Level::error, "queue is full") != Status::no_space
        || logger.pending() != 2) return 1;

    clock.now = 9000;
    if (logger.drainOne() != Status::ok
        || !cms::util::string::startsWith(output.lastLine.view(), "[1000] [INFO] ")
        || cms::util::utf8::validate(output.lastLine.view()) != Status::ok) return 1;

    // sink 실패여도 이미 dequeue한 record는 되돌리지 않는다.
    output.fail = true;
    if (logger.drainOne() != Status::io_error || !logger.empty()
        || logger.drainOne() != Status::out_of_range || output.attempts != 2) return 1;

    // 길이 정책은 application이 정한다. byte 중간을 잘라 넣지 않는다.
    const auto& longLiteral = u8"가나다라마바사아자차카타파하가나다라마바사아자차카타파하";
    const cms::util::StringView longMessage(
        reinterpret_cast<const char*>(longLiteral), sizeof(longLiteral) - 1);
    std::size_t prefix = 0;
    if (logger.log(Level::info, longMessage) != Status::no_space
        || !prefixBytes(longMessage, Logger::messageCapacity() - 1, prefix)
        || prefix != 63) return 1;
    output.fail = false;
    logger.setUseColor(true);
    if (logger.log(Level::info, longMessage.substr(0, prefix)) != Status::ok
        || logger.drainOne() != Status::ok
        || cms::util::utf8::validate(output.lastLine.view()) != Status::ok
        || !cms::util::string::endsWith(output.lastLine.view(), "\n")) return 1;
    std::cout << "logger lifecycle: ok (enqueue time, full, no retry, UTF-8 prefix and ANSI)\n";
    return 0;
}
