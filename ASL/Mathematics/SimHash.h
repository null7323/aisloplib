#pragma once

/// <summary>
/// ASL/Mathematics/SimHash.h
/// SimHash —— 文本的 64 位相似指纹与近似重复判定（Charikar, 2002）
/// </summary>
/// <remarks>
/// 为什么需要它
/// 判断两段文本是否「近似重复」（转载、改标题、插删一两个词）需要一种
/// 可比较的紧凑表示。逐字比较是 O(n) 且对编辑敏感；精确集合比较要求保存
/// 全部词。SimHash 把任意长度文本压成 64 位，比较只需一次异或 + 位计数，
/// 空间 O(1)、时间 O(1)，天然适合海量文本去重与近邻检索（分桶查表）。
/// </remarks>
/// <remarks>
/// 数学依据
/// Charikar (2002) 的随机超平面（random hyperplane）构造：取随机向量 r，
/// 令 h(x) = sign(r · v(x))，其中 v(x) 是文本的词频向量。两个向量夹角为 θ 时，
/// 单个随机超平面把二者分开的概率恰为 θ/π，故
///     Pr[h(A) == h(B)] = 1 - θ/π，
/// 即指纹的汉明相似度是余弦相似度的单调函数。重复 64 次得到 64 位指纹，
/// 汉明距离的期望约为 64·θ/π。
/// 本实现用「按符号置位」代替真正的随机超平面：对每个特征哈希的每一位
/// 累计 +w / -w，最后取符号。特征哈希的 64 个位在理想情况下相互独立，
/// 每一位等价于一个随机超平面，因此这是上述构造的位并行近似。
/// </remarks>
/// <remarks>
/// 确定性
/// 特征哈希固定为 FNV-1a 64（无随机种子、无进程内状态），权重固定为词的
/// 字节长度。同一输入在任何进程、任何机器、任何调用次序下都得到同一指纹，
/// 因此指纹可直接落盘做跨进程快照比对。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

#include <cstddef>
#include <cstdint>

namespace ASL::Mathematics
{
    namespace Implementation
    {
        /// <summary>FNV-1a 64 的初始基值（2^40 + 2^8 + 0xb3 的十进制展开）。</summary>
        inline constexpr UInt64 Fnv1a64OffsetBasis = 14695981039346656037ull;

        /// <summary>FNV-1a 64 的质数乘子（2^40 + 2^8 + 0xb3）。</summary>
        inline constexpr UInt64 Fnv1a64Prime = 1099511628211ull;

        /// <summary>
        /// 逐字节计算 FNV-1a 64 特征哈希。
        /// 为什么选 FNV-1a：实现只有一次乘法和一次异或，无查表、无分支，
        /// 且不需要随机种子 —— 这正是「同一输入必得同一指纹」的前提。
        /// 为什么按字节而不是按字符：UTF-8 多字节序列的每个字节都 >= 0x80，
        /// 与 ASCII 空白永不混淆，因此中文等多字节文本无需解码也能稳定工作。
        /// </summary>
        /// <param name="data">字节起始地址，可为 nullptr（此时 length 必须为 0）。</param>
        /// <param name="length">字节数。</param>
        /// <returns>64 位特征哈希。</returns>
        [[nodiscard]] inline UInt64 Fnv1a64(const char* data, SizeType length) noexcept
        {
            UInt64 hash = Fnv1a64OffsetBasis;
            for (SizeType i = 0; i < length; ++i)
            {
                // 先异或再乘（FNV-1a 与 FNV-1 的唯一区别，前者雪崩更好）
                hash ^= static_cast<UInt64>(static_cast<unsigned char>(data[i]));
                hash *= Fnv1a64Prime;
            }
            return hash;
        }

        /// <summary>
        /// 判断字节是否为 ASCII 空白，用作分词分隔符。
        /// 只认 ASCII：UTF-8 多字节序列的首字节恒 >= 0xC0、续字节恒在 [0x80,0xBF]，
        /// 均不落在空白集合内，故多字节字符绝不会被误切。
        /// </summary>
        /// <param name="value">待判定的字节。</param>
        /// <returns>是空白返回 true。</returns>
        [[nodiscard]] constexpr bool IsAsciiWhitespace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\n'
                || value == '\r' || value == '\v' || value == '\f';
        }
    }

    /// <summary>
    /// SimHash 指纹算法：把文本映射为 64 位整数，用汉明距离度量相似度。
    /// 全部接口为静态函数、无内部状态，因此天然线程安全且结果可复现。
    /// 该类型不可实例化（final + 私有构造函数由纯静态接口隐含）。
    /// </summary>
    class SimHash final
    {
    private:
        /// <summary>指纹位数。Charikar 构造中重复次数，决定分辨率为 1/64。</summary>
        static constexpr UInt32 FingerprintBits = 64;

        /// <summary>
        /// 把一个特征的单票累加进 64 个位计数器：置位的位 +weight，未置位的位 -weight。
        /// 为什么用有符号累加而不是投票计数：有符号求和的符号直接就是
        /// 「多数超平面指向哪一侧」，且平票（恰为 0）可以显式规定为 0，
        /// 从而保证结果与累加次序完全无关（求和可交换）。
        /// </summary>
        /// <param name="feature">特征哈希（一个词的 FNV-1a 值）。</param>
        /// <param name="weight">该特征的权重，恒为正。</param>
        /// <param name="accumulator">64 个位计数器。</param>
        static void AccumulateFeature(UInt64 feature, std::int64_t weight,
                                      std::int64_t (&accumulator)[FingerprintBits]) noexcept
        {
            for (UInt32 bit = 0; bit < FingerprintBits; ++bit)
            {
                if (((feature >> bit) & 1ull) != 0ull)
                {
                    accumulator[bit] += weight;
                }
                else
                {
                    accumulator[bit] -= weight;
                }
            }
        }

        /// <summary>
        /// 把 64 个位计数器的符号折叠成指纹：严格大于 0 置位，否则（含平票）清零。
        /// 空文本的所有计数器均为 0，因此自然得到指纹 0。
        /// </summary>
        /// <param name="accumulator">64 个位计数器。</param>
        /// <returns>64 位指纹。</returns>
        [[nodiscard]] static UInt64 CombineBits(
            const std::int64_t (&accumulator)[FingerprintBits]) noexcept
        {
            UInt64 fingerprint = 0;
            for (UInt32 bit = 0; bit < FingerprintBits; ++bit)
            {
                if (accumulator[bit] > 0)
                {
                    fingerprint |= (1ull << bit);
                }
            }
            return fingerprint;
        }

    public:
        /// <summary>构造 <c>SimHash</c>：按参数初始化实例。</summary>
        SimHash() = delete;

        /// <summary>
        /// 对整段文本生成 64 位指纹：按 ASCII 空白切词，每个词取 FNV-1a 64 作特征，
        /// 权重取该词的字节长度（越长的词携带越多信息，故话语权更大；
        /// 与经典 TF 权重相比，词长权重无需统计全局词频，单遍流式即可计算）。
        /// 词序不影响结果（集合语义）；空文本或纯空白文本返回 0。
        /// </summary>
        /// <param name="text">UTF-8 文本，可含任意多字节字符。</param>
        /// <returns>64 位指纹；无有效词时为 0。</returns>
        [[nodiscard]] static UInt64 Compute(StringView text)
        {
            std::int64_t accumulator[FingerprintBits] = {};
            const char* data = text.Data();
            const SizeType length = text.Length();

            SizeType index = 0;
            while (index < length)
            {
                // 跳过前导分隔符：连续空白不产生空词，因此与「单词以单空格拼接」等价
                while (index < length && Implementation::IsAsciiWhitespace(data[index]))
                {
                    ++index;
                }
                const SizeType wordStart = index;
                while (index < length && !Implementation::IsAsciiWhitespace(data[index]))
                {
                    ++index;
                }
                const SizeType wordLength = index - wordStart;
                if (wordLength != 0)
                {
                    const UInt64 feature = Implementation::Fnv1a64(data + wordStart, wordLength);
                    AccumulateFeature(feature, static_cast<std::int64_t>(wordLength), accumulator);
                }
            }
            return CombineBits(accumulator);
        }

        /// <summary>
        /// 对调用方已分好的词表生成指纹。权重与 <see cref="Compute(StringView)"/>
        /// 一致（词的字节长度），因此把纯 ASCII 词以单空格拼接后走文本重载，
        /// 结果与本重载完全相同。空词项被跳过（不产生任何票），
        /// 以便与文本重载的空词处理保持一致。
        /// </summary>
        /// <param name="tokens">词表，元素为 UTF-8 字符串。</param>
        /// <returns>64 位指纹；词表为空或全为空串时为 0。</returns>
        [[nodiscard]] static UInt64 Compute(const Collections::List<String>& tokens)
        {
            std::int64_t accumulator[FingerprintBits] = {};
            const SizeType count = tokens.Count();
            for (SizeType i = 0; i < count; ++i)
            {
                const String& token = tokens[i];
                const SizeType tokenLength = token.Length();
                if (tokenLength == 0)
                {
                    continue;
                }
                const UInt64 feature = Implementation::Fnv1a64(token.Data(), tokenLength);
                AccumulateFeature(feature, static_cast<std::int64_t>(tokenLength), accumulator);
            }
            return CombineBits(accumulator);
        }

        /// <summary>
        /// 两个指纹的汉明距离，即不同位的个数，范围 [0, 64]。
        /// 与 <see cref="Similarity"/> 相比，整数距离无浮点误差，适合作为判定阈值。
        /// </summary>
        /// <param name="left">指纹 A。</param>
        /// <param name="right">指纹 B。</param>
        /// <returns>不同位的个数，范围 [0, 64]。</returns>
        [[nodiscard]] static UInt32 HammingDistance(UInt64 left, UInt64 right) noexcept
        {
            return static_cast<UInt32>(ASL::BitOperations::PopCount(left ^ right));
        }

        /// <summary>
        /// 指纹相似度 = 1 - 汉明距离 / 64，范围 [0, 1]。
        /// 依据 Charikar (2002)：该值是余弦相似度 1 - θ/π 的估计，
        /// 因此可用于任何只需相对排序的场景（近邻检索、聚类）。
        /// 自反性：dist(x,x)=0，故相似度恒为 1.0。
        /// </summary>
        /// <param name="left">指纹 A。</param>
        /// <param name="right">指纹 B。</param>
        /// <returns>[0, 1] 内的相似度。</returns>
        [[nodiscard]] static double Similarity(UInt64 left, UInt64 right) noexcept
        {
            return 1.0 - static_cast<double>(HammingDistance(left, right))
                             / static_cast<double>(FingerprintBits);
        }

        /// <summary>
        /// 判定两段文本的指纹是否近似重复（汉明距离不超过阈值）。
        /// 默认阈值 3 是文献中的常用取值：64 位指纹下，不相关文本的距离
        /// 集中在 32 附近（标准差约 4），距离 &lt;= 3 的偶然命中概率极低
        /// （约 1e-6），因此误报率与漏报率都很小。
        /// </summary>
        /// <param name="left">指纹 A。</param>
        /// <param name="right">指纹 B。</param>
        /// <param name="maxDistance">允许的最大汉明距离，默认 3。</param>
        /// <returns>距离不超过阈值返回 true。</returns>
        [[nodiscard]] static bool IsNearDuplicate(UInt64 left, UInt64 right,
                                                  UInt32 maxDistance = 3) noexcept
        {
            return HammingDistance(left, right) <= maxDistance;
        }
    };
}
