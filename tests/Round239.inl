// ============================================================================
//  第 239 轮：GPU 参数缓冲（1 文件 / 12 能力，本体 Graphics/Compute）
//  oracle：tools/round239_oracle.py
//  零分配：只写调用方缓冲；每次写入先检查容量，失败返回 InvalidOffset。
// ============================================================================
#include "../ASL/Graphics/Compute/ArgumentBuffer.h"

void TestRound239()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体239 / 打包结果对拍");
    for (const auto& c : AbCases)
    {
        unsigned char storage[256];
        ArgumentBuffer buffer(storage, sizeof(storage));
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0: buffer.SetLayout(static_cast<ShaderLayout>(op.a)); got = 0; break;
            case 1: got = static_cast<Int64>(buffer.WriteFloat(
                        static_cast<Float32>(op.a) / 10.0f)); break;
            case 2: got = static_cast<Int64>(buffer.WriteInt32(op.a)); break;
            case 3: got = static_cast<Int64>(buffer.WriteUInt32(
                        static_cast<UInt32>(op.a))); break;
            case 4: got = static_cast<Int64>(buffer.WriteBool(op.a != 0)); break;
            case 5: got = static_cast<Int64>(buffer.WriteVec2(
                        static_cast<Float32>(op.a) / 10.0f,
                        static_cast<Float32>(op.b) / 10.0f)); break;
            case 6: got = static_cast<Int64>(buffer.WriteVec3(
                        static_cast<Float32>(op.a) / 10.0f,
                        static_cast<Float32>(op.b) / 10.0f,
                        static_cast<Float32>(op.c) / 10.0f)); break;
            case 7: got = static_cast<Int64>(buffer.WriteVec4(
                        static_cast<Float32>(op.a) / 10.0f,
                        static_cast<Float32>(op.b) / 10.0f,
                        static_cast<Float32>(op.c) / 10.0f,
                        static_cast<Float32>(op.d) / 10.0f)); break;
            case 8: got = static_cast<Int64>(buffer.AlignTo(static_cast<UInt64>(op.a))); break;
            case 9: got = static_cast<Int64>(buffer.Offset()); break;
            case 10: got = static_cast<Int64>(buffer.Size()); break;
            case 11:
            {
                Int64 sum = 0;
                const UInt64 size = buffer.Size();
                for (UInt64 k = 0; k < size; ++k) { sum += storage[k]; }
                got = sum;
                break;
            }
            case 12: got = static_cast<Int64>(buffer.Remaining()); break;
            case 13:
            {
                unsigned char bytes[16];
                for (int k = 0; k < op.a && k < 16; ++k)
                {
                    bytes[k] = static_cast<unsigned char>(op.b);
                }
                got = static_cast<Int64>(buffer.WriteBytes(bytes,
                                                           static_cast<UInt64>(op.a)));
                break;
            }
            default:
            {
                Float32 matrix[16];
                for (int k = 0; k < 16; ++k)
                {
                    matrix[k] = static_cast<Float32>(op.a + k) / 10.0f;
                }
                got = static_cast<Int64>(buffer.WriteMat4(matrix));
                break;
            }
            }
            if (got < 0) { got = -1; }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体239 / 容量拒绝与空缓冲");
    {
        unsigned char small[16];
        ArgumentBuffer buffer(small, sizeof(small));
        CHECK(buffer.WriteVec2(1.0f, 2.0f) == 0);   // 占用 0..7
        CHECK(buffer.WriteFloat(3.0f) == 8);        // 占用 8..11
        CHECK(buffer.WriteFloat(4.0f) == 12);       // 占用 12..15
        CHECK(buffer.WriteFloat(5.0f) == ArgumentBuffer::InvalidOffset);   // 越界拒绝
        CHECK(buffer.WriteMat4(nullptr) == ArgumentBuffer::InvalidOffset);
        CHECK(buffer.WriteBytes(nullptr, 4) == ArgumentBuffer::InvalidOffset);
        buffer.Reset();
        CHECK(buffer.Offset() == 0);
        CHECK(buffer.Size() == 0);
        for (int k = 0; k < 16; ++k) { CHECK(small[k] == 0); }   // 重置清零

        ArgumentBuffer empty(nullptr, 0);
        CHECK(!empty.IsValid());
        CHECK(empty.WriteFloat(1.0f) == ArgumentBuffer::InvalidOffset);
        CHECK(empty.Remaining() == 0);
        CHECK(empty.Size() == 0);
    }
}
