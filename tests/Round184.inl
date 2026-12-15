// ============================================================================
//  第 184 批：校验与哈希（1 文件 8 能力）
//  oracle：tools/round184_oracle.py（Adler-32 用 Python zlib 对拍）
//  编写期抓出真 bug：XxHash32 里 `position <= length - 4` 在 length<4 时
//  无符号下溢成巨大数，导致越界读（段错误）→ 改为 `position + 4 <= length`。
// ============================================================================
#include "../ASL/Security/ChecksumAlgorithms.h"

#include <cstring>

void TestRound184()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("校验184 / CRC16-CCITT");
    for (const auto& c : Crc16VCases)
    {
        CHECK(Security::ChecksumAlgorithms::Crc16(c.data, static_cast<SizeType>(c.length)) == c.expected);
    }

    CHECK_SECTION("校验184 / Adler-32");
    for (const auto& c : AdlVCases)
    {
        CHECK(Security::ChecksumAlgorithms::Adler32(c.data, static_cast<SizeType>(c.length)) == c.expected);
    }

    CHECK_SECTION("校验184 / Luhn");
    for (const auto& c : LuhnVCases)
    {
        CHECK((Security::ChecksumAlgorithms::Luhn(c.digits, std::strlen(c.digits)) ? 1 : 0) == c.valid);
    }

    CHECK_SECTION("校验184 / Damm");
    for (const auto& c : DammVCases)
    {
        CHECK((Security::ChecksumAlgorithms::Damm(c.digits, std::strlen(c.digits)) ? 1 : 0) == c.valid);
    }

    CHECK_SECTION("哈希184 / FNV-1a 32");
    for (const auto& c : FnvVCases)
    {
        CHECK(Security::ChecksumAlgorithms::Fnv1a32(c.data, static_cast<SizeType>(c.length)) == c.expected);
    }

    CHECK_SECTION("哈希184 / MurmurHash3 x86_32");
    for (const auto& c : MmrVCases)
    {
        CHECK(Security::ChecksumAlgorithms::Murmur3_32(
            c.data, static_cast<SizeType>(c.length), c.seed) == c.expected);
    }

    CHECK_SECTION("哈希184 / SipHash-2-4");
    for (const auto& c : SipVCases)
    {
        CHECK(Security::ChecksumAlgorithms::SipHash24(c.data, static_cast<SizeType>(c.length)) == c.expected);
    }

    CHECK_SECTION("哈希184 / xxHash32");
    for (const auto& c : XxVCases)
    {
        CHECK(Security::ChecksumAlgorithms::XxHash32(c.data, static_cast<SizeType>(c.length)) == c.expected);
    }
    // 显式回归：短输入曾因无符号下溢越界
    const UInt8 tiny[3] = {1, 2, 3};
    (void)Security::ChecksumAlgorithms::XxHash32(tiny, 1);
    (void)Security::ChecksumAlgorithms::XxHash32(tiny, 2);
    (void)Security::ChecksumAlgorithms::XxHash32(tiny, 3);
    CHECK(true);
}
