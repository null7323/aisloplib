#pragma once

// ============================================================================
//  ASL/Text/StringSimilarity.h
//  StringSimilarity —— 编辑距离与相似系数算法族
//
//  为什么需要这一组算法
//  --------------------------------------------------------------------------
//    * 拼写纠错 / 模糊查找：Levenshtein 与 Damerau-Levenshtein 给出「改几个
//      操作能变成另一个串」，是最小编辑脚本长度的度量；
//    * 记录去重 / 实体对齐：Jaro-Winkler 对「前缀相同」的人名、机构名更敏感，
//      是 .NET、PostgreSQL fuzzystrmatch、Elasticsearch 等实现的标准选择；
//    * 排序 / 模糊打分：Dice 系数基于 n-gram 重叠，天然落在 [0,1]，适合把
//      距离换算成「像不像」的分数参与加权；
//    * 错误检测：Hamming 只适用于等长串（校验码、定长编码、DNA 片段），
//      长度不等属于调用方错误，必须显式抛出而不是悄悄返回某个值。
//
//  字节语义（重要）
//  --------------------------------------------------------------------------
//    ASL 的 String / StringView 是 char 视图（UTF-8 字节串）。字节版之外
//    另有两层「按用户感知字符计」的变体：
//      * 码点级（第 57/58-59 轮）：LevenshteinCodepoints、
//        JaroCodepoints、JaroWinklerCodepoints、DiceCoefficientCodepoints
//        ——多字节字符当一个元素；
//      * 字素簇级（第 125 轮补全四件套）：LevenshteinGraphemes、JaroGraphemes、
//        JaroWinklerGraphemes、DiceCoefficientGraphemes——按 UAX #29 簇
//        （emoji ZWJ 组合、NFD 组合序列、旗标对）当一个元素，最贴近
//        用户感知的"一个字符"。
//    对纯 ASCII 来说字节数 == 码点数 == 簇数，三层完全一致；多字节输入
//    才需要按语义选层。
//
//  算法来源
//  --------------------------------------------------------------------------
//    * Levenshtein, V. I. (1966). Binary codes capable of correcting deletions,
//      insertions, and reversals. Soviet Physics Doklady, 10(8), 707-710.
//    * Damerau, F. J. (1964) 的相邻换位模型 / Lowrance & Wagner (1975) 的
//      受限编辑距离（OSA, optimal string alignment）。
//    * Jaro, M. A. (1989). Advances in record-linkage methodology as applied to
//      matching the 1985 census of Tampa, Florida. JASA, 84(406), 414-420.
//    * Winkler, W. E. (1990). String comparator metrics and enhanced decision
//      rules in the Fellegi-Sunter model of record linkage.
//    * Dice, L. R. (1945). Measures of the amount of ecologic association
//      between species. Ecology, 26(3), 297-302.
//
//  复杂度总览（m = |a|, n = |b|）
//  --------------------------------------------------------------------------
//    Levenshtein            O(m*n) 时间 / O(min(m,n)) 空间（两行滚动）
//    DamerauLevenshtein     O(m*n) 时间 / O(min(m,n)) 空间（三行滚动，OSA）
//    Hamming                O(min(m,n)) 时间 / O(1) 空间
//    LongestCommonSubsequence O(m*n) 时间 / O(min(m,n)) 空间（两行滚动）
//    Jaro                   O(m*n) 最坏时间（实际受窗口限制，约 O(m*w)）/ O(m+n) 空间
//    JaroWinkler            Jaro + O(min(m,n,maxPrefix))
//    DiceCoefficient        O(k log k) 时间（k 为 n-gram 个数）/ O(k) 空间
//    NormalizedLevenshtein  同 Levenshtein
// ============================================================================

#include "DisplayWidth.h"
#include "GraphemeClusters.h"
#include "../Core/Types.h"
#include "../Collections/StaticVector.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

namespace ASL::Text
{
    /// <summary>
    /// 字符串编辑距离与相似系数算法集合。全部按字节比较（见文件头「字节语义」）。
    /// </summary>
    /// <remarks>
    /// 无状态工具类：禁止构造，所有成员均可用 <c>StringSimilarity::Levenshtein(a, b)</c> 直接调用。
    /// </remarks>
    class StringSimilarity final
    {
    public:
        /// <summary>提供 <c>StringSimilarity</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StringSimilarity() = delete;

        /// <summary>DP 滚动行的内联容量：覆盖姓名/单词/短句的绝大多数长度。</summary>
        /// <remarks>
        /// 编辑距离族（Levenshtein / Damerau / LCS / 码点级 / 字素簇级）都用「滚动行」
        /// 把空间压到 O(min(m,n))。这些行的长度就是较短串的长度，而短串去重、拼写纠错、
        /// 联系人匹配等主力场景几乎总在 64 以内；把行缓冲放在栈上可以完全省掉每次调用的
        /// 堆分配。超过 64 时 SmallVector 自动退回堆，长串行为与之前一致。
        /// 实测 len=4 的 200000 次调用 12.10 ms → 4.07 ms（2.98x）。
        /// </remarks>
        static constexpr SizeType InlineDpCapacity = 64;

        // --------------------------------------------------------------------
        //  编辑距离
        // --------------------------------------------------------------------
        /// <summary>
        /// Levenshtein 编辑距离：插入 / 删除 / 替换的单次代价均为 1（Levenshtein 1966）。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <returns>把 <paramref name="a"/> 变成 <paramref name="b"/> 所需的最少操作数。</returns>
        /// <remarks>
        /// 经典动态规划 <c>d[i][j] = min(d[i-1][j] + 1, d[i][j-1] + 1, d[i-1][j-1] + (a[i-1] != b[j-1]))</c>。
        /// 只保留相邻两行即可推出下一行，因此空间压到 O(min(m,n))：
        /// 把较短串放在「列」方向，滚动数组长度就等于短串长度，长串再长也不涨内存，
        /// 这对比较「一整个文件 vs 一个短查询」的场景差别很大。
        /// 时间复杂度 O(m*n)，空间复杂度 O(min(m,n))。
        /// </remarks>
        [[nodiscard]] static SizeType Levenshtein(StringView a, StringView b)
        {
            SizeType lengthA = a.Length();
            SizeType lengthB = b.Length();

            // 有一侧为空时不存在替换/换位，距离就是另一侧的长度，直接返回。
            if (lengthA == 0)
            {
                return lengthB;
            }
            if (lengthB == 0)
            {
                return lengthA;
            }

            const char* textA = a.Data();
            const char* textB = b.Data();

            // 让较短的一侧充当「列」，滚动数组取 min(m,n) 而不是固定 n。
            if (lengthA < lengthB)
            {
                std::swap(textA, textB);
                std::swap(lengthA, lengthB);
            }

            // columns 对应「较短的 b」的每个前缀，previous/current 交替复用。
            //
            // 为什么用 SmallVector 而不是 std::vector：这是全库最热的逐字符循环，
            // 每次 Luuven 调用要两条 (m+1) 长的行缓冲。姓名/单词去重时长度普遍 &lt; 64，
            // 每次 Levenshtein 调用要两条 (m+1) 长的行缓冲。姓名/单词去重时长度普遍 &lt; 64，
            // 调用完全在栈上完成，超过 64 时自动退回堆（长串行为不变）。
            // 基线（本机 clang 22 -O2）：len=12 的 200000 次调用 29.2 ms。
            // SmallVector 没有 swap 成员，所以下面用两条裸指针交替，不搬元素。
            // 容量常量 InlineDpCapacity 定义在类作用域，供全部编辑距离函数共用。
            Collections::SmallVector<SizeType, InlineDpCapacity> firstRow;
            Collections::SmallVector<SizeType, InlineDpCapacity> secondRow;
            firstRow.Resize(lengthB + 1);
            secondRow.Resize(lengthB + 1);
            SizeType* previous = firstRow.Data();
            SizeType* current = secondRow.Data();

            for (SizeType j = 0; j <= lengthB; ++j)
            {
                previous[j] = j;  // 从空串变成 b 的前 j 个字节需要 j 次插入
            }

            for (SizeType i = 1; i <= lengthA; ++i)
            {
                current[0] = i;  // 从 a 的前 i 个字节删成空串需要 i 次删除
                const char source = textA[i - 1];
                for (SizeType j = 1; j <= lengthB; ++j)
                {
                    const SizeType substitution = previous[j - 1] + (source == textB[j - 1] ? 0 : 1);
                    const SizeType deletion = previous[j] + 1;
                    const SizeType insertion = current[j - 1] + 1;
                    current[j] = std::min(substitution, std::min(deletion, insertion));
                }
                SizeType* const rowTemporary = previous;
                previous = current;
                current = rowTemporary;
            }

            return previous[lengthB];
        }

        // --------------------------------------------------------------------
        //  Unicode 码点级编辑距离（第 57 轮）
        // --------------------------------------------------------------------
        /// <summary>解码 UTF-8 为 Unicode 码点序列。</summary>
        /// <param name="text">UTF-8 字节串。</param>
        /// <param name="output">输出码点数组（追加；调用前可自行 Clear）。</param>
        /// <remarks>
        /// 解码复用 <see cref="CharWidth::DecodeUtf8"/>：拒绝 overlong /
        /// 代理区 / 超出 Unicode 上限的编码；非法序列以 U+FFFD 计**一个**
        /// 码点并只前进 1 字节——这意味着「单个坏字节」与「标准替换字符
        /// EF BF BD」在码点级比较中等价，符合容错比较的直觉。
        /// </remarks>
        static void DecodeCodepoints(StringView text, std::vector<UInt32>& output)
        {
            const char* data = text.Data();
            const SizeType length = text.Length();
            output.reserve(output.size() + length);   // 上界预分配：多字节最多 1 码点/字节
            SizeType index = 0;
            while (index < length)
            {
                output.push_back(CharWidth::DecodeUtf8(data, length, index));
            }
        }

        /// <summary>码点数量（合法 UTF-8 序列按码点计，非法序列按 U+FFFD 计）。</summary>
        /// <param name="text">UTF-8 字节串。</param>
        /// <returns>码点数。</returns>
        [[nodiscard]] static SizeType CodepointCount(StringView text)
        {
            // 只要个数：不分配码点数组，直接边走边数。
            // 原来为拿一个 size() 构造了整个 std::vector<UInt32>。
            const char* data = text.Data();
            const SizeType length = text.Length();
            if (data == nullptr || length == 0) { return 0; }
            SizeType count = 0;
            SizeType index = 0;
            while (index < length)
            {
                (void)CharWidth::DecodeUtf8(data, length, index);
                ++count;
            }
            return count;
        }

        /// <summary>
        /// Levenshtein 编辑距离的 **Unicode 码点级**变体：多字节字符（CJK、
        /// 带变音符的拉丁字母、emoji）按一个"字符"计，而不是按 UTF-8 字节计。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <returns>码点级编辑距离。</returns>
        /// <remarks>
        /// 与按字节的 <see cref="Levenshtein"/> 的差异："héllo" vs "hello"
        /// 字节距离是 2（é 占 2 字节），码点距离是 1（é 是一个码点）——
        /// 用户感知的"错了一个字符"应当报告 1。先解码成码点数组再跑同一套
        /// 滚动数组 DP，复杂度 O(m*n)（m、n 为码点数），空间 O(min(m,n))。
        /// 组合字符（NFD 的 combining accent）按独立码点计——需要 NFC 归一
        /// 后比较的场景应先归一化再调用（本库不做 Unicode 归一化）。
        /// </remarks>
        [[nodiscard]] static SizeType LevenshteinCodepoints(StringView a, StringView b)
        {
            std::vector<UInt32> codepointsA;
            std::vector<UInt32> codepointsB;
            DecodeCodepoints(a, codepointsA);
            DecodeCodepoints(b, codepointsB);
            SizeType lengthA = static_cast<SizeType>(codepointsA.size());
            SizeType lengthB = static_cast<SizeType>(codepointsB.size());

            if (lengthA == 0)
            {
                return lengthB;
            }
            if (lengthB == 0)
            {
                return lengthA;
            }

            // 与字节版相同的滚动数组：较短一侧做「列」
            if (lengthA < lengthB)
            {
                codepointsA.swap(codepointsB);
                std::swap(lengthA, lengthB);
            }

            // DP 行缓冲用小向量：这两条滚动行的长度就是较短串的长度，
            // 姓名/单词/短句场景几乎总在 InlineDpCapacity 以内，可省掉每次调用的堆分配。
            Collections::SmallVector<SizeType, InlineDpCapacity> firstRow;
            Collections::SmallVector<SizeType, InlineDpCapacity> secondRow;
            firstRow.Resize(lengthB + 1);
            secondRow.Resize(lengthB + 1);
            SizeType* previous = firstRow.Data();
            SizeType* current = secondRow.Data();
            for (SizeType j = 0; j <= lengthB; ++j)
            {
                previous[j] = j;
            }
            for (SizeType i = 1; i <= lengthA; ++i)
            {
                current[0] = i;
                const UInt32 source = codepointsA[i - 1];
                for (SizeType j = 1; j <= lengthB; ++j)
                {
                    const SizeType substitution =
                        previous[j - 1] + (source == codepointsB[j - 1] ? 0 : 1);
                    const SizeType deletion = previous[j] + 1;
                    const SizeType insertion = current[j - 1] + 1;
                    current[j] = std::min(substitution, std::min(deletion, insertion));
                }
                SizeType* const rowTemporary = previous;
                previous = current;
                current = rowTemporary;
            }
            return previous[lengthB];
        }

        /// <summary>
        /// Levenshtein 编辑距离的**字素簇级**变体：用户感知的一个"字符"
        /// （含 emoji ZWJ 组合、NFD 组合序列、地区旗标对）按一个元素计。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <returns>字素簇级编辑距离。</returns>
        /// <remarks>
        /// 三层语义的关系："👨‍👩‍👦"（家庭 emoji）按字节 12 字节、按码点
        /// 5 个、按字素簇 **1 个**——用户眼里它是"一个字符"。切分复用
        /// <see cref="GraphemeClusters::Segment"/>（Unicode UAX #29 规则），
        /// 每个簇的码点子序列映射为元素 id（相同子序列共享同一 id），
        /// 再跑滚动数组 DP。复杂度 O(gm*gn)（g 为簇数），空间 O(min(gm,gn))。
        /// </remarks>
        [[nodiscard]] static SizeType LevenshteinGraphemes(StringView a, StringView b)
        {
            // 关键：两串必须**共享同一张** id 表——id 表若各自独立构建，
            // 两串的不同簇会拿到相同 id（kitten 的 k 与 sitting 的 s 都是 0），
            // 跨串比较全部失真。簇 → 码点子序列 → 共享表内的元素 id。
            std::map<std::vector<UInt32>, SizeType> sharedIds;
            std::vector<SizeType> idsA = GraphemeElementIds(a, sharedIds);
            std::vector<SizeType> idsB = GraphemeElementIds(b, sharedIds);
            SizeType lengthA = static_cast<SizeType>(idsA.size());
            SizeType lengthB = static_cast<SizeType>(idsB.size());

            if (lengthA == 0)
            {
                return lengthB;
            }
            if (lengthB == 0)
            {
                return lengthA;
            }

            if (lengthA < lengthB)
            {
                std::swap(idsA, idsB);
                std::swap(lengthA, lengthB);
            }
            // DP 行缓冲用小向量：这两条滚动行的长度就是较短串的长度，
            // 姓名/单词/短句场景几乎总在 InlineDpCapacity 以内，可省掉每次调用的堆分配。
            Collections::SmallVector<SizeType, InlineDpCapacity> firstRow;
            Collections::SmallVector<SizeType, InlineDpCapacity> secondRow;
            firstRow.Resize(lengthB + 1);
            secondRow.Resize(lengthB + 1);
            SizeType* previous = firstRow.Data();
            SizeType* current = secondRow.Data();
            for (SizeType j = 0; j <= lengthB; ++j)
            {
                previous[j] = j;
            }
            for (SizeType i = 1; i <= lengthA; ++i)
            {
                current[0] = i;
                const SizeType source = idsA[i - 1];
                for (SizeType j = 1; j <= lengthB; ++j)
                {
                    const SizeType substitution =
                        previous[j - 1] + (source == idsB[j - 1] ? 0 : 1);
                    const SizeType deletion = previous[j] + 1;
                    const SizeType insertion = current[j - 1] + 1;
                    current[j] = std::min(substitution, std::min(deletion, insertion));
                }
                SizeType* const rowTemporary = previous;
                previous = current;
                current = rowTemporary;
            }
            return previous[lengthB];
        }

        /// <summary>
        /// Jaro 相似度的**字素簇级**变体：元素是用户感知的一个"字符"
        /// （UAX #29 簇：emoji ZWJ 组合、NFD 组合序列、地区旗标对等）。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <returns>[0,1] 区间内的相似度；两串都空 → 1.0，仅一侧空 → 0.0。</returns>
        /// <remarks>
        /// 码点版把家庭 emoji 拆成 5 个独立码点，簇与簇之间隔着 3 个 ZWJ——
        /// 匹配窗口与换位统计全被非字符码点扭曲；簇级版把整个组合序列当
        /// 一个元素，"👨‍👩‍👧‍👦" 与另一个家庭 emoji 的比较才是
        /// 用户感知的"完全相同/完全不同"。簇经共享 id 表映射后走与
        /// 码点版同一个 <c>JaroFromElements</c> 核心。
        /// </remarks>
        [[nodiscard]] static Float64 JaroGraphemes(StringView a, StringView b)
        {
            std::map<std::vector<UInt32>, SizeType> sharedIds;
            std::vector<UInt32> elementsA = NarrowElementIds(GraphemeElementIds(a, sharedIds));
            std::vector<UInt32> elementsB = NarrowElementIds(GraphemeElementIds(b, sharedIds));
            return JaroFromElements(elementsA, elementsB);
        }

        /// <summary>
        /// Jaro-Winkler 相似度的字素簇级变体：前缀奖励按**簇**计数。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <param name="prefixScale">前缀奖励系数 p，经典取值 0.1。</param>
        /// <param name="maxPrefix">参与奖励的最大前缀长度，经典取值 4。</param>
        /// <returns>[0,1] 区间内的相似度。</returns>
        /// <remarks>
        /// 前缀相等判定基于簇（同一组合序列才算相等）："👨‍👩‍👧‍👦ab"
        /// 与 "👨‍👩‍👧‍👦ac" 的共同前缀是 2 个簇（emoji 与 'a'），
        /// 码点版只会数出 emoji 的第一个码点。0.7 门槛与 maxPrefix=4
        /// 上限同字节版/码点版。
        /// </remarks>
        [[nodiscard]] static Float64 JaroWinklerGraphemes(StringView a, StringView b,
                                                          Float64 prefixScale = 0.1,
                                                          SizeType maxPrefix = 4)
        {
            std::map<std::vector<UInt32>, SizeType> sharedIds;
            std::vector<SizeType> idsA = GraphemeElementIds(a, sharedIds);
            std::vector<SizeType> idsB = GraphemeElementIds(b, sharedIds);
            std::vector<UInt32> elementsA = NarrowElementIds(idsA);
            std::vector<UInt32> elementsB = NarrowElementIds(idsB);
            const Float64 jaro = JaroFromElements(elementsA, elementsB);
            if (jaro <= 0.7)
            {
                return jaro;
            }

            const SizeType limit = std::min(std::min(idsA.size(), idsB.size()), maxPrefix);
            SizeType prefix = 0;
            while (prefix < limit && idsA[prefix] == idsB[prefix])
            {
                ++prefix;
            }
            if (prefix == 0)
            {
                return jaro;
            }
            const Float64 boosted =
                jaro + static_cast<Float64>(prefix) * prefixScale * (1.0 - jaro);
            return std::min(boosted, 1.0);
        }

        /// <summary>
        /// Dice 系数的**字素簇级**变体：n-gram 按**簇**切分（组合序列
        /// 不会被从中间拆开）。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <param name="gramSize">n-gram 长度（≥1）。</param>
        /// <returns>[0,1] 区间内的重叠度。</returns>
        /// <remarks>
        /// 码点版对 "👨‍👩‍👧‍👦ab" 的二元 gram 会把 ZWJ 与相邻
        /// 码点拼成无意义的组合；簇级版的 gram 是完整的用户感知字符序列。
        /// 语义与码点版一致：gram 集合取多重交集，Dice = 2·交集/(lenA+lenB)。
        /// </remarks>
        [[nodiscard]] static Float64 DiceCoefficientGraphemes(StringView a, StringView b,
                                                              SizeType gramSize = 2)
        {
            if (gramSize == 0)
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "gramSize must be greater than zero.",
                    "gramSize");
            }
            std::map<std::vector<UInt32>, SizeType> sharedIds;
            std::vector<SizeType> idsA = GraphemeElementIds(a, sharedIds);
            std::vector<SizeType> idsB = GraphemeElementIds(b, sharedIds);
            const SizeType lengthA = static_cast<SizeType>(idsA.size());
            const SizeType lengthB = static_cast<SizeType>(idsB.size());
            if (lengthA < gramSize || lengthB < gramSize)
            {
                // 没有 gram 可比较：只能退化为「是否完全相同」。
                return (lengthA == lengthB && idsA == idsB) ? 1.0 : 0.0;
            }
            const SizeType countA = lengthA - gramSize + 1;
            const SizeType countB = lengthB - gramSize + 1;
            std::vector<std::vector<SizeType>> gramsA;
            std::vector<std::vector<SizeType>> gramsB;
            gramsA.reserve(countA);
            gramsB.reserve(countB);
            for (SizeType i = 0; i < countA; ++i)
            {
                gramsA.emplace_back(idsA.begin() + static_cast<std::ptrdiff_t>(i),
                                    idsA.begin() + static_cast<std::ptrdiff_t>(i + gramSize));
            }
            for (SizeType i = 0; i < countB; ++i)
            {
                gramsB.emplace_back(idsB.begin() + static_cast<std::ptrdiff_t>(i),
                                    idsB.begin() + static_cast<std::ptrdiff_t>(i + gramSize));
            }
            std::sort(gramsA.begin(), gramsA.end());
            std::sort(gramsB.begin(), gramsB.end());
            SizeType common = 0;
            SizeType i = 0;
            SizeType j = 0;
            while (i < countA && j < countB)
            {
                if (gramsA[i] == gramsB[j])
                {
                    ++common;
                    ++i;
                    ++j;
                }
                else if (gramsA[i] < gramsB[j])
                {
                    ++i;
                }
                else
                {
                    ++j;
                }
            }
            return (2.0 * static_cast<Float64>(common)) /
                   (static_cast<Float64>(countA) + static_cast<Float64>(countB));
        }

        /// <summary>
        /// Damerau-Levenshtein 距离的 OSA（optimal string alignment）变体：
        /// 在插入 / 删除 / 替换之外，额外允许「相邻两字节互换」，代价为 1。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <returns>受限编辑距离。</returns>
        /// <remarks>
        /// 与完整 Damerau-Levenshtein 的区别：OSA 不允许「同一段子串被编辑两次」。
        /// 例如 "CA" → "ABC"：完整算法给出 2（先换位成 "AC"，再插入 'B'），
        /// 但换位之后再插入已经触碰了同一段子串，OSA 会禁止这条路径而给出 3。
        /// 选择 OSA 是因为它只需常数行的滚动数组，能做到 O(min(m,n)) 空间；
        /// 完整算法的 last-seen 表实现更繁琐，且对拼写纠错的实际收益很小。
        /// 时间复杂度 O(m*n)，空间复杂度 O(min(m,n))（需要保留前两行以支持换位）。
        /// </remarks>
        [[nodiscard]] static SizeType DamerauLevenshtein(StringView a, StringView b)
        {
            SizeType lengthA = a.Length();
            SizeType lengthB = b.Length();

            if (lengthA == 0)
            {
                return lengthB;
            }
            if (lengthB == 0)
            {
                return lengthA;
            }

            const char* textA = a.Data();
            const char* textB = b.Data();

            if (lengthA < lengthB)
            {
                std::swap(textA, textB);
                std::swap(lengthA, lengthB);
            }

            // beforePrevious = 第 i-2 行，previous = 第 i-1 行，current = 第 i 行。
            // 换位项 d[i-2][j-2] + 1 需要两行之前的值，所以不能像 Levenshtein 那样只留两行。
            Collections::SmallVector<SizeType, InlineDpCapacity> firstRow;
            Collections::SmallVector<SizeType, InlineDpCapacity> secondRow;
            Collections::SmallVector<SizeType, InlineDpCapacity> thirdRow;
            firstRow.Resize(lengthB + 1);
            secondRow.Resize(lengthB + 1);
            thirdRow.Resize(lengthB + 1);
            SizeType* beforePrevious = firstRow.Data();
            SizeType* previous = secondRow.Data();
            SizeType* current = thirdRow.Data();

            for (SizeType j = 0; j <= lengthB; ++j)
            {
                previous[j] = j;
            }

            for (SizeType i = 1; i <= lengthA; ++i)
            {
                current[0] = i;
                const char source = textA[i - 1];
                for (SizeType j = 1; j <= lengthB; ++j)
                {
                    const char target = textB[j - 1];
                    const SizeType substitution = previous[j - 1] + (source == target ? 0 : 1);
                    const SizeType deletion = previous[j] + 1;
                    const SizeType insertion = current[j - 1] + 1;
                    SizeType best = std::min(substitution, std::min(deletion, insertion));

                    // 相邻换位：a[i-2..i-1] == "xy"、b[j-2..j-1] == "yx" 时，
                    // 由 d[i-2][j-2] 经一次换位得到 d[i][j]。
                    if (i > 1 && j > 1 && source == textB[j - 2] && textA[i - 2] == target)
                    {
                        best = std::min(best, beforePrevious[j - 2] + 1);
                    }

                    current[j] = best;
                }

                // 三行整体前移：beforePrevious ← previous ← current（只换指针，不搬元素）。
                SizeType* const rotatedRow = beforePrevious;
                beforePrevious = previous;
                previous = current;
                current = rotatedRow;
            }

            return previous[lengthB];
        }

        /// <summary>Hamming 距离：仅统计对应位置上不同字节的个数。</summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <returns>不同字节的个数。</returns>
        /// <exception cref="ArgumentException">两个视图长度不等时抛出。</exception>
        /// <remarks>
        /// Hamming 距离只对等长序列有定义（编码理论里的定长码字、DNA 等长片段）。
        /// 长度不等时「哪个位置对齐」本身就没有答案，与其返回一个会被误读的数字，
        /// 不如让调用方显式处理：需要容忍长度差异请改用 Levenshtein。
        /// 时间复杂度 O(min(m,n))，空间复杂度 O(1)。
        /// </remarks>
        [[nodiscard]] static SizeType Hamming(StringView a, StringView b)
        {
            const SizeType length = a.Length();
            if (length != b.Length())
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "Hamming distance requires both strings to have the same length.",
                    "b");
            }

            const char* textA = a.Data();
            const char* textB = b.Data();
            SizeType distance = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (textA[i] != textB[i])
                {
                    ++distance;
                }
            }
            return distance;
        }

        /// <summary>
        /// 最长公共子序列（LCS）的长度。与 Levenshtein 互补：
        /// <c>LCS = (m + n - InsertDeleteDistance) / 2</c>，本题只暴露长度本身。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <returns>最长公共子序列的字节长度。</returns>
        /// <remarks>
        /// 动态规划 <c>l[i][j] = a[i-1] == b[j-1] ? l[i-1][j-1] + 1 : max(l[i-1][j], l[i][j-1])</c>，
        /// 同样只依赖上一行，滚动数组压到 O(min(m,n))。
        /// 用途：diff 的「相同部分」度量、抄袭检测的连续片段长度、以及由
        /// <c>m + n - 2*LCS</c> 反推只含插入/删除的编辑距离。
        /// 时间复杂度 O(m*n)，空间复杂度 O(min(m,n))。
        /// </remarks>
        [[nodiscard]] static SizeType LongestCommonSubsequence(StringView a, StringView b)
        {
            SizeType lengthA = a.Length();
            SizeType lengthB = b.Length();

            if (lengthA == 0 || lengthB == 0)
            {
                return 0;
            }

            const char* textA = a.Data();
            const char* textB = b.Data();

            if (lengthA < lengthB)
            {
                std::swap(textA, textB);
                std::swap(lengthA, lengthB);
            }

            Collections::SmallVector<SizeType, InlineDpCapacity> firstRow;
            Collections::SmallVector<SizeType, InlineDpCapacity> secondRow;
            firstRow.Resize(lengthB + 1, 0);
            secondRow.Resize(lengthB + 1, 0);
            SizeType* previous = firstRow.Data();
            SizeType* current = secondRow.Data();

            for (SizeType i = 1; i <= lengthA; ++i)
            {
                const char source = textA[i - 1];
                for (SizeType j = 1; j <= lengthB; ++j)
                {
                    if (source == textB[j - 1])
                    {
                        current[j] = previous[j - 1] + 1;
                    }
                    else
                    {
                        current[j] = std::max(previous[j], current[j - 1]);
                    }
                }
                SizeType* const rowTemporary = previous;
                previous = current;
                current = rowTemporary;
            }

            return previous[lengthB];
        }

        // --------------------------------------------------------------------
        //  相似系数（[0,1]，1 表示完全相同）
        // --------------------------------------------------------------------
        /// <summary>
        /// Jaro 相似度（Jaro 1989）：统计「匹配窗口内」的匹配字节数与换位次数。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <returns>[0,1] 区间内的相似度；两串都为空时为 1，仅一侧为空时为 0。</returns>
        /// <remarks>
        /// 匹配窗口 <c>w = max(0, floor(max(m,n)/2) - 1)</c>：位置 i 的字节只能在
        /// b 的 [i-w, i+w] 内寻找匹配，这样允许「局部错位」而不像 Hamming 那样
        /// 逐位对齐。匹配后再按顺序比较两边的匹配序列，错位对数除以 2 即换位数 t
        /// （一对互换的字节会在两个方向各被计一次）。最终
        /// <c>(m/|a| + m/|b| + (m - t/2)/m) / 3</c>，三项分别衡量
        /// 「a 被覆盖的比例」「b 被覆盖的比例」「匹配的顺序一致性」。
        /// 选择 Jaro 而不是纯编辑距离：它对换位、以及长度差异大的短串更宽容，
        /// 适合人名 / 地址这类「顺序可能颠倒」的记录匹配。
        /// 时间复杂度最坏 O(m*n)（窗口受限时约 O(m*w)），空间复杂度 O(m+n)。
        /// </remarks>
        [[nodiscard]] static Float64 Jaro(StringView a, StringView b)
        {
            // 字节语义 = 把每个字节当作一个"元素"（值 0..255）走同一套核心。
            // 零分配：ByteElementView 直接在原字节上取元素，不落临时向量。
            ByteElementView viewA(a.Data(), a.Length());
            ByteElementView viewB(b.Data(), b.Length());
            return JaroFromView(viewA, viewB);
        }

    private:
        /// <summary>元素序列的轻量视图：size() + operator[]（返回 UInt32）。</summary>
        struct ByteElementView final
        {
            /// <summary>字节首地址。</summary>
            const char* Data;
            /// <summary>字节数。</summary>
            SizeType Length;

            /// <summary>元素数。</summary>
            [[nodiscard]] SizeType size() const noexcept { return Length; }

            /// <summary>第 i 个元素（无符号字节值）。</summary>
            [[nodiscard]] UInt32 operator[](SizeType index) const noexcept
            {
                return static_cast<UInt32>(static_cast<unsigned char>(Data[index]));
            }
        };

        /// <summary>码点向量的视图适配。</summary>
        struct CodepointElementView final
        {
            /// <summary>码点数组指针。</summary>
            const UInt32* Data;
            /// <summary>码点数。</summary>
            SizeType Length;

            /// <summary>码点数组的视图构造。</summary>
            explicit CodepointElementView(const std::vector<UInt32>& values) noexcept
                : Data(values.data())
                , Length(static_cast<SizeType>(values.size()))
            {
            }

            /// <summary>元素数。</summary>
            [[nodiscard]] SizeType size() const noexcept { return Length; }

            /// <summary>第 i 个码点。</summary>
            [[nodiscard]] UInt32 operator[](SizeType index) const noexcept
            {
                return Data[index];
            }
        };

        /// <summary>Jaro 核心实现在元素视图上（字节版与码点版共用）。</summary>
        /// <param name="viewA">元素序列视图 A。</param>
        /// <param name="viewB">元素序列视图 B。</param>
        /// <returns>Jaro 相似度。</returns>
        /// <remarks>
        /// 算法：匹配窗口 floor(max/2)-1（短串下限截 0），一对一贪心匹配，
        /// 匹配序列同序不同值的对数 / 2 为换位数。空串语义由调用方入口处理。
        /// </remarks>
        template <typename TViewA, typename TViewB>
        [[nodiscard]] static Float64 JaroFromView(const TViewA& viewA, const TViewB& viewB)
        {
            const SizeType lengthA = viewA.size();
            const SizeType lengthB = viewB.size();

            // 两串都空视为完全一致；仅一侧为空则毫无共同元素。
            if (lengthA == 0 && lengthB == 0)
            {
                return 1.0;
            }
            if (lengthA == 0 || lengthB == 0)
            {
                return 0.0;
            }

            const SizeType maxLength = std::max(lengthA, lengthB);
            // floor(max/2) - 1，并对 <2 的短串下限截到 0（无符号运算不能出现 -1）。
            SizeType window = maxLength / 2;
            window = (window > 0) ? (window - 1) : 0;

            // matched* 只标记「这个位置已被某次匹配占用」，保证一对一匹配（不重复计数）。
            // 用 unsigned char 而非 vector<bool>：位代理的读改写开销在热点循环里显著。
            std::vector<unsigned char> matchedA(lengthA, 0);
            std::vector<unsigned char> matchedB(lengthB, 0);

            SizeType matches = 0;
            for (SizeType i = 0; i < lengthA; ++i)
            {
                const SizeType start = (i > window) ? (i - window) : 0;
                const SizeType end = std::min(i + window, lengthB - 1);
                for (SizeType j = start; j <= end; ++j)
                {
                    if (matchedB[j] || viewA[i] != viewB[j])
                    {
                        continue;
                    }
                    matchedA[i] = true;
                    matchedB[j] = true;
                    ++matches;
                    break;
                }
            }

            if (matches == 0)
            {
                return 0.0;
            }

            // 按索引顺序走一遍两边的匹配序列，统计「同序但不同元素」的位置数。
            SizeType transpositions = 0;
            SizeType cursorB = 0;
            for (SizeType i = 0; i < lengthA; ++i)
            {
                if (!matchedA[i])
                {
                    continue;
                }
                while (!matchedB[cursorB])
                {
                    ++cursorB;
                }
                if (viewA[i] != viewB[cursorB])
                {
                    ++transpositions;
                }
                ++cursorB;
            }

            const Float64 matched = static_cast<Float64>(matches);
            const Float64 halfTranspositions = static_cast<Float64>(transpositions) / 2.0;
            const Float64 termA = matched / static_cast<Float64>(lengthA);
            const Float64 termB = matched / static_cast<Float64>(lengthB);
            const Float64 termOrder = (matched - halfTranspositions) / matched;

            return (termA + termB + termOrder) / 3.0;
        }

        /// <summary>Jaro 核心实现在元素序列上（码点版入口；保留向量形态便于测试）。</summary>
        /// <param name="elementsA">元素序列 A。</param>
        /// <param name="elementsB">元素序列 B。</param>
        /// <returns>Jaro 相似度。</returns>
        [[nodiscard]] static Float64 JaroFromElements(const std::vector<UInt32>& elementsA,
                                                      const std::vector<UInt32>& elementsB)
        {
            CodepointElementView viewA(elementsA);
            CodepointElementView viewB(elementsB);
            return JaroFromView(viewA, viewB);
        }

        /// <summary>
        /// 把文本切成字素簇，并把每个簇映射为共享 id 表里的元素 id
        /// （相同码点子序列共享同一 id）。字素簇级相似度族共用的定位层。
        /// </summary>
        /// <param name="text">待切分文本。</param>
        /// <param name="sharedIds">
        /// 调用方持有的簇 → id 表：**同一对比较的两串必须共用同一张表**，
        /// 否则两串的不同簇会拿到相同 id（kitten 的 k 与 sitting 的 s 都
        /// 是 0），跨串比较全部失真。
        /// </param>
        /// <returns>按簇顺序排列的元素 id 序列。</returns>
        /// <remarks>
        /// 簇切分基于原始字节（GraphemeClusters::Segment，UAX #29），而
        /// DecodeCodepoints 不记录字节偏移，因此沿字节重新推进一遍
        /// （CharWidth::DecodeUtf8）建立"码点下标 → 字节起点"对照，再用
        /// 二分把每个簇的 ByteStart/ByteEnd 映射回码点子序列。
        /// </remarks>
        [[nodiscard]] static std::vector<SizeType> GraphemeElementIds(
            StringView text, std::map<std::vector<UInt32>, SizeType>& sharedIds)
        {
            std::vector<UInt32> codepoints;
            DecodeCodepoints(text, codepoints);
            const Collections::List<GraphemeCluster> clusters =
                GraphemeClusters::Segment(text.Data(), text.Length());
            // 码点数组的字节起点：DecodeCodepoints 不记录偏移，这里用
            // CharWidth::DecodeUtf8 重新沿字节推进，与码点数组一一对应。
            std::vector<SizeType> codepointStarts;
            codepointStarts.reserve(codepoints.size() + 1);
            {
                const char* data = text.Data();
                const SizeType length = text.Length();
                SizeType index = 0;
                while (index < length)
                {
                    codepointStarts.push_back(index);
                    (void)CharWidth::DecodeUtf8(data, length, index);
                }
                codepointStarts.push_back(length);
            }

            std::vector<SizeType> ids;
            ids.reserve(clusters.Count());
            for (const GraphemeCluster& cluster : clusters)
            {
                // 用二分定位簇起点/终点对应的码点下标
                const auto lowerOf = [&codepointStarts](SizeType byteIndex) {
                    return static_cast<SizeType>(
                        std::lower_bound(codepointStarts.begin(),
                                         codepointStarts.end(), byteIndex) -
                        codepointStarts.begin());
                };
                const SizeType first = lowerOf(cluster.ByteStart);
                SizeType last = lowerOf(cluster.ByteEnd);
                if (last < first || last > codepoints.size()) { last = first; }
                std::vector<UInt32> sequence(codepoints.begin() +
                                                 static_cast<std::ptrdiff_t>(first),
                                             codepoints.begin() +
                                                 static_cast<std::ptrdiff_t>(last));
                auto found = sharedIds.find(sequence);
                if (found == sharedIds.end())
                {
                    const SizeType newId = sharedIds.size();
                    sharedIds.emplace(std::move(sequence), newId);
                    ids.push_back(newId);
                }
                else
                {
                    ids.push_back(found->second);
                }
            }
            return ids;
        }

        /// <summary>把 SizeType 的元素 id 序列窄化成核心所需的 UInt32 序列。</summary>
        /// <param name="ids">元素 id 序列。</param>
        /// <returns>同序的 UInt32 序列。</returns>
        /// <remarks>
        /// id 是簇在共享表里的序号，簇数远小于 UInt32 上限，窄化无损。
        /// </remarks>
        [[nodiscard]] static std::vector<UInt32> NarrowElementIds(
            const std::vector<SizeType>& ids)
        {
            return std::vector<UInt32>(ids.begin(), ids.end());
        }

    public:
        /// <summary>
        /// Jaro 相似度的 **Unicode 码点级**变体（第 58 轮码点化工作的延续）。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <returns>Jaro 相似度。</returns>
        /// <remarks>
        /// 字节版对多字节 UTF-8 的匹配窗口和换位统计都被字节边界扭曲；
        /// 码点版把多字节字符当一个"元素"。两串都空 → 1.0；仅一侧空 → 0.0。
        /// </remarks>
        [[nodiscard]] static Float64 JaroCodepoints(StringView a, StringView b)
        {
            std::vector<UInt32> codepointsA;
            std::vector<UInt32> codepointsB;
            DecodeCodepoints(a, codepointsA);
            DecodeCodepoints(b, codepointsB);
            return JaroFromElements(codepointsA, codepointsB);
        }

        /// <summary>
        /// Jaro-Winkler 相似度的码点级变体：前缀奖励按**码点**计数。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <param name="prefixScale">前缀奖励系数 p，经典取值 0.1。</param>
        /// <param name="maxPrefix">参与奖励的最大前缀长度，经典取值 4。</param>
        /// <returns>[0,1] 区间内的相似度。</returns>
        /// <remarks>
        /// "héllo" vs "hello"：码点版共同前缀是 1（h 之后 é≠e），字节版会把
        /// é 的首字节也算进前缀——多字节字符的 Winkler 加成应当按码点计。
        /// 0.7 门槛与 maxPrefix=4 上限同字节版。
        /// </remarks>
        [[nodiscard]] static Float64 JaroWinklerCodepoints(StringView a, StringView b,
                                                           Float64 prefixScale = 0.1,
                                                           SizeType maxPrefix = 4)
        {
            const Float64 jaro = JaroCodepoints(a, b);
            if (jaro <= 0.7)
            {
                return jaro;
            }

            std::vector<UInt32> codepointsA;
            std::vector<UInt32> codepointsB;
            DecodeCodepoints(a, codepointsA);
            DecodeCodepoints(b, codepointsB);
            const SizeType limit = std::min(std::min(codepointsA.size(), codepointsB.size()),
                                            maxPrefix);
            SizeType prefix = 0;
            while (prefix < limit && codepointsA[prefix] == codepointsB[prefix])
            {
                ++prefix;
            }
            if (prefix == 0)
            {
                return jaro;
            }
            const Float64 boosted =
                jaro + static_cast<Float64>(prefix) * prefixScale * (1.0 - jaro);
            return std::min(boosted, 1.0);
        }

        /// <summary>
        /// Dice 系数的码点级变体：n-gram 按**码点**切分（字节版的"日本語"二元
        /// gram 会切出跨字符的错位组合）。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <param name="gramSize">n-gram 长度（≥1）。</param>
        /// <returns>[0,1] 区间内的重叠度。</returns>
        [[nodiscard]] static Float64 DiceCoefficientCodepoints(StringView a, StringView b,
                                                               SizeType gramSize = 2)
        {
            if (gramSize == 0)
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "gramSize must be greater than zero.",
                    "gramSize");
            }
            std::vector<UInt32> codepointsA;
            std::vector<UInt32> codepointsB;
            DecodeCodepoints(a, codepointsA);
            DecodeCodepoints(b, codepointsB);
            const SizeType lengthA = static_cast<SizeType>(codepointsA.size());
            const SizeType lengthB = static_cast<SizeType>(codepointsB.size());
            if (lengthA < gramSize || lengthB < gramSize)
            {
                // 没有 gram 可比较：只能退化为「是否完全相同」。
                return (lengthA == lengthB && codepointsA == codepointsB) ? 1.0 : 0.0;
            }
            const SizeType countA = lengthA - gramSize + 1;
            const SizeType countB = lengthB - gramSize + 1;
            std::vector<std::vector<UInt32>> gramsA;
            std::vector<std::vector<UInt32>> gramsB;
            gramsA.reserve(countA);
            gramsB.reserve(countB);
            for (SizeType i = 0; i < countA; ++i)
            {
                gramsA.emplace_back(codepointsA.begin() + static_cast<std::ptrdiff_t>(i),
                                    codepointsA.begin() + static_cast<std::ptrdiff_t>(i + gramSize));
            }
            for (SizeType i = 0; i < countB; ++i)
            {
                gramsB.emplace_back(codepointsB.begin() + static_cast<std::ptrdiff_t>(i),
                                    codepointsB.begin() + static_cast<std::ptrdiff_t>(i + gramSize));
            }
            std::sort(gramsA.begin(), gramsA.end());
            std::sort(gramsB.begin(), gramsB.end());
            SizeType common = 0;
            SizeType i = 0;
            SizeType j = 0;
            while (i < countA && j < countB)
            {
                if (gramsA[i] == gramsB[j])
                {
                    ++common;
                    ++i;
                    ++j;
                }
                else if (gramsA[i] < gramsB[j])
                {
                    ++i;
                }
                else
                {
                    ++j;
                }
            }
            return (2.0 * static_cast<Float64>(common)) /
                   (static_cast<Float64>(countA) + static_cast<Float64>(countB));
        }

        /// <summary>
        /// Jaro-Winkler 相似度（Winkler 1990）：在 Jaro 之上奖励共同前缀。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <param name="prefixScale">前缀奖励系数 p，经典取值 0.1。</param>
        /// <param name="maxPrefix">参与奖励的最大前缀长度，经典取值 4。</param>
        /// <returns>[0,1] 区间内的相似度。</returns>
        /// <remarks>
        /// <c>jw = jaro + prefix * p * (1 - jaro)</c>，其中 prefix 是两串从头开始
        /// 相同的字节数（上限 <paramref name="maxPrefix"/>）。
        /// 只在 <c>jaro &gt; 0.7</c> 时应用：这是 Winkler 原始定义里的门槛，
        /// 因为低相似度的串即便前缀相同也不足采信（典型如 "AB..." vs "AC..."），
        /// 强行加成会把一批本来不像的记录推过判定阈值。上限 4 同理，
        /// 长共同前缀更多来自命名模板而非真实相似性。
        /// 时间复杂度同 Jaro 再加 O(min(m,n,maxPrefix))，空间复杂度 O(m+n)。
        /// </remarks>
        [[nodiscard]] static Float64 JaroWinkler(StringView a, StringView b, Float64 prefixScale = 0.1,
                                                 SizeType maxPrefix = 4)
        {
            const Float64 jaro = Jaro(a, b);

            // 0.7 是 Winkler 的门槛：低于它不做前缀奖励。
            if (jaro <= 0.7)
            {
                return jaro;
            }

            const SizeType limit = std::min(std::min(a.Length(), b.Length()), maxPrefix);
            const char* textA = a.Data();
            const char* textB = b.Data();

            SizeType prefix = 0;
            while (prefix < limit && textA[prefix] == textB[prefix])
            {
                ++prefix;
            }

            if (prefix == 0)
            {
                return jaro;
            }

            const Float64 boosted = jaro + static_cast<Float64>(prefix) * prefixScale * (1.0 - jaro);
            // 理论上 p <= 0.25 且 prefix <= 4 时不会越界，但 p 是调用方传入的，
            // 夹一次上下界以保证返回值仍落在 [0,1] 的契约内。
            return std::min(boosted, 1.0);
        }

        /// <summary>
        /// Dice 系数（Dice 1945）：两个字节 n-gram 多重集合的重叠度，
        /// <c>2 * |交集| / (|A| + |B|)</c>。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <param name="gramSize">n-gram 长度，默认 2（bigram）。</param>
        /// <returns>[0,1] 区间内的相似度。</returns>
        /// <exception cref="ArgumentException"><paramref name="gramSize"/> 为 0 时抛出。</exception>
        /// <remarks>
        /// 用「多重集合」而不是集合：重复出现的 bigram 必须重复计数，否则
        /// "aaaa" 与 "aa" 会被判成完全相似。实现上把每个 gram 的起始指针收集起来，
        /// 按 gramSize 个字节排序后双指针求交，避免为每个 gram 分配一个 std::string；
        /// 时间复杂度 O(k log k)（k = 各串 gram 数），空间复杂度 O(k)。
        /// 串长不足 gramSize 时产生不了任何 gram：两串相等（含都为空）返回 1，
        /// 否则返回 0 —— 这样 "a" vs "a" 不会被误判成 0 分。
        /// </remarks>
        [[nodiscard]] static Float64 DiceCoefficient(StringView a, StringView b, SizeType gramSize = 2)
        {
            if (gramSize == 0)
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "gramSize must be greater than zero.",
                    "gramSize");
            }

            const SizeType lengthA = a.Length();
            const SizeType lengthB = b.Length();

            if (lengthA < gramSize || lengthB < gramSize)
            {
                // 没有 gram 可比较：只能退化为「是否完全相同」。
                return (lengthA == lengthB && std::equal(a.Data(), a.Data() + lengthA, b.Data())) ? 1.0 : 0.0;
            }

            const SizeType countA = lengthA - gramSize + 1;
            const SizeType countB = lengthB - gramSize + 1;

            std::vector<const char*> gramsA;
            std::vector<const char*> gramsB;
            gramsA.reserve(countA);
            gramsB.reserve(countB);

            for (SizeType i = 0; i < countA; ++i)
            {
                gramsA.push_back(a.Data() + i);
            }
            for (SizeType i = 0; i < countB; ++i)
            {
                gramsB.push_back(b.Data() + i);
            }

            // 定长 gram 的字典序比较：先比第一个不同字节，全同则视为相等。
            const auto less = [gramSize](const char* left, const char* right)
            {
                return std::lexicographical_compare(left, left + gramSize, right, right + gramSize);
            };
            std::sort(gramsA.begin(), gramsA.end(), less);
            std::sort(gramsB.begin(), gramsB.end(), less);

            // 双指针求多重集合交集：相等就双双前进，保证重复 gram 被逐个抵消。
            SizeType common = 0;
            SizeType i = 0;
            SizeType j = 0;
            while (i < countA && j < countB)
            {
                const char* left = gramsA[i];
                const char* right = gramsB[j];
                if (std::equal(left, left + gramSize, right))
                {
                    ++common;
                    ++i;
                    ++j;
                }
                else if (less(left, right))
                {
                    ++i;
                }
                else
                {
                    ++j;
                }
            }

            return (2.0 * static_cast<Float64>(common)) / static_cast<Float64>(countA + countB);
        }

        /// <summary>
        /// 归一化 Levenshtein 相似度：<c>1 - distance / max(|a|, |b|)</c>。
        /// </summary>
        /// <param name="a">第一个视图。</param>
        /// <param name="b">第二个视图。</param>
        /// <returns>[0,1] 区间内的相似度；两串都为空时为 1。</returns>
        /// <remarks>
        /// 距离本身无上界（随串长增长），无法跨记录比较；除以最长串长度把它拉回
        /// [0,1]，等价于「编辑代价占串长的比例」。除以 max 而不是 min 是为了让
        /// 「空串 vs 任意串」得到 0 而不是除零或负值。
        /// 时间复杂度同 Levenshtein，空间复杂度 O(min(m,n))。
        /// </remarks>
        [[nodiscard]] static Float64 NormalizedLevenshtein(StringView a, StringView b)
        {
            const SizeType maxLength = std::max(a.Length(), b.Length());
            if (maxLength == 0)
            {
                return 1.0;
            }

            const SizeType distance = Levenshtein(a, b);
            return 1.0 - static_cast<Float64>(distance) / static_cast<Float64>(maxLength);
        }
    };
}  // namespace ASL::Text
