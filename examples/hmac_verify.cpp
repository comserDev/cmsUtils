// 알려진 HMAC 결과와 정상·변조·길이 불일치 검증을 한 흐름으로 보여 준다.
// 공개 시험용 key이며 제품 key의 생성·보관·transcript 구성은 포함하지 않는다.
#include <cstdint>
#include <iostream>

#include <cms/util/crypto/constant_time.h>
#include <cms/util/crypto/hmac_sha256.h>

int main() {
    using cms::util::ByteView;
    using cms::util::Status;
    using namespace cms::util::crypto;
    std::uint8_t key[20] = {};
    for (auto& value : key) value = 0x0B;
    const std::uint8_t message[] = {'H', 'i', ' ', 'T', 'h', 'e', 'r', 'e'};
    // RFC 4231 case 1의 독립된 기대 결과다.
    const std::uint8_t received[Sha256DigestSize] = {
        0xb0,0x34,0x4c,0x61,0xd8,0xdb,0x38,0x53,
        0x5c,0xa8,0xaf,0xce,0xaf,0x0b,0xf1,0x2b,
        0x88,0x1d,0xc2,0x00,0xc9,0x83,0x3d,0xa7,
        0x26,0xe9,0x37,0x6c,0x2e,0x32,0xcf,0xf7};
    std::uint8_t calculated[Sha256DigestSize] = {};
    const Status computed = hmacSha256(ByteView(key), ByteView(message), calculated);
    if (computed != Status::ok || !constantTimeEqual(ByteView(calculated), ByteView(received))) return 1;

    // 계산 성공과 인증 성공을 구분한다. 실제 수신 MAC 길이도 protocol에서 검사한다.
    std::uint8_t altered[Sha256DigestSize] = {};
    for (std::size_t i = 0; i < Sha256DigestSize; ++i) altered[i] = received[i];
    altered[0] ^= 1;
    if (constantTimeEqual(ByteView(calculated), ByteView(altered))
        || constantTimeEqual(ByteView(calculated), ByteView(received, Sha256DigestSize - 1))) return 1;
    std::cout << "HMAC verify: ok (known vector accepted, changed and short MAC rejected)\n";
    return 0;
}
