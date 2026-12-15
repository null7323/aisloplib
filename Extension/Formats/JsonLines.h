#pragma once

// ============================================================================
//  Extension/JsonLines.h
//  JsonLines —— NDJSON / JSON Lines 流式读写与校验
//
//  格式约定
//  --------------------------------------------------------------------------
//    * 每行一个完整 JSON 值；换行支持 LF 与 CRLF。
//    * 纯空白行被忽略（宽松模式），不计入有效行数。
//    * 每行的合法性交给主库 JsonDocument::TryParse 判定，本模块不重复实现
//      JSON 解析器，也不持有 DOM —— 因此没有"文档只能移动、不能拷贝"的麻烦，
//      适合大文件逐行校验 / 规范化。
//
//  提供的能力
//  --------------------------------------------------------------------------
//    * JsonLines::CountLines / IsValidLine / TryValidate / TryNormalize
//    * JsonLinesWriter：追加单行、可选校验、ToString 输出（末尾带换行）
//    * JsonLinesError：出错行号（1 基）与描述
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Serialization/JsonDocument.h"
#include "../../ASL/String.h"

namespace ASL::Formats::JsonLines
{
    /// <summary>NDJSON 解析错误描述。</summary>
    struct JsonLinesError
    {
        /// <summary>出错的行号（1 基）；0 表示无错误。</summary>
        SizeType LineNumber = 0;
        /// <summary>错误描述。</summary>
        String Message;

        /// <summary>是否记录了错误。</summary>
        /// <returns>有错误时 true。</returns>
        [[nodiscard]] bool HasError() const noexcept
        {
            return LineNumber != 0;
        }

        /// <summary>清空错误。</summary>
        void Reset() noexcept
        {
            LineNumber = 0;
            Message = String();
        }
    };

    /// <summary>NDJSON 校验与规范化门面。</summary>
    class JsonLines final
    {
    private:
        /// <summary>判断一行是否只有空白。</summary>
        /// <param name="line">行文本。</param>
        /// <returns>全空白时 true。</returns>
        [[nodiscard]] static bool IsBlank(StringView line) noexcept
        {
            for (SizeType i = 0; i < line.Length(); ++i)
            {
                const char c = line[i];
                if (c != ' ' && c != '\t')
                {
                    return false;
                }
            }
            return true;
        }

        template <typename Callback>
        /// <summary>逐行遍历（不构造 DOM 之外的临时对象）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="callback">回调：行号、行视图；返回 false 可提前终止。</param>
        /// <returns>回调全部返回 true 时为 true。</returns>
        static bool ForEachLine(StringView text, Callback&& callback)
        {
            SizeType start = 0;
            SizeType lineNumber = 1;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                if (i != text.Length() && text[i] != '\n')
                {
                    continue;
                }
                SizeType end = i;
                if (end > start && text[end - 1] == '\r')
                {
                    --end;
                }
                if (!callback(lineNumber, text.SubString(start, end - start)))
                {
                    return false;
                }
                ++lineNumber;
                start = i + 1;
            }
            return true;
        }

    public:
        /// <summary>统计物理行数（包含空行；末尾无换行也算一行）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>行数；空文本返回 0。</returns>
        [[nodiscard]] static SizeType CountLines(StringView text)
        {
            if (text.IsEmpty())
            {
                return 0;
            }
            SizeType count = 1;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == '\n')
                {
                    ++count;
                }
            }
            // 文本以换行结尾时，末尾的空串不算一行
            if (text[text.Length() - 1] == '\n')
            {
                --count;
            }
            return count;
        }

        /// <summary>校验单行是否是合法 JSON。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="error">解析错误描述输出。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool IsValidLine(StringView line, String& error)
        {
            Serialization::JsonDocument document;
            return Serialization::JsonDocument::TryParse(String(line.Data(), line.Length()),
                                                         document,
                                                         Serialization::JsonDocumentOptions(),
                                                         &error);
        }

        /// <summary>校验整个 NDJSON 文本；遇到第一个非法行即返回。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="error">错误描述（含行号）。</param>
        /// <param name="validLineCount">成功校验的非空行数输出，可为 nullptr。</param>
        /// <returns>全部合法时 true。</returns>
        [[nodiscard]] static bool TryValidate(StringView text, JsonLinesError& error,
                                              SizeType* validLineCount = nullptr)
        {
            error.Reset();
            SizeType valid = 0;
            bool ok = true;
            (void)ForEachLine(text, [&](SizeType lineNumber, StringView line) -> bool
            {
                if (IsBlank(line))
                {
                    return true;
                }
                String parseError;
                if (!IsValidLine(line, parseError))
                {
                    error.LineNumber = lineNumber;
                    error.Message = parseError.IsEmpty() ? String("invalid JSON line") : parseError;
                    ok = false;
                    return false;
                }
                ++valid;
                return true;
            });
            if (validLineCount != nullptr)
            {
                *validLineCount = valid;
            }
            return ok;
        }

        /// <summary>校验并把每个非空行规范化（去掉首尾空白、去掉 CR）后收集。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="lines">输出行列表（追加）。</param>
        /// <param name="error">错误描述（含行号）。</param>
        /// <returns>全部合法时 true；失败时 lines 可能已包含前面的合法行。</returns>
        [[nodiscard]] static bool TryNormalize(StringView text, Collections::List<String>& lines,
                                               JsonLinesError& error)
        {
            error.Reset();
            bool ok = true;
            (void)ForEachLine(text, [&](SizeType lineNumber, StringView line) -> bool
            {
                if (IsBlank(line))
                {
                    return true;
                }
                String parseError;
                if (!IsValidLine(line, parseError))
                {
                    error.LineNumber = lineNumber;
                    error.Message = parseError.IsEmpty() ? String("invalid JSON line") : parseError;
                    ok = false;
                    return false;
                }
                SizeType first = 0;
                SizeType last = line.Length();
                while (first < last && (line[first] == ' ' || line[first] == '\t')) { ++first; }
                while (last > first && (line[last - 1] == ' ' || line[last - 1] == '\t')) { --last; }
                lines.Add(String(line.Data() + first, last - first));
                return true;
            });
            return ok;
        }
    };

    /// <summary>NDJSON 写入器：逐行累积，输出时统一加 LF 换行。</summary>
    class JsonLinesWriter final
    {
    private:
        /// <summary>累积文本。</summary>
        String buffer_;
        /// <summary>已写入行数。</summary>
        SizeType lineCount_;
        /// <summary>最近一次追加错误。</summary>
        JsonLinesError error_;
        /// <summary>是否对追加的行做 JSON 校验。</summary>
        bool validate_;

    public:
        /// <summary>构造写入器。</summary>
        /// <param name="validate">为 true 时 AppendLine 会校验每行 JSON。</param>
        explicit JsonLinesWriter(bool validate = true)
            : buffer_()
            , lineCount_(0)
            , error_()
            , validate_(validate)
        {}

        /// <summary>追加一行（可校验）。</summary>
        /// <param name="jsonLine">一行 JSON 文本。</param>
        /// <returns>追加成功时 true。</returns>
        bool AppendLine(StringView jsonLine)
        {
            if (validate_)
            {
                String parseError;
                if (!JsonLines::IsValidLine(jsonLine, parseError))
                {
                    error_.LineNumber = lineCount_ + 1;
                    error_.Message = parseError.IsEmpty() ? String("invalid JSON line") : parseError;
                    return false;
                }
            }
            buffer_.Append(String(jsonLine.Data(), jsonLine.Length()));
            buffer_.PushBack('\n');
            ++lineCount_;
            return true;
        }

        /// <summary>追加一行而不做校验（调用方自行保证合法性）。</summary>
        /// <param name="jsonLine">一行 JSON 文本。</param>
        void AppendRaw(StringView jsonLine)
        {
            buffer_.Append(String(jsonLine.Data(), jsonLine.Length()));
            buffer_.PushBack('\n');
            ++lineCount_;
        }

        /// <summary>生成 NDJSON 文本（每行以 LF 结尾）。</summary>
        /// <returns>累积文本。</returns>
        [[nodiscard]] String ToString() const
        {
            return buffer_;
        }

        /// <summary>已写入的行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] SizeType LineCount() const noexcept
        {
            return lineCount_;
        }

        /// <summary>最近一次错误。</summary>
        /// <returns>错误描述（无错误时 HasError() 为 false）。</returns>
        [[nodiscard]] const JsonLinesError& Error() const noexcept
        {
            return error_;
        }

        /// <summary>清空全部内容与错误。</summary>
        void Clear()
        {
            buffer_ = String();
            lineCount_ = 0;
            error_.Reset();
        }
    };
}
