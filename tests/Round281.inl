// ============================================================================
//  第 281 轮：位压缩内核（1 文件 / 5 能力，本体 Numerics）
//  oracle：tools/round281_oracle.py
//  LSB-first 位流；Rank 统计前 bitIndex 位里 1 的个数。
// ============================================================================
#include "../ASL/Numerics/BitPackKernels.h"

void TestRound281()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体281 / 打包与解包对拍");
    for (const auto& c : Bp281Cases)
    {
        unsigned char packed[8] = {};
        UInt32 unpacked[8] = {};
        const SizeType count = static_cast<SizeType>(c.count);
        const UInt32 bits = static_cast<UInt32>(c.bits);
        const SizeType bytes = BitPackKernels::PackedBytes(count, bits);

        CHECK(static_cast<int>(bytes) == c.packedBytes);
        BitPackKernels::Pack(c.values, count, bits, packed);
        for (int i = 0; i < c.packedBytes; ++i) { CHECK(packed[i] == c.packed[i]); }
        BitPackKernels::Unpack(packed, count, bits, unpacked);
        for (int i = 0; i < c.count; ++i) { CHECK(unpacked[i] == c.unpacked[i]); }
        CHECK(static_cast<int>(BitPackKernels::PopCount(packed, bytes)) == c.popcount);

        const SizeType indexes[4] = {0, 3, 9,
                                     static_cast<SizeType>(c.count * c.bits)};
        for (int k = 0; k < 4; ++k)
        {
            CHECK(static_cast<int>(BitPackKernels::Rank(packed, bytes, indexes[k]))
                  == c.rank[k]);
        }
    }

    CHECK_SECTION("本体281 / 往返、越界与非法参数");
    {
        const UInt32 values[5] = {5, 2, 7, 0, 6};
        unsigned char packed[8] = {};
        UInt32 restored[5] = {};
        BitPackKernels::Pack(values, 5, 3, packed);
        BitPackKernels::Unpack(packed, 5, 3, restored);
        for (int i = 0; i < 5; ++i) { CHECK(restored[i] == values[i]); }

        // 超出数据长度的位按 0 处理
        UInt32 beyond[8] = {9, 9, 9, 9, 9, 9, 9, 9};
        BitPackKernels::Unpack(packed, 8, 3, beyond);
        CHECK(beyond[5] == 0 && beyond[7] == 0);

        // 非法 bits 不写输出
        unsigned char untouched[2] = {0xAA, 0xAA};
        UInt32 untouchedValues[2] = {7, 7};
        BitPackKernels::Pack(values, 2, 0, untouched);
        BitPackKernels::Pack(values, 2, 33, untouched);
        BitPackKernels::Unpack(packed, 2, 0, untouchedValues);
        CHECK(untouched[0] == 0xAA && untouchedValues[0] == 7);
        CHECK(BitPackKernels::PopCount(nullptr, 4) == 0);
        CHECK(BitPackKernels::Rank(nullptr, 4, 8) == 0);
        CHECK(BitPackKernels::Rank(packed, 2, 0) == 0);
        CHECK(BitPackKernels::PackedBytes(0, 3) == 0);
    }
}
