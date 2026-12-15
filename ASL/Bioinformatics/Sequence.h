#pragma once

// ============================================================================
//  ASL/Bioinformatics/Sequence.h
//  核酸/蛋白序列基础操作与 FASTA / FASTQ 解析
//
//  约定
//  --------------------------------------------------------------------------
//    * 序列大小写不敏感，输出统一大写；N 表示未知碱基；
//    * FASTA 支持多行序列、';' 注释行、空行；FASTQ 按严格四行一组解析，
//      并校验质量串长度与序列长度一致；
//    * 翻译采用标准遗传密码表（64 密码子），终止密码子输出 '*'，
//      含未知碱基的密码子输出 'X'；
//    * GcContent 的分母只统计 A/C/G/T，N 不计入。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cctype>

namespace ASL::Bioinformatics
{
    /// <summary>一条 FASTA 记录。</summary>
    struct FastaRecord final
    {
        /// <summary>标识符（'&gt;' 之后、首个空白之前的文本）。</summary>
        String Name;
        /// <summary>描述（标识符之后的剩余文本，可为空）。</summary>
        String Description;
        /// <summary>序列（大写）。</summary>
        String Sequence;
    };

    /// <summary>一条 FASTQ 记录。</summary>
    struct FastqRecord final
    {
        /// <summary>标识符（'@' 之后、首个空白之前的文本）。</summary>
        String Name;
        /// <summary>序列（大写）。</summary>
        String Sequence;
        /// <summary>质量字符串（与序列等长）。</summary>
        String Quality;
    };

    /// <summary>序列解析与变换。</summary>
    class Sequences final
    {
    public:
        /// <summary>禁用实例化，全部是静态函数。</summary>
        Sequences() = delete;

        /// <summary>解析 FASTA 文本。</summary>
        /// <param name="text">FASTA 文本。</param>
        /// <param name="output">输出记录列表；失败时不修改。</param>
        /// <param name="errorMessage">可选错误信息。</param>
        /// <returns>至少含一条合法记录时 true。</returns>
        [[nodiscard]] static bool TryParseFasta(const StringView& text,
                                                Collections::List<FastaRecord>& output,
                                                String* errorMessage = nullptr)
        {
            Collections::List<String> lines;
            SplitLines(text, lines);
            Collections::List<FastaRecord> parsed;
            bool sawHeader = false;
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const String& line = lines[index];
                if (line.IsEmpty())
                {
                    continue;
                }
                if (line[0] == ';')
                {
                    continue;
                }
                if (line[0] == '>')
                {
                    FastaRecord record;
                    SizeType split = 1;
                    while (split < line.Length() && !IsSpace(line[split]))
                    {
                        ++split;
                    }
                    record.Name = line.SubString(1, split - 1);
                    SizeType descriptionStart = split;
                    while (descriptionStart < line.Length() && IsSpace(line[descriptionStart]))
                    {
                        ++descriptionStart;
                    }
                    if (descriptionStart < line.Length())
                    {
                        record.Description = line.SubString(descriptionStart,
                                                            line.Length() - descriptionStart);
                    }
                    parsed.PushBack(record);
                    sawHeader = true;
                    continue;
                }
                if (!sawHeader)
                {
                    return Fail(errorMessage, String("FASTA sequence before header"));
                }
                FastaRecord& current = parsed[parsed.Count() - 1];
                for (SizeType k = 0; k < line.Length(); ++k)
                {
                    const char character = line[k];
                    if (IsSpace(character) || std::isdigit(static_cast<unsigned char>(character)))
                    {
                        continue;
                    }
                    current.Sequence.PushBack(Upper(character));
                }
            }
            if (!sawHeader || parsed.IsEmpty())
            {
                return Fail(errorMessage, String("empty FASTA document"));
            }
            output = std::move(parsed);
            return true;
        }

        /// <summary>解析 FASTQ 文本（严格四行一组）。</summary>
        /// <param name="text">FASTQ 文本。</param>
        /// <param name="output">输出记录列表；失败时不修改。</param>
        /// <param name="errorMessage">可选错误信息。</param>
        /// <returns>至少含一条合法记录时 true。</returns>
        [[nodiscard]] static bool TryParseFastq(const StringView& text,
                                                Collections::List<FastqRecord>& output,
                                                String* errorMessage = nullptr)
        {
            Collections::List<String> lines;
            SplitLines(text, lines);
            // 去掉末尾空行，避免文件结尾换行被当成残缺记录
            while (!lines.IsEmpty() && lines[lines.Count() - 1].IsEmpty())
            {
                lines.Resize(lines.Count() - 1);
            }
            if (lines.IsEmpty() || lines.Count() % 4 != 0)
            {
                return Fail(errorMessage, String("FASTQ record count is not a multiple of four"));
            }
            Collections::List<FastqRecord> parsed;
            for (SizeType index = 0; index < lines.Count(); index += 4)
            {
                const String& header = lines[index];
                const String& sequence = lines[index + 1];
                const String& plus = lines[index + 2];
                const String& quality = lines[index + 3];
                if (header.IsEmpty() || header[0] != '@' || plus.IsEmpty() || plus[0] != '+')
                {
                    return Fail(errorMessage, String("malformed FASTQ header"));
                }
                if (sequence.Length() != quality.Length())
                {
                    return Fail(errorMessage, String("FASTQ quality length mismatch"));
                }
                FastqRecord record;
                SizeType split = 1;
                while (split < header.Length() && !IsSpace(header[split]))
                {
                    ++split;
                }
                record.Name = header.SubString(1, split - 1);
                for (SizeType k = 0; k < sequence.Length(); ++k)
                {
                    record.Sequence.PushBack(Upper(sequence[k]));
                }
                record.Quality = quality;
                parsed.PushBack(record);
            }
            output = std::move(parsed);
            return true;
        }

        /// <summary>是否为合法 DNA 串（只允许 A/C/G/T/N）。</summary>
        /// <param name="sequence">序列。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool IsValidDna(const StringView& sequence) noexcept
        {
            for (SizeType index = 0; index < sequence.Length(); ++index)
            {
                switch (Upper(sequence[index]))
                {
                case 'A': case 'C': case 'G': case 'T': case 'N':
                    break;
                default:
                    return false;
                }
            }
            return true;
        }

        /// <summary>反向互补。</summary>
        /// <param name="sequence">输入序列。</param>
        /// <returns>反向互补串；未知字符保持 'N'。</returns>
        [[nodiscard]] static String ReverseComplement(const StringView& sequence)
        {
            String result;
            for (SizeType index = sequence.Length(); index > 0; --index)
            {
                result.PushBack(Complement(Upper(sequence[index - 1])));
            }
            return result;
        }

        /// <summary>转录（DNA → RNA，T 替换为 U）。</summary>
        /// <param name="sequence">输入序列。</param>
        /// <returns>RNA 串（大写）。</returns>
        [[nodiscard]] static String Transcribe(const StringView& sequence)
        {
            String result;
            for (SizeType index = 0; index < sequence.Length(); ++index)
            {
                const char character = Upper(sequence[index]);
                result.PushBack(character == 'T' ? 'U' : character);
            }
            return result;
        }

        /// <summary>按标准遗传密码表翻译。</summary>
        /// <param name="sequence">输入序列。</param>
        /// <param name="frame">读码框偏移（0、1 或 2）。</param>
        /// <returns>氨基酸单字母串；终止密码子为 '*'，含 N 的密码子为 'X'。</returns>
        [[nodiscard]] static String Translate(const StringView& sequence, SizeType frame = 0)
        {
            static const char* geneticCode =
                "KNKNTTTTRSRSIIMI"  // base1 = A
                "QHQHPPPPRRRRLLLL"  // base1 = C
                "EDEDAAAAGGGGVVVV"  // base1 = G
                "*Y*YSSSS*CWCLFLF"; // base1 = T/U
            String result;
            for (SizeType index = frame; index + 2 < sequence.Length(); index += 3)
            {
                const Int32 first = BaseIndex(sequence[index]);
                const Int32 second = BaseIndex(sequence[index + 1]);
                const Int32 third = BaseIndex(sequence[index + 2]);
                if (first < 0 || second < 0 || third < 0)
                {
                    result.PushBack('X');
                    continue;
                }
                result.PushBack(geneticCode[first * 16 + second * 4 + third]);
            }
            return result;
        }

        /// <summary>GC 含量（0..1）。</summary>
        /// <param name="sequence">输入序列。</param>
        /// <returns>G+C 占 A/C/G/T 的比例；无有效碱基时返回 0。</returns>
        [[nodiscard]] static Float64 GcContent(const StringView& sequence) noexcept
        {
            SizeType gc = 0;
            SizeType total = 0;
            for (SizeType index = 0; index < sequence.Length(); ++index)
            {
                switch (Upper(sequence[index]))
                {
                case 'G': case 'C':
                    ++gc;
                    [[fallthrough]];
                case 'A': case 'T':
                    ++total;
                    break;
                default:
                    break;
                }
            }
            return total == 0 ? 0.0 : static_cast<Float64>(gc) / static_cast<Float64>(total);
        }

    private:
        /// <summary>字符转大写。</summary>
        /// <param name="character">输入字符。</param>
        /// <returns>大写字符。</returns>
        [[nodiscard]] static char Upper(char character) noexcept
        {
            return (character >= 'a' && character <= 'z')
                       ? static_cast<char>(character - 'a' + 'A')
                       : character;
        }

        /// <summary>是否为空白字符。</summary>
        /// <param name="character">输入字符。</param>
        /// <returns>是空白时 true。</returns>
        [[nodiscard]] static bool IsSpace(char character) noexcept
        {
            return character == ' ' || character == '\t' || character == '\r' ||
                   character == '\n' || character == '\v' || character == '\f';
        }

        /// <summary>碱基转索引（A=0, C=1, G=2, T/U=3）。</summary>
        /// <param name="character">碱基字符。</param>
        /// <returns>0..3，未知返回 -1。</returns>
        [[nodiscard]] static Int32 BaseIndex(char character) noexcept
        {
            switch (Upper(character))
            {
            case 'A': return 0;
            case 'C': return 1;
            case 'G': return 2;
            case 'T': case 'U': return 3;
            default: return -1;
            }
        }

        /// <summary>互补碱基。</summary>
        /// <param name="character">碱基字符。</param>
        /// <returns>互补碱基，未知返回 'N'。</returns>
        [[nodiscard]] static char Complement(char character) noexcept
        {
            switch (character)
            {
            case 'A': return 'T';
            case 'T': case 'U': return 'A';
            case 'C': return 'G';
            case 'G': return 'C';
            default: return 'N';
            }
        }

        /// <summary>按行切分（兼容 CRLF）。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="lines">输出行列表。</param>
        static void SplitLines(const StringView& text, Collections::List<String>& lines)
        {
            String current;
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const char character = text[index];
                if (character == '\n' || character == '\r')
                {
                    lines.PushBack(current);
                    current = String();
                    if (character == '\r' && index + 1 < text.Length() && text[index + 1] == '\n')
                    {
                        ++index;
                    }
                    continue;
                }
                current.PushBack(character);
            }
            if (!current.IsEmpty())
            {
                lines.PushBack(current);
            }
        }

        /// <summary>写入错误信息并返回 false。</summary>
        /// <param name="errorMessage">错误信息指针，可为空。</param>
        /// <param name="message">错误文本。</param>
        /// <returns>恒为 false。</returns>
        static bool Fail(String* errorMessage, const String& message)
        {
            if (errorMessage != nullptr)
            {
                *errorMessage = message;
            }
            return false;
        }
    };
}  // namespace ASL::Bioinformatics
