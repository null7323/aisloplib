#pragma once

// ============================================================================
//  ASL/Bioinformatics/GeneticCode.h
//  NCBI 标准遗传密码表（transl_table 1）的查询、翻译与序列变换
//
//  约定
//  --------------------------------------------------------------------------
//    * 密码子索引顺序为 A=0 / C=1 / G=2 / T(U)=3，与同目录 Sequence.h 完全一致，
//      这样 64 项表可用 first*16 + second*4 + third 直接定位，无需字符串查找；
//    * 大小写归一与 U->T 折算集中在入口（BaseIndex / ToUpper），避免每个
//      调用点各写一遍判据而产生行为漂移；
//    * 质量表存的是"残基态"质量（游离氨基酸分子量 - 18.01528 水），
//      因此 MolecularWeight 只做求和，不再补一分子水；
//    * 质量数值来源：ExPASy ProtParam（Amino Acid Composition / residue mass）。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Bioinformatics
{
    /// <summary>
    /// 标准氨基酸及终止/未知状态。底层固定为 UInt8，便于直接当作各静态表的索引；
    /// 枚举序与残基质量表、代号表严格一一对应，新增成员必须同步三张表。
    /// </summary>
    enum class AminoAcid : UInt8
    {
        /// <summary>枚举值 <c>Alanine</c>。</summary>
        Alanine = 0,   ///< 丙氨酸，A
        /// <summary>枚举值 <c>Arginine</c>。</summary>
        Arginine,      ///< 精氨酸，R
        /// <summary>枚举值 <c>Asparagine</c>。</summary>
        Asparagine,    ///< 天冬酰胺，N
        /// <summary>枚举值 <c>AsparticAcid</c>。</summary>
        AsparticAcid,  ///< 天冬氨酸，D
        /// <summary>枚举值 <c>Cysteine</c>。</summary>
        Cysteine,      ///< 半胱氨酸，C
        /// <summary>枚举值 <c>GlutamicAcid</c>。</summary>
        GlutamicAcid,  ///< 谷氨酸，E
        /// <summary>枚举值 <c>Glutamine</c>。</summary>
        Glutamine,     ///< 谷氨酰胺，Q
        /// <summary>枚举值 <c>Glycine</c>。</summary>
        Glycine,       ///< 甘氨酸，G
        /// <summary>枚举值 <c>Histidine</c>。</summary>
        Histidine,     ///< 组氨酸，H
        /// <summary>枚举值 <c>Isoleucine</c>。</summary>
        Isoleucine,    ///< 异亮氨酸，I
        /// <summary>枚举值 <c>Leucine</c>。</summary>
        Leucine,       ///< 亮氨酸，L
        /// <summary>枚举值 <c>Lysine</c>。</summary>
        Lysine,        ///< 赖氨酸，K
        /// <summary>枚举值 <c>Methionine</c>。</summary>
        Methionine,    ///< 甲硫氨酸，M（同时是起始密码子）
        /// <summary>枚举值 <c>Phenylalanine</c>。</summary>
        Phenylalanine, ///< 苯丙氨酸，F
        /// <summary>枚举值 <c>Proline</c>。</summary>
        Proline,       ///< 脯氨酸，P
        /// <summary>枚举值 <c>Serine</c>。</summary>
        Serine,        ///< 丝氨酸，S
        /// <summary>枚举值 <c>Threonine</c>。</summary>
        Threonine,     ///< 苏氨酸，T
        /// <summary>枚举值 <c>Tryptophan</c>。</summary>
        Tryptophan,    ///< 色氨酸，W
        /// <summary>枚举值 <c>Tyrosine</c>。</summary>
        Tyrosine,      ///< 酪氨酸，Y
        /// <summary>枚举值 <c>Valine</c>。</summary>
        Valine,        ///< 缬氨酸，V
        /// <summary>枚举值 <c>Stop</c>。</summary>
        Stop,          ///< 终止密码子，无残基质量
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown,       ///< 未知/非法输入，无残基质量
    };

    /// <summary>
    /// 遗传密码表门面。刻意做成无状态全静态类，使 64 项表与两张质量表只有一份定义，
    /// 调用方无需自行维护索引或把表实例传来传去。
    /// </summary>
    class GeneticCode final
    {
    public:
        /// <summary>禁用实例化：本类只承载表与算法，不存在可配置的实例状态。</summary>
        GeneticCode() = delete;

        /// <summary>
        /// 取三字母代号用于可读输出（如 FASTA 注释）；与单字母通道分开，
        /// 是为了让"显示"和"写回序列"两种用途不会互相污染。
        /// </summary>
        /// <param name="amino">目标氨基酸。</param>
        /// <returns>三字母代号；Stop 为 "Stop"，Unknown 为 "Xaa"。</returns>
        /// <remarks>越界枚举值按 Unknown 处理，避免非法强转导致表外读取。</remarks>
        [[nodiscard]] static String ToString(AminoAcid amino)
        {
            return String(kThreeLetter[Index(amino)]);
        }

        /// <summary>与 ToString 等价的显式命名，供希望自解释调用点的代码使用。</summary>
        /// <param name="amino">目标氨基酸。</param>
        /// <returns>三字母代号。</returns>
        [[nodiscard]] static String ToThreeLetter(AminoAcid amino)
        {
            return ToString(amino);
        }

        /// <summary>单字母代号的字符串形式，便于直接与 Translate 的结果拼接。</summary>
        /// <param name="amino">目标氨基酸。</param>
        /// <returns>单字母代号；Stop 为 "*"，Unknown 为 "X"。</returns>
        [[nodiscard]] static String ToOneLetter(AminoAcid amino)
        {
            return String(ToChar(amino), 1);
        }

        /// <summary>单字母代号的字符形式，翻译循环用它逐个 PushBack，避免临时 String。</summary>
        /// <param name="amino">目标氨基酸。</param>
        /// <returns>单字母字符；Stop 为 '*'，Unknown 为 'X'。</returns>
        [[nodiscard]] static char ToChar(AminoAcid amino) noexcept
        {
            return kOneLetter[Index(amino)];
        }

        /// <summary>把序列里的单字母残基还原成枚举；大小写不敏感便于直接吃原始输入。</summary>
        /// <param name="code">单字母代号。</param>
        /// <returns>对应氨基酸；'*' 与 '-' 归为 Stop，其余无法识别的字符归为 Unknown。</returns>
        [[nodiscard]] static AminoAcid FromOneLetter(char code) noexcept
        {
            switch (ToUpper(code))
            {
            case 'A': return AminoAcid::Alanine;
            case 'R': return AminoAcid::Arginine;
            case 'N': return AminoAcid::Asparagine;
            case 'D': return AminoAcid::AsparticAcid;
            case 'C': return AminoAcid::Cysteine;
            case 'E': return AminoAcid::GlutamicAcid;
            case 'Q': return AminoAcid::Glutamine;
            case 'G': return AminoAcid::Glycine;
            case 'H': return AminoAcid::Histidine;
            case 'I': return AminoAcid::Isoleucine;
            case 'L': return AminoAcid::Leucine;
            case 'K': return AminoAcid::Lysine;
            case 'M': return AminoAcid::Methionine;
            case 'F': return AminoAcid::Phenylalanine;
            case 'P': return AminoAcid::Proline;
            case 'S': return AminoAcid::Serine;
            case 'T': return AminoAcid::Threonine;
            case 'W': return AminoAcid::Tryptophan;
            case 'Y': return AminoAcid::Tyrosine;
            case 'V': return AminoAcid::Valine;
            case '*': case '-': return AminoAcid::Stop;
            default: return AminoAcid::Unknown;
            }
        }

        /// <summary>把三字母代号还原成枚举；逐一比对表项而非手写映射，保证与 ToString 对称。</summary>
        /// <param name="code">三字母代号（大小写不敏感）。</param>
        /// <returns>对应氨基酸；"Stop"/"Xaa"/"Unknown" 及其他未知串归为相应状态。</returns>
        [[nodiscard]] static AminoAcid FromThreeLetter(StringView code)
        {
            for (SizeType index = 0; index < kCount; ++index)
            {
                if (EqualsIgnoreCase(code, kThreeLetter[index]))
                {
                    return static_cast<AminoAcid>(index);
                }
            }
            return AminoAcid::Unknown;
        }

        /// <summary>长度自适应地分派到单字母或三字母解析，省去调用方先判断长度。</summary>
        /// <param name="code">1 或 3 字符的代号。</param>
        /// <returns>对应氨基酸。</returns>
        [[nodiscard]] static AminoAcid FromString(StringView code)
        {
            return code.Length() == 1 ? FromOneLetter(code[0]) : FromThreeLetter(code);
        }

        /// <summary>
        /// 按 64 项标准表把三联体映射为氨基酸；入口就完成大小写与 U->T 归一，
        /// 这样后续 Translate 不必再关心输入来自 DNA 还是 RNA。
        /// </summary>
        /// <param name="codon">长度为 3 的 DNA/RNA 密码子。</param>
        /// <returns>对应氨基酸；长度非 3 或含非法字符时为 Unknown。</returns>
        /// <remarks>索引采用 A/C/G/T(U)=0/1/2/3，与 Sequence.h 的密码子字符串同构。</remarks>
        [[nodiscard]] static AminoAcid LookupCodon(StringView codon)
        {
            if (codon.Length() != 3)
            {
                return AminoAcid::Unknown;
            }
            const Int32 first = BaseIndex(codon[0]);
            const Int32 second = BaseIndex(codon[1]);
            const Int32 third = BaseIndex(codon[2]);
            if (first < 0 || second < 0 || third < 0)
            {
                return AminoAcid::Unknown;
            }
            return FromOneLetter(kCodonTable[first * 16 + second * 4 + third]);
        }

        /// <summary>
        /// 逐密码子翻译。toStop 控制遇终止子时截断还是显式写 '*'，
        /// 这是"取完整 ORF 肽链"与"保留终止标记"两种常见需求的直接分叉点。
        /// </summary>
        /// <param name="rnaOrDna">DNA 或 RNA 序列，大小写均可。</param>
        /// <param name="toStop">true 时在首个终止密码子处截断；false 时把终止子写成 '*'。</param>
        /// <returns>单字母肽链；非法密码子为 'X'；不足 3 的尾部被忽略。</returns>
        [[nodiscard]] static String Translate(StringView rnaOrDna, bool toStop = true)
        {
            String peptide;
            peptide.Reserve(rnaOrDna.Length() / 3);
            for (SizeType offset = 0; offset + 2 < rnaOrDna.Length(); offset += 3)
            {
                const AminoAcid amino = LookupCodon(StringView(rnaOrDna.Data() + offset, 3));
                if (amino == AminoAcid::Stop)
                {
                    if (toStop)
                    {
                        break;
                    }
                    peptide.PushBack('*');
                    continue;
                }
                peptide.PushBack(ToChar(amino));
            }
            return peptide;
        }

        /// <summary>DNA -> RNA 转录；把 T 换成 U，其余碱基原样大写输出。</summary>
        /// <param name="dna">DNA 序列。</param>
        /// <returns>RNA 序列（大写）；非 ACGT 字符保持其大写形式。</returns>
        [[nodiscard]] static String TranscribeDnaToRna(StringView dna)
        {
            String rna;
            rna.Reserve(dna.Length());
            const SizeType dnaLength = dna.Length();
            for (SizeType index = 0; index < dnaLength; ++index)
            {
                const char base = ToUpper(dna[index]);
                rna.PushBack(base == 'T' ? 'U' : base);
            }
            return rna;
        }

        /// <summary>RNA -> DNA 反转录；把 U 换回 T，保证结果可再喂给 DNA 方向的算法。</summary>
        /// <param name="rna">RNA 序列。</param>
        /// <returns>DNA 序列（大写）。</returns>
        [[nodiscard]] static String TranscribeRnaToDna(StringView rna)
        {
            String dna;
            dna.Reserve(rna.Length());
            const SizeType rnaLength = rna.Length();
            for (SizeType index = 0; index < rnaLength; ++index)
            {
                const char base = ToUpper(rna[index]);
                dna.PushBack(base == 'U' ? 'T' : base);
            }
            return dna;
        }

        /// <summary>GC 含量。分母只数 A/C/G/T(U)，使 N 等歧义码不稀释比例。</summary>
        /// <param name="sequence">核酸序列。</param>
        /// <returns>G+C 占有效碱基的比例，范围 [0,1]；无有效碱基时为 0。</returns>
        [[nodiscard]] static Float64 GcContent(StringView sequence) noexcept
        {
            SizeType gc = 0;
            SizeType total = 0;
            const SizeType sequenceLength = sequence.Length();
            for (SizeType index = 0; index < sequenceLength; ++index)
            {
                switch (ToUpper(sequence[index]))
                {
                case 'G': case 'C':
                    ++gc;
                    [[fallthrough]];
                case 'A': case 'T': case 'U':
                    ++total;
                    break;
                default:
                    break;
                }
            }
            return total == 0 ? 0.0 : static_cast<Float64>(gc) / static_cast<Float64>(total);
        }

        /// <summary>反向互补。作为静态成员提供，是为让只 include 本头的代码也能独立调用。</summary>
        /// <param name="dna">DNA 序列。</param>
        /// <returns>反向互补串（大写）；无法互补的字符写为 'N'。</returns>
        [[nodiscard]] static String ReverseComplement(StringView dna)
        {
            String result;
            result.Reserve(dna.Length());
            for (SizeType index = dna.Length(); index > 0; --index)
            {
                result.PushBack(Complement(ToUpper(dna[index - 1])));
            }
            return result;
        }

        /// <summary>
        /// 按残基质量求蛋白分子量。表内存放的已是脱水残基质量，
        /// 故只求和；monoisotopic 让质谱场景可切到单同位素刻度。
        /// </summary>
        /// <param name="protein">单字母蛋白序列。</param>
        /// <param name="monoisotopic">true 用单同位素质量，false 用平均质量。</param>
        /// <returns>总分子量（Da）；未知/终止字符贡献 0。</returns>
        /// <remarks>质量取自 ExPASy ProtParam；允许与参考值有约 0.01 的舍入误差。</remarks>
        [[nodiscard]] static Float64 MolecularWeight(const StringView& protein,
                                                     bool monoisotopic = false) noexcept
        {
            const Float64* table = monoisotopic ? kMonoisotopicMass : kAverageMass;
            Float64 total = 0.0;
            for (SizeType index = 0; index < protein.Length(); ++index)
            {
                total += table[static_cast<SizeType>(FromOneLetter(protein[index]))];
            }
            return total;
        }

    private:
        static constexpr SizeType kCount = 22;

        static constexpr const char* kThreeLetter[kCount] =
        {
            "Ala", "Arg", "Asn", "Asp", "Cys", "Glu", "Gln", "Gly", "His", "Ile",
            "Leu", "Lys", "Met", "Phe", "Pro", "Ser", "Thr", "Trp", "Tyr", "Val",
            "Stop", "Xaa",
        };

        static constexpr char kOneLetter[kCount] =
        {
            'A', 'R', 'N', 'D', 'C', 'E', 'Q', 'G', 'H', 'I',
            'L', 'K', 'M', 'F', 'P', 'S', 'T', 'W', 'Y', 'V',
            '*', 'X',
        };

        static constexpr Float64 kAverageMass[kCount] =
        {
            71.0788, 156.1875, 114.1038, 115.0886, 103.1388,
            129.1155, 128.1307, 57.0519, 137.1411, 113.1594,
            113.1594, 128.1741, 131.1926, 147.1766, 97.1167,
            87.0782, 101.1051, 186.2132, 163.1760, 99.1326,
            0.0, 0.0,
        };

        static constexpr Float64 kMonoisotopicMass[kCount] =
        {
            71.03711, 156.10111, 114.04293, 115.02694, 103.00919,
            129.04259, 128.05858, 57.02146, 137.05891, 113.08406,
            113.08406, 128.09496, 131.04049, 147.06841, 97.05276,
            87.03203, 101.04768, 186.07931, 163.06333, 99.06841,
            0.0, 0.0,
        };

        static constexpr char kCodonTable[] =
            "KNKNTTTTRSRSIIMI"
            "QHQHPPPPRRRRLLLL"
            "EDEDAAAAGGGGVVVV"
            "*Y*YSSSS*CWCLFLF";

        /// <summary>把枚举压成表下标；非法值折叠到 Unknown，防止越界。</summary>
        [[nodiscard]] static SizeType Index(AminoAcid amino) noexcept
        {
            const SizeType value = static_cast<SizeType>(amino);
            return value < kCount ? value : static_cast<SizeType>(AminoAcid::Unknown);
        }

        /// <summary>纯 ASCII 大写化，绕开 locale 并保证任何输入字节都安全。</summary>
        [[nodiscard]] static char ToUpper(char character) noexcept
        {
            return (character >= 'a' && character <= 'z')
                       ? static_cast<char>(character - 'a' + 'A')
                       : character;
        }

        /// <summary>把 A/C/G/T/U 折算为 0..3，U 与 T 同值以统一 DNA/RNA 入口。</summary>
        [[nodiscard]] static Int32 BaseIndex(char character) noexcept
        {
            switch (ToUpper(character))
            {
            case 'A': return 0;
            case 'C': return 1;
            case 'G': return 2;
            case 'T': case 'U': return 3;
            default: return -1;
            }
        }

        /// <summary>互补碱基；未知字符统一写 'N'，与 Sequence.h 的行为一致。</summary>
        [[nodiscard]] static char Complement(char base) noexcept
        {
            switch (base)
            {
            case 'A': return 'T';
            case 'T': case 'U': return 'A';
            case 'C': return 'G';
            case 'G': return 'C';
            default: return 'N';
            }
        }

        /// <summary>大小写不敏感地比较视图与字面量；以字面量结束为终止条件。</summary>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, const char* right) noexcept
        {
            SizeType index = 0;
            for (; index < left.Length() && right[index] != '\0'; ++index)
            {
                if (ToUpper(left[index]) != ToUpper(right[index]))
                {
                    return false;
                }
            }
            return index == left.Length() && right[index] == '\0';
        }
    };
}  // namespace ASL::Bioinformatics
