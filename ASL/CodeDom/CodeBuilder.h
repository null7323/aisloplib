#pragma once

// ============================================================================
//  ASL/CodeDom/CodeBuilder.h
//  源码文本构建 —— 缩进写入器、双风格类构建器、标识符清洗、代码片段
//
//  内容
//  --------------------------------------------------------------------------
//    CodeWriter            带缩进状态的逐行写入器（默认 4 空格一级）
//    CodeBuilder           C# / C++ 双风格的类骨架生成器
//    IdentifierSanitizer   任意文本 → 合法标识符；关键字检测；去重命名
//    CodeSnippet           ⽂本片段 + 语言标签，可转 Markdown 围栏代码块
//
//  与 CodeDom 的关系
//  --------------------------------------------------------------------------
//  Compiler.h 用 DOM（CodeTypeDeclaration / CodeMemberMethod ...）描述结构，
//  由 CSharpCodeProvider 一次性渲染；本头反过来面向"直接写文本"的场景：
//  构建脚本里拼一段类、把模型输出包成 Markdown、生成代码片段做快照对比。
//  两者都只产出文本，不编译、不解析，也不做语法校验。
//
//  排版约定
//  --------------------------------------------------------------------------
//  * 缩进单位默认 4 个空格，可经构造函数改成制表符或其他宽度；
//  * CodeBuilder 的命名空间与类型体一律 Allman 风格（左花括号独占一行），
//    因为这是 C# 的默认习惯，C++ 侧沿用同一套排版便于对比生成结果；
//    CodeWriter::OpenBlock 另外提供 K&R 形式（header + " {"），供直接写
//    片段时使用；
//  * 类内成员之间：连续字段紧排；其余组合（字段与属性/方法、属性与方法、
//    方法与方法）之间插入一个空行；注释与其后的成员贴在一起；
//  * 所有接口不抛异常：空名字、空修饰符、越界缩进一律宽松处理（见各方法）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <utility>

namespace ASL::CodeDom
{
    /// <summary>目标语言；只影响关键字拼写与访问修饰符的写法，不影响缩进。</summary>
    enum class CodeLanguage : UInt8
    {
        /// <summary>C#：<c>using N;</c>、<c>public class C : B</c>、<c>public T P { get; set; }</c>。</summary>
        CSharp = 0,
        /// <summary>C++：<c>using namespace N;</c>、<c>class C : public B</c>、<c>public:</c> 标签。</summary>
        Cpp
    };

    // ========================================================================
    //  CodeWriter
    // ========================================================================
    /// <summary>
    /// 带缩进状态的逐行文本写入器。
    /// </summary>
    /// <remarks>
    /// 只负责"缩进 + 一行文本 + 换行"这一件事，不认识任何语言语法；
    /// 需要语法感知时用 <see cref="CodeBuilder"/>。
    /// 缩进层级从 0 起，<see cref="Unindent"/> 在 0 处保持不变，
    /// 因此多减几次不会出现负缩进，也不会写出负数量的空格。
    /// </remarks>
    class CodeWriter final
    {
    public:
        /// <summary>构造写入器。</summary>
        /// <param name="newLine">行尾序列，默认 <c>"\n"</c>；Windows 目标可传 <c>"\r\n"</c>。</param>
        /// <param name="indentWidth">每一级缩进的空格数，默认 4；小于 0 时按 0 处理。</param>
        explicit CodeWriter(String newLine = String("\n"), Int32 indentWidth = 4)
            : lineEnding(std::move(newLine))
            , level(0)
            , width(indentWidth > 0 ? indentWidth : 0)
            , lineCount(0)
        {
        }

        /// <summary>写入一行（按当前层级缩进）。</summary>
        /// <param name="text">行内容；为空时写出一个完全空白的行（不写缩进空格）。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>
        /// 文本内部的换行符不会被改写，<see cref="LineCount"/> 会把它们一并计数；
        /// 需要严格一行一条时请自行拆分文本。
        /// </remarks>
        CodeWriter& Line(const String& text = String())
        {
            if (!text.IsEmpty())
            {
                AppendIndent();
                buffer.Append(text);
            }
            buffer.Append(lineEnding);
            ++lineCount;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (text[index] == '\n')
                {
                    ++lineCount;
                }
            }
            return *this;
        }

        /// <summary>缩进层级加一。</summary>
        /// <returns>自身引用。</returns>
        CodeWriter& Indent()
        {
            ++level;
            return *this;
        }

        /// <summary>缩进层级减一；已经是 0 时保持不变。</summary>
        /// <returns>自身引用。</returns>
        CodeWriter& Unindent()
        {
            if (level > 0)
            {
                --level;
            }
            return *this;
        }

        /// <summary>写 <c>header + " {"</c>（K&amp;R 风格）并缩进一层。</summary>
        /// <param name="header">块头，例如 <c>if (ready)</c>；为空时只写 <c>{</c>。</param>
        /// <returns>自身引用。</returns>
        CodeWriter& OpenBlock(const String& header)
        {
            if (header.IsEmpty())
            {
                Line(String("{"));
            }
            else
            {
                Line(header + String(" {"));
            }
            return Indent();
        }

        /// <summary>先减一层缩进，再写出收尾行。</summary>
        /// <param name="suffix">收尾文本，默认 <c>}</c>；传空串则写一个空行。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>缩进已在 0 时不会减到负数，只会在第 0 层写出收尾行。</remarks>
        CodeWriter& CloseBlock(const String& suffix = String("}"))
        {
            Unindent();
            return Line(suffix);
        }

        /// <summary>写出一个空行（不写缩进空格）。</summary>
        /// <returns>自身引用。</returns>
        CodeWriter& BlankLine()
        {
            buffer.Append(lineEnding);
            ++lineCount;
            return *this;
        }

        /// <summary>已累积的全文。</summary>
        /// <returns>常量引用；写入器销毁前一直有效。</returns>
        [[nodiscard]] const String& Text() const noexcept
        {
            return buffer;
        }

        /// <summary>当前缩进层级（0 表示顶格）。</summary>
        /// <returns>层级数。</returns>
        [[nodiscard]] Int32 IndentLevel() const noexcept
        {
            return level;
        }

        /// <summary>已写出的逻辑行数，含空行与文本内部的换行。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] SizeType LineCount() const noexcept
        {
            return lineCount;
        }

        /// <summary>清空文本与缩进状态，保留行尾序列与缩进宽度。</summary>
        void Clear()
        {
            buffer = String();
            level = 0;
            lineCount = 0;
        }

    private:
        /// <summary>按当前层级与宽度追加空格。</summary>
        void AppendIndent()
        {
            const Int32 total = level * width;
            for (Int32 index = 0; index < total; ++index)
            {
                buffer.Append(' ');
            }
        }

        /// <summary>行尾序列。</summary>
        String lineEnding;
        /// <summary>已累积的文本。</summary>
        String buffer;
        /// <summary>当前缩进层级。</summary>
        Int32 level;
        /// <summary>一级缩进的空格数。</summary>
        Int32 width;
        /// <summary>已写出的行数。</summary>
        SizeType lineCount;
    };

    // ========================================================================
    //  CodeBuilder
    // ========================================================================
    /// <summary>
    /// C# / C++ 双风格的类骨架构建器：按调用顺序把 using、命名空间、类、
    /// 字段、属性、方法、构造函数写成文本。
    /// </summary>
    /// <remarks>
    /// <para>
    /// 状态是"当前文本 + 缩进 + 已打开的块层数"。打开命名空间后没有对应的
    /// 关闭接口，<see cref="Build"/> 会在副本上补齐仍处于打开状态的
    /// <c>class</c> / <c>namespace</c> 的右花括号，因此产出的文本总是配平的；
    /// 副本操作保证 <see cref="Build"/> 可重复调用且不改变写入器状态。
    /// </para>
    /// <para>
    /// 语言差异：C# 用 <c>using N;</c> 与 <c>public class</c>，成员自带
    /// 访问修饰符；C++ 用 <c>using namespace N;</c> 与 <c>class C : public B</c>，
    /// 类体第一行自动写 <c>public:</c>，成员不再重复访问修饰符。
    /// </para>
    /// </remarks>
    class CodeBuilder final
    {
    public:
        /// <summary>构造构建器。</summary>
        /// <param name="language">目标语言，默认 C#。</param>
        explicit CodeBuilder(CodeLanguage language = CodeLanguage::CSharp)
            : languageValue(language)
            , namespaceDepth(0)
            , classDepth(0)
            , hasHeaderLines(false)
        {
        }

        /// <summary>写一条 using 指令。</summary>
        /// <param name="ns">命名空间名；为空时忽略本次调用。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>C# 写 <c>using N;</c>，C++ 写 <c>using namespace N;</c>。</remarks>
        CodeBuilder& Using(const String& ns)
        {
            if (ns.IsEmpty())
            {
                return *this;
            }
            if (languageValue == CodeLanguage::CSharp)
            {
                writer.Line(String("using ") + ns + String(";"));
            }
            else
            {
                writer.Line(String("using namespace ") + ns + String(";"));
            }
            hasHeaderLines = true;
            return *this;
        }

        /// <summary>打开一个命名空间块并缩进。</summary>
        /// <param name="name">命名空间名；为空时忽略本次调用。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>
        /// 若之前写过 using，会在命名空间前补一个空行（只补一次）。
        /// 命名空间块由 <see cref="Build"/> 补齐右花括号。
        /// </remarks>
        CodeBuilder& Namespace(const String& name)
        {
            if (name.IsEmpty())
            {
                return *this;
            }
            if (hasHeaderLines)
            {
                writer.BlankLine();
                hasHeaderLines = false;
            }
            writer.Line(String("namespace ") + name);
            writer.Line(String("{"));
            writer.Indent();
            ++namespaceDepth;
            return *this;
        }

        /// <summary>打开一个类声明块并缩进。</summary>
        /// <param name="name">类名；为空时按 <c>Unnamed</c> 写出。</param>
        /// <param name="base">基类名；为空表示无基类。多个基类请改用 <see cref="Raw"/>。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>
        /// <para>
        /// 输出形如 <c>public class Person : Entity</c>（C#）或
        /// <c>class Person : public Entity</c>（C++）；C++ 还会在类体首行写出
        /// <c>public:</c>。若此前没有打开命名空间，类直接写在顶层，不做补全。
        /// </para>
        /// <para>允许嵌套类：每层各占一个缩进层级，各自拥有独立的成员排版状态。</para>
        /// </remarks>
        CodeBuilder& BeginClass(const String& name, const String& base = String())
        {
            const String typeName = name.IsEmpty() ? String("Unnamed") : name;
            String header = (languageValue == CodeLanguage::CSharp) ? String("public class ")
                                                                   : String("class ");
            header.Append(typeName);
            if (!base.IsEmpty())
            {
                header.Append(languageValue == CodeLanguage::CSharp ? String(" : ")
                                                                    : String(" : public "));
                header.Append(base);
            }
            writer.Line(header);
            writer.Line(String("{"));
            writer.Indent();
            ++classDepth;
            memberKinds.PushBack(0);
            if (languageValue == CodeLanguage::Cpp)
            {
                writer.Line(String("public:"));
            }
            return *this;
        }

        /// <summary>关闭最近一次打开的类块。</summary>
        /// <returns>自身引用。</returns>
        /// <remarks>没有已打开的类时什么也不做（不抛异常），便于在分支里成对书写。</remarks>
        CodeBuilder& EndClass()
        {
            if (classDepth <= 0)
            {
                return *this;
            }
            writer.Unindent();
            writer.Line(String("}"));
            --classDepth;
            if (!memberKinds.IsEmpty())
            {
                memberKinds.PopBack();
            }
            return *this;
        }

        /// <summary>写一个字段。</summary>
        /// <param name="type">字段类型，如 <c>string</c>。</param>
        /// <param name="name">字段名。</param>
        /// <param name="modifiers">访问修饰符，默认 <c>private</c>；C# 下原样前置，C++ 下忽略。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>
        /// C++ 的访问级别由类体的 <c>public:</c> 标签统一控制，C++ 没有
        /// 行内 <c>private T x;</c> 语法，因此这里忽略 <paramref name="modifiers"/>；
        /// 需要切换访问级别时用 <see cref="Raw"/> 写访问标签。
        /// </remarks>
        CodeBuilder& Field(const String& type, const String& name,
                           const String& modifiers = String("private"))
        {
            BeginMember(true);
            String line;
            if (languageValue == CodeLanguage::CSharp && !modifiers.IsEmpty())
            {
                line.Append(modifiers);
                line.Append(' ');
            }
            line.Append(type);
            line.Append(' ');
            line.Append(name);
            line.Append(';');
            writer.Line(line);
            MarkMember(true);
            return *this;
        }

        /// <summary>写一个属性及其 get/set 访问器。</summary>
        /// <param name="type">属性类型。</param>
        /// <param name="name">属性名。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>
        /// <para>
        /// C# 生成自动属性单行：<c>public T Name { get; set; }</c>。
        /// </para>
        /// <para>
        /// C++ 没有属性语法，改为生成一对内联访问器：<c>T GetName() const</c> 与
        /// <c>void SetName(const T&amp; value)</c>，两者读写同名的成员 <c>name</c>；
        /// 该成员需由调用方另行用 <see cref="Field"/> 声明（或本来就在类里）。
        /// 访问器名由属性名首字母大写得到。
        /// </para>
        /// </remarks>
        CodeBuilder& Property(const String& type, const String& name)
        {
            BeginMember(false);
            if (languageValue == CodeLanguage::CSharp)
            {
                writer.Line(String("public ") + type + String(" ") + name +
                            String(" { get; set; }"));
            }
            else
            {
                const String capitalized = Capitalize(name);
                writer.Line(type + String(" Get") + capitalized + String("() const { return ") +
                            name + String("; }"));
                writer.Line(String("void Set") + capitalized + String("(const ") + type +
                            String("& value) { ") + name + String(" = value; }"));
            }
            MarkMember(false);
            return *this;
        }

        /// <summary>写一个方法定义。</summary>
        /// <param name="returnType">返回类型。</param>
        /// <param name="name">方法名。</param>
        /// <param name="parameters">参数列表，每项写成 <c>类型 名字</c>（C++ 的默认值、引用符由调用方写进字符串）。</param>
        /// <param name="bodyLines">方法体，每项一行，按方法体缩进写出；为空则生成空方法体。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>C# 前置 <c>public</c>；C++ 依赖类体的 <c>public:</c>，不再重复。</remarks>
        CodeBuilder& Method(const String& returnType, const String& name,
                            const Collections::List<String>& parameters,
                            const Collections::List<String>& bodyLines)
        {
            BeginMember(false);
            String signature;
            if (languageValue == CodeLanguage::CSharp)
            {
                signature.Append("public ");
            }
            signature.Append(returnType);
            signature.Append(' ');
            signature.Append(name);
            signature.Append('(');
            AppendParameters(signature, parameters);
            signature.Append(')');
            writer.Line(signature);
            WriteBody(bodyLines);
            MarkMember(false);
            return *this;
        }

        /// <summary>写一个构造函数。</summary>
        /// <param name="className">类名，同时作为构造函数名。</param>
        /// <param name="parameters">参数列表，写法同 <see cref="Method"/>。</param>
        /// <param name="bodyLines">构造函数体，每项一行。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>
        /// C# 写 <c>public Name(...)</c>；C++ 写 <c>Name(...)</c>。
        /// 不支持 C++ 的成员初始化列表，需要时把 <c>: a(1)</c> 拼进 <paramref name="bodyLines"/>
        /// 的第一行之前，或用 <see cref="Raw"/> 手写整个构造函数。
        /// </remarks>
        CodeBuilder& Constructor(const String& className,
                                 const Collections::List<String>& parameters,
                                 const Collections::List<String>& bodyLines)
        {
            BeginMember(false);
            String signature;
            if (languageValue == CodeLanguage::CSharp)
            {
                signature.Append("public ");
            }
            signature.Append(className);
            signature.Append('(');
            AppendParameters(signature, parameters);
            signature.Append(')');
            writer.Line(signature);
            WriteBody(bodyLines);
            MarkMember(false);
            return *this;
        }

        /// <summary>写单行注释。</summary>
        /// <param name="text">注释正文；含换行时逐行加前缀，为空时写一个 <c>//</c>。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>
        /// C# 与 C++ 的行注释都是 <c>//</c>，因此两种语言下输出一致。
        /// 类内调用时：若上方已有成员，会先补一个空行把注释与上一成员隔开；
        /// 连续多次调用不会在注释之间插空行，紧跟其后的成员也不再补空行，
        /// 从而让注释紧贴它所描述的成员。
        /// </remarks>
        CodeBuilder& Comment(const String& text)
        {
            if (classDepth > 0)
            {
                Int32& last = memberKinds[memberKinds.Count() - 1];
                if (last > 0 && last != 3)
                {
                    writer.BlankLine();
                }
                last = 3;
            }
            if (text.IsEmpty())
            {
                writer.Line(String("//"));
                return *this;
            }
            SizeType start = 0;
            while (start < text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r')
                {
                    ++end;
                }
                writer.Line(String("// ") + text.SubString(start, end - start));
                if (end >= text.Length())
                {
                    break;
                }
                if (text[end] == '\r' && end + 1 < text.Length() && text[end + 1] == '\n')
                {
                    ++end;
                }
                start = end + 1;
            }
            return *this;
        }

        /// <summary>原样追加一行文本（仅套用当前缩进）。</summary>
        /// <param name="text">行内容，不做任何改写。</param>
        /// <returns>自身引用。</returns>
        /// <remarks>不参与成员空行管理，适合写特性、访问标签、预处理指令等。</remarks>
        CodeBuilder& Raw(const String& text)
        {
            writer.Line(text);
            return *this;
        }

        /// <summary>取当前文本。</summary>
        /// <returns>
        /// 完整源码；仍处于打开状态的类与命名空间会在副本上补齐右花括号，
        /// 因此结果始终是配平的。不重置状态，可重复调用且结果相同。
        /// </returns>
        [[nodiscard]] String Build()
        {
            CodeWriter snapshot = writer;
            for (Int32 index = 0; index < classDepth; ++index)
            {
                snapshot.CloseBlock();
            }
            for (Int32 index = 0; index < namespaceDepth; ++index)
            {
                snapshot.CloseBlock();
            }
            return snapshot.Text();
        }

        /// <summary>目标语言。</summary>
        /// <returns>构造时传入的语言。</returns>
        [[nodiscard]] CodeLanguage Language() const noexcept
        {
            return languageValue;
        }

    private:
        /// <summary>把成员前的空行规则应用到写入器。</summary>
        /// <param name="isField">当前成员是否为字段。</param>
        /// <remarks>规则：首个成员不空行；连续字段不空行；紧跟注释不空行；其余情况空一行。</remarks>
        void BeginMember(bool isField)
        {
            if (classDepth <= 0 || memberKinds.IsEmpty())
            {
                return;
            }
            const Int32 last = memberKinds[memberKinds.Count() - 1];
            const bool noBlank = (last == 0) || (last == 3) || (last == 1 && isField);
            if (!noBlank)
            {
                writer.BlankLine();
            }
        }

        /// <summary>记录刚写完的成员类别。</summary>
        /// <param name="isField">是否字段。</param>
        void MarkMember(bool isField)
        {
            if (classDepth <= 0 || memberKinds.IsEmpty())
            {
                return;
            }
            memberKinds[memberKinds.Count() - 1] = isField ? 1 : 2;
        }

        /// <summary>写方法体：左花括号独占一行，体内容缩进一层，再写右花括号。</summary>
        /// <param name="bodyLines">体内容，每项一行。</param>
        void WriteBody(const Collections::List<String>& bodyLines)
        {
            writer.Line(String("{"));
            writer.Indent();
            for (SizeType index = 0; index < bodyLines.Count(); ++index)
            {
                writer.Line(bodyLines[index]);
            }
            writer.Unindent();
            writer.Line(String("}"));
        }

        /// <summary>把参数用 <c>, </c> 拼接到签名尾部。</summary>
        /// <param name="target">目标字符串。</param>
        /// <param name="parameters">参数列表。</param>
        static void AppendParameters(String& target, const Collections::List<String>& parameters)
        {
            for (SizeType index = 0; index < parameters.Count(); ++index)
            {
                if (index > 0)
                {
                    target.Append(", ");
                }
                target.Append(parameters[index]);
            }
        }

        /// <summary>把首字母改成大写，用于由属性名派生访问器名。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>首字母大写的结果；空串原样返回。</returns>
        [[nodiscard]] static String Capitalize(const String& text)
        {
            if (text.IsEmpty() || text[0] < 'a' || text[0] > 'z')
            {
                return text;
            }
            String result = text;
            result[0] = static_cast<char>(result[0] - 'a' + 'A');
            return result;
        }

        /// <summary>底层写入器。</summary>
        CodeWriter writer;
        /// <summary>目标语言。</summary>
        CodeLanguage languageValue;
        /// <summary>已打开且未关闭的命名空间层数（收集顺序无关，Build 时统一补右括号）。</summary>
        Int32 namespaceDepth;
        /// <summary>已打开且未关闭的类层数。</summary>
        Int32 classDepth;
        /// <summary>是否写过 using，用于在命名空间前补一次空行。</summary>
        bool hasHeaderLines;
        /// <summary>每个打开的类各自的成员排版状态：0 无、1 字段、2 其它成员、3 注释。</summary>
        Collections::List<Int32> memberKinds;
        public:
        /// <summary>计算片段与分隔符拼接后的总字节数。</summary>
        /// <param name="parts">片段数组。</param>
        /// <param name="count">片段个数。</param>
        /// <param name="separator">片段间分隔符。</param>
        /// <returns>总字节数；空指针或零片段返回 0。</returns>
        [[nodiscard]] static SizeType TotalLength(const StringView* parts,
                                                    SizeType count,
                                                    StringView separator) noexcept
        {
            if (parts == nullptr || count == 0) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i) { total += parts[i].Length(); }
            return total + separator.Length() * (count - 1);
        }
        /// <summary>把片段按分隔符追加到已有 String（一次预留）。</summary>
        /// <param name="parts">片段数组。</param>
        /// <param name="count">片段个数。</param>
        /// <param name="separator">分隔符。</param>
        /// <param name="output">目标字符串，保留原有内容。</param>
        /// <returns>本次追加字节数。</returns>
        [[nodiscard]] static SizeType AppendParts(const StringView* parts,
                                                    SizeType count,
                                                    StringView separator,
                                                    String& output)
        {
            const SizeType added = TotalLength(parts, count, separator);
            if (added == 0) { return 0; }
            output.Reserve(output.Length() + added);
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0)
                {
                    const SizeType separatorLength = separator.Length();
                    for (SizeType j = 0; j < separatorLength; ++j)
                    {
                        output.PushBack(separator[j]);
                    }
                }
                const StringView part = parts[i];
                for (SizeType j = 0; j < part.Length(); ++j)
                {
                    output.PushBack(part[j]);
                }
            }
            return added;
        }
        /// <summary>追加带引号并双写内部引号的字面量。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="quote">引用字符。</param>
        /// <param name="output">目标字符串，保留原有内容。</param>
        /// <returns>本次追加字节数。</returns>
        [[nodiscard]] static SizeType AppendQuoted(StringView text, char quote,
                                                     String& output)
        {
            SizeType length = 2;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                ++length;
                if (text[i] == quote) { ++length; }
            }
            output.Reserve(output.Length() + length);
            output.PushBack(quote);
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (text[i] == quote) { output.PushBack(quote); }
                output.PushBack(text[i]);
            }
            output.PushBack(quote);
            return length;
        }
        /// <summary>追加一行文本与行尾符。</summary>
        /// <param name="text">行内容。</param>
        /// <param name="eol">行尾符（如 "\\n" 或 "\\r\\n"）。</param>
        /// <param name="output">目标字符串，保留原有内容。</param>
        /// <returns>本次追加字节数。</returns>
        [[nodiscard]] static SizeType AppendLine(StringView text, StringView eol,
                                                   String& output)
        {
            output.Reserve(output.Length() + text.Length() + eol.Length());
            SizeType added = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                output.PushBack(text[i]);
                ++added;
            }
            const SizeType eolLength = eol.Length();
            for (SizeType i = 0; i < eolLength; ++i)
            {
                output.PushBack(eol[i]);
                ++added;
            }
            return added;
        }

        public:
        /// <summary>LEB128 变长编码所需字节数。</summary>
        /// <param name="value">待编码无符号整数。</param>
        /// <returns>字节数（1 到 10）。</returns>
        [[nodiscard]] static SizeType VarintSize(UInt64 value) noexcept
        {
            SizeType size = 1;
            while (value >= 0x80ull) { value >>= 7; ++size; }
            return size;
        }

        /// <summary>把无符号整数写入 LEB128 变长字节流。</summary>
        /// <param name="value">待编码整数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        static SizeType VarintEncode(UInt64 value, UInt8* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity < VarintSize(value)) { return 0; }
            SizeType written = 0;
            while (value >= 0x80ull)
            {
                output[written++] = static_cast<UInt8>((value & 0x7Full) | 0x80ull);
                value >>= 7;
            }
            output[written++] = static_cast<UInt8>(value);
            return written;
        }

        /// <summary>解码 LEB128 变长无符号整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>消费字节数；数据不完整返回 0。</returns>
        static SizeType VarintDecode(const UInt8* data, SizeType length, UInt64& value) noexcept
        {
            value = 0;
            if (data == nullptr || length == 0) { return 0; }
            UInt64 result = 0;
            SizeType shift = 0;
            for (SizeType i = 0; i < length && i < 10; ++i)
            {
                const UInt8 byte = data[i];
                result |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0) { value = result; return i + 1; }
                shift += 7;
            }
            return 0;
        }

        /// <summary>ZigZag + LEB128 编码有符号整数。</summary>
        /// <param name="value">待编码整数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        static SizeType SignedVarintEncode(Int64 value, UInt8* output, SizeType capacity) noexcept
        {
            const UInt64 zigzag = (static_cast<UInt64>(value) << 1) ^ static_cast<UInt64>(value >> 63);
            return VarintEncode(zigzag, output, capacity);
        }

        /// <summary>解码 ZigZag + LEB128 有符号整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>消费字节数；数据不完整返回 0。</returns>
        static SizeType SignedVarintDecode(const UInt8* data, SizeType length, Int64& value) noexcept
        {
            value = 0;
            UInt64 zigzag = 0;
            const SizeType used = VarintDecode(data, length, zigzag);
            if (used == 0) { return 0; }
            value = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1ull) + 1ull));
            return used;
        }

    };

    // ========================================================================
    //  IdentifierSanitizer
    // ========================================================================
    /// <summary>
    /// 标识符处理：把任意文本清洗成合法标识符、判断关键字、生成不冲突的名字。
    /// </summary>
    /// <remarks>
    /// 只按 ASCII 判定：UTF-8 多字节序列的每个字节都会变成下划线并被折叠，
    /// 所以中文标识符最终会退化成一个 <c>_</c>。这是有意的取舍——
    /// 生成的代码要能同时在 C# 与 MSVC/clang 的 C++ 下解析。
    /// </remarks>
    class IdentifierSanitizer final
    {
    public:
        /// <summary>把任意文本转成合法标识符。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>非空标识符。</returns>
        /// <remarks>
        /// 规则：
        /// <list type="number">
        /// <item><description>ASCII 字母、数字、下划线保留，其余字节一律替换为 <c>_</c>；</description></item>
        /// <item><description>连续的 <c>_</c> 折叠成一个；</description></item>
        /// <item><description>结果以数字开头时在前面补 <c>_</c>；</description></item>
        /// <item><description>结果为空时返回 <c>_</c>。</description></item>
        /// </list>
        /// 例：<c>"9lives!"</c> → <c>"_9lives_"</c>，<c>"a  b"</c> → <c>"a_b"</c>，
        /// <c>"名前"</c> → <c>"_"</c>。
        /// </remarks>
        [[nodiscard]] static String Sanitize(const String& text)
        {
            StringBuilder builder;
            bool previousUnderscore = false;
            if (!text.IsEmpty() && IsDigit(text[0]))
            {
                builder.Append('_');
                previousUnderscore = true;
            }
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const char character = text[index];
                if (IsIdentifierPart(character))
                {
                    builder.Append(character);
                    previousUnderscore = false;
                    continue;
                }
                if (previousUnderscore)
                {
                    continue;
                }
                builder.Append('_');
                previousUnderscore = true;
            }
            if (builder.Length() == 0)
            {
                return String("_");
            }
            return builder.ToStringMove();
        }

        /// <summary>判断是否为 C# 或 C++ 关键字。</summary>
        /// <param name="text">待检查的文本，区分大小写。</param>
        /// <returns>命中内置关键字表时 true。</returns>
        /// <remarks>
        /// 表里合并了两种语言的关键字（含 C++20 的 <c>concept</c>/<c>requires</c>/<c>co_await</c>、
        /// C# 的 <c>string</c>/<c>var</c> 等）；对目标语言多余的项只会让清洗更保守，
        /// 不影响正确性。上下文关键字（如 C# 的 <c>async</c>）不在表内。
        /// </remarks>
        [[nodiscard]] static bool IsKeyword(const String& text)
        {
            for (const char* keyword : Keywords)
            {
                if (text == keyword)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>在已有名字集合中生成不冲突的名字。</summary>
        /// <param name="base">基础名；为空时按 <c>_</c> 处理。</param>
        /// <param name="existing">已占用的名字集合。</param>
        /// <returns>
        /// <paramref name="base"/> 未被占用时原样返回，否则依次尝试
        /// <c>base_2</c>、<c>base_3</c>……直到不冲突；极端情况下（候选耗尽）返回基础名。
        /// </returns>
        /// <remarks>
        /// 例：<c>Unique("a", { "a", "a_2" })</c> 得到 <c>"a_3"</c>。
        /// 只做字面比较，不区分大小写、不做清洗，需要时先调用 <see cref="Sanitize"/>。
        /// </remarks>
        [[nodiscard]] static String Unique(const String& base,
                                           const Collections::List<String>& existing)
        {
            const String stem = base.IsEmpty() ? String("_") : base;
            if (!Contains(existing, stem))
            {
                return stem;
            }
            UInt32 suffix = 2;
            while (suffix != 0)
            {
                StringBuilder builder;
                builder.Append(stem);
                builder.Append('_');
                builder.Append(static_cast<Int64>(suffix));
                String candidate = builder.ToString();
                if (!Contains(existing, candidate))
                {
                    return candidate;
                }
                ++suffix;
            }
            return stem;
        }

    private:
        /// <summary>是否为 ASCII 数字。</summary>
        /// <param name="character">字符。</param>
        /// <returns>是数字时 true。</returns>
        static bool IsDigit(char character) noexcept
        {
            return character >= '0' && character <= '9';
        }

        /// <summary>是否可作为标识符首字符（ASCII 字母或下划线）。</summary>
        /// <param name="character">字符。</param>
        /// <returns>可作首字符时 true。</returns>
        static bool IsIdentifierStart(char character) noexcept
        {
            return (character >= 'A' && character <= 'Z') ||
                   (character >= 'a' && character <= 'z') || character == '_';
        }

        /// <summary>是否可作为标识符的后续字符。</summary>
        /// <param name="character">字符。</param>
        /// <returns>可作后续字符时 true。</returns>
        static bool IsIdentifierPart(char character) noexcept
        {
            return IsIdentifierStart(character) || IsDigit(character);
        }

        /// <summary>在名字集合中查找。</summary>
        /// <param name="existing">名字集合。</param>
        /// <param name="name">待查名字。</param>
        /// <returns>存在时 true。</returns>
        static bool Contains(const Collections::List<String>& existing, const String& name)
        {
            for (SizeType index = 0; index < existing.Count(); ++index)
            {
                if (existing[index] == name)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>内置关键字表，覆盖 C# 常用关键字与 C++（至 C++20）关键字。</summary>
        static constexpr const char* Keywords[] = {
            "abstract", "alignas", "alignof", "and", "and_eq", "asm", "as", "auto",
            "base", "bitand", "bitor", "bool", "break", "byte",
            "case", "catch", "char", "char16_t", "char32_t", "char8_t", "checked",
            "class", "co_await", "co_return", "co_yield", "compl", "concept", "const",
            "const_cast", "consteval", "constexpr", "constinit", "continue", "decimal",
            "decltype", "default", "delegate", "delete", "do", "double", "dynamic_cast",
            "else", "enum", "event", "explicit", "export", "extern", "false", "finally",
            "fixed", "float", "for", "foreach", "friend", "goto", "if", "implicit",
            "in", "inline", "int", "interface", "internal", "is", "lock", "long",
            "mutable", "namespace", "new", "noexcept", "not", "not_eq", "null", "nullptr",
            "object", "operator", "or", "or_eq", "out", "override",
            "params", "private", "protected", "public",
            "readonly", "ref", "register", "reinterpret_cast", "requires", "return",
            "sbyte", "sealed", "short", "sizeof", "stackalloc", "static", "static_assert",
            "static_cast", "string", "struct", "switch",
            "template", "this", "thread_local", "throw", "true", "try", "typeid",
            "typename", "typeof",
            "uint", "ulong", "unchecked", "union", "unsafe", "unsigned", "ushort",
            "using", "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq"
        };

        public:
        /// <summary>把单字节广播到 64 位字（SWAR 乘法，无循环）。</summary>
        /// <param name="value">源字节。</param>
        /// <returns>8 个相同字节组成的 64 位字。</returns>
        [[nodiscard]] static UInt64 SwrBroadcastByte(UInt8 value) noexcept
        {
            return 0x0101010101010101ull * static_cast<UInt64>(value);
        }

        /// <summary>SWAR 并行位计数（无 popcnt 指令依赖，可移植）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>置位个数（0 到 64）。</returns>
        [[nodiscard]] static SizeType SwrPopCount(UInt64 value) noexcept
        {
            value = value - ((value >> 1) & 0x5555555555555555ull);
            value = (value & 0x3333333333333333ull) + ((value >> 2) & 0x3333333333333333ull);
            value = (value + (value >> 4)) & 0x0F0F0F0F0F0F0F0Full;
            return static_cast<SizeType>((value * 0x0101010101010101ull) >> 56);
        }

        /// <summary>统计最低位连续零的个数；输入为 0 时返回 64。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部零位个数。</returns>
        [[nodiscard]] static SizeType SwrTrailingZeros(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            SizeType count = 0;
            while ((value & 1ull) == 0) { value >>= 1; ++count; }
            return count;
        }

        /// <summary>SWAR 三阶段字节序反转（无内置 bswap 依赖）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>字节序反转后的字。</returns>
        [[nodiscard]] static UInt64 SwrSwapBytes(UInt64 value) noexcept
        {
            value = ((value & 0x00FF00FF00FF00FFull) << 8) | ((value >> 8) & 0x00FF00FF00FF00FFull);
            value = ((value & 0x0000FFFF0000FFFFull) << 16) | ((value >> 16) & 0x0000FFFF0000FFFFull);
            return (value << 32) | (value >> 32);
        }

        /// <summary>无分支生成低 bits 位全 1 掩码（bits 不小于 64 时返回全 1）。</summary>
        /// <param name="bits">掩码位数。</param>
        /// <returns>低位连续置位掩码。</returns>
        [[nodiscard]] static UInt64 SwrMaskLowBits(UInt32 bits) noexcept
        {
            if (bits == 0) { return 0; }
            if (bits >= 64) { return ~0ull; }
            return (1ull << bits) - 1ull;
        }

    };

    // ========================================================================
    //  CodeSnippet
    // ========================================================================
    /// <summary>一段带语言标签的源码文本，可直接转成 Markdown 围栏代码块。</summary>
    struct CodeSnippet
    {
        /// <summary>语言标签，如 <c>csharp</c>、<c>cpp</c>、<c>json</c>；可为空。</summary>
        String Language;
        /// <summary>片段正文，按原样保留（含缩进与换行）。</summary>
        String Text;

        /// <summary>转成 Markdown 围栏代码块。</summary>
        /// <returns>
        /// <c>```Language</c>、正文、<c>```</c> 三段；正文末尾没有换行时补一个，
        /// 正文为空时得到 <c>```Language</c> 与紧接的 <c>```</c> 两行。
        /// </returns>
        /// <remarks>不校验语言标签是否合法，也不转义正文中的反引号。</remarks>
        [[nodiscard]] String ToMarkdown() const
        {
            StringBuilder builder;
            builder.Append("```");
            builder.Append(Language);
            builder.Append('\n');
            builder.Append(Text);
            if (!Text.IsEmpty() && Text[Text.Length() - 1] != '\n')
            {
                builder.Append('\n');
            }
            builder.Append("```");
            return builder.ToStringMove();
        }
    };
}  // namespace ASL::CodeDom
