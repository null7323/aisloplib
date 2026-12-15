// ============================================================================
//  第 135 轮：GZipDecoder 流式解压（分块喂入 / 串联成员 / 尾部数据 / 校验）
//  正确性基准 = 一次性 GZip::Compress + 精确字节对照；分块边界覆盖
//  头解析（10 字节）、deflate 增量、尾部 8 字节三个阶段的错位切分。
// ============================================================================
#include "../ASL/IO/Compression/GZip.h"

namespace Round135Detail
{
    namespace IC = IO::Compression;

    /// <summary>确定性伪随机负载（mt19937，种子固定）。</summary>
    [[nodiscard]] inline Collections::List<Byte> MakePayload(SizeType length, UInt32 seed)
    {
        std::mt19937 generator(seed);
        Collections::List<Byte> data;
        data.Reserve(length);
        for (SizeType i = 0; i < length; ++i)
        {
            // 混合"可压缩的重复段"与"不可压缩的随机字节"
            if (i % 64 < 48)
            {
                data.PushBack(static_cast<Byte>('A' + (i % 23)));
            }
            else
            {
                data.PushBack(static_cast<Byte>(generator() & 0xFFu));
            }
        }
        return data;
    }

    /// <summary>按混合块长喂入全部压缩字节。</summary>
    inline bool FeedAll(IC::GZipDecoder& decoder, const Collections::List<Byte>& compressed,
                        Collections::List<Byte>& output, String& error)
    {
        // 故意用 1/7/64KiB 混合块长，让头/deflate/尾三个阶段都被错位切分
        static const SizeType pattern[] = {1, 7, 65536, 3, 1024, 1, 4096};
        constexpr SizeType patternLength = sizeof(pattern) / sizeof(pattern[0]);
        SizeType offset = 0;
        SizeType step = 0;
        while (offset < compressed.Count())
        {
            const SizeType take = (offset + pattern[step] <= compressed.Count())
                                      ? pattern[step]
                                      : compressed.Count() - offset;
            if (!decoder.Write(compressed.Data() + offset, take, output, error))
            {
                return false;
            }
            offset += take;
            step = (step + 1) % patternLength;
        }
        return true;
    }

    /// <summary>判定两段字节完全一致。</summary>
    [[nodiscard]] inline bool BytesEqual(const Collections::List<Byte>& left,
                                         const Collections::List<Byte>& right)
    {
        if (left.Count() != right.Count())
        {
            return false;
        }
        for (SizeType i = 0; i < left.Count(); ++i)
        {
            if (left[i] != right[i])
            {
                return false;
            }
        }
        return true;
    }

    // ------------------------------------------------------------------
    //  基本分块解压 + 消费字节数
    // ------------------------------------------------------------------

    inline void TestGZipDecoderBasic()
    {
        const Collections::List<Byte> payload = MakePayload(70000, 20251129);
        Collections::List<Byte> compressed;
        IC::GZip::Compress(payload.Data(), payload.Count(), compressed);
        CHECK(compressed.Count() > 10);  // 确认压缩流非空壳

        IC::GZipDecoder decoder;
        CHECK(decoder.GetState() == IC::GZipDecoderState::NeedHeader);

        Collections::List<Byte> output;
        String error;
        CHECK(FeedAll(decoder, compressed, output, error));
        CHECK(error.IsEmpty());
        CHECK(decoder.MemberCount() == 1);
        CHECK(decoder.TotalConsumedBytes() == compressed.Count());
        CHECK(decoder.TotalOutputBytes() == payload.Count());
        CHECK(BytesEqual(output, payload));

        // 成员收齐但未 Finish：状态停在 BetweenMembers（等下一成员或收尾）
        CHECK(decoder.GetState() == IC::GZipDecoderState::BetweenMembers);
        CHECK(decoder.Finish(output, error));
        CHECK(decoder.GetState() == IC::GZipDecoderState::Finished);
        CHECK(!decoder.TakeTrailingBytes(output));  // 无尾随数据

        // 一次性接口作对照：同一负载必须得到相同输出
        Collections::List<Byte> oneShot;
        CHECK(IC::GZip::TryDecompress(compressed.Data(), compressed.Count(), oneShot));
        CHECK(BytesEqual(oneShot, payload));
    }

    // ------------------------------------------------------------------
    //  一次喂入 + 串联成员（RFC 1952 §2.2）
    // ------------------------------------------------------------------

    inline void TestGZipDecoderConcatenated()
    {
        Collections::List<Byte> memberA;
        Collections::List<Byte> memberB;
        Collections::List<Byte> memberC;
        IC::GZip::Compress(reinterpret_cast<const Byte*>("first member"), 12, memberA,
                           IC::CompressionLevel::Optimal, String("a.txt"));
        IC::GZip::Compress(reinterpret_cast<const Byte*>("second"), 6, memberB);
        IC::GZip::Compress(reinterpret_cast<const Byte*>("third!"), 6, memberC);

        Collections::List<Byte> stream = memberA;
        stream.PushRange(memberB.Data(), memberB.Count());
        stream.PushRange(memberC.Data(), memberC.Count());

        IC::GZipDecoder decoder;
        Collections::List<Byte> output;
        String error;
        CHECK(decoder.Write(stream.Data(), stream.Count(), output, error));
        CHECK(decoder.Finish(output, error));

        CHECK(decoder.MemberCount() == 3);
        CHECK(decoder.GetState() == IC::GZipDecoderState::Finished);
        CHECK(decoder.TotalConsumedBytes() == stream.Count());
        CHECK(decoder.TotalOutputBytes() == 24);
        CHECK(output.Count() == 24);
        CHECK(std::memcmp(output.Data(), "first membersecondthird!", 24) == 0);
        CHECK(decoder.OriginalName() == String("a.txt"));

        // 消费字节数逐成员可切片：成员 A 的边界即其压缩流长度
        CHECK(decoder.TotalConsumedBytes() == stream.Count());
    }

    // ------------------------------------------------------------------
    //  尾部无关数据：解压正常结束、多余字节可取回
    // ------------------------------------------------------------------

    inline void TestGZipDecoderTrailing()
    {
        Collections::List<Byte> member;
        IC::GZip::Compress(reinterpret_cast<const Byte*>("payload"), 7, member);
        const char* trailing = "NOT-GZIP";
        Collections::List<Byte> stream = member;
        stream.PushRange(reinterpret_cast<const Byte*>(trailing), 8);

        IC::GZipDecoder decoder;
        Collections::List<Byte> output;
        String error;
        CHECK(decoder.Write(stream.Data(), stream.Count(), output, error));
        CHECK(decoder.Finish(output, error));
        CHECK(decoder.GetState() == IC::GZipDecoderState::Finished);
        CHECK(decoder.MemberCount() == 1);
        CHECK(output.Count() == 7);
        CHECK(std::memcmp(output.Data(), "payload", 7) == 0);
        // 消费字节数不含尾随数据
        CHECK(decoder.TotalConsumedBytes() == member.Count());
        Collections::List<Byte> trailingBytes;
        CHECK(decoder.TakeTrailingBytes(trailingBytes));
        CHECK(trailingBytes.Count() == 8);
        CHECK(std::memcmp(trailingBytes.Data(), "NOT-GZIP", 8) == 0);
        CHECK(!decoder.TakeTrailingBytes(trailingBytes));  // 第二次取为空
    }

    // ------------------------------------------------------------------
    //  失败路径：CRC 损坏 / 截断 / 空流 / 头部结构错
    // ------------------------------------------------------------------

    inline void TestGZipDecoderFailures()
    {
        // (a) CRC 损坏：翻转 deflate 区间的字节 → 尾部校验失败
        Collections::List<Byte> corrupted;
        IC::GZip::Compress(reinterpret_cast<const Byte*>("integrity matters"), 17,
                           corrupted);
        CHECK(corrupted.Count() > 15);
        corrupted[corrupted.Count() - 12] =
            static_cast<Byte>(corrupted[corrupted.Count() - 12] ^ 0xFF);
        {
            IC::GZipDecoder decoder;
            Collections::List<Byte> output;
            String error;
            const bool ok = decoder.Write(corrupted.Data(), corrupted.Count(), output, error) &&
                            decoder.Finish(output, error);
            CHECK(!ok);
            CHECK(decoder.IsFailed());
            CHECK(decoder.GetState() == IC::GZipDecoderState::Failed);
            CHECK(!error.IsEmpty());
        }

        // (b) 截断：只喂一半就 Finish
        {
            Collections::List<Byte> compressed;
            IC::GZip::Compress(reinterpret_cast<const Byte*>("truncated stream"), 16,
                               compressed);
            IC::GZipDecoder decoder;
            Collections::List<Byte> output;
            String error;
            CHECK(decoder.Write(compressed.Data(), compressed.Count() / 2, output, error));
            CHECK(!decoder.Finish(output, error));
            CHECK(decoder.IsFailed());
        }

        // (c) 空流：一个成员都没出现
        {
            IC::GZipDecoder decoder;
            Collections::List<Byte> output;
            String error;
            CHECK(!decoder.Finish(output, error));
            CHECK(decoder.IsFailed());
        }

        // (d) 头部结构错：CM 不是 deflate
        {
            Collections::List<Byte> bad;
            IC::GZip::Compress(reinterpret_cast<const Byte*>("x"), 1, bad);
            bad[2] = 0x09;  // CM = 9（保留值）
            IC::GZipDecoder decoder;
            Collections::List<Byte> output;
            String error;
            CHECK(!decoder.Write(bad.Data(), bad.Count(), output, error));
            CHECK(decoder.IsFailed());
            CHECK(error.Contains(StringView("compression method")));
        }

        // (e) 失败后的 Write 拒绝继续
        {
            IC::GZipDecoder decoder;
            Collections::List<Byte> output;
            String error;
            CHECK(!decoder.Finish(output, error));  // 先制造 Failed
            Collections::List<Byte> compressed;
            IC::GZip::Compress(reinterpret_cast<const Byte*>("y"), 1, compressed);
            CHECK(!decoder.Write(compressed.Data(), compressed.Count(), output, error));
        }
    }

    // ------------------------------------------------------------------
    //  复位复用 + FNAME 各字段组合
    // ------------------------------------------------------------------

    inline void TestGZipDecoderResetAndFields()
    {
        // (a) Reset 后可解码新流（上一次的失败/状态全部清零）
        IC::GZipDecoder decoder;
        Collections::List<Byte> output;
        String error;
        CHECK(!decoder.Finish(output, error));  // 制造 Failed
        decoder.Reset();
        CHECK(decoder.GetState() == IC::GZipDecoderState::NeedHeader);
        Collections::List<Byte> compressed;
        IC::GZip::Compress(reinterpret_cast<const Byte*>("fresh"), 5, compressed);
        CHECK(decoder.Write(compressed.Data(), compressed.Count(), output, error));
        CHECK(decoder.Finish(output, error));
        CHECK(output.Count() >= 5);

        // (b) FEXTRA + FNAME + FCOMMENT + FHCRC 全开的手工头（增量头解析）
        Collections::List<Byte> member;
        member.PushBack(0x1F);
        member.PushBack(0x8B);
        member.PushBack(0x08);
        member.PushBack(0x1E);  // FEXTRA | FNAME | FCOMMENT | FHCRC
        member.PushBack(0x00);  // MTIME 4 字节 = 0
        member.PushBack(0x00);
        member.PushBack(0x00);
        member.PushBack(0x00);
        member.PushBack(0x00);  // XFL
        member.PushBack(0xFF);  // OS
        member.PushBack(0x04);  // FEXTRA 长度 = 4（LE）
        member.PushBack(0x00);
        member.PushBack(0xAA);  // extra 负载 4 字节
        member.PushBack(0xBB);
        member.PushBack(0xCC);
        member.PushBack(0xDD);
        member.PushBack('n');   // FNAME = "name" + NUL
        member.PushBack('a');
        member.PushBack('m');
        member.PushBack('e');
        member.PushBack(0x00);
        member.PushBack('c');   // FCOMMENT = "c" + NUL
        member.PushBack(0x00);
        member.PushBack(0x12);  // FHCRC 2 字节（不校验）
        member.PushBack(0x34);
        {
            Collections::List<Byte> deflate;
            IC::GZip::Compress(reinterpret_cast<const Byte*>("body"), 4, deflate);
            // 取出 deflate 体（跳过一次性接口的 10 字节头），复用其尾部
            member.PushRange(deflate.Data() + 10, deflate.Count() - 10);
        }
        IC::GZipDecoder decoder2;
        Collections::List<Byte> output2;
        CHECK(decoder2.Write(member.Data(), member.Count(), output2, error));
        CHECK(decoder2.Finish(output2, error));
        CHECK(decoder2.MemberCount() == 1);
        CHECK(output2.Count() == 4);
        CHECK(std::memcmp(output2.Data(), "body", 4) == 0);
        CHECK(decoder2.OriginalName() == String("name"));
    }
}

/// <summary>
/// 第 135 轮测试入口：GZipDecoder 流式解压（分块/串联/尾随/失败路径/字段组合）。
/// </summary>
inline void TestRound135()
{
    Round135Detail::TestGZipDecoderBasic();
    Round135Detail::TestGZipDecoderConcatenated();
    Round135Detail::TestGZipDecoderTrailing();
    Round135Detail::TestGZipDecoderFailures();
    Round135Detail::TestGZipDecoderResetAndFields();
}
