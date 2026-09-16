#include <chrono>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <type_traits>

#include <cms/util/log/clock.h>
#include <cms/util/platform/system_clock.h>

#include "test.h"

namespace {

cms::util::log::Timestamp systemClockSnapshot() noexcept {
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
        > std::numeric_limits<cms::util::log::Timestamp>::digits) {
        const Count maximum = static_cast<Count>(
            (std::numeric_limits<cms::util::log::Timestamp>::max)());
        if (count > maximum) {
            return (std::numeric_limits<cms::util::log::Timestamp>::max)();
        }
    }
    return static_cast<cms::util::log::Timestamp>(count);
}

void checkCurrentSystemClock(cms::util::platform::SystemClock& clock) {
    const cms::util::log::Timestamp before = systemClockSnapshot();
    const cms::util::log::Timestamp actual = clock.nowMilliseconds();
    const cms::util::log::Timestamp after = systemClockSnapshot();
    const cms::util::log::Timestamp lower = before < after ? before : after;
    const cms::util::log::Timestamp upper = before < after ? after : before;

    // backward adjustment를 허용하면서 같은 epoch와 millisecond scale인지 확인한다.
    CMS_TEST_CHECK(actual >= lower);
    CMS_TEST_CHECK(actual <= upper);
}

} // namespace

int main() {
    cms::util::platform::SystemClock clock;
    checkCurrentSystemClock(clock);
    checkCurrentSystemClock(clock);

    std::printf(
        "sizeof(cms::util::platform::SystemClock)=%zu\n",
        sizeof(cms::util::platform::SystemClock));

    return cms::test::finish();
}
