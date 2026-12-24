#pragma once

// ============================================================================
//  ASL/Formats/Csv.h
//  RFC 4180 风格分隔符文本（CSV/TSV）的读取与写出
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Formats 下已有 AsciiTable（等宽表格）、Toml/Yaml/JSON 类格式，却没有最常用的
//  "逗号分隔 + 引号转义"：过去调用方只能自己切 Split(',')，一遇到字段里的逗号、
//  引号或换行就静默错位。这里把解析状态机写全，并把错误位置（逻辑行号）带到调用方。
//
//  支持的方言
//  --------------------------------------------------------------------------
//  * 分隔符、引号字符、转义字符可配（CSV 默认 ',' '"' '"'，TSV 用 '\t'）；
//  * 引号字段可包含分隔符、换行与成对引号（"" 表示一个字面引号）；
//  * CRLF / LF 行尾均可读，写出统一用配置的行尾；
//  * 可选 UTF-8 BOM 跳过、注释行、空行跳过、未引号字段两端空白裁剪；
//  * 可选首行表头与"每行字段数必须与首行一致"校验。
//  按**字节**处理：String 存的是 UTF-8 字节，非 ASCII 字节不会被误认为分隔符或引号。
//
//  失败语义
//  --------------------------------------------------------------------------
//  解析失败返回 false 并把"第 N 行：原因"写入 error；ReadAll 在失败时清空输出，
//  避免调用方误用半截表格。写出端不做失败判定（只有 String 扩容可能失败）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cstdio>

namespace ASL::Formats
{
    /// <summary>CSV 方言与解析策略。</summary>
    struct CsvOptions final
    {
        /// <summary>字段分隔符。</summary>
        char Delimiter = ',';
        /// <summary>引号字符。</summary>
        char Quote = '"';
        /// <summary>引号内的转义字符；默认与 Quote 相同（RFC 4180 的成对引号）。</summary>
        char Escape = '"';
        /// <summary>首行是否是表头。</summary>
        bool HasHeader = false;
        /// <summary>是否跳过空行（只有空白字符也算空行）。</summary>
        bool SkipEmptyLines = true;
        /// <summary>是否裁剪未引号字段两端的空格与制表符。</summary>
        bool TrimFields = false;
        /// <summary>是否允许以 <c>Comment</c> 开头的注释行。</summary>
        bool AllowComments = false;
        /// <summary>注释行起始字符，仅 <c>AllowComments</c> 为真时有效。</summary>
        char Comment = '#';
        /// <summary>是否要求所有行的字段数与第一行一致。</summary>
        bool EnforceSameWidth = false;
        /// <summary>写出时使用的行尾；默认 CRLF（RFC 4180）。</summary>
        String LineEnding = String("\r\n");

        /// <summary>构造 TSV 方言（制表符分隔）。</summary>
        /// <returns>分隔符为 '\t' 的选项。</returns>
        [[nodiscard]] static CsvOptions Tsv() noexcept
        {
            CsvOptions options;
            options.Delimiter = '\t';
            return options;
        }
    };

    // ========================================================================
    //  CsvReader
    // ========================================================================
    /// <summary>CSV 文本读取器，可逐行推进也可一次读完。</summary>
    /// <remarks>
    /// 对象内部只保存输入引用、读游标与行号；逐行读取时不会一次分配整张表。
    /// 一次 <c>ReadRow</c> 返回的 <c>List&lt;String&gt;</c> 归调用方所有，下一行会重新填充
    /// 传入的容器。
    /// </remarks>
    class CsvReader final
    {
    public:
        /// <summary>绑定输入文本。</summary>
        /// <param name="text">完整 CSV 内容（UTF-8 字节）。</param>
        /// <param name="options">方言与策略。</param>
        explicit CsvReader(const String& text, CsvOptions options = CsvOptions())
            : text_(text)   // 拥有副本：调用方常传临时串，存引用会悬垂
            , options_(options)
            , position_(0)
            , logicalLine_(1)
            , finished_(false)
        {
            // UTF-8 BOM 不是数据的一部分；留在首字段里会让表头匹配全部失败。
            if (text_.Length() >= 3 &&
                static_cast<UInt8>(text_[0]) == 0xEFu &&
                static_cast<UInt8>(text_[1]) == 0xBBu &&
                static_cast<UInt8>(text_[2]) == 0xBFu)
            {
                position_ = 3;
            }
        }

        /// <summary>读取下一行。</summary>
        /// <param name="row">输出字段；调用前会被清空。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>读到一行返回 true；输入结束返回 false 且 <c>IsFinished</c> 为真。</returns>
        /// <remarks>
        /// 注释行与空行在内部跳过，不会作为行返回。引号未闭合、引号后跟非法字符
        /// （既不是分隔符也不是行尾）都算格式错误——后一种情况虽然有些解析器会
        /// 宽容跳过，但通常意味着上游数据被截断，静默接受只会让错位延续。
        /// </remarks>
        [[nodiscard]] bool ReadRow(Collections::List<String>& row, String& error)
        {
            error = String();
            row.Clear();
            while (!finished_)
            {
                if (position_ >= text_.Length())
                {
                    finished_ = true;
                    return false;
                }
                if (IsLineBreakHere())
                {
                    ConsumeLineBreak();
                    continue;
                }
                if (options_.SkipEmptyLines && IsBlankLine())
                {
                    if (position_ >= text_.Length())
                    {
                        finished_ = true;
                        return false;
                    }
                    ConsumeLineBreak();
                    continue;
                }
                if (options_.AllowComments && text_[position_] == options_.Comment &&
                    !IsInsideField())
                {
                    SkipToLineBreak();
                    continue;
                }

                ParsePhysicalRecord(row, error);
                if (!error.IsEmpty())
                {
                    return false;
                }
                if (row.Count() == 0 && options_.SkipEmptyLines)
                {
                    continue;
                }
                if (expectedWidth_ != 0 && row.Count() != expectedWidth_)
                {
                    error = Describe(String("field count differs from the first row"));
                    return false;
                }
                if (expectedWidth_ == 0)
                {
                    expectedWidth_ = row.Count();
                }
                return true;
            }
            return false;
        }

        /// <summary>一次读完所有行。</summary>
        /// <param name="rows">输出表格；失败或被清空。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>全部行解析成功时返回 true。</returns>
        [[nodiscard]] bool ReadAll(Collections::List<Collections::List<String>>& rows, String& error)
        {
            error = String();
            rows.Clear();
            while (true)
            {
                Collections::List<String> row;
                if (!ReadRow(row, error))
                {
                    if (!error.IsEmpty())
                    {
                        rows.Clear();
                        return false;
                    }
                    return true;   // 正常结束
                }
                rows.Add(row);
            }
        }

        /// <summary>是否读到末尾。</summary>
        /// <returns>最后一次 <c>ReadRow</c> 返回 false 后为 true。</returns>
        [[nodiscard]] bool IsFinished() const noexcept
        {
            return finished_;
        }

        /// <summary>当前逻辑行号（从 1 开始）。</summary>
        /// <returns>用于错误信息定位。</returns>
        [[nodiscard]] SizeType LineNumber() const noexcept
        {
            return logicalLine_;
        }

        /// <summary>表头字段名（只有读到首行后才有内容）。</summary>
        /// <returns>首行的副本；未设置 HasHeader 时也可用于取列名。</returns>
        [[nodiscard]] const Collections::List<String>& Header() const noexcept
        {
            return header_;
        }

    private:
        /// <summary>"当前位置是不是行尾"。</summary>
        [[nodiscard]] bool IsLineBreakHere() const noexcept
        {
            return position_ < text_.Length() &&
                   (text_[position_] == '\r' || text_[position_] == '\n');
        }

        /// <summary>当前位置是否位于待解析记录的起始处（而非引号内部）。</summary>
        /// <remarks>调用点在记录之间，因此恒为 false；保留以便注释判断语义清晰。</remarks>
        [[nodiscard]] static bool IsInsideField() noexcept
        {
            return false;
        }

        /// <summary>吃掉一个 CRLF 或 LF，并推进逻辑行号。</summary>
        void ConsumeLineBreak() noexcept
        {
            if (text_[position_] == '\r')
            {
                ++position_;
                if (position_ < text_.Length() && text_[position_] == '\n')
                {
                    ++position_;
                }
            }
            else
            {
                ++position_;   // '\n'
            }
            ++logicalLine_;
        }

        /// <summary>跳到行尾（不消费行尾字符）。</summary>
        void SkipToLineBreak() noexcept
        {
            while (position_ < text_.Length() && !IsLineBreakHere())
            {
                ++position_;
            }
        }

        /// <summary>拼接带行号的错误信息。</summary>
        /// <param name="reason">原因。</param>
        /// <returns>"第 N 行：reason"。</returns>
        [[nodiscard]] String Describe(const String& reason) const
        {
            char label[48];
            std::snprintf(label, sizeof(label), "CSV line %llu: ",
                          static_cast<unsigned long long>(logicalLine_));
            return String(label) + reason;
        }

        /// <summary>当前物理行是否只有空白（或完全为空）。</summary>
        [[nodiscard]] bool IsBlankLine() const noexcept
        {
            SizeType cursor = position_;
            while (cursor < text_.Length() &&
                   (text_[cursor] == ' ' || text_[cursor] == '\t'))
            {
                ++cursor;
            }
            return cursor >= text_.Length() || text_[cursor] == '\r' || text_[cursor] == '\n';
        }

        /// <summary>解析一条物理记录（可能跨多个物理行，因为引号内允许换行）。</summary>
        /// <param name="row">输出字段。</param>
        /// <param name="error">失败原因。</param>
        void ParsePhysicalRecord(Collections::List<String>& row, String& error)
        {
            const SizeType recordStartLine = logicalLine_;
            field_.Clear();
            lastCommitted_ = 0;   // 每条记录独立计数，否则第二行起无法识别"字段起点"
            bool endedAtLineBreak = false;

            while (position_ < text_.Length())
            {
                const char current = text_[position_];
                if (current == options_.Delimiter)
                {
                    CommitField(row);
                    ++position_;
                    continue;
                }
                if (current == '\r' || current == '\n')
                {
                    CommitField(row);
                    ConsumeLineBreak();
                    endedAtLineBreak = true;
                    break;
                }
                if (current == options_.Quote && field_.IsEmpty() && row.Count() == lastCommitted_)
                {
                    if (!ParseQuoted(error))
                    {
                        return;
                    }
                    continue;
                }
                field_ += current;
                ++position_;
            }

            if (position_ >= text_.Length())
            {
                // 行尾刚好是文件末尾时字段已在上面提交，不能再补一个空字段，
                // 否则"最后一行字段数永远多 1"，宽度校验和表头都会错位。
                if (!endedAtLineBreak)
                {
                    CommitField(row);
                }
                finished_ = true;
            }
            if (row.Count() == 0 && field_.IsEmpty())
            {
                // 空记录（例如连续两个换行）交给上层按 SkipEmptyLines 决定
                return;
            }
            if (header_.Count() == 0 && expectedWidth_ == 0 && recordStartLine == 1)
            {
                for (SizeType index = 0; index < row.Count(); ++index)
                {
                    header_.Add(row[index]);
                }
            }
        }

        /// <summary>解析一个引号字段，结尾停留在右引号之后。</summary>
        /// <param name="error">失败原因。</param>
        /// <returns>未提前结束时返回 true。</returns>
        [[nodiscard]] bool ParseQuoted(String& error)
        {
            ++position_;   // 开引号
            while (position_ < text_.Length())
            {
                const char current = text_[position_];
                if (current == options_.Escape)
                {
                    // RFC 4180："" 表示一个字面引号；若 Escape 与 Quote 不同，
                    // 则转义字符总是吃掉下一个字符。
                    if (options_.Escape == options_.Quote &&
                        position_ + 1 < text_.Length() &&
                        text_[position_ + 1] == options_.Quote)
                    {
                        field_ += options_.Quote;
                        position_ += 2;
                        continue;
                    }
                    if (options_.Escape != options_.Quote)
                    {
                        if (position_ + 1 >= text_.Length())
                        {
                            error = Describe(String("escape at end of quoted field"));
                            return false;
                        }
                        field_ += text_[position_ + 1];
                        position_ += 2;
                        continue;
                    }
                }
                if (current == options_.Quote)
                {
                    ++position_;
                    // 右引号之后只允许分隔符或行尾；其它字符视为格式错误
                    if (position_ < text_.Length() &&
                        text_[position_] != options_.Delimiter &&
                        text_[position_] != '\r' && text_[position_] != '\n')
                    {
                        error = Describe(String("unexpected character after closing quote"));
                        return false;
                    }
                    return true;
                }
                if (current == '\r' || current == '\n')
                {
                    // 引号内换行是数据，不是记录边界
                    field_ += current;
                    if (current == '\r' && position_ + 1 < text_.Length() &&
                        text_[position_ + 1] == '\n')
                    {
                        field_ += '\n';
                        ++position_;
                    }
                    ++logicalLine_;
                }
                else
                {
                    field_ += current;
                }
                ++position_;
            }
            error = Describe(String("unterminated quoted field"));
            return false;
        }

        /// <summary>把当前字段写入行并清空。</summary>
        /// <param name="row">目标行。</param>
        void CommitField(Collections::List<String>& row)
        {
            if (options_.TrimFields)
            {
                SizeType begin = 0;
                SizeType end = field_.Length();
                while (begin < end && (field_[begin] == ' ' || field_[begin] == '\t'))
                {
                    ++begin;
                }
                while (end > begin && (field_[end - 1] == ' ' || field_[end - 1] == '\t'))
                {
                    --end;
                }
                row.Add(field_.SubString(begin, end - begin));
            }
            else
            {
                row.Add(field_);
            }
            field_.Clear();
            ++lastCommitted_;
        }

        /// <summary>输入文本的副本（避免临时串悬垂）。</summary>
        String text_;
        /// <summary>方言选项。</summary>
        CsvOptions options_;
        /// <summary>读游标。</summary>
        SizeType position_;
        /// <summary>逻辑行号，含引号内换行。</summary>
        SizeType logicalLine_;
        /// <summary>已到末尾。</summary>
        bool finished_;
        /// <summary>当前字段缓冲。</summary>
        String field_;
        /// <summary>已经提交的字段数（用于判断是否位于字段起点）。</summary>
        SizeType lastCommitted_ = 0;
        /// <summary>首行字段数，用于宽度校验。</summary>
        SizeType expectedWidth_ = 0;
        /// <summary>首行表头。</summary>
        Collections::List<String> header_;
    };

    // ========================================================================
    //  CsvWriter
    // ========================================================================
    /// <summary>CSV 文本写出器。</summary>
    /// <remarks>
    /// 只做转义，不做任何数值格式化：字段的字符串形态由调用方决定，这样同一套规则
    /// 既能写数据库导出的原始文本，也能写已经本地化过的显示值。
    /// </remarks>
    class CsvWriter final
    {
    public:
        /// <summary>构造写出器。</summary>
        /// <param name="options">方言选项；只使用 Delimiter/Quote/Escape/LineEnding。</param>
        explicit CsvWriter(CsvOptions options = CsvOptions()) noexcept
            : options_(options)
        {}

        /// <summary>把一个字段转义成 CSV 单元格。</summary>
        /// <param name="field">原始字段。</param>
        /// <returns>需要引号时返回带引号且已双写引号的形式，否则原样返回。</returns>
        [[nodiscard]] String EscapeField(const String& field) const
        {
            bool needsQuote = field.IsEmpty() && false;   // 空字段不需要引号，除非整行只有一个空字段由调用方处理
            const SizeType fieldLength = field.Length();
            for (SizeType index = 0; index < fieldLength; ++index)
            {
                const char value = field[index];
                if (value == options_.Delimiter || value == options_.Quote ||
                    value == '\r' || value == '\n')
                {
                    needsQuote = true;
                    break;
                }
            }
            if (!needsQuote)
            {
                return field;
            }

            String escaped;
            escaped += options_.Quote;
            for (SizeType index = 0; index < field.Length(); ++index)
            {
                if (field[index] == options_.Quote)
                {
                    escaped += options_.Escape;
                }
                escaped += field[index];
            }
            escaped += options_.Quote;
            return escaped;
        }

        /// <summary>把一行追加到输出文本。</summary>
        /// <param name="row">字段序列。</param>
        /// <param name="out">输出文本，内容被追加。</param>
        void WriteRow(const Collections::List<String>& row, String& out) const
        {
            const SizeType rowCount = row.Count();
            for (SizeType index = 0; index < rowCount; ++index)
            {
                if (index != 0)
                {
                    out += options_.Delimiter;
                }
                out += EscapeField(row[index]);
            }
            out += options_.LineEnding;
        }

        /// <summary>把整张表写入新文本。</summary>
        /// <param name="rows">行序列。</param>
        /// <returns>生成的 CSV 文本。</returns>
        [[nodiscard]] String WriteAll(const Collections::List<Collections::List<String>>& rows) const
        {
            String out;
            const SizeType rowsCount = rows.Count();
            for (SizeType index = 0; index < rowsCount; ++index)
            {
                WriteRow(rows[index], out);
            }
            return out;
        }

    private:
        /// <summary>方言选项。</summary>
        CsvOptions options_;
    };
}  // namespace ASL::Formats
