// ============================================================================
//  ASL/Net/HttpETag.h
//  ETag 解析、格式化与强弱比较
// ============================================================================
#ifndef ASL_NET_HTTPETAG_H
#define ASL_NET_HTTPETAG_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>HTTP ETag 工具。</summary>
    class HttpETag final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpETag() = delete;

        /// <summary>格式化强/弱 ETag。</summary>
        /// <param name="value">实体标签值（不含引号与反斜杠）。</param>
        /// <param name="weak">是否生成弱 ETag（W/ 前缀）。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>成功返回 true；值含非法字符时返回 false。</returns>
        [[nodiscard]] static bool Format(StringView value, bool weak, String& output)
        {
            output.Clear();
            output.Reserve(value.Length());
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                if (value[i] == '"' || value[i] == '\\') { return false; }
            }
            if (weak) { output.Append(StringView("W/")); }
            output.PushBack('"');
            for (SizeType i = 0; i < value.Length(); ++i) { output.PushBack(value[i]); }
            output.PushBack('"');
            return true;
        }

        /// <summary>解析 ETag 文本。</summary>
        /// <param name="header">ETag 文本。</param>
        /// <param name="weak">输出是否弱 ETag。</param>
        /// <param name="value">输出标签值。</param>
        /// <returns>格式合法返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView header, bool& weak, String& value)
        {
            weak = false;
            value.Clear();
            value.Reserve(header.Length());
            StringView text = Trim(header);
            if (text.Length() >= 2 && text[0] == 'W' && text[1] == '/')
            {
                weak = true;
                text = text.SubString(2);
            }
            if (text.Length() < 2 || text[0] != '"' || text[text.Length() - 1] != '"')
            {
                return false;
            }
            for (SizeType i = 1; i + 1 < text.Length(); ++i)
            {
                if (text[i] == '"' || text[i] == '\\') { return false; }
                value.PushBack(text[i]);
            }
            return true;
        }

        /// <summary>按弱比较规则比较两个 ETag（忽略 W/ 前缀）。</summary>
        /// <param name="left">左 ETag。</param>
        /// <param name="right">右 ETag。</param>
        /// <returns>标签值相同返回 true。</returns>
        [[nodiscard]] static bool WeakEquals(StringView left, StringView right)
        {
            bool weakLeft = false;
            bool weakRight = false;
            String a;
            String b;
            if (!Parse(left, weakLeft, a) || !Parse(right, weakRight, b)) { return false; }
            return a == b;
        }

        /// <summary>按强比较规则比较两个 ETag（弱标记也须一致）。</summary>
        /// <param name="left">左 ETag。</param>
        /// <param name="right">右 ETag。</param>
        /// <returns>弱标记与标签值都相同返回 true。</returns>
        [[nodiscard]] static bool StrongEquals(StringView left, StringView right)
        {
            bool weakLeft = false;
            bool weakRight = false;
            String a;
            String b;
            if (!Parse(left, weakLeft, a) || !Parse(right, weakRight, b)) { return false; }
            return weakLeft == weakRight && a == b;
        }

    private:
        /// <summary>去除首尾空格与制表符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubString(start, end - start);
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_HTTPETAG_H
