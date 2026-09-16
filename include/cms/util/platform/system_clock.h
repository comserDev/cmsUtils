#pragma once

#include <chrono>
#include <limits>
#include <type_traits>

#include <cms/util/log/clock.h>

namespace cms {
namespace util {
namespace platform {

// system_clock epoch이 Unix epoch인 지원 platform/toolchain용 adapter다.
// C++17 자체는 이 epoch를 보장하지 않으며 timezone offset은 적용하지 않는다.
class SystemClock {
public:
    // system clock의 Unix epoch 기준 milliseconds를 반환한다. 음수는 0으로,
    // Timestamp 범위를 넘는 값은 최댓값으로 제한한다.
    log::Timestamp nowMilliseconds() noexcept {
        const auto elapsed = std::chrono::duration_cast<
            std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch());
        const auto count = elapsed.count();
        if (count <= 0) {
            return 0;
        }

        using Count = typename std::remove_cv<decltype(count)>::type;
        if constexpr (
            std::numeric_limits<Count>::digits
            > std::numeric_limits<log::Timestamp>::digits) {
            const Count maximum = static_cast<Count>(
                (std::numeric_limits<log::Timestamp>::max)());
            if (count > maximum) {
                return (std::numeric_limits<log::Timestamp>::max)();
            }
        }
        return static_cast<log::Timestamp>(count);
    }
};

} // namespace platform
} // namespace util
} // namespace cms
