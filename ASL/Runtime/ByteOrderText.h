// ASL/Runtime/ByteOrderText.h
// 字节序名称解析与格式化（little/big 及常见别名）
#ifndef ASL_RUNTIME_BYTEORDERTEXT_H
#define ASL_RUNTIME_BYTEORDERTEXT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>字节序文本工具。</summary>
    class ByteOrderText final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteOrderText() = delete;
        /// <summary>解析字节序名称。</summary>
        /// <param name="text">名称文本（大小写不敏感）。</param>
        /// <param name="littleEndian">输出是否小端。</param>
        /// <returns>识别成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, bool& littleEndian) noexcept
        {
            littleEndian = false;
            if (Equal(text, "le") || Equal(text, "little") ||
                Equal(text, "little-endian") || Equal(text, "lsb"))
            {
                littleEndian = true;
                return true;
            }
            if (Equal(text, "be") || Equal(text, "big") ||
                Equal(text, "big-endian") || Equal(text, "msb"))
            {
                littleEndian = false;
                return true;
            }
            return false;
        }
        /// <summary>格式化字节序名称。</summary>
        /// <param name="littleEndian">是否小端。</param>
        /// <returns>静态名称。</returns>
        [[nodiscard]] static const char* Format(bool littleEndian) noexcept
        {
            return littleEndian ? "little" : "big";
        }
    private:
        /// <summary>大小写不敏感比较小写词。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="lower">小写目标。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool Equal(StringView text, const char* lower) noexcept
        {
            const StringView target(lower);
            if (text.Length() != target.Length()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char ch = text[i];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                if (ch != target[i]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_RUNTIME_BYTEORDERTEXT_H
