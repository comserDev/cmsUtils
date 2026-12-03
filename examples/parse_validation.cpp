// 숫자 접두사와 입력 전체 검증을 구분한다.
#include <cstdint>
#include <iostream>

#include <cms/util/parse.h>
#include <cms/util/string_ops.h>

namespace {
// token은 공백 없는 1..65535의 십진수여야 한다. 실패 시 output은 유지한다.
bool parsePort(cms::util::StringView token, std::uint16_t& output) {
    const auto parsed = cms::util::parse::unsignedInteger(token);
    if (parsed.status != cms::util::Status::ok || parsed.consumed != token.size()
        || parsed.value == 0 || parsed.value > 65535) return false;
    output = static_cast<std::uint16_t>(parsed.value);
    return true;
}
}

int main() {
    using cms::util::Status;
    std::uint16_t port = 80;
    if (!parsePort("8080", port) || port != 8080) return 1;

    // parser 성공은 업무 입력의 유효성을 뜻하지 않는다.
    const auto prefix = cms::util::parse::unsignedInteger("8080extra");
    if (prefix.status != Status::ok || prefix.consumed != 4) return 1;
    for (const cms::util::StringView invalid : {
        cms::util::StringView("8080extra"), cms::util::StringView("65536"),
        cms::util::StringView("0"), cms::util::StringView("+80"),
        cms::util::StringView(" 80")}) {
        if (parsePort(invalid, port) || port != 8080) return 1;
    }
    // 공백 허용은 호출자가 명시적으로 선택한다.
    if (!parsePort(cms::util::string::trim(" 443 "), port) || port != 443) return 1;

    const auto hex = cms::util::parse::unsignedInteger("0xFF", 16);
    const auto overflow = cms::util::parse::unsignedInteger("18446744073709551616");
    const auto signedValue = cms::util::parse::signedInteger("-42");
    const auto decimal = cms::util::parse::floatingPoint(".5");
    const cms::util::StringView exponent("1e3");
    const auto fixedPrefix = cms::util::parse::floatingPoint(exponent);
    if (hex.status != Status::ok || hex.value != 255 || hex.consumed != 4
        || overflow.status != Status::out_of_range
        || signedValue.status != Status::ok || signedValue.value != -42
        || decimal.status != Status::ok || decimal.value != 0.5
        || fixedPrefix.status != Status::ok || fixedPrefix.consumed == exponent.size()) return 1;

    // C++17의 char와 C++20/23의 char8_t literal을 byte 문자열 경계에서 취급한다.
    const auto& literal = u8"온도: 25도";
    const cms::util::StringView text(reinterpret_cast<const char*>(literal), sizeof(literal) - 1);
    if (text.empty()) return 1;
    std::cout << "parse validation: ok (port=" << port << ", hex=" << hex.value << ")\n";
    return 0;
}
