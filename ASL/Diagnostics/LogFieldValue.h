// ASL/Diagnostics/LogFieldValue.h
// 日志键值提取
#ifndef ASL_DIAGNOSTICS_LOGFIELDVALUE_H
#define ASL_DIAGNOSTICS_LOGFIELDVALUE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>日志键值提取。</summary>
    class LogFieldValue final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LogFieldValue() = delete;
        /// <summary>查找形如 key=value 的字段值（以空白或分号分隔）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="key">字段名。</param>
        /// <returns>字段值视图；未找到返回空视图。</returns>
        [[nodiscard]] static StringView Find(StringView text, StringView key) noexcept
        {
                if (key.IsEmpty()) { return StringView(); }
                SizeType pos = 0;
                while (pos < text.Length())
                {
                    const SizeType found = text.SubView(pos).IndexOf(key);
                    if (found == StringView::NPos) { break; }
                    const SizeType start = pos + found;
                    const SizeType after = start + key.Length();
                    if ((start == 0 || text[start - 1] == ' ' || text[start - 1] == ';')
                        && after < text.Length() && text[after] == '=')
                    {
                        SizeType end = after + 1;
                        while (end < text.Length() && text[end] != ' ' && text[end] != ';' && text[end] != '\n') { ++end; }
                        return text.SubView(after + 1, end - after - 1);
                    }
                    pos = start + 1;
                }
                return StringView();
        }
        /// <summary>判定文本是否含指定字段。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="key">字段名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool HasKey(StringView text, StringView key) noexcept
        {
            return !Find(text, key).IsEmpty();
        }
        /// <summary>统计包含等号的空白或分号分隔片段数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>字段数。</returns>
        [[nodiscard]] static SizeType FieldCount(StringView text) noexcept
        {
                SizeType count = 0, start = 0;
                for (SizeType i = 0; i <= text.Length(); ++i)
                {
                    if (i != text.Length() && text[i] != ' ' && text[i] != ';' && text[i] != '\n') { continue; }
                    if (text.SubView(start, i - start).Contains(StringView("="))) { ++count; }
                    start = i + 1;
                }
                return count;
        }
        /// <summary>取第 index 个含等号片段的键名。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="index">序号。</param>
        /// <returns>键名视图。</returns>
        [[nodiscard]] static StringView KeyAt(StringView text, SizeType index) noexcept
        {
                SizeType seen = 0, start = 0;
                for (SizeType i = 0; i <= text.Length(); ++i)
                {
                    if (i != text.Length() && text[i] != ' ' && text[i] != ';' && text[i] != '\n') { continue; }
                    const StringView piece = text.SubView(start, i - start);
                    const SizeType eq = piece.IndexOf('=');
                    if (eq != StringView::NPos)
                    {
                        if (seen == index) { return piece.SubView(0, eq); }
                        ++seen;
                    }
                    start = i + 1;
                }
                return StringView();
        }
    };
}
#endif  // ASL_DIAGNOSTICS_LOGFIELDVALUE_H
