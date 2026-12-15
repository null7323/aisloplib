#pragma once

// ============================================================================
//  ASL/Globalization/Tzif.h
//  TZif —— IANA 时区数据文件的二进制解析（RFC 8536，第 142 轮）
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  解析 TZif v1 / v2 / v3 文件布局：头部计数、转换时间表（v1 32 位 /
//  v2+ 64 位）、本地时间类型（UTC 偏移 + DST + 指定名）、闰秒记录、
//  v2+ 的 POSIX TZ 尾串（footer）。查询：OffsetAt / DesignationAt
//  按转换表二分定位任一 Unix 时点的生效偏移与缩写。
//
//  模型边界（刻意不做，均有据）
//  --------------------------------------------------------------------------
//  * **不提供 IANA 名字索引**（Asia/Shanghai → 文件）：名字到 TZif 字节的
//    映射依赖系统 tzdata 路径（Windows 没有），由宿主负责供给字节；
//  * **不做 POSIX TZ 尾串求值**（footer 的 "EST5EDT,M3.2.0,M11.1.0" 语义）：
//    尾串只解析出来原样返回，求值是另一门状态机；
//  * **不做 sl/cl（v3 的字符串延续）扩展字段**、不做 2486 版的负 DST 偏移
//    特判；
//  * 首个转换前的类型选择：RFC 8536 §3.1 规定用"第一个非 DST 类型"，
//    没有非 DST 类型时用第 0 个类型（与 tzcode 行为一致的简化）。
//
//  字节序
//  --------------------------------------------------------------------------
//  TZif 全部多整数字段都是**大端**（与 ELF 同向、与 Mach-O 相反）。
//  时间戳：v1 块 32 位、v2+ 块 64 位（v2 文件必须同时携带 v1 兼容块）。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Globalization
{
    /// <summary>TZif 版本（头部第 5 字节）。</summary>
    enum class TzifVersion : UInt8
    {
        /// <summary>v1：只有 32 位时间块。</summary>
        V1 = '1',
        /// <summary>v2：新增 64 位时间块 + POSIX 尾串。</summary>
        V2 = '2',
        /// <summary>v3：允许 footer 引用 %z 等扩展。</summary>
        V3 = '3',
        /// <summary>v4：同 v3（tzcode 新版标记）。</summary>
        V4 = '4',
    };

    /// <summary>一条转换：从该 Unix 时点起切换到指定本地时间类型。</summary>
    struct TzifTransition final
    {
        /// <summary>切换发生的 Unix 秒（v2+ 为 64 位；v1 会有符号扩展）。</summary>
        Int64 Occurrence = 0;
        /// <summary>本地时间类型下标。</summary>
        UInt32 TypeIndex = 0;
    };

    /// <summary>一个本地时间类型（ttinfo）。</summary>
    struct TzifType final
    {
        /// <summary>UTC 偏移秒数（东正西负；如中国 +28800）。</summary>
        Int32 UtcOffset = 0;

        /// <summary>是否夏令时。</summary>
        bool IsDst = false;

        /// <summary>指定缩写（已从指定名区解出，如 "CST"）。</summary>
        String Designation;

        /// <summary>standard/wall 指示位（isstdcnt 覆盖时才有意义）。</summary>
        bool IsStandard = false;

        /// <summary>UT/local 指示位（isutcnt 覆盖时才有意义）。</summary>
        bool IsUt = false;
    };

    /// <summary>一条闰秒记录。</summary>
    struct TzifLeapSecond final
    {
        /// <summary>发生时刻（Unix 秒）。</summary>
        Int64 Occurrence = 0;
        /// <summary>该时刻之后的累计修正秒数（正负均可）。</summary>
        Int32 Correction = 0;
    };

    /// <summary>TZif 解析结果。</summary>
    struct TzifResult final
    {
        /// <summary>解析成功。</summary>
        bool Valid = false;

        /// <summary>版本。</summary>
        TzifVersion Version = TzifVersion::V1;

        /// <summary>转换表（按发生时刻升序；来自 v2+ 的 64 位块）。</summary>
        Collections::List<TzifTransition> Transitions;

        /// <summary>本地时间类型表。</summary>
        Collections::List<TzifType> Types;

        /// <summary>闰秒记录。</summary>
        Collections::List<TzifLeapSecond> LeapSeconds;

        /// <summary>v2+ 的 POSIX TZ 尾串（不含两侧换行；v1 为空）。</summary>
        String FooterPosix;

        /// <summary>错误说明（Valid=false 时非空）。</summary>
        String Error;
    };

    /// <summary>
    /// 以只读视图方式解析 TZif 文件并做时点查询。
    /// </summary>
    /// <remarks>
    /// 全部多整数字段为**大端**。不分配整个文件的副本，数据来自调用方的
    /// `Span`。解析失败以 Valid=false + Error 结束，绝不越界读。
    /// </remarks>
    class TzifLayout final
    {
    public:
        /// <summary>禁止实例化。</summary>
        TzifLayout() = delete;

        // ------------------------------------------------------------------
        //  基础读取
        // ------------------------------------------------------------------

        /// <summary>在指定偏移读 32 位大端；越界返回 0。</summary>
        [[nodiscard]] static UInt32 Read32(Collections::Span<const Byte> image, UInt64 offset)
        {
            if (!InRange(image, offset, 4))
            {
                return 0;
            }
            const SizeType base = static_cast<SizeType>(offset);
            return (static_cast<UInt32>(image[base]) << 24) |
                   (static_cast<UInt32>(image[base + 1]) << 16) |
                   (static_cast<UInt32>(image[base + 2]) << 8) |
                   static_cast<UInt32>(image[base + 3]);
        }

        /// <summary>在指定偏移读 64 位大端；越界返回 0。</summary>
        [[nodiscard]] static UInt64 Read64(Collections::Span<const Byte> image, UInt64 offset)
        {
            if (!InRange(image, offset, 8))
            {
                return 0;
            }
            const SizeType base = static_cast<SizeType>(offset);
            UInt64 value = 0;
            for (SizeType i = 0; i < 8; ++i)
            {
                value = (value << 8) | static_cast<UInt64>(image[base + i]);
            }
            return value;
        }

        /// <summary>在指定偏移读有符号 32 位大端。</summary>
        [[nodiscard]] static Int32 Read32Signed(Collections::Span<const Byte> image, UInt64 offset)
        {
            return static_cast<Int32>(Read32(image, offset));
        }

        /// <summary>在指定偏移读有符号 64 位大端。</summary>
        [[nodiscard]] static Int64 Read64Signed(Collections::Span<const Byte> image, UInt64 offset)
        {
            return static_cast<Int64>(Read64(image, offset));
        }

        // ------------------------------------------------------------------
        //  解析入口
        // ------------------------------------------------------------------

        /// <summary>解析 TZif 文件（v1/v2/v3/v4）。</summary>
        /// <param name="image">完整文件字节。</param>
        /// <param name="result">解析结果；失败时 Valid=false 且 Error 说明。</param>
        /// <returns>解析成功返回 true。</returns>
        /// <remarks>
        /// v2+ 文件先携带一份 v1 兼容块（现代 tzdata 生成时通常为空），再
        /// 携带 64 位块；转换表取自 64 位块。RFC 8536 §3.2 的计数约束
        /// （isutcnt/isstdcnt 为 0 或 typecnt；typecnt/charcnt 非零）全部校验。
        /// </remarks>
        [[nodiscard]] static bool Parse(Collections::Span<const Byte> image,
                                        TzifResult& result)
        {
            result.Valid = false;
            result.Version = TzifVersion::V1;
            result.Transitions.Clear();
            result.Types.Clear();
            result.LeapSeconds.Clear();
            result.FooterPosix.Clear();
            result.Error.Clear();

            if (!InRange(image, 0, 20))
            {
                result.Error = String("文件太小，装不下 TZif 头");
                return false;
            }
            if (!(image[0] == 'T' && image[1] == 'Z' && image[2] == 'i' &&
                  image[3] == 'f'))
            {
                result.Error = String("缺少 TZif 魔数");
                return false;
            }
            const Byte versionByte = image[4];
            if (versionByte != static_cast<Byte>(TzifVersion::V1) &&
                versionByte != static_cast<Byte>(TzifVersion::V2) &&
                versionByte != static_cast<Byte>(TzifVersion::V3) &&
                versionByte != static_cast<Byte>(TzifVersion::V4))
            {
                result.Error = String("不支持的 TZif 版本");
                return false;
            }
            result.Version = static_cast<TzifVersion>(versionByte);

            const bool has64BitBlock = result.Version != TzifVersion::V1;
            UInt64 cursor = 20;
            if (!ParseDataBlock(image, cursor, false, result))
            {
                return false;
            }

            if (has64BitBlock)
            {
                // 第二个头 + 64 位数据块（转换表以它为准）
                if (!InRange(image, cursor, 20))
                {
                    result.Error = String("v2+ 文件缺少第二个头");
                    return false;
                }
                cursor += 20;
                result.Transitions.Clear();
                result.Types.Clear();
                result.LeapSeconds.Clear();
                if (!ParseDataBlock(image, cursor, true, result))
                {
                    return false;
                }
                // POSIX 尾串：\n TZ 字符串 \n
                if (cursor < image.Count() && image[static_cast<SizeType>(cursor)] == '\n')
                {
                    SizeType end = static_cast<SizeType>(cursor) + 1;
                    while (end < image.Count() && image[end] != '\n')
                    {
                        ++end;
                    }
                    if (end < image.Count())
                    {
                        result.FooterPosix = String(
                            reinterpret_cast<const char*>(&image[static_cast<SizeType>(cursor) + 1]),
                            static_cast<SizeType>(end - cursor - 1));
                        cursor = end + 1;
                    }
                }
                if (cursor != image.Count())
                {
                    result.Error = String("文件在 TZif 结构之后还有残余字节");
                    return false;
                }
            }

            result.Valid = true;
            return true;
        }

        // ------------------------------------------------------------------
        //  时点查询
        // ------------------------------------------------------------------

        /// <summary>查询某 Unix 时点的 UTC 偏移（秒）。</summary>
        /// <param name="result">已解析的 TZif。</param>
        /// <param name="unixSeconds">Unix 时点。</param>
        /// <returns>生效类型的偏移；无类型可用返回 0。</returns>
        /// <remarks>
        /// 转换表按发生时刻升序：取最后一个 ≤ 时点的转换所属类型；
        /// 早于首个转换时用"第一个非 DST 类型"（没有则用类型 0）——
        /// RFC 8536 §3.1 的规则。
        /// </remarks>
        [[nodiscard]] static Int32 OffsetAt(const TzifResult& result, Int64 unixSeconds)
        {
            const UInt32 typeIndex = TypeIndexAt(result, unixSeconds);
            if (typeIndex >= result.Types.Count())
            {
                return 0;
            }
            return result.Types[static_cast<SizeType>(typeIndex)].UtcOffset;
        }

        /// <summary>查询某 Unix 时点的缩写。</summary>
        /// <param name="result">已解析的 TZif。</param>
        /// <param name="unixSeconds">Unix 时点。</param>
        /// <returns>生效类型的指定缩写；无类型可用返回空串。</returns>
        [[nodiscard]] static String DesignationAt(const TzifResult& result, Int64 unixSeconds)
        {
            const UInt32 typeIndex = TypeIndexAt(result, unixSeconds);
            if (typeIndex >= result.Types.Count())
            {
                return String();
            }
            return result.Types[static_cast<SizeType>(typeIndex)].Designation;
        }

        /// <summary>定位某 Unix 时点生效的类型下标。</summary>
        [[nodiscard]] static UInt32 TypeIndexAt(const TzifResult& result, Int64 unixSeconds)
        {
            const SizeType count = result.Transitions.Count();
            if (count == 0)
            {
                return FallbackTypeIndex(result);
            }
            // 最后一个 Occurrence ≤ unixSeconds 的转换（上界的前一个）
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (result.Transitions[middle].Occurrence <= unixSeconds)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            if (low == 0)
            {
                return FallbackTypeIndex(result);  // 早于首个转换
            }
            return result.Transitions[low - 1].TypeIndex;
        }

    private:
        /// <summary>首个非 DST 类型的下标；没有则 0（RFC 8536 §3.1 规则）。</summary>
        [[nodiscard]] static UInt32 FallbackTypeIndex(const TzifResult& result)
        {
            for (SizeType i = 0; i < result.Types.Count(); ++i)
            {
                if (!result.Types[i].IsDst)
                {
                    return static_cast<UInt32>(i);
                }
            }
            return 0;
        }

        /// <summary>偏移区间是否完全在映像内。</summary>
        [[nodiscard]] static bool InRange(Collections::Span<const Byte> image,
                                          UInt64 offset, UInt64 size) noexcept
        {
            return offset <= image.Count() && size <= image.Count() - offset;
        }

        /// <summary>解析一个数据块（v1 32 位 / v2+ 64 位）。</summary>
        /// <param name="image">完整文件字节。</param>
        /// <param name="cursor">输入输出偏移（块起点，结束指向块尾）。</param>
        /// <param name="wide">true = 64 位时间（v2+）。</param>
        /// <param name="result">解析结果容器。</param>
        /// <returns>失败返回 false（Error 已写）。</returns>
        [[nodiscard]] static bool ParseDataBlock(Collections::Span<const Byte> image,
                                                 UInt64& cursor, bool wide,
                                                 TzifResult& result)
        {
            // 头部 6 个大端 u32 计数
            if (!InRange(image, cursor, 24))
            {
                result.Error = String("文件太小，装不下 TZif 计数区");
                return false;
            }
            const UInt32 isUtcCount = Read32(image, cursor);
            const UInt32 isStandardCount = Read32(image, cursor + 4);
            const UInt32 leapCount = Read32(image, cursor + 8);
            const UInt32 timeCount = Read32(image, cursor + 12);
            const UInt32 typeCount = Read32(image, cursor + 16);
            const UInt32 charCount = Read32(image, cursor + 20);
            cursor += 24;

            if (typeCount == 0)
            {
                result.Error = String("typecnt 为 0（TZif 必须至少一个类型）");
                return false;
            }
            if (charCount == 0)
            {
                result.Error = String("charcnt 为 0（TZif 必须至少一个指定名）");
                return false;
            }
            if ((isUtcCount != 0 && isUtcCount != typeCount) ||
                (isStandardCount != 0 && isStandardCount != typeCount))
            {
                result.Error = String("isutcnt/isstdcnt 必须为 0 或 typecnt");
                return false;
            }

            const UInt64 timeSize = wide ? 8u : 4u;
            const UInt64 leapSize = wide ? 12u : 8u;

            // 布局（RFC 8536 §3.2 顺序）：转换时间 → 类型下标 → ttinfo →
            // 指定名 → 闰秒 → standard/wall → UT/local
            const UInt64 transitionsBytes = static_cast<UInt64>(timeCount) * timeSize;
            const UInt64 indicesBytes = static_cast<UInt64>(timeCount);
            const UInt64 typesBytes = static_cast<UInt64>(typeCount) * 6u;
            const UInt64 leapBytes = static_cast<UInt64>(leapCount) * leapSize;
            const UInt64 totalBytes = transitionsBytes + indicesBytes + typesBytes +
                                      static_cast<UInt64>(charCount) + leapBytes +
                                      static_cast<UInt64>(isStandardCount) +
                                      static_cast<UInt64>(isUtcCount);
            if (!InRange(image, cursor, totalBytes))
            {
                result.Error = String("数据块越界");
                return false;
            }

            // 转换时间 + 类型下标
            for (UInt32 i = 0; i < timeCount; ++i)
            {
                const UInt64 timeOffset = cursor + static_cast<UInt64>(i) * timeSize;
                const Int64 occurrence = wide ? Read64Signed(image, timeOffset)
                                              : Read32Signed(image, timeOffset);
                const UInt64 indexOffset = cursor + transitionsBytes + i;
                if (image[static_cast<SizeType>(indexOffset)] >= typeCount)
                {
                    result.Error = String("转换类型下标越界");
                    return false;
                }
                result.Transitions.PushBack(TzifTransition{
                    occurrence,
                    static_cast<UInt32>(image[static_cast<SizeType>(indexOffset)])});
            }

            // ttinfo：utoff s32 / isdst u8 / desigidx u8
            const UInt64 typesBase = cursor + transitionsBytes + indicesBytes;
            const UInt64 charsBase = typesBase + typesBytes;
            for (UInt32 i = 0; i < typeCount; ++i)
            {
                const UInt64 base = typesBase + static_cast<UInt64>(i) * 6u;
                TzifType type;
                type.UtcOffset = Read32Signed(image, base);
                type.IsDst = image[static_cast<SizeType>(base + 4)] != 0;
                const UInt32 desigIndex = static_cast<UInt32>(image[static_cast<SizeType>(base + 5)]);
                if (desigIndex >= charCount)
                {
                    result.Error = String("指定名下标越界");
                    return false;
                }
                type.Designation = ReadDesignation(image, charsBase + desigIndex,
                                                   charsBase + charCount);
                result.Types.PushBack(std::move(type));
            }

            cursor = charsBase + charCount;

            // 闰秒
            for (UInt32 i = 0; i < leapCount; ++i)
            {
                const UInt64 base = cursor + static_cast<UInt64>(i) * leapSize;
                TzifLeapSecond leap;
                leap.Occurrence = wide ? Read64Signed(image, base)
                                       : Read32Signed(image, base);
                leap.Correction = wide ? Read32Signed(image, base + 8)
                                       : Read32Signed(image, base + 4);
                result.LeapSeconds.PushBack(leap);
            }
            cursor += leapBytes;

            // standard/wall 与 UT/local 指示位
            for (UInt32 i = 0; i < isStandardCount; ++i)
            {
                result.Types[static_cast<SizeType>(i)].IsStandard =
                    image[static_cast<SizeType>(cursor + i)] != 0;
            }
            cursor += isStandardCount;
            for (UInt32 i = 0; i < isUtcCount; ++i)
            {
                result.Types[static_cast<SizeType>(i)].IsUt =
                    image[static_cast<SizeType>(cursor + i)] != 0;
            }
            cursor += isUtcCount;
            return true;
        }

        /// <summary>在 [begin, charsEnd) 内读 NUL 结尾指定名（无 NUL 取到边界）。</summary>
        [[nodiscard]] static String ReadDesignation(Collections::Span<const Byte> image,
                                                    UInt64 begin, UInt64 charsEnd)
        {
            if (begin >= charsEnd || !InRange(image, begin, 1))
            {
                return String();
            }
            SizeType length = 0;
            while (begin + static_cast<UInt64>(length) < charsEnd &&
                   InRange(image, begin + static_cast<UInt64>(length), 1) &&
                   image[static_cast<SizeType>(begin) + length] != 0)
            {
                ++length;
            }
            if (length == 0)
            {
                return String();
            }
            return String(reinterpret_cast<const char*>(&image[static_cast<SizeType>(begin)]),
                          static_cast<SizeType>(length));
        }
    };
}  // namespace ASL::Globalization
