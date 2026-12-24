// ============================================================================
//  ASL/Formats/Vcd.h
//  VCD（Value Change Dump）波形转储读写
//
//    * 解析 $date/$version/$timescale/$scope/$upscope/$var/$enddefinitions 声明；
//    * 解析 #time、标量 0/1/x/z 与向量 b/B 变化；
//    * 写出规范声明与变化序列；失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_VCD_H
#define ASL_FORMATS_VCD_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>VCD 信号声明。</summary>
    struct VcdSignal final
    {
        /// <summary>短标识符（$var 的第三个 token）。</summary>
        String Code;
        /// <summary>信号名。</summary>
        String Name;
        /// <summary>信号类型（wire/reg/integer 等）。</summary>
        String Type;
        /// <summary>位宽。</summary>
        UInt32 Width = 1;
        /// <summary>所在作用域路径，用点分隔。</summary>
        String Scope;
        /// <summary>可选位宽范围，如 [7:0]。</summary>
        String Range;
    };

    /// <summary>VCD 值变化记录。</summary>
    struct VcdChange final
    {
        /// <summary>时间戳。</summary>
        UInt64 Time = 0;
        /// <summary>信号短标识符。</summary>
        String Code;
        /// <summary>值文本；标量为一个字符，向量为二进制串。</summary>
        String Value;
        /// <summary>是否为向量变化。</summary>
        bool Vector = false;
    };

    /// <summary>VCD 文档。</summary>
    struct VcdDocument final
    {
        /// <summary>日期文本。</summary>
        String Date;
        /// <summary>版本文本。</summary>
        String Version;
        /// <summary>时间尺度文本，如 1ns。</summary>
        String Timescale;
        /// <summary>顶层作用域名；空表示无嵌套作用域。</summary>
        String TopScope;
        /// <summary>信号声明表。</summary>
        Collections::List<VcdSignal> Signals;
        /// <summary>值变化序列。</summary>
        Collections::List<VcdChange> Changes;
    };

    /// <summary>VCD 解析与写出。</summary>
    class Vcd final
    {
    public:
        /// <summary>解析 VCD 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, VcdDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            const Collections::List<StringView> tokens =
                text.SplitAny(StringView(" \t\r\n"), StringSplitOptions::RemoveEmptyEntries);
            VcdDocument document;
            UInt64 currentTime = 0;
            String scope;
            bool sawDefinitions = false;
            SizeType index = 0;
            while (index < tokens.Count())
            {
                const StringView token = tokens[index];
                if (token[0] == '#')
                {
                    if (!ParseUInt64(StringView(token.Data() + 1, token.Length() - 1), currentTime))
                    {
                        return Fail(error, "invalid timestamp");
                    }
                    ++index;
                    continue;
                }
                if (token[0] == '$')
                {
                    Collections::List<StringView> block;
                    while (index < tokens.Count())
                    {
                        const StringView part = tokens[index++];
                        block.PushBack(part);
                        if (part == StringView("$end")) { break; }
                    }
                    if (block.Count() < 2 || block[block.Count() - 1] != StringView("$end"))
                    {
                        return Fail(error, "unterminated declaration");
                    }
                    const StringView keyword = block[0];
                    if (keyword == StringView("$date"))
                    {
                        document.Date = Join(block, 1, block.Count() - 1);
                    }
                    else if (keyword == StringView("$version"))
                    {
                        document.Version = Join(block, 1, block.Count() - 1);
                    }
                    else if (keyword == StringView("$timescale"))
                    {
                        document.Timescale = Join(block, 1, block.Count() - 1);
                    }
                    else if (keyword == StringView("$scope"))
                    {
                        if (block.Count() < 3) { return Fail(error, "invalid $scope"); }
                        scope = scope.IsEmpty() ? String(block[2]) : scope + String(".") + String(block[2]);
                        if (document.TopScope.IsEmpty()) { document.TopScope = String(block[2]); }
                    }
                    else if (keyword == StringView("$upscope"))
                    {
                        const SizeType dot = scope.LastIndexOf('.');
                        scope = dot == InvalidIndex ? String() : scope.SubString(0, dot);
                    }
                    else if (keyword == StringView("$var"))
                    {
                        if (block.Count() < 5) { return Fail(error, "invalid $var"); }
                        VcdSignal signal;
                        signal.Type = String(block[1]);
                        if (!ParseUInt32(block[2], signal.Width) || signal.Width == 0)
                        {
                            return Fail(error, "invalid signal width");
                        }
                        signal.Code = String(block[3]);
                        signal.Name = String(block[4]);
                        signal.Scope = scope;
                        if (block.Count() > 5) { signal.Range = Join(block, 5, block.Count() - 1); }
                        document.Signals.PushBack(std::move(signal));
                    }
                    else if (keyword == StringView("$enddefinitions"))
                    {
                        sawDefinitions = true;
                    }
                    continue;
                }
                if (!sawDefinitions) { return Fail(error, "value before $enddefinitions"); }
                if (token.Length() < 2) { return Fail(error, "invalid value change"); }
                const char prefix = token[0];
                VcdChange change;
                change.Time = currentTime;
                if (prefix == 'b' || prefix == 'B')
                {
                    if (token.Length() < 3) { return Fail(error, "invalid vector change"); }
                    change.Vector = true;
                    change.Value = String(StringView(token.Data() + 1, token.Length() - 1));
                    const SizeType split = token.IndexOf(' ', 1);
                    if (split != InvalidIndex)
                    {
                        change.Value = String(StringView(token.Data() + 1, split - 1));
                        change.Code = String(StringView(token.Data() + split + 1,
                                                        token.Length() - split - 1)).Trim();
                    }
                    else if (index + 1 < tokens.Count())
                    {
                        change.Code = String(tokens[index + 1]);
                    }
                    else
                    {
                        return Fail(error, "missing vector code");
                    }
                    if (!IsBinary(change.Value)) { return Fail(error, "invalid vector value"); }
                    if (split == InvalidIndex)
                    {
                        index += 2;
                        document.Changes.PushBack(std::move(change));
                        continue;
                    }
                }
                else if (prefix == '0' || prefix == '1' || prefix == 'x' || prefix == 'X' ||
                         prefix == 'z' || prefix == 'Z')
                {
                    change.Vector = false;
                    change.Value = String(1, Lower(prefix));
                    change.Code = String(StringView(token.Data() + 1, token.Length() - 1));
                }
                else if (prefix == 'r' || prefix == 'R' || prefix == 's' || prefix == 'S')
                {
                    change.Vector = true;
                    change.Value = String(StringView(token.Data() + 1, token.Length() - 1));
                    const SizeType split = token.IndexOf(' ', 1);
                    if (split != InvalidIndex)
                    {
                        change.Value = String(StringView(token.Data() + 1, split - 1));
                        change.Code = String(StringView(token.Data() + split + 1,
                                                        token.Length() - split - 1)).Trim();
                    }
                    else if (index + 1 < tokens.Count())
                    {
                        change.Code = String(tokens[index + 1]);
                    }
                    else
                    {
                        return Fail(error, "missing real code");
                    }
                    if (split == InvalidIndex)
                    {
                        index += 2;
                        document.Changes.PushBack(std::move(change));
                        continue;
                    }
                }
                else
                {
                    return Fail(error, "unknown value change");
                }
                if (change.Code.IsEmpty()) { return Fail(error, "empty signal code"); }
                document.Changes.PushBack(std::move(change));
                ++index;
            }
            if (!sawDefinitions) { return Fail(error, "missing $enddefinitions"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 VCD 文本。</summary>
        /// <param name="document">VCD 文档。</param>
        /// <returns>VCD 文本；缺少信号表时返回空串。</returns>
        [[nodiscard]] static String Write(const VcdDocument& document)
        {
            if (document.Signals.Count() == 0) { return String(); }
            String output;
            output.Append(String("$date\n   "));
            output.Append(document.Date.IsEmpty() ? String("today") : document.Date);
            output.Append(String("\n   $end\n$version\n   "));
            output.Append(document.Version.IsEmpty() ? String("ASL VCD writer") : document.Version);
            output.Append(String("\n   $end\n$timescale "));
            output.Append(document.Timescale.IsEmpty() ? String("1ns") : document.Timescale);
            output.Append(String(" $end\n"));
            String currentScope;
            for (const VcdSignal& signal : document.Signals)
            {
                if (signal.Code.IsEmpty() || signal.Name.IsEmpty() || signal.Width == 0)
                {
                    return String();
                }
                if (signal.Scope != currentScope)
                {
                    if (!currentScope.IsEmpty()) { output.Append(String("$upscope $end\n")); }
                    if (!signal.Scope.IsEmpty())
                    {
                        output.Append(String("$scope module "));
                        output.Append(signal.Scope.SubString(signal.Scope.LastIndexOf('.') == InvalidIndex
                                                                 ? 0
                                                                 : signal.Scope.LastIndexOf('.') + 1));
                        output.Append(String(" $end\n"));
                    }
                    currentScope = signal.Scope;
                }
                output.Append(String("$var "));
                output.Append(signal.Type.IsEmpty() ? String("wire") : signal.Type);
                output.Append(String(" "));
                AppendUInt64(output, signal.Width);
                output.Append(String(" "));
                output.Append(signal.Code);
                output.Append(String(" "));
                output.Append(signal.Name);
                if (!signal.Range.IsEmpty())
                {
                    output.Append(String(" "));
                    output.Append(signal.Range);
                }
                output.Append(String(" $end\n"));
            }
            if (!currentScope.IsEmpty()) { output.Append(String("$upscope $end\n")); }
            output.Append(String("$enddefinitions $end\n"));
            for (const VcdChange& change : document.Changes)
            {
                output.Append(String("#"));
                AppendUInt64(output, change.Time);
                output.Append(String("\n"));
                if (change.Vector)
                {
                    output.Append(String("b"));
                    output.Append(change.Value);
                    output.Append(String(" "));
                }
                else
                {
                    output.Append(change.Value.IsEmpty() ? String("x") : change.Value);
                }
                output.Append(change.Code);
                output.Append(String("\n"));
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static char Lower(char value)
        {
            return value >= 'A' && value <= 'Z' ? static_cast<char>(value - 'A' + 'a') : value;
        }

        [[nodiscard]] static bool IsBinary(StringView value)
        {
            if (value.IsEmpty()) { return false; }
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const char ch = value[i];
                if (ch != '0' && ch != '1' && ch != 'x' && ch != 'X' && ch != 'z' && ch != 'Z')
                {
                    return false;
                }
            }
            return true;
        }

        [[nodiscard]] static String Join(const Collections::List<StringView>& tokens,
                                         SizeType start, SizeType end)
        {
            String output;
            for (SizeType i = start; i < end; ++i)
            {
                if (i != start) { output.Append(String(" ")); }
                output.Append(String(tokens[i]));
            }
            return output;
        }

        [[nodiscard]] static bool ParseUInt64(StringView text, UInt64& output)
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch < '0' || ch > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (value > (18446744073709551615ull - digit) / 10ull) { return false; }
                value = value * 10ull + digit;
            }
            output = value;
            return true;
        }

        [[nodiscard]] static bool ParseUInt32(StringView text, UInt32& output)
        {
            UInt64 value = 0;
            if (!ParseUInt64(text, value) || value > 4294967295ull) { return false; }
            output = static_cast<UInt32>(value);
            return true;
        }

        static void AppendUInt64(String& output, UInt64 value)
        {
            char buffer[24];
            int length = 0;
            if (value == 0) { buffer[length++] = '0'; }
            while (value > 0)
            {
                buffer[length++] = static_cast<char>('0' + value % 10ull);
                value /= 10ull;
            }
            while (length > 0) { output.PushBack(buffer[--length]); }
        }
    };
}  // namespace ASL::Formats
#endif
