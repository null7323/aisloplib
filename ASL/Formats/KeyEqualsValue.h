// ASL/Formats/KeyEqualsValue.h
// 键值对行解析
#ifndef ASL_FORMATS_KEYEQUALSVALUE_H
#define ASL_FORMATS_KEYEQUALSVALUE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>键值对行解析工具。</summary>
    class KeyEqualsValue final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KeyEqualsValue() = delete;
        /// <summary>按首个等号拆分 key=value 行并去除两侧空白。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="key">输出键名（先清空）。</param>
        /// <param name="value">输出值（先清空）。</param>
        /// <returns>存在非空键名返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView line, String& key, String& value)
        {
            key.Clear(); value.Clear();
            SizeType eq = InvalidIndex;
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                if (line[i] == '=') { eq = i; break; }
            }
            if (eq == InvalidIndex) { return false; }
            SizeType kb = 0, ke = eq;
            while (kb < ke && (line[kb] == ' ' || line[kb] == '\t')) { ++kb; }
            while (ke > kb && (line[ke - 1] == ' ' || line[ke - 1] == '\t')) { --ke; }
            if (kb == ke) { return false; }
            for (SizeType i = kb; i < ke; ++i) { key.PushBack(line[i]); }
            SizeType vb = eq + 1, ve = line.Length();
            while (vb < ve && (line[vb] == ' ' || line[vb] == '\t')) { ++vb; }
            while (ve > vb && (line[ve - 1] == ' ' || line[ve - 1] == '\t')) { --ve; }
            for (SizeType i = vb; i < ve; ++i) { value.PushBack(line[i]); }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_KEYEQUALSVALUE_H
