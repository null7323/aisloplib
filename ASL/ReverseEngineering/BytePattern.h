#pragma once

// ============================================================================
//  ASL/ReverseEngineering/BytePattern.h
//  字节签名扫描：通配符 / 掩码 / 多模式编译匹配
//
//  为什么单独开一个模块
//  --------------------------------------------------------------------------
//  逆向工程里最基础的一步是「在一段二进制里找到某条已知的字节序列」。
//  本库已有的设施都不做这件事：
//    * `IO/HexDump.h` 只负责**打印**字节，不比对；
//    * `Text/GlobMatcher.h` 工作在字符层，`?` 与 `*` 的语义是
//      「任意一个字符」「任意长度字符串」，与「任意一个字节」并不相同 ——
//      用 glob 去匹配二进制还会在遇到 0x00 时提前截断；
//    * `Algorithms/Search.h` 的 `Find` 是精确子串匹配，没有通配符；
//    * `Reflection/Metadata/PeImage.h` 只解析头部，不做模式搜索。
//
//  于是这里重新写一套面向**二进制**的扫描器。
//
//  通配符的两种表示
//  --------------------------------------------------------------------------
//  两者都支持，因为逆向工具链里两种写法都很常见：
//    * **签名文本**：`"48 8B 05 ?? ?? ?? ??"`、`"48 8b 05 ? ? ? ？"`、
//      也接受 IDA 的 `"48 8B 05 ? ? ? ?"` 与连续的 `"488B05????"`。
//      `??` / `?` / `**` 都表示「任意字节」。
//    * **掩码对**：直接给 `bytes` 与 `mask` 两个等长数组，
//      `mask[i] != 0` 的位才参与比较。这是给「只关心低 4 位」这类
//      非整字节模糊度留的出口 —— 但注意：**本模块只支持整字节粒度 + 按位掩码**，
//      不支持「某个半字节任意」之外的更细粒度表达式。
//
//  为什么签名解析要返回错误而不是抛异常
//  --------------------------------------------------------------------------
//  签名通常来自配置文件或命令行，写错是**常态**而不是异常状态。
//  解析失败时返回 `false` 并带上出错的字符位置，比抛异常更便于
//  在工具里直接报「你第 7 个字节写错了」。
//
//  搜索的复杂度
//  --------------------------------------------------------------------------
//  单模式用「首字节 / 首个固定字节」做锚点跳过，最坏 O(n·m)，
//  平均接近 O(n / m + m)。多模式用**首字节桶**分派：先按模式的第一个
//  固定字节分组，扫描时只在对应桶里逐个比较 —— 这样一次遍历能同时
//  找所有模式，而不是每个模式各扫一遍。
//
//  匹配结果的顺序
//  --------------------------------------------------------------------------
//  `ScanAll` 严格按**出现位置的升序**返回，同一起点上多个模式命中时
//  按模式下标升序。这个约定必须写死：签名扫描的调用方普遍只想要
//  「最靠前的那个」，若顺序不稳定，同一份二进制在不同实现上会给出
//  不同结论，而两份结论**看起来**都「找到了」。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::ReverseEngineering
{
    /// <summary>无效下标常量（命名空间级，供各结构体与类共用）。</summary>
    inline constexpr SizeType PatternNPos = static_cast<SizeType>(-1);

    /// <summary>编译后的字节模式：用于快速重复扫描。</summary>
    /// <remarks>
    /// 编译后把「固定字节」与「掩码」拆成两张等长数组，
    /// 匹配时只比较 mask 非 0 的位置。这样连「哪几位要比较」的分支
    /// 都被提到循环外，扫描内层只有一个比较。
    /// </remarks>
    struct CompiledPattern final
    {
        /// <summary>模式长度（字节）。</summary>
        SizeType Length = 0;

        /// <summary>期望字节值；与 <c>Mask</c> 逐位相与后比较。</summary>
        Collections::List<Byte> Values;

        /// <summary>掩码；0 表示该字节任意，0xFF 表示必须精确相等。</summary>
        Collections::List<Byte> Mask;

        /// <summary>第一个固定字节的位置；没有固定字节时等于 <c>Length</c>。</summary>
        SizeType AnchorIndex = 0;

        /// <summary>第一个固定字节的期望值。</summary>
        Byte AnchorValue = 0;

        /// <summary>全部字节都可任意时仍要求长度匹配。</summary>
        [[nodiscard]] bool HasAnchor() const noexcept { return AnchorIndex < Length; }
    };

    /// <summary>一次匹配命中。</summary>
    struct PatternMatch final
    {
        /// <summary>命中位置（相对于被扫描缓冲区的起始）。</summary>
        SizeType Offset = 0;

        /// <summary>命中的模式下标（多模式扫描时用于区分）。</summary>
        SizeType PatternIndex = 0;
    };

    /// <summary>签名解析结果。</summary>
    struct PatternParseResult final
    {
        /// <summary>是否解析成功。</summary>
        bool Valid = false;

        /// <summary>解析出的编译模式。</summary>
        CompiledPattern Pattern;

        /// <summary>出错时的字符位置（从 0 开始）；成功时为 <c>NPos</c>。</summary>
        SizeType ErrorOffset = PatternNPos;

        /// <summary>出错说明。</summary>
        String Error;
    };

    /// <summary>
    /// 二进制字节签名扫描器。
    /// </summary>
    /// <remarks>
    /// 全部函数静态、无状态、可并发调用。不读文件、不抛异常。
    ///
    /// 支持三种签名写法，都表示同一个意思（0x48 0x8B 然后两个任意字节）：
    /// <code>
    ///   "48 8B ?? ??"      双问号（IDA / x64dbg 常用）
    ///   "48 8B ? ?"        单问号
    ///   "488B????"         无分隔符的紧凑写法
    /// </code>
    /// 十六进制大小写不限。
    /// </remarks>
    class BytePatternScanner final
    {
    public:
        /// <summary>无效下标。</summary>
        static constexpr SizeType NPos = PatternNPos;

        /// <summary>禁止实例化。</summary>
        BytePatternScanner() = delete;

        // ------------------------------------------------------------------
        //  签名解析
        // ------------------------------------------------------------------

        /// <summary>把一个签名文本解析成可复用的编译模式。</summary>
        /// <param name="signature">签名文本，例如 <c>"48 8B 05 ?? ?? ?? ??"</c>。</param>
        /// <param name="result">输出：解析结果与错误位置。</param>
        /// <returns>解析成功返回 true。</returns>
        /// <remarks>
        /// 接受的字符集合只有：十六进制数字、空白、<c>?</c>、<c>*</c>。
        /// 其它字符会让解析在该处失败并报出偏移，而不是被静默跳过 ——
        /// 静默跳过会把 <c>"48 8B 0x05"</c>（把 <c>0x</c> 当成十六进制）
        /// 解析成一个**看起来正常**的模式，然后永远扫不到东西。
        ///
        /// 空签名被拒绝：长度为 0 的模式会在任意位置「匹配成功」，
        /// 让调用方拿到一片虚假的命中。
        /// </remarks>
        [[nodiscard]] static bool TryParse(StringView signature, PatternParseResult& result)
        {
            result.Valid = false;
            result.Pattern.Values.Clear();
            result.Pattern.Mask.Clear();
            result.Pattern.Length = 0;
            result.Pattern.AnchorIndex = 0;
            result.Pattern.AnchorValue = 0;
            result.ErrorOffset = NPos;
            result.Error.Clear();
            return ParseTokens(signature, result);
        }

        /// <summary>直接用「值数组 + 掩码数组」构造编译模式。</summary>
        /// <param name="values">期望字节值。</param>
        /// <param name="mask">
        /// 等长掩码；<c>0xFF</c> 精确比较、<c>0x00</c> 任意。
        /// 中间值表示按位比较（例如 <c>0xF0</c> 只比较高 4 位）。
        /// </param>
        /// <param name="pattern">输出：编译模式。</param>
        /// <returns>长度一致且非空返回 true。</returns>
        /// <remarks>
        /// 这是给「半字节有效」这类精细模糊度留的入口。
        /// 掩码中间值必须被真正支持：把它当成布尔（非 0 即要求相等）会让
        /// <c>0xF0</c> 掩码退化成 <c>0xFF</c>，从而漏掉所有低半字节不同的匹配。
        /// </remarks>
        [[nodiscard]] static bool TryCompileMasked(const Collections::List<Byte>& values,
                                                  const Collections::List<Byte>& mask,
                                                  CompiledPattern& pattern)
        {
            pattern.Values.Clear();
            pattern.Mask.Clear();
            pattern.Length = 0;
            pattern.AnchorIndex = 0;
            pattern.AnchorValue = 0;
            if (values.IsEmpty() || values.Count() != mask.Count())
            {
                return false;
            }
            pattern.Length = values.Count();
            pattern.Values.Reserve(values.Count());
            pattern.Mask.Reserve(mask.Count());
            for (SizeType index = 0; index < values.Count(); ++index)
            {
                pattern.Values.Add(values[index]);
                pattern.Mask.Add(mask[index]);
            }
            FindAnchor(pattern);
            return true;
        }

        // ------------------------------------------------------------------
        //  单模式扫描
        // ------------------------------------------------------------------

        /// <summary>找到第一个与模式匹配的位置。</summary>
        /// <param name="data">被扫描的字节。</param>
        /// <param name="pattern">已编译的模式。</param>
        /// <returns>命中的偏移；未找到返回 <c>NPos</c>。</returns>
        /// <remarks>按偏移升序返回第一个，等价于 <c>ScanAll(...)[0]</c>。</remarks>
        [[nodiscard]] static SizeType FindFirst(Collections::Span<const Byte> data,
                                               const CompiledPattern& pattern)
        {
            if (pattern.Length == 0 || data.Count() < pattern.Length)
            {
                return NPos;
            }
            const SizeType last = data.Count() - pattern.Length;
            if (!pattern.HasAnchor())
            {
                // 全通配：长度够就算命中，位置 0
                return 0;
            }
            const SizeType anchor = pattern.AnchorIndex;
            const Byte expected = pattern.AnchorValue;
            for (SizeType start = 0; start <= last; ++start)
            {
                if ((data[start + anchor] & pattern.Mask[anchor]) !=
                    (expected & pattern.Mask[anchor]))
                {
                    continue;
                }
                if (MatchesAt(data, start, pattern))
                {
                    return start;
                }
            }
            return NPos;
        }

        /// <summary>找到全部匹配位置（升序、允许重叠）。</summary>
        /// <param name="data">被扫描的字节。</param>
        /// <param name="pattern">已编译的模式。</param>
        /// <param name="matches">输出：全部命中偏移，升序。</param>
        /// <returns>至少命中一次返回 true。</returns>
        /// <remarks>
        /// **允许重叠**：模式 <c>"AA AA"</c> 在 <c>"AA AA AA"</c> 上返回
        /// {0, 1} 而不是 {0}。重叠命中在逆向里常常是需要的
        /// （例如找重复的指令前缀），因此不做去重；若调用方只想要互不重叠的
        /// 结果，自己在拿到列表后过滤即可。
        /// </remarks>
        [[nodiscard]] static bool ScanAll(Collections::Span<const Byte> data,
                                          const CompiledPattern& pattern,
                                          Collections::List<SizeType>& matches)
        {
            matches.Clear();
            if (pattern.Length == 0 || data.Count() < pattern.Length)
            {
                return false;
            }
            const SizeType last = data.Count() - pattern.Length;
            for (SizeType start = 0; start <= last; ++start)
            {
                if (MatchesAt(data, start, pattern))
                {
                    matches.Add(start);
                }
            }
            return !matches.IsEmpty();
        }

        // ------------------------------------------------------------------
        //  多模式扫描
        // ------------------------------------------------------------------

        /// <summary>一次遍历同时匹配多个模式，结果按偏移升序。</summary>
        /// <param name="data">被扫描的字节。</param>
        /// <param name="patterns">已编译的模式集合。</param>
        /// <param name="matches">输出：命中列表，先按偏移升序、再按模式下标升序。</param>
        /// <returns>至少命中一次返回 true。</returns>
        /// <remarks>
        /// 用「首固定字节」建 256 个桶。扫描到位置 <c>p</c> 时，
        /// 只看 `data[p]` 对应的桶 —— 桶里是「锚点恰好等于该字节」的模式。
        /// 没有固定字节的模式（全通配）单独放在一组，每个位置都要试。
        ///
        /// 这个索引只有在**有锚点**的模式上才有意义。若把所有模式都塞进
        /// 「每个位置都试」的慢路径，功能上没错，但多模式扫描就退化成
        /// 「每个位置 × 每个模式」，与逐个 `ScanAll` 没有区别 —— 那这个
        /// API 就失去了存在理由。
        /// </remarks>
        [[nodiscard]] static bool ScanMultiple(Collections::Span<const Byte> data,
                                               const Collections::List<CompiledPattern>& patterns,
                                               Collections::List<PatternMatch>& matches)
        {
            matches.Clear();
            if (patterns.IsEmpty() || data.IsEmpty())
            {
                return false;
            }
            // 建桶：buckets[byte] = 锚点值为 byte 的模式下标
            Collections::List<Collections::List<SizeType>> buckets;
            buckets.Resize(256);
            Collections::List<SizeType> anchorless;
            for (SizeType index = 0; index < patterns.Count(); ++index)
            {
                const CompiledPattern& pattern = patterns[index];
                if (pattern.Length == 0)
                {
                    continue;
                }
                if (!pattern.HasAnchor())
                {
                    anchorless.Add(index);
                    continue;
                }
                // 锚点值按掩码可以对应多个字节：把 256 个可能值里匹配的都放进去
                const Byte expected = pattern.AnchorValue;
                const Byte mask = pattern.Mask[pattern.AnchorIndex];
                for (SizeType candidate = 0; candidate < 256; ++candidate)
                {
                    if ((static_cast<Byte>(candidate) & mask) == (expected & mask))
                    {
                        buckets[candidate].Add(index);
                    }
                }
            }

            const SizeType length = data.Count();
            for (SizeType position = 0; position < length; ++position)
            {
                const Collections::List<SizeType>& bucket =
                    buckets[static_cast<SizeType>(data[position])];
                for (SizeType slot = 0; slot < bucket.Count(); ++slot)
                {
                    const SizeType index = bucket[slot];
                    const CompiledPattern& pattern = patterns[index];
                    // 锚点必须落在 position 上才能命中
                    const SizeType anchor = pattern.AnchorIndex;
                    if (position < anchor)
                    {
                        continue;
                    }
                    const SizeType start = position - anchor;
                    if (start + pattern.Length > length)
                    {
                        continue;
                    }
                    if (MatchesAt(data, start, pattern))
                    {
                        PatternMatch hit;
                        hit.Offset = start;
                        hit.PatternIndex = index;
                        matches.Add(hit);
                    }
                }
                for (SizeType slot = 0; slot < anchorless.Count(); ++slot)
                {
                    const SizeType index = anchorless[slot];
                    const CompiledPattern& pattern = patterns[index];
                    if (position + pattern.Length > length)
                    {
                        continue;
                    }
                    if (MatchesAt(data, position, pattern))
                    {
                        PatternMatch hit;
                        hit.Offset = position;
                        hit.PatternIndex = index;
                        matches.Add(hit);
                    }
                }
            }
            SortMatches(matches);
            return !matches.IsEmpty();
        }

        // ------------------------------------------------------------------
        //  辅助
        // ------------------------------------------------------------------

        /// <summary>判定模式是否在指定位置匹配。</summary>
        /// <param name="data">被扫描的字节。</param>
        /// <param name="start">候选起点（调用方保证 <c>start + Length</c> 不越界）。</param>
        /// <param name="pattern">已编译的模式。</param>
        /// <returns>匹配返回 true。</returns>
        /// <remarks>
        /// 逐字节按掩码比较：<c>(data &amp; mask) == (value &amp; mask)</c>。
        /// 注意右边也要与 mask 相与 —— 只对左边相与会让未定义位参与比较，
        /// 从而把「掩码允许差异」的字节判成不匹配。
        /// </remarks>
        [[nodiscard]] static bool MatchesAt(Collections::Span<const Byte> data, SizeType start,
                                            const CompiledPattern& pattern)
        {
            for (SizeType index = 0; index < pattern.Length; ++index)
            {
                const Byte mask = pattern.Mask[index];
                if (mask == 0)
                {
                    continue;
                }
                if ((data[start + index] & mask) != (pattern.Values[index] & mask))
                {
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>找出第一个固定字节作为锚点。</summary>
        /// <param name="pattern">待补全锚点信息的模式。</param>
        /// <remarks>
        /// 优先选掩码为 0xFF 的字节：锚点越「确定」，扫描时被跳过的位置越多。
        /// 没有全确定字节时退而求其次，选第一个掩码非 0 的字节。
        /// 全部字节都任意时 <c>AnchorIndex == Length</c>，表示没有锚点。
        /// </remarks>
        static void FindAnchor(CompiledPattern& pattern)
        {
            pattern.AnchorIndex = pattern.Length;
            pattern.AnchorValue = 0;
            // 第一优先：完全确定的字节
            for (SizeType index = 0; index < pattern.Length; ++index)
            {
                if (pattern.Mask[index] == static_cast<Byte>(0xFF))
                {
                    pattern.AnchorIndex = index;
                    pattern.AnchorValue = pattern.Values[index];
                    return;
                }
            }
            // 第二优先：任意一个掩码非 0 的字节
            for (SizeType index = 0; index < pattern.Length; ++index)
            {
                if (pattern.Mask[index] != 0)
                {
                    pattern.AnchorIndex = index;
                    pattern.AnchorValue = pattern.Values[index];
                    return;
                }
            }
        }

        /// <summary>按 (偏移, 模式下标) 升序排序命中列表。</summary>
        /// <param name="matches">待排序的命中列表。</param>
        /// <remarks>
        /// 用插入排序而不是 `List::Sort`：命中数通常很小（几十），
        /// 而插入排序在部分有序（扫描天然接近有序）时接近线性。
        /// </remarks>
        static void SortMatches(Collections::List<PatternMatch>& matches)
        {
            for (SizeType index = 1; index < matches.Count(); ++index)
            {
                const PatternMatch key = matches[index];
                SizeType position = index;
                while (position > 0)
                {
                    const PatternMatch& previous = matches[position - 1];
                    const bool ordered = previous.Offset < key.Offset ||
                                         (previous.Offset == key.Offset &&
                                          previous.PatternIndex <= key.PatternIndex);
                    if (ordered)
                    {
                        break;
                    }
                    matches[position] = previous;
                    --position;
                }
                matches[position] = key;
            }
        }

        /// <summary>判定是否为空白字符。</summary>
        /// <param name="value">待判定的字符。</param>
        /// <returns>空白返回 true。</returns>
        [[nodiscard]] static bool IsSpace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n';
        }

        /// <summary>把一个十六进制字符转成 0..15；非法返回 -1。</summary>
        /// <param name="value">待转换的字符。</param>
        /// <returns>0..15，或 -1。</returns>
        /// <remarks>
        /// 只接受 ASCII 的 0-9 / a-f / A-F。
        /// 不接受 <c>0x</c> 前缀，也不接受全角字符 —— 这些在签名文本里
        /// 一律当非法输入报出位置，而不是猜测调用方的意图。
        /// </remarks>
        [[nodiscard]] static int HexNibble(char value) noexcept
        {
            if (value >= '0' && value <= '9')
            {
                return value - '0';
            }
            if (value >= 'a' && value <= 'f')
            {
                return value - 'a' + 10;
            }
            if (value >= 'A' && value <= 'F')
            {
                return value - 'A' + 10;
            }
            return -1;
        }

        /// <summary>把签名文本切成 token 再解析（统一处理两种写法）。</summary>
        /// <param name="signature">签名文本。</param>
        /// <param name="result">输出：解析结果。</param>
        /// <returns>解析成功返回 true。</returns>
        /// <remarks>
        /// 分词规则：
        /// <list type="bullet">
        /// <item>含空白 → 每个空白分隔的 token 是一个字节（<c>"?"</c> / <c>"??"</c> / 两位十六进制）；</item>
        /// <item>不含空白 → 每两位十六进制是一个字节，<c>?</c> / <c>*</c> 各占一个字节。</item>
        /// </list>
        /// </remarks>
        [[nodiscard]] static bool ParseTokens(StringView signature, PatternParseResult& result)
        {
            const SizeType length = signature.Length();
            if (length == 0)
            {
                result.Error = String("签名不能为空");
                result.ErrorOffset = 0;
                return false;
            }
            bool hasSpace = false;
            for (SizeType scan = 0; scan < length; ++scan)
            {
                if (IsSpace(signature[scan]))
                {
                    hasSpace = true;
                    break;
                }
            }

            if (hasSpace)
            {
                SizeType scan = 0;
                while (scan < length)
                {
                    while (scan < length && IsSpace(signature[scan]))
                    {
                        ++scan;
                    }
                    if (scan >= length)
                    {
                        break;
                    }
                    const SizeType tokenStart = scan;
                    bool wildcard = false;
                    int digits = 0;
                    Byte value = 0;
                    while (scan < length && !IsSpace(signature[scan]))
                    {
                        const char character = signature[scan];
                        if (character == '?' || character == '*')
                        {
                            wildcard = true;
                            ++scan;
                            continue;
                        }
                        const int nibble = HexNibble(character);
                        if (nibble < 0)
                        {
                            result.ErrorOffset = scan;
                            result.Error = String("签名中出现非法字符");
                            return false;
                        }
                        value = static_cast<Byte>((value << 4) | nibble);
                        ++digits;
                        if (digits > 2)
                        {
                            result.ErrorOffset = tokenStart;
                            result.Error = String("单个字节超过两位十六进制");
                            return false;
                        }
                        ++scan;
                    }
                    if (wildcard && digits != 0)
                    {
                        result.ErrorOffset = tokenStart;
                        result.Error = String("同一字节内不能混用通配符与十六进制");
                        return false;
                    }
                    if (wildcard)
                    {
                        result.Pattern.Values.Add(0);
                        result.Pattern.Mask.Add(0);
                        continue;
                    }
                    if (digits == 0)
                    {
                        result.ErrorOffset = tokenStart;
                        result.Error = String("空的字节 token");
                        return false;
                    }
                    // 允许 `"8"` 这种一位写法，按 0x08 解释
                    result.Pattern.Values.Add(value);
                    result.Pattern.Mask.Add(static_cast<Byte>(0xFF));
                }
            }
            else
            {
                SizeType scan = 0;
                while (scan < length)
                {
                    const char character = signature[scan];
                    if (character == '?' || character == '*')
                    {
                        // 紧凑写法里通配符必须成对出现：`??` 是一个整字节。
                        // 若把单个 '?' 也当成一个字节，`"488B????"` 会被解析成
                        // 6 字节（48 8B ? ? ? ?），而它的本意是 4 字节
                        // （48 8B ?? ??）—— 多出来的两个通配字节会让签名
                        // 悄悄变成「更长、更宽松」的模式，进而匹配到不该匹配的位置，
                        // 或者因为长度不对而完全扫不到。
                        if (scan + 1 >= length ||
                            (signature[scan + 1] != '?' && signature[scan + 1] != '*'))
                        {
                            result.ErrorOffset = scan;
                            result.Error = String("紧凑签名的通配符必须成对出现（?? 表示一个字节）");
                            return false;
                        }
                        result.Pattern.Values.Add(0);
                        result.Pattern.Mask.Add(0);
                        scan += 2;
                        continue;
                    }
                    const int high = HexNibble(character);
                    if (high < 0)
                    {
                        result.ErrorOffset = scan;
                        result.Error = String("紧凑签名中出现非法字符");
                        return false;
                    }
                    if (scan + 1 >= length)
                    {
                        result.ErrorOffset = scan;
                        result.Error = String("紧凑签名的十六进制位数为奇数");
                        return false;
                    }
                    const int low = HexNibble(signature[scan + 1]);
                    if (low < 0)
                    {
                        result.ErrorOffset = scan + 1;
                        result.Error = String("紧凑签名中出现非法字符");
                        return false;
                    }
                    result.Pattern.Values.Add(static_cast<Byte>((high << 4) | low));
                    result.Pattern.Mask.Add(static_cast<Byte>(0xFF));
                    scan += 2;
                }
            }

            if (result.Pattern.Values.IsEmpty())
            {
                result.Error = String("签名不含任何字节");
                result.ErrorOffset = 0;
                return false;
            }
            result.Pattern.Length = result.Pattern.Values.Count();
            FindAnchor(result.Pattern);
            result.Valid = true;
            result.ErrorOffset = NPos;
            return true;
        }
    };
} // namespace ASL::ReverseEngineering
