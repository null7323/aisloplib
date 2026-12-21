// ============================================================================
//  ASL/Text/CharsetNameFast.h
//  字符集名称规范化：忽略大小写与分隔符，将常见别名映射到标准名
// ============================================================================
#ifndef ASL_TEXT_CHARSETNAMEFAST_H
#define ASL_TEXT_CHARSETNAMEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>字符集别名规范化工具。</summary>
    class CharsetNameFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CharsetNameFast() = delete;

        /// <summary>把字符集别名规范化为标准小写名称。</summary>
        /// <param name="name">输入名称（大小写、连字符、下划线、空格不限）。</param>
        /// <param name="canonical">输出标准名；未知时为空。</param>
        /// <returns>已识别返回 true。</returns>
        [[nodiscard]] static bool Canonical(StringView name, String& canonical)
        {
            canonical.Clear();
            String compact;
            for (SizeType index = 0; index < name.Length(); ++index)
            {
                char ch = name[index];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))
                {
                    compact.PushBack(ch);
                }
            }
            if (compact.IsEmpty()) { return false; }
            const StringView key(compact);
            if (Matches(key, "utf8", "unicode11utf8", "unicode20utf8"))
            {
                canonical = String("utf-8");
                return true;
            }
            if (Matches(key, "ascii", "usascii", "ansix341968"))
            {
                canonical = String("us-ascii");
                return true;
            }
            if (Matches(key, "iso88591", "latin1", "l1", "cp819"))
            {
                canonical = String("iso-8859-1");
                return true;
            }
            if (Matches(key, "utf16", "utf16le"))
            {
                canonical = String("utf-16le");
                return true;
            }
            if (Matches(key, "utf16be"))
            {
                canonical = String("utf-16be");
                return true;
            }
            if (Matches(key, "utf32", "utf32le"))
            {
                canonical = String("utf-32le");
                return true;
            }
            if (Matches(key, "utf32be"))
            {
                canonical = String("utf-32be");
                return true;
            }
            if (Matches(key, "gbk", "cp936", "windows936"))
            {
                canonical = String("gbk");
                return true;
            }
            if (Matches(key, "gb2312"))
            {
                canonical = String("gb2312");
                return true;
            }
            if (Matches(key, "gb18030"))
            {
                canonical = String("gb18030");
                return true;
            }
            if (Matches(key, "big5", "cp950"))
            {
                canonical = String("big5");
                return true;
            }
            if (Matches(key, "shiftjis", "sjis", "csshiftjis", "mskanji"))
            {
                canonical = String("shift_jis");
                return true;
            }
            if (Matches(key, "eucjp"))
            {
                canonical = String("euc-jp");
                return true;
            }
            if (Matches(key, "euckr", "cp949"))
            {
                canonical = String("euc-kr");
                return true;
            }
            if (Matches(key, "windows1252", "cp1252"))
            {
                canonical = String("windows-1252");
                return true;
            }
            return false;
        }

    private:
        /// <summary>判断 key 是否匹配任一候选别名（compact 形式）。</summary>
        /// <param name="key">紧凑小写键。</param>
        /// <param name="a">候选一。</param>
        /// <param name="b">候选二。</param>
        /// <param name="c">候选三。</param>
        /// <param name="d">候选四。</param>
        /// <returns>命中任一返回 true。</returns>
        [[nodiscard]] static bool Matches(StringView key, const char* a,
                                            const char* b = nullptr,
                                            const char* c = nullptr,
                                            const char* d = nullptr) noexcept
        {
            if (key == StringView(a)) { return true; }
            if (b != nullptr && key == StringView(b)) { return true; }
            if (c != nullptr && key == StringView(c)) { return true; }
            if (d != nullptr && key == StringView(d)) { return true; }
            return false;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_CHARSETNAMEFAST_H
