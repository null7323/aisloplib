// ASL/Configuration/KeyValueLine.h
// 键值行解析
#ifndef ASL_CONFIGURATION_KEYVALUELINE_H
#define ASL_CONFIGURATION_KEYVALUELINE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Configuration
{
    /// <summary>键值行解析。</summary>
    class KeyValueLine final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KeyValueLine() = delete;
        /// <summary>按首个等号切分键值行并裁剪两侧空白。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="key">输出键名。</param>
        /// <param name="value">输出值。</param>
        /// <returns>含等号返回 true。</returns>
        [[nodiscard]] static bool Split(StringView line, StringView& key, StringView& value) noexcept
        {
                const SizeType eq = line.IndexOf('=');
                if (eq == StringView::NPos) { return false; }
                key = line.SubView(0, eq).Trim();
                value = line.SubView(eq + 1).Trim();
                return !key.IsEmpty();
        }
        /// <summary>拼接 key=value 文本。</summary>
        /// <param name="key">键名。</param>
        /// <param name="value">值文本。</param>
        /// <returns>键值行。</returns>
        [[nodiscard]] static String Join(StringView key, StringView value) noexcept
        {
                String result(key);
                result.PushBack('=');
                result.Append(value);
                return result;
        }
        /// <summary>判定行是否为以 # 或 ; 开头的注释（忽略前导空白）。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>注释行返回 true。</returns>
        [[nodiscard]] static bool IsComment(StringView line) noexcept
        {
                const StringView trimmed = line.TrimStart();
                return !trimmed.IsEmpty() && (trimmed[0] == '#' || trimmed[0] == ';');
        }
        /// <summary>判定行是否为方括号包裹的节名。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>节行返回 true。</returns>
        [[nodiscard]] static bool IsSection(StringView line) noexcept
        {
                const StringView trimmed = line.Trim();
                return trimmed.Length() >= 2 && trimmed[0] == '[' && trimmed[trimmed.Length() - 1] == ']';
        }
    };
}
#endif  // ASL_CONFIGURATION_KEYVALUELINE_H
