// ============================================================================
//  ASL/CodeDom/IncludeGuardFast.h
//  头文件保护宏生成与识别：#ifndef/#define 配对检测
// ============================================================================
#ifndef ASL_CODEDOM_INCLUDEGUARDFAST_H
#define ASL_CODEDOM_INCLUDEGUARDFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>include guard 生成与识别工具。</summary>
    class IncludeGuardFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IncludeGuardFast() = delete;

        /// <summary>按路径生成保护宏名（大写、非字母数字折成单下划线并追加 _H）。</summary>
        /// <param name="path">文件路径（/ 或 \ 均可）。</param>
        /// <returns>保护宏名；空路径返回 "HEADER_H"。</returns>
        [[nodiscard]] static String BuildGuard(StringView path)
        {
            SizeType effectiveLength = path.Length();
            SizeType lastSeparator = InvalidIndex;
            SizeType lastDot = InvalidIndex;
            for (SizeType index = 0; index < path.Length(); ++index)
            {
                const char ch = path[index];
                if (ch == '/' || ch == '\\')
                {
                    lastSeparator = index;
                    lastDot = InvalidIndex;
                }
                else if (ch == '.')
                {
                    lastDot = index;
                }
            }
            if (lastDot != InvalidIndex && lastDot > lastSeparator + 1)
            {
                effectiveLength = lastDot;
            }
            String raw;
            bool previousUnderscore = false;
            for (SizeType index = 0; index < effectiveLength; ++index)
            {
                unsigned char ch = static_cast<unsigned char>(path[index]);
                char mapped = '_';
                if (ch >= 'a' && ch <= 'z')
                {
                    mapped = static_cast<char>(ch - 'a' + 'A');
                }
                else if (ch >= 'A' && ch <= 'Z')
                {
                    mapped = static_cast<char>(ch);
                }
                else if (ch >= '0' && ch <= '9')
                {
                    mapped = static_cast<char>(ch);
                }
                if (mapped == '_')
                {
                    if (raw.IsEmpty() || previousUnderscore) { continue; }
                    previousUnderscore = true;
                }
                else
                {
                    previousUnderscore = false;
                }
                raw.PushBack(mapped);
            }
            while (!raw.IsEmpty() && raw[raw.Length() - 1] == '_')
            {
                raw = raw.SubString(0, raw.Length() - 1);
            }
            if (raw.IsEmpty()) { raw = String("HEADER"); }
            String guard;
            if (raw[0] >= '0' && raw[0] <= '9') { guard = String("H_"); }
            guard += raw;
            guard += String("_H");
            return guard;
        }

        /// <summary>从源码中检测配对的 #ifndef / #define 保护宏。</summary>
        /// <param name="source">源码文本。</param>
        /// <param name="guard">输出保护宏名；未找到时为空。</param>
        /// <returns>找到并配对成功返回 true。</returns>
        [[nodiscard]] static bool Detect(StringView source, String& guard)
        {
            guard.Clear();
            SizeType position = 0;
            if (source.Length() >= 3 &&
                static_cast<unsigned char>(source[0]) == 0xEF &&
                static_cast<unsigned char>(source[1]) == 0xBB &&
                static_cast<unsigned char>(source[2]) == 0xBF)
            {
                position = 3;
            }
            StringView pending;
            bool hasPending = false;
            while (position < source.Length())
            {
                StringView line = NextLine(source, position);
                const StringView trimmed = TrimAscii(line);
                if (trimmed.IsEmpty()) { continue; }
                if (hasPending)
                {
                    StringView rest;
                    if (SkipDirective(trimmed, "#define", rest))
                    {
                        rest = TrimAscii(rest);
                        if (rest == pending)
                        {
                            guard = String(pending);
                            return true;
                        }
                    }
                    hasPending = false;
                }
                StringView rest;
                if (SkipDirective(trimmed, "#ifndef", rest))
                {
                    rest = TrimAscii(rest);
                    if (IsIdentifier(rest))
                    {
                        pending = rest;
                        hasPending = true;
                    }
                }
            }
            return false;
        }

    private:
        /// <summary>读取下一行（不含换行符与行尾 \r）。</summary>
        /// <param name="source">源码。</param>
        /// <param name="position">游标，推进到下一行开头。</param>
        /// <returns>行视图。</returns>
        [[nodiscard]] static StringView NextLine(StringView source,
                                                  SizeType& position) noexcept
        {
            const SizeType start = position;
            SizeType end = start;
            while (end < source.Length() && source[end] != '\n' && source[end] != '\r')
            {
                ++end;
            }
            const SizeType lineLength = end - start;
            if (end < source.Length() && source[end] == '\r') { ++end; }
            if (end < source.Length() && source[end] == '\n') { ++end; }
            position = end;
            return source.SubString(start, lineLength);
        }

        /// <summary>去掉行首尾 ASCII 空白。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView TrimAscii(StringView text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubString(start, end - start);
        }

        /// <summary>匹配以指令开头且后接空白的行。</summary>
        /// <param name="line">已裁剪的行。</param>
        /// <param name="directive">指令文本，如 "#ifndef"。</param>
        /// <param name="rest">输出指令后的剩余文本。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool SkipDirective(StringView line, StringView directive,
                                                 StringView& rest) noexcept
        {
            if (line.Length() <= directive.Length()) { return false; }
            if (line.SubString(0, directive.Length()) != directive) { return false; }
            const char next = line[directive.Length()];
            if (next != ' ' && next != '\t') { return false; }
            rest = line.SubString(directive.Length() + 1);
            return true;
        }

        /// <summary>判断是否为 C 标识符。</summary>
        /// <param name="text">文本。</param>
        /// <returns>合法标识符返回 true。</returns>
        [[nodiscard]] static bool IsIdentifier(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const char first = text[0];
            if (!((first >= 'A' && first <= 'Z') || (first >= 'a' && first <= 'z') ||
                  first == '_'))
            {
                return false;
            }
            for (SizeType index = 1; index < text.Length(); ++index)
            {
                const char ch = text[index];
                if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                      (ch >= '0' && ch <= '9') || ch == '_'))
                {
                    return false;
                }
            }
            return true;
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_INCLUDEGUARDFAST_H
