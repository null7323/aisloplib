#pragma once

// ============================================================================
//  ASL/Text/GraphemeClusters.h
//  Unicode 字素簇切分（UAX #29 常用子集）与按簇排版
//
//  为什么需要
//  --------------------------------------------------------------------------
//    DisplayWidth.h 按「码点」计宽：👨‍👩‍👧 会被当成 3 个 2 列码点 + 2 个
//    零宽 ZWJ，算成 6 列，而终端实际只显示 2 列；家庭 Emoji、肤色修饰符、
//    国旗（区域指示符对）、键帽、变体选择符都有同样的问题。截断与换行若按
//    码点切，还会把 ZWJ 序列拦腰切断，输出一个破碎的 Emoji。
//
//  支持的簇规则
//  --------------------------------------------------------------------------
//    CRLF 作为一个簇；控制字符 / 换行各自成簇；
//    组合附加符号、变体选择符、Emoji 肤色修饰符、键帽 U+20E3 跟随基底；
//    ZWJ 连接 Extended_Pictographic（家庭 / 职业 / 情侣 Emoji）；
//    区域指示符成对（国旗）；
//    Hangul Jamo 按 L / V / T / LV / LVT 规则组合；
//    其余每个码点一个簇。
//
//  宽度规则
//  --------------------------------------------------------------------------
//    簇宽不是簇内各码点宽度之和：ZWJ 序列 / 带 VS16 的 Emoji / 国旗 / 键帽
//    统一记 2 列；普通簇取簇内第一个有宽度的码点的宽度（组合符号记 0）；
//    控制字符记 0。这样 "e\u0301" 是 1 列、家庭 Emoji 是 2 列、汉字是 2 列。
//
//  说明
//  --------------------------------------------------------------------------
//    这是 UAX #29 的常用子集，未覆盖 Prepend（阿拉伯数字前缀）、
//    SpacingMark、完整的 Indic_Conjunct_Break；对终端排版场景足够。
//    Segment 会分配一次码点数组，热路径请复用结果而不是反复调用 WidthOf。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/StaticVector.h"
#include "../Core/Types.h"
#include "../String.h"
#include "DisplayWidth.h"

#include <vector>

namespace ASL::Text
{
    /// <summary>一个字素簇在字节串中的范围与显示宽度。</summary>
    struct GraphemeCluster
    {
        /// <summary>簇起点（字节下标，含）。</summary>
        SizeType ByteStart = 0;
        /// <summary>簇终点（字节下标，不含）。</summary>
        SizeType ByteEnd = 0;
        /// <summary>该簇的终端显示列数。</summary>
        SizeType Width = 0;
    };

    /// <summary>字素簇切分与按簇排版。</summary>
    class GraphemeClusters final
    {
    private:
        /// <summary>码点缓冲的内联容量（字节数不超过该值时不分配堆）。</summary>
        /// <remarks>
        /// 姓名、短句、UI 标签、单行日志等绝大多数调用都在此范围内，可完全避免堆分配。
        /// 超过该容量时 <c>SmallVector</c> 自动退回堆，行为与之前的容器一致。
        /// </remarks>
        static constexpr SizeType InlineCodePointCapacity = 64;

        /// <summary>解码后的单个码点及其字节范围。</summary>
        struct CodePoint
        {
            /// <summary>码点值。</summary>
            UInt32 Value = 0;
            /// <summary>起点字节下标。</summary>
            SizeType Start = 0;
            /// <summary>终点字节下标（不含）。</summary>
            SizeType End = 0;
        };

        /// <summary>Hangul 音节状态。</summary>
        enum class HangulState : UInt8
        {
            /// <summary>非 Hangul。</summary>
            None,
            /// <summary>L（声母）。</summary>
            L,
            /// <summary>V（韵母）。</summary>
            V,
            /// <summary>T（韵尾）。</summary>
            T,
            /// <summary>LV 预组合音节。</summary>
            Lv,
            /// <summary>LVT 预组合音节。</summary>
            Lvt
        };

        /// <summary>把字节串解码为码点数组。</summary>
        /// <param name="data">字节串。</param>
        /// <param name="length">长度。</param>
        /// <returns>码点数组。</returns>
        [[nodiscard]] static Collections::SmallVector<CodePoint, InlineCodePointCapacity> Decode(
            const char* data, SizeType length)
        {
            Collections::SmallVector<CodePoint, InlineCodePointCapacity> result;
            if (data == nullptr) { return result; }
            // 一次性预留到上界（UTF-8 最短码点 1 字节），避免逐个 push_back 触发多次扩容搬移。
            result.Reserve(length);
            SizeType index = 0;
            while (index < length)
            {
                const SizeType start = index;
                const UInt32 value = CharWidth::DecodeUtf8(data, length, index);
                CodePoint point;
                point.Value = value;
                point.Start = start;
                point.End = index;
                result.PushBack(point);
            }
            return result;
        }

        /// <summary>是否为控制字符或换行。</summary>
        /// <param name="cp">码点。</param>
        /// <returns>是控制字符时 true。</returns>
        [[nodiscard]] static bool IsControl(UInt32 cp) noexcept
        {
            return cp < 0x20 || (cp >= 0x7F && cp < 0xA0) ||
                   cp == 0x2028 || cp == 0x2029;
        }

        /// <summary>是否为跟随前一个码点的 Extend 类。</summary>
        /// <param name="cp">码点。</param>
        /// <returns>应并入当前簇时 true。</returns>
        [[nodiscard]] static bool IsExtend(UInt32 cp) noexcept
        {
            // 快速路径：所有 Extend 范围都在 U+0300 以上，ASCII 与 Latin-1 直接排除。
            // 这条判断让纯 ASCII 文本的逐字符开销从「28 次区间比较」降到 1 次。
            if (cp < 0x0300) { return false; }
            return (cp >= 0x0300 && cp <= 0x036F) ||
                   (cp >= 0x0483 && cp <= 0x0489) ||
                   (cp >= 0x0591 && cp <= 0x05BD) ||
                   (cp >= 0x05BF && cp <= 0x05C7) ||
                   (cp >= 0x0610 && cp <= 0x061A) ||
                   (cp >= 0x064B && cp <= 0x065F) ||
                   (cp >= 0x0670 && cp <= 0x0670) ||
                   (cp >= 0x06D6 && cp <= 0x06ED) ||
                   (cp >= 0x0900 && cp <= 0x0903) ||
                   (cp >= 0x093A && cp <= 0x094F) ||
                   (cp >= 0x0951 && cp <= 0x0957) ||
                   (cp >= 0x1AB0 && cp <= 0x1AFF) ||
                   (cp >= 0x1DC0 && cp <= 0x1DFF) ||
                   (cp >= 0x200C && cp <= 0x200D) ||
                   (cp >= 0x20D0 && cp <= 0x20FF) ||
                   (cp >= 0x2CEF && cp <= 0x2CF1) ||
                   (cp >= 0x2DE0 && cp <= 0x2DFF) ||
                   (cp >= 0x302A && cp <= 0x302F) ||
                   (cp >= 0x3099 && cp <= 0x309A) ||
                   (cp >= 0xFE00 && cp <= 0xFE0F) ||
                   (cp >= 0xFE20 && cp <= 0xFE2F) ||
                   (cp >= 0x1F3FB && cp <= 0x1F3FF) ||
                   (cp >= 0xE0100 && cp <= 0xE01EF) ||
                   cp == 0x20E3 || cp == 0xFF9E || cp == 0xFF9F ||
                   cp == 0xFEFF;
        }

        /// <summary>是否为 Extended_Pictographic（可被 ZWJ 连接的图形码点）。</summary>
        /// <param name="cp">码点。</param>
        /// <returns>是图形 Emoji 时 true。</returns>
        [[nodiscard]] static bool IsExtendedPictographic(UInt32 cp) noexcept
        {
            // 快速路径：绝大多数 Extended_Pictographic 在 U+203C 以上，
            // 纯 ASCII 文本（除 0x00A9/0x00AE 两个版权符号）可直接排除。
            if (cp < 0x00A9) { return false; }
            if ((cp >= 0x1F000 && cp <= 0x1FAFF) ||
                (cp >= 0x1FC00 && cp <= 0x1FFFD) ||
                (cp >= 0x2600 && cp <= 0x27BF) ||
                (cp >= 0x2B00 && cp <= 0x2BFF) ||
                (cp >= 0x2300 && cp <= 0x23FF) ||
                (cp >= 0x25A0 && cp <= 0x25FF) ||
                (cp >= 0x2190 && cp <= 0x21FF) ||
                (cp >= 0x2900 && cp <= 0x297F))
            {
                return true;
            }
            switch (cp)
            {
            case 0x00A9: case 0x00AE: case 0x203C: case 0x2049:
            case 0x2122: case 0x2139: case 0x3030: case 0x303D:
            case 0x3297: case 0x3299:
                return true;
            default:
                return false;
            }
        }

        /// <summary>是否为区域指示符（国旗的一半）。</summary>
        /// <param name="cp">码点。</param>
        /// <returns>是区域指示符时 true。</returns>
        [[nodiscard]] static bool IsRegionalIndicator(UInt32 cp) noexcept
        {
            return cp >= 0x1F1E6 && cp <= 0x1F1FF;
        }

        /// <summary>取码点的 Hangul 类别。</summary>
        /// <param name="cp">码点。</param>
        /// <returns>Hangul 状态。</returns>
        [[nodiscard]] static HangulState HangulOf(UInt32 cp) noexcept
        {
            if ((cp >= 0x1100 && cp <= 0x115F) || (cp >= 0xA960 && cp <= 0xA97C))
            {
                return HangulState::L;
            }
            if ((cp >= 0x1160 && cp <= 0x11A7) || (cp >= 0xD7B0 && cp <= 0xD7C6))
            {
                return HangulState::V;
            }
            if ((cp >= 0x11A8 && cp <= 0x11FF) || (cp >= 0xD7CB && cp <= 0xD7FB))
            {
                return HangulState::T;
            }
            if (cp >= 0xAC00 && cp <= 0xD7A3)
            {
                return ((cp - 0xAC00) % 28) == 0 ? HangulState::Lv : HangulState::Lvt;
            }
            return HangulState::None;
        }

        /// <summary>Hangul 状态能否继续吞并下一个 Jamo。</summary>
        /// <param name="current">当前状态。</param>
        /// <param name="next">下一个码点的状态。</param>
        /// <returns>应并入同一簇时 true。</returns>
        [[nodiscard]] static bool CanFollowHangul(HangulState current,
                                                  HangulState next) noexcept
        {
            switch (current)
            {
            case HangulState::L:
                return next == HangulState::L || next == HangulState::V ||
                       next == HangulState::Lv || next == HangulState::Lvt;
            case HangulState::V:
            case HangulState::Lv:
                return next == HangulState::V || next == HangulState::T;
            case HangulState::T:
            case HangulState::Lvt:
                return next == HangulState::T;
            default:
                return false;
            }
        }

        /// <summary>计算一个簇的显示宽度。</summary>
        /// <param name="points">码点数组。</param>
        /// <param name="first">簇起点下标。</param>
        /// <param name="last">簇终点下标（不含）。</param>
        /// <returns>列数。</returns>
        [[nodiscard]] static SizeType ClusterWidth(
            const Collections::SmallVector<CodePoint, InlineCodePointCapacity>& points,
            SizeType first, SizeType last) noexcept
        {
            if (first >= last) { return 0; }
            if (IsControl(points[first].Value)) { return 0; }
            bool hasZwj = false;
            bool hasVs16 = false;
            bool hasModifier = false;
            bool hasKeycap = false;
            SizeType regionalCount = 0;
            SizeType firstWidth = 0;
            for (SizeType i = first; i < last; ++i)
            {
                const UInt32 cp = points[i].Value;
                if (cp == 0x200D) { hasZwj = true; }
                if (cp == 0xFE0F) { hasVs16 = true; }
                if (cp >= 0x1F3FB && cp <= 0x1F3FF) { hasModifier = true; }
                if (cp == 0x20E3) { hasKeycap = true; }
                if (IsRegionalIndicator(cp)) { ++regionalCount; }
                const SizeType width = CharWidth::Of(cp);
                if (width > 0 && firstWidth == 0) { firstWidth = width; }
            }
            if (regionalCount >= 2) { return 2; }
            if (hasKeycap) { return 2; }
            const bool startsWithPicture = IsExtendedPictographic(points[first].Value) ||
                                           IsRegionalIndicator(points[first].Value);
            if ((hasZwj || hasVs16 || hasModifier) && startsWithPicture) { return 2; }
            return firstWidth;
        }

        /// <summary>只数簇个数，不保存任何簇数据。</summary>
        struct CountSink
        {
            /// <summary>已数到的簇个数。</summary>
            SizeType Count = 0;
            /// <summary>累计显示宽度（此处不使用）。</summary>
            /// <summary>累计显示宽度（此处不使用）。</summary>
            SizeType Width = 0;
            /// <summary>是否已决定停止扫描（此类永不停止）。</summary>
            bool Stopped = false;
            /// <summary>记录一个簇。</summary>
            /// <param name="start">簇起点的字节下标。</param>
            /// <param name="end">簇终点的字节下标（不含）。</param>
            /// <param name="width">簇的显示列数。</param>
            void Accept(SizeType start, SizeType end, SizeType width) noexcept
            {
                (void)start;
                (void)end;
                (void)width;
                ++Count;
            }
        };

        /// <summary>只累加显示宽度，不保存任何簇数据。</summary>
        struct WidthSink
        {
            /// <summary>已数到的簇个数（此处不使用）。</summary>
            SizeType Count = 0;
            /// <summary>累计显示宽度。</summary>
            SizeType Width = 0;
            /// <summary>是否已决定停止扫描（此类永不停止）。</summary>
            bool Stopped = false;

            /// <summary>累加一个簇的宽度。</summary>
            /// <param name="start">簇起点的字节下标。</param>
            /// <param name="end">簇终点的字节下标（不含）。</param>
            /// <param name="width">簇的显示列数。</param>
            void Accept(SizeType start, SizeType end, SizeType width) noexcept
            {
                (void)start;
                (void)end;
                Width += width;
            }
        };

        /// <summary>按显示宽度截断时的接收器：遇到越界即停止。</summary>
        struct TruncateSink
        {
            /// <summary>允许的最大列数。</summary>
            SizeType MaxWidth = 0;
            /// <summary>已累加的列数。</summary>
            SizeType Width = 0;
            /// <summary>最后一个完整落入的簇的终点字节下标。</summary>
            SizeType Cut = 0;
            /// <summary>是否已决定停止扫描。</summary>
            bool Stopped = false;

            /// <summary>尝试接纳一个簇，越界时置 <c>Stopped</c>。</summary>
            /// <param name="start">簇起点的字节下标。</param>
            /// <param name="end">簇终点的字节下标（不含）。</param>
            /// <param name="width">簇的显示列数。</param>
            void Accept(SizeType start, SizeType end, SizeType width) noexcept
            {
                (void)start;
                if (Width + width > MaxWidth)
                {
                    Stopped = true;
                    return;
                }
                Width += width;
                Cut = end;
            }
        };

        /// <summary>把簇追加到列表的接收器。</summary>
        struct SegmentSink
        {
            /// <summary>输出列表。</summary>
            Collections::List<GraphemeCluster>* Output = nullptr;
            /// <summary>是否已决定停止扫描（此类永不停止）。</summary>
            bool Stopped = false;

            /// <summary>追加一个簇。</summary>
            /// <param name="start">簇起点的字节下标。</param>
            /// <param name="end">簇终点的字节下标（不含）。</param>
            /// <param name="width">簇的显示列数。</param>
            void Accept(SizeType start, SizeType end, SizeType width)
            {
                GraphemeCluster cluster;
                cluster.ByteStart = start;
                cluster.ByteEnd = end;
                cluster.Width = width;
                Output->Add(cluster);
            }
        };

        /// <summary>按 UAX #29 常用子集遍历字素簇，逐个交给接收器。</summary>
        /// <param name="points">已解码的码点序列。</param>
        /// <param name="sink">接收器；按值传入，结果通过引用回写。</param>
        /// <returns>接收器最终状态。</returns>
        /// <remarks>
        /// 簇切分规则只写一遍，<c>Segment</c> / <c>Count</c> / <c>WidthOf</c> / <c>Truncate</c>
        /// 共用它。标量接口因此不必分配簇数组，避免「只要一个数却建整张表」。
        /// </remarks>
        template <typename SinkType>
        [[nodiscard]] static SinkType ScanClusters(
            const Collections::SmallVector<CodePoint, InlineCodePointCapacity>& points,
            SinkType sink)
        {
            const SizeType count = points.Count();
            SizeType i = 0;
            while (i < count)
            {
                SizeType j = i + 1;
                const UInt32 first = points[i].Value;
                if (first == '\r' && j < count && points[j].Value == '\n')
                {
                    ++j;
                }
                else if (!IsControl(first))
                {
                    // 快速路径：可打印 ASCII 后面紧跟着可打印 ASCII、且用不到带宽度的
                    // ZWJ/VS16/肤色修饰符/keycap 时，两个码点必然分属两簇。
                    // 纯 ASCII 行（日志、标识符、英文姓名）走这里，每簇只花几次比较。
                    if (first >= 0x20 && first < 0x7F && j < count)
                    {
                        const UInt32 next = points[j].Value;
                        if (next >= 0x20 && next < 0x7F)
                        {
                            sink.Accept(points[i].Start, points[i].End,
                                        ClusterWidth(points, i, j));
                            if (sink.Stopped) { return sink; }
                            i = j;
                            continue;
                        }
                    }
                    {
                    HangulState hangul = HangulOf(first);
                    if (IsRegionalIndicator(first) && j < count &&
                        IsRegionalIndicator(points[j].Value))
                    {
                        ++j;                       // 区域指示符成对
                    }
                    // 遇到 ZWJ 时置 expectPicture，让「ZWJ + 图形码点」成对并入；
                    // 不能简单地把后续 Extend 全吞掉——家庭 Emoji 里
                    // 第二个 ZWJ 会被当成 Extend 吃掉，序列就断成两簇了。
                    bool expectPicture = false;
                    bool zwjLeftIsPicture = IsExtendedPictographic(first);
                    while (j < count)
                    {
                        const UInt32 cp = points[j].Value;
                        if (cp == 0x200D)
                        {
                            if (!zwjLeftIsPicture) { break; }
                            ++j;
                            expectPicture = true;
                            continue;
                        }
                        if (expectPicture)
                        {
                            expectPicture = false;
                            if (!IsExtendedPictographic(cp))
                            {
                                break;              // 仅 Extended_Pictographic 可接在 ZWJ 后
                            }
                            zwjLeftIsPicture = true;
                            ++j;
                            while (j < count && IsExtend(points[j].Value) &&
                                   points[j].Value != 0x200D)
                            {
                                ++j;
                            }
                            continue;
                        }
                        const HangulState nextHangul = HangulOf(cp);
                        if (hangul != HangulState::None && nextHangul != HangulState::None &&
                            CanFollowHangul(hangul, nextHangul))
                        {
                            hangul = nextHangul;
                            ++j;
                            continue;
                        }
                        if (IsExtend(cp)) { ++j; continue; }
                        break;
                    }
                    }
                }
                sink.Accept(points[i].Start, points[j - 1].End, ClusterWidth(points, i, j));
                if (sink.Stopped) { return sink; }
                i = j;
            }
            return sink;
        }

    public:
        /// <summary>把字节串切成字素簇（含范围与宽度）。</summary>
        /// <param name="data">字节串（UTF-8）。</param>
        /// <param name="length">长度。</param>
        /// <returns>簇列表；空串返回空列表。</returns>
        [[nodiscard]] static Collections::List<GraphemeCluster> Segment(const char* data,
                                                                        SizeType length)
        {
            const Collections::SmallVector<CodePoint, InlineCodePointCapacity> points =
                Decode(data, length);
            Collections::List<GraphemeCluster> result;
            result.Reserve(points.Count());
            SegmentSink sink;
            sink.Output = &result;
            (void)ScanClusters(points, sink);
            return result;
        }

        /// <summary>把字符串切成字素簇。</summary>
        /// <param name="text">文本。</param>
        /// <returns>簇列表。</returns>
        [[nodiscard]] static Collections::List<GraphemeCluster> Segment(const String& text)
        {
            return Segment(text.Data(), text.Length());
        }

        /// <summary>按字素簇切分文本（每个元素是一个完整簇）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>簇文本列表。</returns>
        [[nodiscard]] static Collections::List<String> Split(const String& text)
        {
            const Collections::List<GraphemeCluster> clusters = Segment(text);
            Collections::List<String> result;
            for (SizeType i = 0; i < clusters.Count(); ++i)
            {
                const GraphemeCluster& cluster = clusters[i];
                result.Add(text.SubString(cluster.ByteStart,
                                          cluster.ByteEnd - cluster.ByteStart));
            }
            return result;
        }

        /// <summary>字素簇个数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>簇个数。</returns>
        [[nodiscard]] static SizeType Count(const String& text)
        {
            const Collections::SmallVector<CodePoint, InlineCodePointCapacity> points =
                Decode(text.Data(), text.Length());
            return ScanClusters(points, CountSink{}).Count;
        }

        /// <summary>字素簇个数。</summary>
        /// <param name="data">字节串（UTF-8）。</param>
        /// <param name="length">长度。</param>
        /// <returns>簇个数。</returns>
        [[nodiscard]] static SizeType Count(const char* data, SizeType length)
        {
            const Collections::SmallVector<CodePoint, InlineCodePointCapacity> points =
                Decode(data, length);
            return ScanClusters(points, CountSink{}).Count;
        }

        /// <summary>按字素簇计算显示列数（修正 ZWJ Emoji 高估）。</summary>
        /// <param name="data">字节串（UTF-8）。</param>
        /// <param name="length">长度。</param>
        /// <returns>列数。</returns>
        [[nodiscard]] static SizeType WidthOf(const char* data, SizeType length)
        {
            const Collections::SmallVector<CodePoint, InlineCodePointCapacity> points =
                Decode(data, length);
            return ScanClusters(points, WidthSink{}).Width;
        }

        /// <summary>按字素簇计算显示列数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>列数。</returns>
        [[nodiscard]] static SizeType WidthOf(const String& text)
        {
            return WidthOf(text.Data(), text.Length());
        }

        /// <summary>按显示宽度截断，保证不切断字素簇。</summary>
        /// <param name="text">文本。</param>
        /// <param name="maxWidth">最大列数。</param>
        /// <returns>截断后的文本。</returns>
        [[nodiscard]] static String Truncate(const String& text, SizeType maxWidth)
        {
            const Collections::SmallVector<CodePoint, InlineCodePointCapacity> points =
                Decode(text.Data(), text.Length());
            TruncateSink sink;
            sink.MaxWidth = maxWidth;
            const TruncateSink outcome = ScanClusters(points, sink);
            return outcome.Cut == 0 ? String() : text.SubString(0, outcome.Cut);
        }

        /// <summary>按字素簇反转文本（不拆散组合符号与 Emoji 序列）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>反转后的文本。</returns>
        [[nodiscard]] static String Reverse(const String& text)
        {
            const Collections::List<String> clusters = Split(text);
            String result;
            for (SizeType i = clusters.Count(); i > 0; --i)
            {
                result.Append(clusters[i - 1]);
            }
            return result;
        }
    };
}
