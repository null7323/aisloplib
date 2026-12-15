#pragma once

// ============================================================================
//  Extension/Csv.h
//  RFC 4180 CSV 读写
//
//  支持范围
//  --------------------------------------------------------------------------
//  * 字段分隔符与引号字符可配置（默认 , 与 "）；
//  * 引号字段内可含分隔符、CR/LF、双引号（"" 表示一个字面引号）；
//  * 读取时 CRLF 与 LF 都识别，引用字段里的换行原样保留在值中；
//  * 写入时只在必要时加引号，并自动转义内部引号；行尾默认 CRLF。
//  * 解析失败（未闭合的引号）通过 Error() 返回原因，不抛异常。
//
//  与库内模块的关系
//  --------------------------------------------------------------------------
//  这是纯文本层面的切分，不做编码探测：调用方先用 Text::Encoding 得到
//  UTF-8 的 String 再交给 CsvReader。字段值一律是 String，不做类型转换
//  （需要数字时用 Convert / Text::LexicalCast）。
//
//  用法
//  --------------------------------------------------------------------------
//      ASL::Formats::Csv::CsvReader reader(text);
//      ASL::Collections::List<ASL::String> row;
//      while (reader.ReadRow(row)) { /* row[0], row[1] ... */ }
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <utility>

namespace ASL::Formats::Csv
{
    /// <summary>CSV 读写的可配置项。</summary>
    struct CsvOptions
    {
        /// <summary>字段分隔符；默认逗号。</summary>
        char Delimiter = ',';
        /// <summary>引用字符；默认双引号。</summary>
        char Quote = '"';
        /// <summary>写入时是否用 CRLF 换行；false 则只用 LF。</summary>
        bool UseCrLf = true;
    };

    /// <summary>流式 CSV 读取器；按行推进，不一次性构造二维表。</summary>
    class CsvReader final
    {
    private:
        /// <summary>保存 <c>source_</c> 的状态；类型与取值范围见声明。</summary>
        String source_;
        /// <summary>保存 <c>options_</c> 的状态；类型与取值范围见声明。</summary>
        CsvOptions options_;
        /// <summary>保存 <c>position_</c> 的状态；类型与取值范围见声明。</summary>
        SizeType position_ = 0;
        /// <summary>保存 <c>error_</c> 的状态；类型与取值范围见声明。</summary>
        String error_;

    public:
        /// <summary>用 CSV 文本构造读取器。</summary>
        /// <param name="source">CSV 文本。</param>
        /// <param name="options">分隔符与引号配置。</param>
        explicit CsvReader(String source, CsvOptions options = CsvOptions())
            : source_(std::move(source))
            , options_(options)
        {}

        /// <summary>读取下一行；到达文件末尾或解析失败时返回 false。</summary>
        /// <param name="row">输出参数，调用前会被清空。</param>
        /// <returns>成功读到一行时返回 true。</returns>
        [[nodiscard]] bool ReadRow(Collections::List<String>& row)
        {
            row.Clear();
            error_.Clear();
            const SizeType length = source_.Length();
            if (position_ >= length)
            {
                return false;
            }
            const char* data = source_.CStr();
            String field;
            bool inQuotes = false;
            bool afterClosingQuote = false;

            while (position_ < length)
            {
                const char current = data[position_];
                if (inQuotes)
                {
                    if (current == options_.Quote)
                    {
                        if (position_ + 1 < length && data[position_ + 1] == options_.Quote)
                        {
                            field.PushBack(options_.Quote);
                            position_ += 2;
                            continue;
                        }
                        inQuotes = false;
                        afterClosingQuote = true;
                        ++position_;
                        continue;
                    }
                    field.PushBack(current);   // 引用字段里的换行原样保留
                    ++position_;
                    continue;
                }
                if (afterClosingQuote)
                {
                    if (current == options_.Delimiter)
                    {
                        row.Add(field);
                        field.Clear();
                        afterClosingQuote = false;
                        ++position_;
                        continue;
                    }
                    if (current == '\n' || current == '\r')
                    {
                        break;
                    }
                    // 闭合引号后的杂散字符：按字面值容错处理
                    afterClosingQuote = false;
                    field.PushBack(current);
                    ++position_;
                    continue;
                }
                if (current == options_.Delimiter)
                {
                    row.Add(field);
                    field.Clear();
                    ++position_;
                    continue;
                }
                if (current == '\n' || current == '\r')
                {
                    break;
                }
                if (current == options_.Quote && field.IsEmpty())
                {
                    inQuotes = true;
                    ++position_;
                    continue;
                }
                field.PushBack(current);
                ++position_;
            }

            if (inQuotes)
            {
                error_ = String("Unterminated quoted field");
                return false;
            }
            row.Add(field);
            if (position_ < length && data[position_] == '\r')
            {
                ++position_;
            }
            if (position_ < length && data[position_] == '\n')
            {
                ++position_;
            }
            return true;
        }

        /// <summary>一次性读完剩余所有行。</summary>
        /// <returns>行列表；解析失败时在出错行之前停止。</returns>
        [[nodiscard]] Collections::List<Collections::List<String>> ReadAll()
        {
            Collections::List<Collections::List<String>> result;
            Collections::List<String> row;
            while (ReadRow(row))
            {
                result.Add(row);
            }
            return result;
        }

        /// <summary>最近一次失败的原因；成功时为空串。</summary>
        /// <returns>错误文本常量引用。</returns>
        [[nodiscard]] const String& Error() const noexcept
        {
            return error_;
        }

        /// <summary>当前读取位置（按字节计）。</summary>
        /// <returns>已消费的字节数。</returns>
        [[nodiscard]] SizeType Position() const noexcept
        {
            return position_;
        }
    };

    /// <summary>CSV 写入器；逐行追加，必要时自动加引号。</summary>
    class CsvWriter final
    {
    private:
        /// <summary>保存 <c>options_</c> 的状态；类型与取值范围见声明。</summary>
        CsvOptions options_;
        /// <summary>保存 <c>buffer_</c> 的状态；类型与取值范围见声明。</summary>
        String buffer_;
        /// <summary>保存 <c>firstRow_</c> 的状态；类型与取值范围见声明。</summary>
        bool firstRow_ = true;

        /// <summary>按 CSV 规则追加一个字段。</summary>
        /// <param name="value">字段值。</param>
        void AppendField(const String& value)
        {
            const char* data = value.CStr();
            const SizeType length = value.Length();
            bool needsQuote = false;
            for (SizeType i = 0; i < length; ++i)
            {
                const char c = data[i];
                if (c == options_.Delimiter || c == options_.Quote || c == '\r' || c == '\n')
                {
                    needsQuote = true;
                    break;
                }
            }
            if (!needsQuote)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    buffer_.PushBack(data[i]);
                }
                return;
            }
            buffer_.PushBack(options_.Quote);
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] == options_.Quote)
                {
                    buffer_.PushBack(options_.Quote);
                }
                buffer_.PushBack(data[i]);
            }
            buffer_.PushBack(options_.Quote);
        }

    public:
        /// <summary>构造写入器。</summary>
        /// <param name="options">分隔符、引号与换行配置。</param>
        explicit CsvWriter(CsvOptions options = CsvOptions())
            : options_(options)
        {}

        /// <summary>追加一行。</summary>
        /// <param name="row">该行的各字段。</param>
        void WriteRow(const Collections::List<String>& row)
        {
            if (!firstRow_)
            {
                if (options_.UseCrLf)
                {
                    buffer_.PushBack('\r');
                }
                buffer_.PushBack('\n');
            }
            firstRow_ = false;
            for (SizeType i = 0; i < row.Count(); ++i)
            {
                if (i > 0)
                {
                    buffer_.PushBack(options_.Delimiter);
                }
                AppendField(row[i]);
            }
        }

        /// <summary>读取已写出的 CSV 文本。</summary>
        /// <returns>缓冲区常量引用。</returns>
        [[nodiscard]] const String& ToString() const noexcept
        {
            return buffer_;
        }

        /// <summary>清空缓冲区，重新从第一行开始。</summary>
        void Clear() noexcept
        {
            buffer_.Clear();
            firstRow_ = true;
        }
    };
}  // namespace ASL::Formats::Csv
