// 고정 버퍼에서 endian·embedded NUL·CRC와 실패 시 상태 보존을 확인한다.
// 여기의 필드 배치와 CRC 대상은 예제 규격이며 cmsUtils의 protocol 규격이 아니다.
#include <cstdint>
#include <iostream>

#include <cms/util/binary_reader.h>
#include <cms/util/binary_writer.h>
#include <cms/util/crc32.h>
#include <cms/util/static_byte_buffer.h>

int main() {
    using namespace cms::util;
    const std::uint8_t payload[] = {'A', 0, 'B'};
    StaticByteBuffer<32> frame;
    BinaryWriter writer(frame.buffer());
    if (writer.writeUint16BigEndian(0x1234) != Status::ok
        || writer.writeUint32BigEndian(2500) != Status::ok
        || writer.writeBytes(ByteView(payload)) != Status::ok) return 1;

    // 이 예제는 맨 뒤 CRC 필드를 계산 대상에서 제외한다.
    const auto checksum = crc32::isoHdlc(frame.view());
    if (writer.writeUint32BigEndian(checksum) != Status::ok || frame.size() != 13) return 1;

    BinaryReader reader(frame.view());
    std::uint16_t kind = 0;
    std::uint32_t durationMs = 0;
    ByteView decoded;
    std::uint32_t receivedChecksum = 0;
    if (reader.readUint16BigEndian(kind) != Status::ok
        || reader.readUint32BigEndian(durationMs) != Status::ok
        || reader.readBytes(3, decoded) != Status::ok
        || reader.readUint32BigEndian(receivedChecksum) != Status::ok) return 1;
    if (kind != 0x1234 || durationMs != 2500 || decoded.size() != 3
        || decoded[0] != 'A' || decoded[1] != 0 || decoded[2] != 'B'
        || receivedChecksum != crc32::isoHdlc(frame.view().subview(0, frame.size() - 4))) return 1;

    std::uint8_t unchanged = 99;
    if (reader.readUint8(unchanged) != Status::out_of_range
        || reader.position() != 13 || unchanged != 99) return 1;

    StaticByteBuffer<2> small;
    BinaryWriter bounded(small.buffer());
    if (bounded.writeUint8(9) != Status::ok
        || bounded.writeUint32BigEndian(123) != Status::no_space
        || small.size() != 1 || small.data()[0] != 9) return 1;

    // 수신 중 변조는 CRC 재계산으로 검출하며 복구와 재전송은 caller가 맡는다.
    frame.data()[0] ^= 1;
    if (receivedChecksum == crc32::isoHdlc(frame.view().subview(0, frame.size() - 4))) return 1;
    std::cout << "binary roundtrip: ok (13 bytes, embedded NUL, rejected overflow and corruption)\n";
    return 0;
}
