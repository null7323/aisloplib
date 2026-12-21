// ============================================================================
//  ASL/CodeDom/TypeRefFormatFast.h
//  泛型类型名格式与反引号元数据解析：零分配拼接与顶层逗号计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  C#/Java/TypeScript 代码生成经常组合命名空间、类型名与泛型实参列表，
//  而反射元数据又用 `1 表示泛型元数。本文件提供命名空间前缀拼接、
//  泛型参数列表格式化、反引号元数拆解及尖括号感知的顶层逗号计数，
//  避免反复构造中间字符串。
// ============================================================================
#ifndef ASL_CODEDOM_TYPEREFFORMATFAST_H
#define ASL_CODEDOM_TYPEREFFORMATFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>泛型类型名拆解与格式化工具。</summary>
    class TypeRefFormatFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TypeRefFormatFast() = delete;

        /// <summary>拆解 CLR 风格反引号元数（如 List`1 → List、1）。</summary>
        /// <param name="name">类型名。</param>
        /// <param name="baseName">成功时写入去元数的名称。</param>
        /// <param name="arity">成功时写入元数；无反引号为 0。</param>
        /// <returns>合法返回 true；空输入或非法数字返回 false。</returns>
        [[nodiscard]] static bool SplitArity(StringView name,
                                               StringView& baseName,
                                               SizeType& arity) noexcept
        {
            if (name.IsEmpty()) { return false; }
            SizeType tick = static_cast<SizeType>(-1);
            for (SizeType i = 0; i < name.Length(); ++i)
            {
                if (name[i] == '`')
                {
                    if (tick != static_cast<SizeType>(-1)) { return false; }
                    tick = i;
                }
            }
            if (tick == static_cast<SizeType>(-1))
            {
                baseName = name;
                arity = 0;
                return true;
            }
            if (tick + 1 >= name.Length()) { return false; }
            SizeType value = 0;
            for (SizeType i = tick + 1; i < name.Length(); ++i)
            {
                if (name[i] < '0' || name[i] > '9') { return false; }
                value = value * 10 + static_cast<SizeType>(name[i] - '0');
                if (value > 1000000u) { return false; }
            }
            baseName = name.SubView(0, tick);
            arity = value;
            return true;
        }

        /// <summary>统计尖括号嵌套中的顶层逗号个数。</summary>
        /// <param name="text">类型参数列表文本。</param>
        /// <returns>顶层逗号个数；括号未配对时仍按深度统计。</returns>
        [[nodiscard]] static SizeType CountTopLevelCommas(StringView text) noexcept
        {
            SizeType depth = 0;
            SizeType commas = 0;
            bool hasAngle = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char ch = text[i];
                if (ch == '<') { ++depth; hasAngle = true; }
                else if (ch == '>' && depth > 0) { --depth; }
                else if (ch == ',')
                {
                    const SizeType targetDepth = hasAngle ? 1 : 0;
                    if (depth == targetDepth) { ++commas; }
                }
            }
            return commas;
        }

        /// <summary>格式化命名空间、类型名与可选泛型实参列表。</summary>
        /// <param name="ns">命名空间，可为空。</param>
        /// <param name="name">类型名。</param>
        /// <param name="arguments">泛型实参视图数组，可为空。</param>
        /// <param name="argumentCount">泛型实参个数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Format(StringView ns, StringView name,
                                               const StringView* arguments,
                                               SizeType argumentCount,
                                               String& output)
        {
            output.Clear();
            Append(output, ns);
            if (!ns.IsEmpty() && !name.IsEmpty())
            {
                output.PushBack(':');
                output.PushBack(':');
            }
            Append(output, name);
            if (arguments != nullptr && argumentCount > 0)
            {
                output.PushBack('<');
                for (SizeType i = 0; i < argumentCount; ++i)
                {
                    if (i != 0) { output.PushBack(','); output.PushBack(' '); }
                    Append(output, arguments[i]);
                }
                output.PushBack('>');
            }
            return output.Length();
        }

        /// <summary>用 ", " 连接多个类型名。</summary>
        /// <param name="names">类型名数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType JoinArguments(const StringView* names,
                                                      SizeType count,
                                                      String& output)
        {
            output.Clear();
            if (names == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0) { output.PushBack(','); output.PushBack(' '); }
                Append(output, names[i]);
            }
            return output.Length();
        }

    private:
        static void Append(String& output, StringView text)
        {
            output.Reserve(output.Length() + text.Length());
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                output.PushBack(text[i]);
            }
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_TYPEREFFORMATFAST_H
