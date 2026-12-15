// ============================================================================
//  第 142 轮：TZif（IANA 时区数据文件）解析 + 时点偏移查询
//  测试镜像逐字节手工构建（全大端），期望值按 RFC 8536 §3.2 的字段偏移
//  逐项推演；OffsetAt 用转换边界（含）两侧对照。
// ============================================================================
#include "../ASL/Globalization/Tzif.h"

namespace Round142Detail
{
    namespace GL = Globalization;
    using GL::TzifLayout;
    using GL::TzifResult;
    using GL::TzifVersion;

    /// <summary>字节缓冲构建器（BE 写入）。</summary>
    struct TzifBuilder final
    {
        Collections::List<Byte> Buffer;

        void Put8(Byte value) { Buffer.PushBack(value); }

        void Put32(UInt32 value)
        {
            Put8(static_cast<Byte>(value >> 24));
            Put8(static_cast<Byte>((value >> 16) & 0xFFu));
            Put8(static_cast<Byte>((value >> 8) & 0xFFu));
            Put8(static_cast<Byte>(value & 0xFFu));
        }

        void Put64(UInt64 value)
        {
            for (int i = 7; i >= 0; --i)
            {
                Put8(static_cast<Byte>((value >> (8 * i)) & 0xFFu));
            }
        }

        void PutText(const char* text)   // 含结尾 NUL
        {
            for (const char* p = text; *p != '\0'; ++p)
            {
                Put8(static_cast<Byte>(*p));
            }
            Put8(0x00);
        }

        void Patch32(SizeType offset, UInt32 value)
        {
            Buffer.Data()[offset] = static_cast<Byte>(value >> 24);
            Buffer.Data()[offset + 1] = static_cast<Byte>((value >> 16) & 0xFFu);
            Buffer.Data()[offset + 2] = static_cast<Byte>((value >> 8) & 0xFFu);
            Buffer.Data()[offset + 3] = static_cast<Byte>(value & 0xFFu);
        }

        [[nodiscard]] Collections::Span<const Byte> AsSpan() const
        {
            return Collections::Span<const Byte>(Buffer.Data(), Buffer.Count());
        }
    };

    /// <summary>把映像包成只读 Span。</summary>
    inline Collections::Span<const Byte> AsSpanTz(const Collections::List<Byte>& buffer)
    {
        return Collections::Span<const Byte>(buffer.Data(), buffer.Count());
    }

    /// <summary>写入 TZif 头（魔数/版本/保留 15 字节/6 计数）。</summary>
    inline void PutHeader(TzifBuilder& b, TzifVersion version, UInt32 isUtcCount,
                          UInt32 isStdCount, UInt32 leapCount, UInt32 timeCount,
                          UInt32 typeCount, UInt32 charCount)
    {
        b.Put8('T');
        b.Put8('Z');
        b.Put8('i');
        b.Put8('f');
        b.Put8(static_cast<Byte>(version));
        for (int i = 0; i < 15; ++i)
        {
            b.Put8(0x00);  // 保留
        }
        b.Put32(isUtcCount);
        b.Put32(isStdCount);
        b.Put32(leapCount);
        b.Put32(timeCount);
        b.Put32(typeCount);
        b.Put32(charCount);
    }

    // ------------------------------------------------------------------
    //  v1 基本布局：两类型两转换 + OffsetAt 边界语义
    // ------------------------------------------------------------------

    inline void TestTzifV1Basics()
    {
        // 类型 0：CST +28800（标准）；类型 1：CDT +32400（夏令时）
        TzifBuilder b;
        PutHeader(b, TzifVersion::V1, 0, 0, 0, 2, 2, 8);
        // 转换时间（v1 32 位）：1000 → 类型 0；2000 → 类型 1
        b.Put32(1000u);
        b.Put32(2000u);
        b.Put8(0u);   // 类型下标
        b.Put8(1u);
        // ttinfo ×2：utoff / isdst / desigidx
        b.Put32(28800u);
        b.Put8(0u);
        b.Put8(0u);   // 指定名下标 0
        b.Put32(32400u);
        b.Put8(1u);
        b.Put8(4u);   // 指定名下标 4
        // 指定名区（8 字节）："CST\0" "CDT\0"
        b.PutText("CST");
        b.PutText("CDT");

        TzifResult result;
        CHECK(TzifLayout::Parse(AsSpanTz(b.Buffer), result));
        CHECK(result.Valid);
        CHECK(result.Version == TzifVersion::V1);
        CHECK(result.Transitions.Count() == 2);
        CHECK(result.Types.Count() == 2);
        CHECK(result.FooterPosix.IsEmpty());

        // 类型字段
        CHECK(result.Types[0].UtcOffset == 28800);
        CHECK(!result.Types[0].IsDst);
        CHECK(result.Types[0].Designation == String("CST"));
        CHECK(result.Types[1].UtcOffset == 32400);
        CHECK(result.Types[1].IsDst);
        CHECK(result.Types[1].Designation == String("CDT"));

        // OffsetAt：早于首个转换 → 首个非 DST 类型（CST +8）
        CHECK(TzifLayout::OffsetAt(result, 0) == 28800);
        CHECK(TzifLayout::OffsetAt(result, 999) == 28800);
        // 转换时刻（含）即新类型生效
        CHECK(TzifLayout::OffsetAt(result, 1000) == 28800);
        CHECK(TzifLayout::OffsetAt(result, 1500) == 28800);
        CHECK(TzifLayout::OffsetAt(result, 2000) == 32400);
        CHECK(TzifLayout::OffsetAt(result, 5000) == 32400);
        // 缩写同步变化
        CHECK(TzifLayout::DesignationAt(result, 1500) == String("CST"));
        CHECK(TzifLayout::DesignationAt(result, 3000) == String("CDT"));
        // 转换时间符号扩展：v1 的 0xFFFFFFFF = -1（1969 年末）
        CHECK(TzifLayout::OffsetAt(result, -1) == 28800);
    }

    // ------------------------------------------------------------------
    //  v2：64 位块 + footer + v1 兼容块为空
    // ------------------------------------------------------------------

    inline void TestTzifV2WideBlock()
    {
        TzifBuilder b;
        // 第一个头：v2 标记，v1 兼容块全空（timecnt/typecnt/charcnt 均 0
        // 会被拒？——RFC：v1 块必须合法，tzdata 现代产物 v1 块也带类型。
        // 这里让 v1 块同样带 1 类型 1 名，转换 0 条。）
        PutHeader(b, TzifVersion::V2, 0, 0, 0, 0, 1, 4);
        b.Put32(28800u);
        b.Put8(0u);
        b.Put8(0u);
        b.PutText("CST");
        // 第二个头：64 位块，2 转换 / 2 类型 / 闰秒 1 条 / std+ut 指示
        PutHeader(b, TzifVersion::V2, 2, 2, 1, 2, 2, 8);
        const Int64 farTransition = 4102444800LL;  // 2100-01-01T00:00:00Z
        b.Put64(static_cast<UInt64>(0));           // 0 → 类型 0
        b.Put64(static_cast<UInt64>(farTransition)); // → 类型 1
        b.Put8(0u);
        b.Put8(1u);
        b.Put32(28800u);
        b.Put8(0u);
        b.Put8(0u);
        b.Put32(32400u);
        b.Put8(1u);
        b.Put8(4u);
        b.PutText("CST");
        b.PutText("CDT");
        // 闰秒 1 条（v2：8 字节时刻 + 4 字节修正）
        b.Put64(static_cast<UInt64>(78796800));  // 1992-07-01
        b.Put32(1u);                              // 修正 +1
        // standard/wall：2 × 0；UT/local：2 × 1
        b.Put8(1u);
        b.Put8(0u);
        b.Put8(1u);
        b.Put8(1u);
        // footer
        b.Put8('\n');
        for (const char* p = "CST-8"; *p != 0; ++p) { b.Put8(static_cast<Byte>(*p)); }
        b.Put8('\n');

        TzifResult result;
        CHECK(TzifLayout::Parse(AsSpanTz(b.Buffer), result));
        CHECK(result.Valid);
        CHECK(result.Version == TzifVersion::V2);
        CHECK(result.Transitions.Count() == 2);
        CHECK(result.Types.Count() == 2);
        CHECK(result.LeapSeconds.Count() == 1);
        CHECK(result.LeapSeconds[0].Occurrence == 78796800);
        CHECK(result.LeapSeconds[0].Correction == 1);
        CHECK(result.FooterPosix == String("CST-8"));
        // 64 位时间：2100 转换前后
        CHECK(TzifLayout::OffsetAt(result, farTransition - 1) == 28800);
        CHECK(TzifLayout::OffsetAt(result, farTransition) == 32400);
        CHECK(TzifLayout::DesignationAt(result, farTransition) == String("CDT"));
        // standard/UT 指示位落位
        CHECK(result.Types[0].IsStandard);
        CHECK(result.Types[0].IsUt);
        CHECK(!result.Types[1].IsStandard);
        CHECK(result.Types[1].IsUt);
    }

    // ------------------------------------------------------------------
    //  v3 版本号 + 无 footer（缺尾部换行也不算错？——RFC 要求有，但
    //  解析器把"没有 footer"当合法：footer 是可选信息）
    // ------------------------------------------------------------------

    inline void TestTzifV3NoFooter()
    {
        TzifBuilder b;
        // v1 兼容块（RFC 8536 §3.2：v2+ 文件必须先携带 v1 块，常为空但必须合法）
        PutHeader(b, TzifVersion::V3, 0, 0, 0, 0, 1, 4);
        b.Put32(0u);
        b.Put8(0u);
        b.Put8(0u);
        b.PutText("LMT");
        // 64 位块（转换表以此为准）
        PutHeader(b, TzifVersion::V3, 0, 0, 0, 0, 1, 4);
        b.Put32(0u);
        b.Put8(0u);
        b.Put8(0u);
        b.PutText("LMT");
        TzifResult result;
        CHECK(TzifLayout::Parse(AsSpanTz(b.Buffer), result));
        CHECK(result.Valid);
        CHECK(result.Version == TzifVersion::V3);
        CHECK(result.FooterPosix.IsEmpty());
        CHECK(result.Transitions.Count() == 0);
        // 无转换：全部时点用首个非 DST 类型
        CHECK(TzifLayout::OffsetAt(result, 1234567890) == 0);
        CHECK(TzifLayout::DesignationAt(result, 1234567890) == String("LMT"));
    }

    // ------------------------------------------------------------------
    //  失败路径：魔数 / 版本 / 计数约束 / 下标越界 / 数据块越界
    // ------------------------------------------------------------------

    inline void TestTzifFailures()
    {
        // (a) 魔数错
        {
            TzifBuilder b;
            b.Put8('X');
            b.Put8('Z');
            b.Put8('i');
            b.Put8('f');
            for (int i = 0; i < 20; ++i) { b.Put8(0u); }
            TzifResult result;
            CHECK(!TzifLayout::Parse(AsSpanTz(b.Buffer), result));
            CHECK(result.Error.Contains(StringView("魔数")));
        }

        // (b) 版本错（'5'）
        {
            TzifBuilder b;
            PutHeader(b, static_cast<TzifVersion>(static_cast<UInt8>('5')), 0, 0, 0, 0, 1, 4);
            b.Put32(0u);
            b.Put8(0u);
            b.Put8(0u);
            b.PutText("UTC");
            TzifResult result;
            CHECK(!TzifLayout::Parse(AsSpanTz(b.Buffer), result));
            CHECK(result.Error.Contains(StringView("版本")));
        }

        // (c) typecnt = 0
        {
            TzifBuilder b;
            PutHeader(b, TzifVersion::V1, 0, 0, 0, 0, 0, 4);
            b.PutText("UTC");
            TzifResult result;
            CHECK(!TzifLayout::Parse(AsSpanTz(b.Buffer), result));
            CHECK(result.Error.Contains(StringView("typecnt")));
        }

        // (d) isutcnt 既不是 0 也不是 typecnt
        {
            TzifBuilder b;
            PutHeader(b, TzifVersion::V1, 3, 0, 0, 0, 2, 8);
            b.Put32(28800u);
            b.Put8(0u);
            b.Put8(0u);
            b.Put32(32400u);
            b.Put8(1u);
            b.Put8(4u);
            b.PutText("CST");
            b.PutText("CDT");
            TzifResult result;
            CHECK(!TzifLayout::Parse(AsSpanTz(b.Buffer), result));
            CHECK(result.Error.Contains(StringView("isutcnt")));
        }

        // (e) 转换类型下标越界
        {
            TzifBuilder b;
            PutHeader(b, TzifVersion::V1, 0, 0, 0, 1, 1, 4);
            b.Put32(1000u);
            b.Put8(5u);   // 下标 5 ≥ typecnt 1
            b.Put32(0u);
            b.Put8(0u);
            b.Put8(0u);
            b.PutText("UTC");
            TzifResult result;
            CHECK(!TzifLayout::Parse(AsSpanTz(b.Buffer), result));
            CHECK(result.Error.Contains(StringView("类型下标")));
        }

        // (f) 数据块整体越界（声明 charCount 很大）
        {
            TzifBuilder b;
            PutHeader(b, TzifVersion::V1, 0, 0, 0, 0, 1, 100000);
            b.Put32(0u);
            b.Put8(0u);
            b.Put8(0u);
            b.PutText("UTC");
            TzifResult result;
            CHECK(!TzifLayout::Parse(AsSpanTz(b.Buffer), result));
            CHECK(result.Error.Contains(StringView("越界")));
        }

        // (g) 指定名下标越界
        {
            TzifBuilder b;
            PutHeader(b, TzifVersion::V1, 0, 0, 0, 0, 1, 4);
            b.Put32(0u);
            b.Put8(0u);
            b.Put8(9u);   // desigidx 9 ≥ charCount 4
            b.PutText("UTC");
            TzifResult result;
            CHECK(!TzifLayout::Parse(AsSpanTz(b.Buffer), result));
            CHECK(result.Error.Contains(StringView("指定名")));
        }
    }
}

/// <summary>
/// 第 142 轮测试入口：TZif 解析（v1/v2/v3、64 位块、闰秒、footer、失败路径）
/// 与 OffsetAt/DesignationAt 边界语义。
/// </summary>
inline void TestRound142()
{
    Round142Detail::TestTzifV1Basics();
    Round142Detail::TestTzifV2WideBlock();
    Round142Detail::TestTzifV3NoFooter();
    Round142Detail::TestTzifFailures();
}
