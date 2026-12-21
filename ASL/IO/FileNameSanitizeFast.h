// ============================================================================
//  ASL/IO/FileNameSanitizeFast.h
//  文件名净化：非法字符替换、首尾点空格修剪、Windows 保留名规避与长度限制
// ============================================================================
#ifndef ASL_IO_FILENAMESANITIZEFAST_H
#define ASL_IO_FILENAMESANITIZEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::IO
{
    /// <summary>跨平台文件名净化工具（不作文件系统存在性检查）。</summary>
    class FileNameSanitizeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FileNameSanitizeFast() = delete;

        /// <summary>净化文件名或单段路径。</summary>
        /// <param name="name">原始名称。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="windows">是否额外替换 Windows 禁用字符并规避保留名。</param>
        /// <param name="maxLength">最大字节数；0 表示不限制。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Sanitize(StringView name, String& output,
                                  bool windows = true, SizeType maxLength = 255)
        {
            output.Clear();
            for (SizeType index = 0; index < name.Length(); ++index)
            {
                const unsigned char ch = static_cast<unsigned char>(name[index]);
                bool invalid = ch < 0x20 || ch == 0x7F || ch == '/' || ch == '\\';
                if (windows &&
                    (ch == ':' || ch == '*' || ch == '?' || ch == '"' ||
                     ch == '<' || ch == '>' || ch == '|'))
                {
                    invalid = true;
                }
                output.PushBack(invalid ? '_' : static_cast<char>(ch));
            }
            TrimTrailing(output);
            if (output.IsEmpty()) { output.PushBack('_'); }
            if (windows && IsReserved(output))
            {
                String prefixed;
                prefixed.PushBack('_');
                for (SizeType index = 0; index < output.Length(); ++index)
                {
                    prefixed.PushBack(output[index]);
                }
                output = prefixed;
            }
            if (maxLength != 0 && output.Length() > maxLength)
            {
                String truncated;
                for (SizeType index = 0; index < maxLength; ++index)
                {
                    truncated.PushBack(output[index]);
                }
                TrimTrailing(truncated);
                if (truncated.IsEmpty()) { truncated.PushBack('_'); }
                output = truncated;
            }
            return output.Length();
        }

        /// <summary>判断名称是否为 Windows 保留设备名（大小写不敏感，忽略扩展名）。</summary>
        /// <param name="name">文件名。</param>
        /// <returns>属于 CON/PRN/AUX/NUL/COM1-9/LPT1-9 返回 true。</returns>
        [[nodiscard]] static bool IsReserved(StringView name) noexcept
        {
            SizeType baseLength = 0;
            while (baseLength < name.Length() && name[baseLength] != '.') { ++baseLength; }
            const StringView base = name.SubString(0, baseLength);
            if (EqualsIgnoreCase(base, StringView("CON")) ||
                EqualsIgnoreCase(base, StringView("PRN")) ||
                EqualsIgnoreCase(base, StringView("AUX")) ||
                EqualsIgnoreCase(base, StringView("NUL")))
            {
                return true;
            }
            if (base.Length() == 4)
            {
                if (EqualsIgnoreCase(base.SubString(0, 3), StringView("COM")) ||
                    EqualsIgnoreCase(base.SubString(0, 3), StringView("LPT")))
                {
                    const char digit = base[3];
                    return digit >= '1' && digit <= '9';
                }
            }
            return false;
        }

    private:
        /// <summary>去除末尾的点与空格。</summary>
        /// <param name="text">待修剪字符串。</param>
        static void TrimTrailing(String& text) noexcept
        {
            SizeType length = text.Length();
            SizeType end = length;
            while (end > 0 && (text[end - 1] == '.' || text[end - 1] == ' ')) { --end; }
            if (end == length) { return; }
            String trimmed;
            for (SizeType index = 0; index < end; ++index)
            {
                trimmed.PushBack(text[index]);
            }
            text = trimmed;
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>长度相同且忽略大小写一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            for (SizeType index = 0; index < left.Length(); ++index)
            {
                char a = left[index];
                char b = right[index];
                if (a >= 'a' && a <= 'z') { a = static_cast<char>(a - 'a' + 'A'); }
                if (b >= 'a' && b <= 'z') { b = static_cast<char>(b - 'a' + 'A'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::IO

#endif  // ASL_IO_FILENAMESANITIZEFAST_H
