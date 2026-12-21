// ASL/CodeDom/IdentifierValidate.h
// C 标识符合法性校验
#ifndef ASL_CODEDOM_IDENTIFIERVALIDATE_H
#define ASL_CODEDOM_IDENTIFIERVALIDATE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::CodeDom
{
    /// <summary>C 标识符合法性校验工具。</summary>
    class IdentifierValidate final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IdentifierValidate() = delete;
        /// <summary>判断文本是否为合法的 C/C++ 标识符。</summary>
        /// <param name="name">候选标识符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView name)
        {
            if (name.IsEmpty()) { return false; }
            if (!IsStart(name[0])) { return false; }
            for (SizeType i = 1; i < name.Length(); ++i)
            {
                const char ch = name[i];
                if (!IsStart(ch) && !(ch >= '0' && ch <= '9')) { return false; }
            }
            return true;
        }
    private:
        /// <summary>判断是否可作为标识符首字符或后续字符的字母/下划线。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>字母或下划线返回 true。</returns>
        [[nodiscard]] static bool IsStart(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
        }
    };
}
#endif  // ASL_CODEDOM_IDENTIFIERVALIDATE_H
