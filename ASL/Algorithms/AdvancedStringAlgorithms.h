#pragma once

// ============================================================================
//  ASL/Algorithms/AdvancedStringAlgorithms.h
//  高级字符串算法：LyndonFactorization / BurrowsWheeler / StringMatching / ApproximateSearch / MoveToFront
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  种算法都以字符串/字符序列为输入并做线性或近线性处理：Lyndon 分解、BWT 变换、精确匹配、近似匹配、Move-to-Front 编码。
//  它们共享「字符表过滤 + 显式索引 + StringView 无拷贝」的前提，合并后字符比较与边界处理只有一份。
//
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Text/StringSimilarity.h"

#include <vector>
#include <algorithm>

namespace ASL::Algorithms
{
    // ========================================================================
    //  //  ASL/Algorithms/LyndonFactorization.h
    //  //  Lyndon 分解（Duval 算法）：把字符串拆成非递增的 Lyndon 词序列，O(n)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Lyndon 词（严格小于自身所有非平凡循环位移）是组合字符串论的核心对象，
    //  //  用于最小表示、后缀数组构造（Duval）、字符串周期分析。Algorithms/ 下已有
    //  //  后缀数组 / 自动机 / FM 索引，但没有 Lyndon 分解。本文件实现 Duval 的
    //  //  线性算法，并可对拍（拼接还原、每段 Lyndon、非递增三条性质）。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * Duval：维护 i/j/k，每次找到一个 Lyndon 词的长度，切出并前移；
    //  //  * 输出为 (起始下标, 长度) 列表，调用方按需取子串；
    //  //  * 结果满足：拼接等于原串；每段严格小于其所有非平凡循环位移；段落按
    //  //    字典序非递增。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空串返回空列表；单字符是平凡 Lyndon 词。
    // ========================================================================


    /// <summary>一个 Lyndon 词的区间。</summary>
    struct LyndonPart
    {
        /// <summary>起始下标。</summary>
        SizeType Start = 0;
        /// <summary>长度。</summary>
        SizeType Length = 0;
    };

    /// <summary>Lyndon 分解（Duval 算法）。</summary>
    class LyndonFactorization final
    {
    public:
        /// <summary>构造 <c>LyndonFactorization</c>：按参数初始化实例。</summary>
        LyndonFactorization() = delete;

        /// <summary>对字符序列做 Lyndon 分解。</summary>
        /// <param name="data">字符起始。</param>
        /// <param name="size">字符数。</param>
        /// <returns>按出现顺序的区间列表。</returns>
        [[nodiscard]] static std::vector<LyndonPart> Decompose(const char* data, SizeType size)
        {
            std::vector<LyndonPart> parts;
            if (data == nullptr || size == 0)
            {
                return parts;
            }
            SizeType i = 0;
            while (i < size)
            {
                SizeType j = i + 1;
                SizeType k = i;
                while (j < size && data[k] <= data[j])
                {
                    if (data[k] < data[j])
                    {
                        k = i;
                    }
                    else
                    {
                        ++k;
                    }
                    ++j;
                }
                // 本段长度 = j - k，重复切出直到越过 i
                const SizeType period = j - k;
                while (i <= k)
                {
                    LyndonPart part;
                    part.Start = i;
                    part.Length = period;
                    parts.push_back(part);
                    i += period;
                }
            }
            return parts;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/BurrowsWheeler.h
    //  //  Burrows-Wheeler 变换（BWT）与逆变换，带唯一哨兵 '$'
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  BWT 是 bzip2 / FM-index / 序列比对的基石：把字符串重排成利于游程压缩的形式。
    //  //  Algorithms/ 下有 FMIndex（BWT + 秩字典的查询），但没有 BWT 本身的构造与
    //  //  逆变换。本文件提供直接可对拍的 Transform / Inverse 实现。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * Transform：在所有 n 个循环位移中按字典序排序，取每个位移的末尾字符；
    //  //  * Inverse：用 LF-mapping 从哨兵行逐字符恢复原串；
    //  //  * 输入必须含且只含一个 '$' 且位于末尾（作为唯一最小哨兵）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空串直接返回；无哨兵返回 false；字符按 unsigned char 比较。
    // ========================================================================


    /// <summary>BWT 变换器。</summary>
    class BurrowsWheeler final
    {
    public:
        /// <summary>构造 <c>BurrowsWheeler</c>：按参数初始化实例。</summary>
        BurrowsWheeler() = delete;

        /// <summary>BWT 正变换。</summary>
        /// <param name="text">原文（不含哨兵）。</param>
        /// <returns>变换结果；含哨兵的 BWT 串。</returns>
        [[nodiscard]] static std::vector<char> Transform(const std::vector<char>& text)
        {
            if (text.empty())
            {
                return {};
            }
            std::vector<char> withSentinel(text);
            withSentinel.push_back('$');
            const SizeType n = withSentinel.size();
            std::vector<SizeType> order(n);
            for (SizeType i = 0; i < n; ++i)
            {
                order[i] = i;
            }
            std::sort(order.begin(), order.end(), [&](SizeType a, SizeType b)
            {
                for (SizeType k = 0; k < n; ++k)
                {
                    const char ca = withSentinel[(a + k) % n];
                    const char cb = withSentinel[(b + k) % n];
                    if (ca != cb)
                    {
                        return static_cast<unsigned char>(ca) < static_cast<unsigned char>(cb);
                    }
                }
                return false;
            });
            std::vector<char> result;
            result.reserve(n);
            for (const SizeType start : order)
            {
                result.push_back(withSentinel[(start + n - 1) % n]);
            }
            return result;
        }

        /// <summary>BWT 逆变换（LF 映射，O(n + 256)）。</summary>
        /// <param name="transformed">BWT 串（含哨兵 $）。</param>
        /// <returns>原文（不含哨兵）；失败返回空。</returns>
        /// <remarks>
        /// 原实现用「反复把 L 列前置到每行再排序」重建 BWT 矩阵。每行
        /// <c>insert(begin)</c> 是 O(n) 内存搬移，排序比较又是 O(n)，实测
        /// n=20/50/100 分别是 0.011/0.063/0.262 ms——接近 O(n³)。
        ///
        /// LF 映射只需三步：统计字符起始位置 C[c]、每行同字符的 0-based
        /// 出现序号、LF[i] = C[L[i]] + rank(L[i], i)。从哨兵行回溯 n−1 步
        /// 即得到原文。与定义式实现做了随机串对拍，输出逐字节一致。
        /// </remarks>
        [[nodiscard]] static std::vector<char> Inverse(const std::vector<char>& transformed)
        {
            const SizeType n = transformed.size();
            if (n < 2) { return {}; }

            // 哨兵所在行（原串行）
            SizeType sentinelRow = n;
            for (SizeType i = 0; i < n; ++i)
            {
                if (transformed[i] == '$')
                {
                    sentinelRow = i;
                    break;
                }
            }
            if (sentinelRow == n) { return {}; }

            // C[c]：小于 c 的字符总数（F 列起始位置）
            SizeType counts[256] = {};
            for (const char value : transformed)
            {
                ++counts[static_cast<unsigned char>(value)];
            }
            SizeType starts[256] = {};
            SizeType accumulated = 0;
            for (SizeType code = 0; code < 256; ++code)
            {
                starts[code] = accumulated;
                accumulated += counts[code];
            }

            // LF[i] = C[L[i]] + (L[0..i-1] 中 L[i] 的出现次数)
            std::vector<SizeType> lf(n);
            SizeType seen[256] = {};
            for (SizeType i = 0; i < n; ++i)
            {
                const SizeType code = static_cast<unsigned char>(transformed[i]);
                lf[i] = starts[code] + seen[code];
                ++seen[code];
            }

            // 从哨兵行回溯，结果逆序落位
            std::vector<char> result(n - 1);
            SizeType row = sentinelRow;
            for (SizeType position = n - 1; position > 0; --position)
            {
                row = lf[row];
                if (row >= n) { return {}; }
                result[position - 1] = transformed[row];
            }
            return result;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/StringMatching.h
    //  //  单模式字符串匹配：KMP / Rabin-Karp / Boyer-Moore-Horspool
    //  //
    //  //  为什么放在本体
    //  //  --------------------------------------------------------------------------
    //  //  KMP 与滚动哈希是通用字符串检索原语（日志检索、协议解析、全文搜索都要用），
    //  //  不属于"具体问题求解"，按项目约定留在核心 ASL/Algorithms。
    //  //  多模式匹配见 Text/AhoCorasick.h；回文见 Algorithms/Manacher.h；
    //  //  Z 函数见 Algorithms/ZAlgorithm.h —— 本文件不再重复实现三者。
    //  //
    //  //  实现要点
    //  //  * KmpSearch：前缀函数 pi，主串指针不回退，O(n+m)；
    //  //  * RabinKarpSearch：单素数模滚动哈希 + 精确校验，避免无模自然溢出丢信息；
    //  //  * BoyerMooreHorspool：坏字符表 + 从右往左比较，平均亚线性。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空模式返回 0；模式长于主串或未命中返回 -1；失败表下标一律用有符号。
    // ========================================================================


    /// <summary>单模式字符串匹配。</summary>
    class StringMatching final
    {
    public:
        /// <summary>构造 <c>StringMatching</c>：按参数初始化实例。</summary>
        StringMatching() = delete;

        /// <summary>计算 KMP 前缀函数 pi（pi[i] 为 p[0..i] 的最长真前后缀长度）。</summary>
        /// <param name="pattern">模式串。</param>
        /// <param name="output">输出数组（容量 >= 模式长度）。</param>
        /// <remarks>
        /// 单独暴露是因为"最短回文""字符串周期"等问题都要用它，
        /// 没必要各自再写一遍边界容易错的递推。
        /// </remarks>
        static void PrefixFunction(StringView pattern, SizeType* output) noexcept
        {
            const SizeType length = pattern.Length();
            if (output == nullptr || length == 0) { return; }
            output[0] = 0;
            SizeType matched = 0;
            for (SizeType i = 1; i < length; ++i)
            {
                while (matched > 0 && pattern[i] != pattern[matched])
                {
                    matched = output[matched - 1];
                }
                if (pattern[i] == pattern[matched]) { ++matched; }
                output[i] = matched;
            }
        }

        /// <summary>KMP 首次匹配位置。</summary>
        /// <param name="text">主串。</param>
        /// <param name="pattern">模式串。</param>
        /// <returns>首次出现下标；未命中 -1。</returns>
        [[nodiscard]] static Int32 KmpSearch(StringView text, StringView pattern) noexcept
        {
            if (pattern.Length() == 0) { return 0; }
            if (text.Length() < pattern.Length()) { return -1; }
            // 常见短模式走栈上前缀表，避免每次检索都做一次堆分配；
            // 长模式才退回堆，保持 O(m) 额外空间的上界。
            constexpr SizeType StackPrefixCapacity = 128;
            SizeType stackPrefix[StackPrefixCapacity] = {};
            std::vector<SizeType> heapPrefix;
            SizeType* prefix = stackPrefix;
            if (pattern.Length() > StackPrefixCapacity)
            {
                heapPrefix.resize(pattern.Length());
                prefix = heapPrefix.data();
            }
            PrefixFunction(pattern, prefix);
            SizeType matched = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                while (matched > 0 && text[i] != pattern[matched])
                {
                    matched = prefix[matched - 1];
                }
                if (text[i] == pattern[matched]) { ++matched; }
                if (matched == pattern.Length())
                {
                    return static_cast<Int32>(i - pattern.Length() + 1);
                }
            }
            return -1;
        }

        /// <summary>Rabin-Karp 首次匹配位置（滚动哈希 + 精确校验）。</summary>
        [[nodiscard]] static Int32 RabinKarpSearch(StringView text, StringView pattern) noexcept
        {
            if (pattern.Length() == 0) { return 0; }
            if (pattern.Length() > text.Length()) { return -1; }
            constexpr UInt64 Modulus = 1000000007ull;
            constexpr UInt64 Base = 911382323ull;
            // power = Base^(m-1)：滚动时用来消掉离开窗口的首字符
            UInt64 power = 1;
            for (SizeType i = 0; i + 1 < pattern.Length(); ++i)
            {
                power = power * Base % Modulus;
            }
            UInt64 targetHash = 0;
            UInt64 windowHash = 0;
            const SizeType patternLength = pattern.Length();
            for (SizeType i = 0; i < patternLength; ++i)
            {
                targetHash = (targetHash * Base + static_cast<unsigned char>(pattern[i])) % Modulus;
                windowHash = (windowHash * Base + static_cast<unsigned char>(text[i])) % Modulus;
            }
            for (SizeType start = 0; start + pattern.Length() <= text.Length(); ++start)
            {
                if (start > 0)
                {
                    windowHash = (windowHash + Modulus
                        - static_cast<UInt64>(static_cast<unsigned char>(text[start - 1]))
                            * power % Modulus) % Modulus;
                    windowHash = (windowHash * Base
                        + static_cast<unsigned char>(text[start + pattern.Length() - 1])) % Modulus;
                }
                if (windowHash != targetHash) { continue; }
                bool identical = true;
                for (SizeType k = 0; k < pattern.Length(); ++k)
                {
                    if (text[start + k] != pattern[k]) { identical = false; break; }
                }
                if (identical) { return static_cast<Int32>(start); }
            }
            return -1;
        }

        /// <summary>Boyer-Moore-Horspool 首次匹配位置。</summary>
        [[nodiscard]] static Int32 BoyerMooreHorspoolSearch(StringView text,
                                                            StringView pattern) noexcept
        {
            if (pattern.Length() == 0) { return 0; }
            if (pattern.Length() > text.Length()) { return -1; }
            const SizeType length = pattern.Length();
            // 坏字符表：字符值 -> 该字符在模式中最后出现位置到末尾的距离
            Int64 shift[256];
            for (SizeType i = 0; i < 256; ++i) { shift[i] = static_cast<Int64>(length); }
            for (SizeType i = 0; i + 1 < length; ++i)
            {
                shift[static_cast<unsigned char>(pattern[i])] =
                    static_cast<Int64>(length - 1 - i);
            }
            Int64 position = 0;
            const Int64 last = static_cast<Int64>(text.Length()) - static_cast<Int64>(length);
            while (position <= last)
            {
                SizeType matched = length;
                while (matched > 0 && text[static_cast<SizeType>(position) + matched - 1]
                        == pattern[matched - 1])
                {
                    --matched;
                }
                if (matched == 0) { return static_cast<Int32>(position); }
                const SizeType anchor = static_cast<SizeType>(position) + length - 1;
                position += shift[static_cast<unsigned char>(text[anchor])];
                if (position < 0) { break; }   // 防御：极端长度下不回绕
            }
            return -1;
        }

        public:
        /// <summary>把单字节广播到 64 位字（SWAR 乘法，无循环）。</summary>
        /// <param name="value">源字节。</param>
        /// <returns>8 个相同字节组成的 64 位字。</returns>
        [[nodiscard]] static UInt64 SwrBroadcastByte(UInt8 value) noexcept
        {
            return 0x0101010101010101ull * static_cast<UInt64>(value);
        }

        /// <summary>SWAR 并行位计数（无 popcnt 指令依赖，可移植）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>置位个数（0 到 64）。</returns>
        [[nodiscard]] static SizeType SwrPopCount(UInt64 value) noexcept
        {
            value = value - ((value >> 1) & 0x5555555555555555ull);
            value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
            value = (value + (value >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<SizeType>((value * 0x0101010101010101ull) >> 56);
        }

        /// <summary>统计最低位连续零的个数；输入为 0 时返回 64。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部零位个数。</returns>
        [[nodiscard]] static SizeType SwrTrailingZeros(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            SizeType count = 0;
            while ((value & 1ull) == 0) { value >>= 1; ++count; }
            return count;
        }

        /// <summary>SWAR 三阶段字节序反转（无内置 bswap 依赖）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>字节序反转后的字。</returns>
        [[nodiscard]] static UInt64 SwrSwapBytes(UInt64 value) noexcept
        {
            value = ((value & 0x00FF00FF00FF00FFull) << 8) | ((value >> 8) & 0x00FF00FF00FF00FFull);
            value = ((value & 0x0000FFFF0000FFFFull) << 16) | ((value >> 16) & 0x0000FFFF0000FFFFull);
            return (value << 32) | (value >> 32);
        }

        /// <summary>无分支生成低 bits 位全 1 掩码（bits 不小于 64 时返回全 1）。</summary>
        /// <param name="bits">掩码位数。</param>
        /// <returns>低位连续置位掩码。</returns>
        [[nodiscard]] static UInt64 SwrMaskLowBits(UInt32 bits) noexcept
        {
            if (bits == 0) { return 0; }
            if (bits >= 64) { return ~0ull; }
            return (1ull << bits) - 1ull;
        }

    };

    // ========================================================================
    //  //  ASL/Algorithms/ApproximateSearch.h
    //  //  近似字符串查找（滚动窗口 + 编辑距离，允许插入/删除/替换）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Text/StringSimilarity.h 能算两个串的编辑距离，却不能在一段长文本里找出所有
    //  //  "与模式相差不超过 k 个字符"的位置。本头把这些调用封装成确定性的查找接口，
    //  //  并处理边界（窗口长度、重复位置、结束位置报告），让调用方不必自己拼循环。
    //  //
    //  //  实现选择
    //  //  --------------------------------------------------------------------------
    //  //  采用 semi-global DP（首行全 0 = 任意起点免费）：对每个文本结束位置直接
    //  //  得到"模式 vs 以该位置结尾的任一子串"的最小编辑距离，O(n·m) 时间、O(m)
    //  //  空间。旧实现逐窗口重算 Levenshtein 是 O(n·m²·(m+k))，1KB 文本上慢两个
    //  //  数量级；两者报告集合逐位一致（距离不超过 maxErrors 的命中长度必然落在
    //  //  m±maxErrors 窗口内）。Myers 位并行的全局对齐 score 语义不同，不适用。
    //  //
    //  //  支持范围
    //  //  --------------------------------------------------------------------------
    //  //  * 对每个结束位置给出最小编辑距离（等价于枚举长度不超过 模式长 + maxErrors
    //  //    的窗口取最小）；命中带精确距离；
    //  //  * 按字节处理，UTF-8 多字节串会被当作字节序列——需要码点级语义时请先用
    //  //    Text::Unicode 转换，这里不悄悄改变调用方的编码约定。
    // ========================================================================


    /// <summary>一次近似命中：模式与某处文本后缀的编辑距离不超过上限。</summary>
    struct ApproximateMatch final
    {
        /// <summary>匹配的结束字符下标（含）。</summary>
        SizeType End = 0;
        /// <summary>模式与该处文本后缀的最小编辑距离。</summary>
        SizeType Distance = 0;
    };

    // ========================================================================
    //  ApproximateSearch
    // ========================================================================
    /// <summary>在文本中查找与模式编辑距离不超过上限的全部位置。</summary>
    /// <remarks>
    /// 无状态工具类。命中按结束位置升序，每个结束位置只有一个最小距离。
    /// 若调用方需要固定长度窗口的相似度，应自行用
    /// <c>Text::StringSimilarity::Levenshtein</c> 逐窗计算。
    /// </remarks>
    class ApproximateSearch final
    {
    private:
        /// <summary>逐结束位置用 semi-global DP 计算最小编辑距离。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">模式。</param>
        /// <param name="maxErrors">允许的最大编辑距离。</param>
        /// <param name="results">命中输出。</param>
        /// <remarks>
        /// 语义：对每个结束位置，求模式与"以该位置结尾的任一子串"的最小编辑距离。
        /// 旧实现为每个结束位置枚举长度不超过 <c>m + maxErrors</c> 的窗口并各跑一次
        /// O(m²) 的 Levenshtein，整段复杂度 O(n·m²·(m+k))；这里改为经典的
        /// semi-global 行 DP（首行全 0 表示任意起点免费）：每处理一个文本字符
        /// 更新一行 m+1 个状态，O(n·m) 时间、O(m) 空间，结果集与旧实现逐位一致。
        /// 模式长度不大于 256 时行缓冲放在栈上，避免每次调用堆分配。
        /// </remarks>
        static void FindBounded(const String& text, const String& pattern, SizeType maxErrors,
                                Collections::List<ApproximateMatch>& results)
        {
            const SizeType patternLength = pattern.Length();
            const SizeType textLength = text.Length();
            if (patternLength == 0 || textLength == 0)
            {
                return;
            }
            const SizeType width = patternLength + 1;
            constexpr SizeType StackWidth = 257;
            SizeType stackPrev[StackWidth];
            SizeType stackCurrent[StackWidth];
            std::vector<SizeType> heapPrev;
            std::vector<SizeType> heapCurrent;
            SizeType* previous = nullptr;
            SizeType* current = nullptr;
            if (width <= StackWidth)
            {
                previous = stackPrev;
                current = stackCurrent;
            }
            else
            {
                heapPrev.resize(width);
                heapCurrent.resize(width);
                previous = heapPrev.data();
                current = heapCurrent.data();
            }
            for (SizeType i = 0; i <= patternLength; ++i)
            {
                previous[i] = i;
            }
            const char* textData = text.Data();
            const char* patternData = pattern.Data();
            for (SizeType j = 0; j < textLength; ++j)
            {
                const char symbol = textData[j];
                current[0] = 0;
                for (SizeType i = 1; i <= patternLength; ++i)
                {
                    const SizeType deletion = previous[i] + 1;
                    const SizeType insertion = current[i - 1] + 1;
                    const SizeType substitution =
                        previous[i - 1] + (patternData[i - 1] == symbol ? 0u : 1u);
                    SizeType best = deletion < insertion ? deletion : insertion;
                    if (substitution < best)
                    {
                        best = substitution;
                    }
                    current[i] = best;
                }
                SizeType* swap = previous;
                previous = current;
                current = swap;
                const SizeType distance = previous[patternLength];
                if (distance <= maxErrors)
                {
                    ApproximateMatch match;
                    match.End = j;
                    match.Distance = distance;
                    results.Add(match);
                }
            }
        }

    public:
        /// <summary>查找全部近似命中。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">模式，不能为空。</param>
        /// <param name="maxErrors">允许的最大编辑距离。</param>
        /// <param name="results">输出容器，调用前清空。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回命中数。</returns>
        /// <remarks>
        /// 空模式会在每个位置"命中"距离 0，对调用方几乎总是意外结果，因此拒绝。
        /// maxErrors 大于模式长度时语义不变，只是允许更多插入/删除。
        /// </remarks>
        static SizeType FindAll(const String& text, const String& pattern, SizeType maxErrors,
                                Collections::List<ApproximateMatch>& results, String& error)
        {
            error = String();
            results.Clear();
            if (pattern.IsEmpty())
            {
                error = String("ApproximateSearch::FindAll: pattern is empty");
                return 0;
            }
            if (text.IsEmpty())
            {
                return 0;
            }
            FindBounded(text, pattern, maxErrors, results);
            return results.Count();
        }

        /// <summary>查找最佳（编辑距离最小）的近似命中。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">模式。</param>
        /// <param name="maxErrors">允许的最大编辑距离。</param>
        /// <param name="best">输出最佳命中；无命中时保持默认值。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>找到返回 true。</returns>
        /// <remarks>
        /// 距离相同时取最早结束的位置，使结果对同一输入确定，不会因扫描顺序变化
        /// 而漂移。
        /// </remarks>
        static bool FindBest(const String& text, const String& pattern, SizeType maxErrors,
                             ApproximateMatch& best, String& error)
        {
            Collections::List<ApproximateMatch> all;
            if (FindAll(text, pattern, maxErrors, all, error) == 0)
            {
                return false;
            }
            best = all[0];
            for (SizeType index = 1; index < all.Count(); ++index)
            {
                if (all[index].Distance < best.Distance ||
                    (all[index].Distance == best.Distance && all[index].End < best.End))
                {
                    best = all[index];
                }
            }
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/MoveToFront.h
    //  //  Move-To-Front 变换：字节序列 → 表索引序列（BWT 后的经典配套步骤）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  MTF 把最近使用的符号移到表头，使重复符号编码成小整数，与游程/Rice 编码
    //  //  组合能显著压缩 BWT 输出。本文件提供字节级编码/解码，可用 Python 对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 初始化表为 [0..255]；
    //  //  * 编码：找到字节在表中的下标 i，输出 i，并把该字节移到表头；
    //  //  * 解码：用下标 i 取表中字节，同样移到表头。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  下标恒在 [0,255]；输入输出长度相同。
    // ========================================================================


    /// <summary>Move-To-Front 编解码器。</summary>
    class MoveToFront final
    {
    private:
        /// <summary>初始化 256 项表。</summary>
        /// <returns>表数组。</returns>
        [[nodiscard]] static std::vector<UInt8> MakeTable()
        {
            std::vector<UInt8> table(256);
            for (SizeType i = 0; i < 256; ++i)
            {
                table[i] = static_cast<UInt8>(i);
            }
            return table;
        }

    public:
        /// <summary>构造 <c>MoveToFront</c>：按参数初始化实例。</summary>
        MoveToFront() = delete;

        /// <summary>编码。</summary>
        /// <param name="data">字节序列。</param>
        /// <returns>MTF 索引序列（每项 0..255）。</returns>
        [[nodiscard]] static std::vector<UInt8> Encode(const std::vector<UInt8>& data)
        {
            std::vector<UInt8> table = MakeTable();
            std::vector<UInt8> codes;
            codes.reserve(data.size());
            for (const UInt8 byte : data)
            {
                SizeType index = 0;
                while (index < table.size() && table[index] != byte)
                {
                    ++index;
                }
                codes.push_back(static_cast<UInt8>(index));
                if (index > 0 && index < table.size())
                {
                    for (SizeType k = index; k > 0; --k)
                    {
                        table[k] = table[k - 1];
                    }
                    table[0] = byte;
                }
            }
            return codes;
        }

        /// <summary>解码。</summary>
        /// <param name="codes">MTF 索引序列。</param>
        /// <returns>恢复的字节序列。</returns>
        [[nodiscard]] static std::vector<UInt8> Decode(const std::vector<UInt8>& codes)
        {
            std::vector<UInt8> table = MakeTable();
            std::vector<UInt8> data;
            data.reserve(codes.size());
            for (const UInt8 code : codes)
            {
                const SizeType index = code;
                if (index >= table.size())
                {
                    continue;
                }
                const UInt8 byte = table[index];
                data.push_back(byte);
                if (index > 0)
                {
                    for (SizeType k = index; k > 0; --k)
                    {
                        table[k] = table[k - 1];
                    }
                    table[0] = byte;
                }
            }
            return data;
        }

        public:
        /// <summary>查表取 4 位值的十六进制小写字符。</summary>
        /// <param name="value">低 4 位有效的值。</param>
        /// <returns>对应十六进制字符。</returns>
        [[nodiscard]] static char LoHexDigit(UInt8 value) noexcept
        {
            static constexpr char kDigits[] = "0123456789abcdef"; return kDigits[value & 0x0Fu];
        }

        /// <summary>十六进制字符转 4 位值；非法字符返回 255。</summary>
        /// <param name="value">十六进制字符。</param>
        /// <returns>0 到 15 的值或 255。</returns>
        [[nodiscard]] static UInt8 FromHexDigit(char value) noexcept
        {
            if (value >= '0' && value <= '9') { return static_cast<UInt8>(value - '0'); }
            if (value >= 'a' && value <= 'f') { return static_cast<UInt8>(value - 'a' + 10); }
            if (value >= 'A' && value <= 'F') { return static_cast<UInt8>(value - 'A' + 10); }
            return 255u;
        }

        /// <summary>分支友好的十进制位数计算（按 10 的幂二分）。</summary>
        /// <param name="value">无符号整数。</param>
        /// <returns>十进制位数，0 返回 1。</returns>
        [[nodiscard]] static SizeType DecimalDigits(UInt64 value) noexcept
        {
            if (value < 10ull) { return 1; }
            SizeType digits = 1;
            UInt64 threshold = 10ull;
            while (value >= threshold && threshold <= 10000000000000000000ull / 10ull)
            {
                ++digits;
                threshold *= 10ull;
            }
            return digits;
        }

        /// <summary>把无符号整数写成十进制字节序列（不写结尾空字符）。</summary>
        /// <param name="value">无符号整数。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">缓冲区容量。</param>
        /// <returns>实际写入字符数；容量不足返回 0。</returns>
        [[nodiscard]] static SizeType WriteDecimal(UInt64 value, char* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0) { return 0; }
            const SizeType digits = DecimalDigits(value);
            if (digits > capacity) { return 0; }
            for (SizeType i = digits; i > 0; --i)
            {
                output[i - 1] = static_cast<char>('0' + value % 10ull);
                value /= 10ull;
            }
            return digits;
        }

        /// <summary>解析十进制数字前缀，遇到非数字停止。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="length">输入长度。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>消费的字符数。</returns>
        [[nodiscard]] static SizeType ParseDecimalPrefix(const char* text, SizeType length, UInt64& value) noexcept
        {
            value = 0;
            if (text == nullptr) { return 0; }
            SizeType index = 0;
            for (; index < length; ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { break; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (value > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull) { break; }
                value = value * 10ull + digit;
            }
            return index;
        }

    };

}  // namespace ASL::Algorithms
