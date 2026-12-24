#pragma once

// ============================================================================
//  ASL/Bioinformatics/SequenceAlgorithms.h
//  序列统计与注释类算法：k-mer 计数、ORF 查找、组成统计、FASTA 读写
//
//  定位
//  --------------------------------------------------------------------------
//    本头只放"统计 / 注释"这一层；比对（Alignment.h）、翻译与密码子表
//    （GeneticCode.h）、FASTA/FASTQ 基础解析（Sequence.h）已经存在，这里
//    直接复用，不重复实现：
//      * 反向互补的通用语义由 KmerCounter::ReverseComplement 提供（与
//        Sequences 的版本差异见该函数说明：非 ACGT 字符原样保留而非改写为 N）；
//      * ORF 的肽链用 GeneticCode::Translate 生成；
//      * FASTA 解析委托 Sequences::TryParseFasta；
//      * GcContent 委托 Sequences::GcContent。
//
//  共同约定
//  --------------------------------------------------------------------------
//    * 坐标体系：Start / Length 全部是 0 基半开区间 [Start, Start+Length)；
//      Orf::Length 含终止密码子（见 OrfFinder）。
//    * 链方向：ReverseStrand == false 表示序列自身（forward），true 表示其
//      反向互补链（reverse），此时 Start 已映射回原序列坐标。
//    * 碱基识别只认 A/C/G/T（大小写不敏感）；U、N、'-' 及其他字节一律按
//      "非 ACGT"处理，不参与 k-mer、不计入 GC 分母。
//    * 不抛异常：非法参数返回空容器 / 默认对象 / false。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../IO/File.h"
#include "../String.h"
#include "GeneticCode.h"
#include "Sequence.h"

#include <cstdio>

namespace ASL::Bioinformatics
{
    /// <summary>本头内部共用的字符与数值处理，不对外暴露。</summary>
    namespace SequenceAlgorithmsDetail
    {
        /// <summary>纯 ASCII 大写化；不依赖 locale，任何字节都安全。</summary>
        /// <param name="character">输入字符。</param>
        /// <returns>小写字母转大写，其余原样返回。</returns>
        [[nodiscard]] inline char ToUpper(char character) noexcept
        {
            return (character >= 'a' && character <= 'z')
                       ? static_cast<char>(character - 'a' + 'A')
                       : character;
        }

        /// <summary>是否为可参与 k-mer / GC 计算的规范碱基（A/C/G/T）。</summary>
        /// <param name="character">输入字符，大小写均可。</param>
        /// <returns>A/C/G/T（含小写）返回 true。</returns>
        [[nodiscard]] inline bool IsCanonicalBase(char character) noexcept
        {
            switch (ToUpper(character))
            {
            case 'A': case 'C': case 'G': case 'T':
                return true;
            default:
                return false;
            }
        }

        /// <summary>把无符号整数追加到文本，避免引入 String::Format 的重型依赖。</summary>
        /// <param name="text">输出文本。</param>
        /// <param name="value">待写入的整数。</param>
        inline void AppendUnsigned(String& text, unsigned long long value)
        {
            char buffer[24] = {};
            const int written = std::snprintf(buffer, sizeof(buffer), "%llu", value);
            if (written > 0)
            {
                text += buffer;
            }
        }

        /// <summary>把浮点数按 4 位小数追加到文本。</summary>
        /// <param name="text">输出文本。</param>
        /// <param name="value">待写入的数值。</param>
        inline void AppendFixed(String& text, double value)
        {
            char buffer[64] = {};
            const int written = std::snprintf(buffer, sizeof(buffer), "%.4f", value);
            if (written > 0)
            {
                text += buffer;
            }
        }
    }  // namespace SequenceAlgorithmsDetail

    /// <summary>
    /// k-mer 计数与核酸基础度量。全部静态函数，无可配置状态。
    /// </summary>
    /// <remarks>
    /// k 上限固定为 31：k-mer 表用 String 存储，31 已足够覆盖常规种子/索引场景，
    /// 同时避免 <c>4^k</c> 级别的内存承诺；更大的 k 直接返回空表而不是截断。
    /// </remarks>
    class KmerCounter final
    {
    public:
        /// <summary>允许的最大 k 值。</summary>
        static constexpr UInt32 MaxKmerLength = 31;

        /// <summary>禁用实例化：本类只承载静态函数。</summary>
        KmerCounter() = delete;

        /// <summary>统计全部 k-mer 的出现次数。</summary>
        /// <param name="sequence">核酸序列，大小写不敏感。</param>
        /// <param name="k">k-mer 长度，有效范围 1..31。</param>
        /// <returns>
        /// 键为大写 k-mer、值为出现次数的字典；k 越界或序列短于 k 时返回空表。
        /// 任一碱基不是 A/C/G/T 的窗口整段跳过（该窗口不产生 k-mer），
        /// 而不只是丢弃该字符，以免 N 两侧的碱基被错误拼成一个新 k-mer。
        /// </returns>
        [[nodiscard]] static Collections::Dictionary<String, UInt32> Count(const String& sequence,
                                                                          UInt32 k)
        {
            Collections::Dictionary<String, UInt32> counts;
            if (k == 0 || k > MaxKmerLength || sequence.Length() < k)
            {
                return counts;
            }
            const SizeType width = k;
            const SizeType length = sequence.Length();
            for (SizeType index = 0; index + width <= length; ++index)
            {
                String kmer;
                kmer.Reserve(width);
                bool canonical = true;
                for (SizeType offset = 0; offset < width; ++offset)
                {
                    const char base = sequence[index + offset];
                    if (!SequenceAlgorithmsDetail::IsCanonicalBase(base))
                    {
                        canonical = false;
                        break;
                    }
                    kmer.PushBack(SequenceAlgorithmsDetail::ToUpper(base));
                }
                if (!canonical)
                {
                    continue;
                }
                ++counts[kmer];
            }
            return counts;
        }

        /// <summary>只保留出现次数达到阈值的 k-mer。</summary>
        /// <param name="sequence">核酸序列。</param>
        /// <param name="k">k-mer 长度，有效范围 1..31。</param>
        /// <param name="minCount">最小出现次数；传 0 等价于不筛选（全部保留）。</param>
        /// <returns>筛选后的字典；k 越界时为空表。</returns>
        [[nodiscard]] static Collections::Dictionary<String, UInt32> Frequent(const String& sequence,
                                                                             UInt32 k,
                                                                             UInt32 minCount)
        {
            const Collections::Dictionary<String, UInt32> all = Count(sequence, k);
            Collections::Dictionary<String, UInt32> filtered;
            for (auto iterator = all.Begin(); iterator != all.End(); ++iterator)
            {
                if (iterator->Second >= minCount)
                {
                    filtered.Insert(iterator->First, iterator->Second);
                }
            }
            return filtered;
        }

        /// <summary>反向互补：A&lt;-&gt;T、C&lt;-&gt;G，其余字符原样保留。</summary>
        /// <param name="sequence">输入序列。</param>
        /// <returns>
        /// 反向互补串。大小写跟随输入（'a' 得 't'）；N、'-' 等非 ACGT 字符
        /// 不参与互补、按原字符原样写入，因此不会像 Sequences::ReverseComplement
        /// 那样把未知碱基改写成 'N'，便于在带 gap / 小写软屏蔽的序列上保真往返。
        /// </returns>
        [[nodiscard]] static String ReverseComplement(const String& sequence)
        {
            String result;
            result.Reserve(sequence.Length());
            for (SizeType index = sequence.Length(); index > 0; --index)
            {
                switch (sequence[index - 1])
                {
                case 'A': result.PushBack('T'); break;
                case 'T': result.PushBack('A'); break;
                case 'C': result.PushBack('G'); break;
                case 'G': result.PushBack('C'); break;
                case 'a': result.PushBack('t'); break;
                case 't': result.PushBack('a'); break;
                case 'c': result.PushBack('g'); break;
                case 'g': result.PushBack('c'); break;
                default:  result.PushBack(sequence[index - 1]); break;
                }
            }
            return result;
        }

        /// <summary>GC 含量。</summary>
        /// <param name="sequence">输入序列。</param>
        /// <returns>G+C 占 A/C/G/T 总数的比例，范围 [0,1]；空序列或全为歧义字符时返回 0。</returns>
        /// <remarks>分母不含 N 等歧义码，与 Sequences::GcContent 的语义一致。</remarks>
        [[nodiscard]] static double GcContent(const String& sequence)
        {
            return static_cast<double>(Sequences::GcContent(sequence));
        }
    };

    /// <summary>
    /// 一个开放阅读框（ORF）。
    /// </summary>
    /// <remarks>
    /// 坐标约定：<c>[Start, Start + Length)</c> 为 0 基半开区间，且 Length
    /// <b>包含</b>起始密码子 ATG 与末尾终止密码子，即 Length 必为 3 的倍数。
    /// 对反向链，Start 已从反向互补坐标映射回原序列：若反向互补链上的 ORF
    /// 起于 s、长 L、原序列长 n，则 Start = n - s - L。
    /// </remarks>
    struct Orf final
    {
        /// <summary>在原序列上的 0 基起点（反向链已映射回原序列坐标）。</summary>
        SizeType Start = 0;
        /// <summary>核苷酸长度，含起始与终止密码子，恒为 3 的倍数。</summary>
        SizeType Length = 0;
        /// <summary>
        /// 读框号。正向为 1..3，对应读框在序列上的偏移 0..2；
        /// 反向为 -1..-3，对应读框在<b>反向互补链</b>上的偏移 0..2
        /// （即 -1 表示反向互补链上从 0 位开始的读框）。
        /// </summary>
        Int32 Frame = 0;
        /// <summary>true 表示该 ORF 位于反向互补链。</summary>
        bool ReverseStrand = false;
        /// <summary>
        /// 肽链（单字母，不含末尾 '*'）。正向链直接翻译原序列片段；反向链翻译
        /// 反向互补链上的对应片段，因此它就是该 ORF 编码的蛋白序列。
        /// 含歧义碱基的密码子由 GeneticCode 翻译为 'X'。
        /// </summary>
        String Protein;
    };

    /// <summary>
    /// 查找 ATG..(TAA|TAG|TGA) 形式的开放阅读框。
    /// </summary>
    /// <remarks>
    /// 扫描规则（每个读框一次线性扫描）：
    /// <list type="number">
    /// <item>仅在"当前没有打开 ORF"时接受 ATG 作为起点；已打开时遇到的内部
    ///       ATG 被忽略，不做嵌套起点枚举。这样做避免了同一读框内起点组合
    ///       爆炸（长度 n 的 ATG 串会产生 O(n^2) 个 ORF）。</item>
    /// <item>遇到终止密码子即收尾，并在收尾后把起点重置为空，允许下游的新
    ///       ATG 开启下一个 ORF；因此同一读框内 ORF 互不重叠。</item>
    /// <item>序列末尾仍未遇到终止密码子的 5' 端 ORF（不完整 ORF）不报告，
    ///       因为其 3' 边界无法由序列自身确定。</item>
    /// <item>不同读框之间、正向与反向链之间的 ORF 可以重叠。</item>
    /// </list>
    /// 返回顺序为：正向 frame 1、2、3，随后反向 frame -1、-2、-3；
    /// 同读框内按起点升序，<b>不</b>按坐标全局排序。
    /// </remarks>
    class OrfFinder final
    {
    public:
        /// <summary>禁用实例化：本类只承载静态函数。</summary>
        OrfFinder() = delete;

        /// <summary>查找所有完整 ORF。</summary>
        /// <param name="sequence">核酸序列，大小写不敏感。</param>
        /// <param name="minNucleotides">最小核苷酸长度（含终止密码子）；短于该值的 ORF 被丢弃。</param>
        /// <param name="includeReverse">是否同时扫描反向互补链。</param>
        /// <returns>ORF 列表；没有命中时为空。</returns>
        [[nodiscard]] static Collections::List<Orf> Find(const String& sequence,
                                                         SizeType minNucleotides = 30,
                                                         bool includeReverse = false)
        {
            Collections::List<Orf> result;
            ScanStrand(sequence, false, minNucleotides, result);
            if (includeReverse)
            {
                const String reverseComplement = KmerCounter::ReverseComplement(sequence);
                ScanStrand(reverseComplement, true, minNucleotides, result);
            }
            return result;
        }

        /// <summary>取最长的 ORF。</summary>
        /// <param name="sequence">核酸序列。</param>
        /// <param name="minNucleotides">最小核苷酸长度（含终止密码子）。</param>
        /// <param name="includeReverse">是否同时扫描反向互补链。</param>
        /// <returns>
        /// 长度最大的 ORF；并列时取扫描顺序中的第一个（先正向、再反向，
        /// 读框 1/2/3 优先）。没有命中时返回默认构造对象（Length == 0、Frame == 0）。
        /// </returns>
        [[nodiscard]] static Orf Longest(const String& sequence, SizeType minNucleotides = 30,
                                         bool includeReverse = false)
        {
            const Collections::List<Orf> candidates =
                Find(sequence, minNucleotides, includeReverse);
            Orf best;
            for (SizeType index = 0; index < candidates.Count(); ++index)
            {
                if (candidates[index].Length > best.Length)
                {
                    best = candidates[index];
                }
            }
            return best;
        }

    private:
        /// <summary>密码子在 ORF 扫描中的角色。</summary>
        enum class CodonKind
        {
            /// <summary>枚举值 <c>Other</c>。</summary>
            Other,  ///< 既不是起始也不是终止（含歧义密码子、非 ACGT 密码子）
            /// <summary>枚举值 <c>Start</c>。</summary>
            Start,  ///< ATG
            /// <summary>枚举值 <c>Stop</c>。</summary>
            Stop,   ///< TAA / TAG / TGA
        };

        /// <summary>对 strand[offset..offset+3) 分类；窗口越界或含歧义碱基时为 Other。</summary>
        /// <param name="strand">被扫描的链。</param>
        /// <param name="offset">密码子起点，须满足 offset + 3 &lt;= Length()。</param>
        /// <returns>密码子角色。</returns>
        [[nodiscard]] static CodonKind ClassifyCodon(const String& strand,
                                                     SizeType offset) noexcept
        {
            char codon[3] = {};
            for (SizeType index = 0; index < 3; ++index)
            {
                const char base = strand[offset + index];
                if (!SequenceAlgorithmsDetail::IsCanonicalBase(base))
                {
                    return CodonKind::Other;
                }
                codon[index] = SequenceAlgorithmsDetail::ToUpper(base);
            }
            if (codon[0] == 'A' && codon[1] == 'T' && codon[2] == 'G')
            {
                return CodonKind::Start;
            }
            const bool taaOrTag = (codon[0] == 'T' && codon[1] == 'A' &&
                                   (codon[2] == 'A' || codon[2] == 'G'));
            const bool tga = (codon[0] == 'T' && codon[1] == 'G' && codon[2] == 'A');
            return (taaOrTag || tga) ? CodonKind::Stop : CodonKind::Other;
        }

        /// <summary>把一条链上的命中组装成 Orf（处理坐标映射与肽链翻译）。</summary>
        /// <param name="strand">被扫描的链（反向时为反向互补串）。</param>
        /// <param name="start">ATG 在该链上的起点。</param>
        /// <param name="span">含终止密码子的核苷酸长度。</param>
        /// <param name="frameOffset">该链上的读框偏移（0..2）。</param>
        /// <param name="reverse">该链是否为反向互补链。</param>
        /// <returns>填充完毕的 ORF。</returns>
        [[nodiscard]] static Orf MakeOrf(const String& strand, SizeType start, SizeType span,
                                         SizeType frameOffset, bool reverse)
        {
            Orf orf;
            orf.Length = span;
            orf.ReverseStrand = reverse;
            orf.Frame = reverse ? -static_cast<Int32>(frameOffset + 1)
                                : static_cast<Int32>(frameOffset + 1);
            // 反向互补满足 rc[i] == original[n-1-i]，故区间
            // rc[start, start+span) 对应 original[n-start-span, n-start)。
            orf.Start = reverse ? (strand.Length() - start - span) : start;
            // span 含终止密码子，翻译只取前 span-3 个碱基；toStop=true 时
            // 若不慎出现内部终止子会截断，而不会把 '*' 写进肽链。
            orf.Protein = GeneticCode::Translate(
                StringView(strand.Data() + start, span - 3), true);
            return orf;
        }

        /// <summary>在单条链的三个读框里各做一次线性扫描，命中追加到 output。</summary>
        /// <param name="strand">被扫描的链。</param>
        /// <param name="reverse">该链是否为反向互补链（决定 Frame 符号与坐标映射）。</param>
        /// <param name="minNucleotides">最小核苷酸长度（含终止密码子）。</param>
        /// <param name="output">输出列表。</param>
        static void ScanStrand(const String& strand, bool reverse, SizeType minNucleotides,
                               Collections::List<Orf>& output)
        {
            const SizeType length = strand.Length();
            const SizeType frameCount = (length < 3) ? length : 3;
            for (SizeType frameOffset = 0; frameOffset < frameCount; ++frameOffset)
            {
                bool open = false;
                SizeType start = 0;
                SizeType position = frameOffset;
                while (position + 3 <= length)
                {
                    const CodonKind kind = ClassifyCodon(strand, position);
                    if (kind == CodonKind::Start)
                    {
                        if (!open)
                        {
                            open = true;
                            start = position;
                        }
                    }
                    else if (kind == CodonKind::Stop && open)
                    {
                        const SizeType span = position + 3 - start;
                        if (span >= minNucleotides)
                        {
                            output.PushBack(MakeOrf(strand, start, span, frameOffset, reverse));
                        }
                        // 收尾后重置起点：同一读框内 ORF 不重叠，避免 5' 端
                        // 多个 ATG 与同一终止子组合出的重复/嵌套结果。
                        open = false;
                    }
                    position += 3;
                }
                // 循环结束时 open == true 表示缺 3' 终止子的不完整 ORF，按约定丢弃。
            }
        }
    };

    /// <summary>一条序列的组成统计结果。</summary>
    struct SequenceStats final
    {
        /// <summary>序列总字符数（含歧义字符，不做任何归一）。</summary>
        SizeType Length = 0;
        /// <summary>
        /// 四种规范碱基的计数，下标固定为 A=0、C=1、G=2、T=3，大小写不敏感。
        /// 用 UInt32 而非 SizeType：单条序列的碱基数远达不到 2^32，可省一半内存。
        /// </summary>
        UInt32 ACgt[4] = {0, 0, 0, 0};
        /// <summary>非 A/C/G/T 的字符数（N、U、'-'、数字等一切其它字节）。</summary>
        SizeType Ambiguous = 0;
        /// <summary>GC 含量，(C+G)/(A+C+G+T)，范围 [0,1]；无规范碱基时为 0。</summary>
        double GcContent = 0.0;
        /// <summary>最长同碱基连续段长度，只统计 A/C/G/T 组成的段。</summary>
        SizeType LongestHomopolymer = 0;

        /// <summary>单行文本摘要，便于日志/表格输出。</summary>
        /// <returns>
        /// 形如 <c>Length=9, A=3, C=3, G=2, T=1, Ambiguous=0, GC=0.5556, LongestHomopolymer=3</c>
        /// 的文本；GC 固定 4 位小数。
        /// </returns>
        [[nodiscard]] String ToText() const
        {
            String text;
            text += "Length=";
            SequenceAlgorithmsDetail::AppendUnsigned(text, Length);
            text += ", A=";
            SequenceAlgorithmsDetail::AppendUnsigned(text, ACgt[0]);
            text += ", C=";
            SequenceAlgorithmsDetail::AppendUnsigned(text, ACgt[1]);
            text += ", G=";
            SequenceAlgorithmsDetail::AppendUnsigned(text, ACgt[2]);
            text += ", T=";
            SequenceAlgorithmsDetail::AppendUnsigned(text, ACgt[3]);
            text += ", Ambiguous=";
            SequenceAlgorithmsDetail::AppendUnsigned(text, Ambiguous);
            text += ", GC=";
            SequenceAlgorithmsDetail::AppendFixed(text, GcContent);
            text += ", LongestHomopolymer=";
            SequenceAlgorithmsDetail::AppendUnsigned(text, LongestHomopolymer);
            return text;
        }
    };

    /// <summary>
    /// 序列组成与测序质量统计。全部静态函数。
    /// </summary>
    class SequenceStatistics final
    {
    public:
        /// <summary>禁用实例化：本类只承载静态函数。</summary>
        SequenceStatistics() = delete;

        /// <summary>统计碱基组成、GC 含量与最长同碱基段。</summary>
        /// <param name="sequence">核酸序列，大小写不敏感。</param>
        /// <returns>统计结果；空序列得到全零对象。</returns>
        /// <remarks>
        /// 同碱基段遇到非 A/C/G/T 字符即中断，因此 "AAA-N-AAA" 的最长段是 3 而不是 7；
        /// 这样歧义区不会被当成真实的多聚碱基。
        /// </remarks>
        [[nodiscard]] static SequenceStats Analyze(const String& sequence)
        {
            SequenceStats stats;
            stats.Length = sequence.Length();
            SizeType currentRun = 0;
            char previousBase = '\0';
            const SizeType sequenceLength = sequence.Length();
            for (SizeType index = 0; index < sequenceLength; ++index)
            {
                const char base = SequenceAlgorithmsDetail::ToUpper(sequence[index]);
                SizeType slot = 4;
                switch (base)
                {
                case 'A': slot = 0; break;
                case 'C': slot = 1; break;
                case 'G': slot = 2; break;
                case 'T': slot = 3; break;
                default:  break;
                }
                if (slot == 4)
                {
                    ++stats.Ambiguous;
                    currentRun = 0;
                    previousBase = '\0';
                    continue;
                }
                ++stats.ACgt[slot];
                if (base == previousBase)
                {
                    ++currentRun;
                }
                else
                {
                    currentRun = 1;
                    previousBase = base;
                }
                if (currentRun > stats.LongestHomopolymer)
                {
                    stats.LongestHomopolymer = currentRun;
                }
            }
            const SizeType canonical = static_cast<SizeType>(stats.ACgt[0]) +
                                       static_cast<SizeType>(stats.ACgt[1]) +
                                       static_cast<SizeType>(stats.ACgt[2]) +
                                       static_cast<SizeType>(stats.ACgt[3]);
            if (canonical != 0)
            {
                stats.GcContent =
                    static_cast<double>(stats.ACgt[1] + stats.ACgt[2]) /
                    static_cast<double>(canonical);
            }
            return stats;
        }

        /// <summary>质量串（Phred+33，即 FASTQ 的 ASCII 质量行）的汇总指标。</summary>
        struct QualitySummary final
        {
            /// <summary>算术平均 Phred 分数。</summary>
            double Mean = 0.0;
            /// <summary>中位数 Phred 分数；偶数个时取中间两个的平均。</summary>
            double Median = 0.0;
            /// <summary>Phred 严格小于 20 的碱基占比，范围 [0,1]。</summary>
            double FractionBelowQ20 = 0.0;
        };

        /// <summary>分析质量串。</summary>
        /// <param name="qualityAscii">FASTQ 质量行原文（未做任何裁剪）。</param>
        /// <returns>均值 / 中位数 / 低于 Q20 比例；空串返回全零。</returns>
        /// <remarks>
        /// Phred = ASCII - 33。小于 33 的字节按 Q0 计（不产生负分数），
        /// 大于 126 的字节按 Q93 计，二者都只影响极端异常输入，不会越界。
        /// </remarks>
        [[nodiscard]] static QualitySummary AnalyzeQuality(const String& qualityAscii)
        {
            QualitySummary summary;
            const SizeType count = qualityAscii.Length();
            if (count == 0)
            {
                return summary;
            }
            // 直方图统计：O(n) 时间、O(1) 空间，无需为求中位数而排序整串。
            UInt32 histogram[128] = {};
            double sum = 0.0;
            for (SizeType index = 0; index < count; ++index)
            {
                int phred = static_cast<int>(static_cast<unsigned char>(qualityAscii[index])) - 33;
                if (phred < 0)
                {
                    phred = 0;
                }
                else if (phred > 127)
                {
                    phred = 127;
                }
                ++histogram[phred];
                sum += static_cast<double>(phred);
            }
            summary.Mean = sum / static_cast<double>(count);

            const SizeType lowerIndex = (count - 1) / 2;
            const SizeType upperIndex = count / 2;
            SizeType cumulative = 0;
            UInt32 lower = 0;
            UInt32 upper = 0;
            bool lowerResolved = false;
            for (int phred = 0; phred < 128; ++phred)
            {
                cumulative += histogram[phred];
                if (!lowerResolved && cumulative > lowerIndex)
                {
                    lower = static_cast<UInt32>(phred);
                    lowerResolved = true;
                }
                if (cumulative > upperIndex)
                {
                    upper = static_cast<UInt32>(phred);
                    break;
                }
            }
            summary.Median = (static_cast<double>(lower) + static_cast<double>(upper)) / 2.0;

            SizeType below = 0;
            for (int phred = 0; phred < 20; ++phred)
            {
                below += histogram[phred];
            }
            summary.FractionBelowQ20 = static_cast<double>(below) / static_cast<double>(count);
            return summary;
        }
    };

    /// <summary>
    /// FASTA 多记录读写。
    /// </summary>
    /// <remarks>
    /// 记录类型直接复用 Sequence.h 的 <see cref="FastaRecord"/>（字段 Name /
    /// Description / Sequence），不在此重复定义同名结构体；需求里的 "Id"
    /// 即该结构的 Name（'>' 之后、首个空白之前的文本）。
    /// 解析同样委托 Sequences::TryParseFasta：忽略空行与 ';' 注释行、序列行
    /// 拼接、剔除空白与数字、序列统一大写。
    /// </remarks>
    class FastaReader final
    {
    public:
        /// <summary>禁用实例化：本类只承载静态函数。</summary>
        FastaReader() = delete;

        /// <summary>解析多记录 FASTA 文本。</summary>
        /// <param name="text">FASTA 文本。</param>
        /// <returns>记录列表；文本非法或没有任何记录时为空列表（不抛异常）。</returns>
        [[nodiscard]] static Collections::List<FastaRecord> Parse(const String& text)
        {
            Collections::List<FastaRecord> records;
            String ignoredError;
            if (!Sequences::TryParseFasta(text, records, &ignoredError))
            {
                return Collections::List<FastaRecord>();
            }
            return records;
        }

        /// <summary>从文件读取并解析 FASTA。</summary>
        /// <param name="path">文件路径（UTF-8；读取时自动识别 BOM）。</param>
        /// <param name="out">成功时写入解析结果；失败时不修改。</param>
        /// <param name="error">失败时的错误信息（可为空字符串）。</param>
        /// <returns>读取且至少解析出一条记录时 true。</returns>
        [[nodiscard]] static bool LoadFile(const String& path, Collections::List<FastaRecord>& out,
                                           String& error)
        {
            String text;
            if (!IO::File::ReadAllText(path, text))
            {
                error = "cannot read FASTA file: ";
                error += path;
                return false;
            }
            Collections::List<FastaRecord> records = Parse(text);
            if (records.IsEmpty())
            {
                error = "no FASTA record parsed from: ";
                error += path;
                return false;
            }
            out = std::move(records);
            error.Clear();
            return true;
        }

        /// <summary>按固定宽度折行输出 FASTA 文本。</summary>
        /// <param name="records">记录列表；空列表返回空文本。</param>
        /// <param name="lineWidth">序列行宽度；传 0 表示不折行（整条序列写在一行）。</param>
        /// <returns>
        /// 以 '\n' 结尾的 FASTA 文本：每条记录先写 <c>&gt;Name[ 空格 Description]</c>，
        /// 再按 lineWidth 切分序列写行。序列中的换行不会被额外插入，也不会被清理，
        /// 因此调用方应保证 Sequence 本身不含空白（Parse/Write 往返时天然成立）。
        /// </returns>
        [[nodiscard]] static String Write(const Collections::List<FastaRecord>& records,
                                          SizeType lineWidth = 60)
        {
            String text;
            for (SizeType index = 0; index < records.Count(); ++index)
            {
                const FastaRecord& record = records[index];
                text.PushBack('>');
                text += record.Name;
                if (!record.Description.IsEmpty())
                {
                    text.PushBack(' ');
                    text += record.Description;
                }
                text.PushBack('\n');
                const SizeType length = record.Sequence.Length();
                if (lineWidth == 0)
                {
                    if (length != 0)
                    {
                        text += record.Sequence;
                        text.PushBack('\n');
                    }
                    continue;
                }
                for (SizeType position = 0; position < length; position += lineWidth)
                {
                    const SizeType remaining = length - position;
                    const SizeType chunk = (remaining < lineWidth) ? remaining : lineWidth;
                    for (SizeType offset = 0; offset < chunk; ++offset)
                    {
                        text.PushBack(record.Sequence[position + offset]);
                    }
                    text.PushBack('\n');
                }
            }
            return text;
        }
    };
}  // namespace ASL::Bioinformatics
