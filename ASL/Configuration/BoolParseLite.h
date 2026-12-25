// ASL/Configuration/BoolParseLite.h
// 布尔文本解析
#ifndef ASL_CONFIGURATION_BOOLPARSELITE_H
#define ASL_CONFIGURATION_BOOLPARSELITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Configuration
{
    /// <summary>布尔文本解析。</summary>
    class BoolParseLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BoolParseLite() = delete;
        /// <summary>解析常见布尔文本（1/0、true/false、yes/no、on/off，大小写不敏感）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出布尔值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, bool& output) noexcept
        {
                String lowered = text.Trim().ToString();
                for (SizeType i = 0; i < lowered.Length(); ++i)
                {
                    if (lowered[i] >= 'A' && lowered[i] <= 'Z') { lowered[i] = static_cast<char>(lowered[i] + 32); }
                }
                if (lowered == String("1") || lowered == String("true") || lowered == String("yes") || lowered == String("on"))
                {
                    output = true; return true;
                }
                if (lowered == String("0") || lowered == String("false") || lowered == String("no") || lowered == String("off"))
                {
                    output = false; return true;
                }
                return false;
        }
        /// <summary>解析布尔文本，非法按 false 处理。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>开关是否启用。</returns>
        [[nodiscard]] static bool Enabled(StringView text) noexcept
        {
            bool value = false; Parse(text, value); return value;
        }
        /// <summary>判定文本是否显式表示关闭。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>显式关闭返回 true。</returns>
        [[nodiscard]] static bool Disabled(StringView text) noexcept
        {
            bool value = true; return Parse(text, value) && !value;
        }
        /// <summary>去掉等号前的键名两侧空白。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>键名视图。</returns>
        [[nodiscard]] static StringView TrimKey(StringView text) noexcept
        {
                const SizeType eq = text.IndexOf('=');
                return (eq == StringView::NPos ? text : text.SubView(0, eq)).Trim();
        }
    };
}
#endif  // ASL_CONFIGURATION_BOOLPARSELITE_H
