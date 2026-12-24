#pragma once

// ============================================================================
//  ASL/Xml/XmlReader.h
//  XML 拉取式读取器（对应 System.Xml.XmlReader）
//
//  实现方式
//  --------------------------------------------------------------------------
//  * 构造时把整个文档解析成一串"词法记号"（Element / EndElement / Text /
//    CDATA / Comment / ProcessingInstruction / XmlDeclaration / DocumentType），
//    之后 Read() 只是游标前移；
//  * 这样做的好处是错误（未闭合标签、非法实体、属性缺引号）在构造阶段就能
//    一次性检出，而不是在 Read 的某个深层分支里；代价是需要整份文档驻留内存，
//    与 XmlDocument 的定位一致（真正的流式解析不在本模块范围内）。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * 标签、属性、自闭合元素、CDATA、注释、处理指令、XML 声明、DOCTYPE 跳过；
//  * 实体：&lt; &gt; &amp; &quot; &apos; 与数字实体 &#nnn; / &#xhh;；
//  * 不校验 DTD / Schema，不做命名空间解析（LocalName 只按 ':' 切分）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <cstdio>
#include <cstring>

namespace ASL::Xml
{
    // ========================================================================
    //  XmlNodeType
    // ========================================================================
    /// <summary>类型 <c>XmlNodeType</c>：职责与用法见下列公开成员。</summary>
    enum class XmlNodeType : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Element</c>。</summary>
        Element = 1,
        /// <summary>枚举值 <c>Attribute</c>。</summary>
        Attribute = 2,
        /// <summary>枚举值 <c>Text</c>。</summary>
        Text = 3,
        /// <summary>枚举值 <c>CDATA</c>。</summary>
        CDATA = 4,
        /// <summary>枚举值 <c>EntityReference</c>。</summary>
        EntityReference = 5,
        /// <summary>枚举值 <c>ProcessingInstruction</c>。</summary>
        ProcessingInstruction = 7,
        /// <summary>枚举值 <c>Comment</c>。</summary>
        Comment = 8,
        /// <summary>枚举值 <c>Document</c>。</summary>
        Document = 9,
        /// <summary>枚举值 <c>DocumentType</c>。</summary>
        DocumentType = 10,
        /// <summary>枚举值 <c>DocumentFragment</c>。</summary>
        DocumentFragment = 11,
        /// <summary>枚举值 <c>Whitespace</c>。</summary>
        Whitespace = 13,
        /// <summary>枚举值 <c>EndElement</c>。</summary>
        EndElement = 15,
        /// <summary>枚举值 <c>XmlDeclaration</c>。</summary>
        XmlDeclaration = 17
    };

    // ---- XmlNodeTypeExtensions 的枚举/类型辅助 ----
    /// <summary>类型 <c>XmlNodeTypeExtensions</c>：职责与用法见下列公开成员。</summary>
    class XmlNodeTypeExtensions
    {
    public:
    /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
    /// <param name="type">类型标识。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] static inline const char* Name(XmlNodeType type) noexcept
    {
        switch (type)
        {
        case XmlNodeType::Element: return "Element";
        case XmlNodeType::Attribute: return "Attribute";
        case XmlNodeType::Text: return "Text";
        case XmlNodeType::CDATA: return "CDATA";
        case XmlNodeType::EntityReference: return "EntityReference";
        case XmlNodeType::ProcessingInstruction: return "ProcessingInstruction";
        case XmlNodeType::Comment: return "Comment";
        case XmlNodeType::Document: return "Document";
        case XmlNodeType::DocumentType: return "DocumentType";
        case XmlNodeType::DocumentFragment: return "DocumentFragment";
        case XmlNodeType::Whitespace: return "Whitespace";
        case XmlNodeType::EndElement: return "EndElement";
        case XmlNodeType::XmlDeclaration: return "XmlDeclaration";
        default: return "None";
        }
    }
    };

    // ========================================================================
    //  XmlException
    // ========================================================================
    /// <summary>类型 <c>XmlException</c>：职责与用法见下列公开成员。</summary>
    class XmlException : public Runtime::SystemException
    {
    private:
        /// <summary>保存 <c>line</c> 的状态；类型与取值范围见声明。</summary>
        Int64 line;
        /// <summary>保存 <c>column</c> 的状态；类型与取值范围见声明。</summary>
        Int64 column;

    public:
        /// <summary>提供 <c>XmlException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="lineNumber">其类型与用途由方法签名决定。</param>
        /// <param name="columnNumber">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlException(String text, Int64 lineNumber = 0, Int64 columnNumber = 0)
            : Runtime::SystemException(BuildMessage(text, lineNumber, columnNumber))
            , line(lineNumber)
            , column(columnNumber)
        {}

        /// <summary>提供 <c>LineNumber</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 LineNumber() const noexcept
        {
            return line;
        }

        /// <summary>提供 <c>LinePosition</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 LinePosition() const noexcept
        {
            return column;
        }

    private:
        /// <summary>构造并返回 <c>BuildMessage</c> 描述的新实例或结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="lineNumber">其类型与用途由方法签名决定。</param>
        /// <param name="columnNumber">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static String BuildMessage(const String& text, Int64 lineNumber, Int64 columnNumber)
        {
            if (lineNumber <= 0)
            {
                return text;
            }
            StringBuilder builder;
            builder.Append(text.CStr(), text.Length());
            builder.Append(" (line ");
            builder.Append(lineNumber);
            builder.Append(", column ");
            builder.Append(columnNumber);
            builder.Append(")");
            return builder.ToStringMove();
        }
    };

    // ========================================================================
    //  XmlReaderSettings
    // ========================================================================
    /// <summary>类型 <c>DtdProcessing</c>：职责与用法见下列公开成员。</summary>
    enum class DtdProcessing : UInt8
    {
        /// <summary>枚举值 <c>Prohibit</c>。</summary>
        Prohibit = 0,
        /// <summary>枚举值 <c>Ignore</c>。</summary>
        Ignore = 1,
        /// <summary>枚举值 <c>Parse</c>。</summary>
        Parse = 2
    };

    /// <summary>类型 <c>XmlReaderSettings</c>：职责与用法见下列公开成员。</summary>
    class XmlReaderSettings
    {
    public:
        /// <summary>保存 <c>IgnoreWhitespace</c> 的状态；类型与取值范围见声明。</summary>
        bool IgnoreWhitespace;
        /// <summary>保存 <c>IgnoreComments</c> 的状态；类型与取值范围见声明。</summary>
        bool IgnoreComments;
        /// <summary>保存 <c>IgnoreProcessingInstructions</c> 的状态；类型与取值范围见声明。</summary>
        bool IgnoreProcessingInstructions;
        /// <summary>保存 <c>DtdProcessing</c> 的状态；类型与取值范围见声明。</summary>
        DtdProcessing DtdProcessing;
        /// <summary>保存 <c>CheckCharacters</c> 的状态；类型与取值范围见声明。</summary>
        bool CheckCharacters;

        /// <summary>提供 <c>XmlReaderSettings</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlReaderSettings() noexcept
            : IgnoreWhitespace(true)
            , IgnoreComments(false)
            , IgnoreProcessingInstructions(false)
            , DtdProcessing(DtdProcessing::Prohibit)
            , CheckCharacters(true)
        {}
    };

    namespace Implementation
    {
        /// <summary>XML 词法记号</summary>
        struct XmlToken
        {
            /// <summary>保存 <c>Type</c> 的状态；类型与取值范围见声明。</summary>
            XmlNodeType Type;
            /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
            String Name;
            /// <summary>保存 <c>LocalName</c> 的状态；类型与取值范围见声明。</summary>
            String LocalName;
            /// <summary>保存 <c>Prefix</c> 的状态；类型与取值范围见声明。</summary>
            String Prefix;
            /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
            String Value;
            /// <summary>保存 <c>IsEmptyElement</c> 的状态；类型与取值范围见声明。</summary>
            bool IsEmptyElement;
            /// <summary>保存 <c>Depth</c> 的状态；类型与取值范围见声明。</summary>
            SizeType Depth;
            /// <summary>保存 <c>AttributeNames</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<String> AttributeNames;
            /// <summary>保存 <c>AttributeValues</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<String> AttributeValues;

            /// <summary>提供 <c>XmlToken</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            XmlToken() noexcept
                : Type(XmlNodeType::None)
                , IsEmptyElement(false)
                , Depth(0)
            {}

            /// <summary>获取 <c>GetAttribute</c> 对应的值；只读，不改变对象状态。</summary>
            /// <param name="name">名称标识。</param>
            /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
            [[nodiscard]] String GetAttribute(const String& name) const
            {
                for (SizeType i = 0; i < AttributeNames.Count(); ++i)
                {
                    if (AttributeNames[i] == name)
                    {
                        return AttributeValues[i];
                    }
                }
                return String();
            }

            /// <summary>判断当前对象是否具有 <c>HasAttribute</c> 描述的特征或成员。</summary>
            /// <param name="name">名称标识。</param>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool HasAttribute(const String& name) const
            {
                for (SizeType i = 0; i < AttributeNames.Count(); ++i)
                {
                    if (AttributeNames[i] == name)
                    {
                        return true;
                    }
                }
                return false;
            }
        };

        // --------------------------------------------------------------------
        //  实体解码
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendCodePoint(StringBuilder& builder, UInt32 codePoint)
        {
            // UTF-8 编码
            if (codePoint <= 0x7F)
            {
                builder.Append(static_cast<char>(codePoint));
            }
            else if (codePoint <= 0x7FF)
            {
                builder.Append(static_cast<char>(0xC0 | (codePoint >> 6)));
                builder.Append(static_cast<char>(0x80 | (codePoint & 0x3F)));
            }
            else if (codePoint <= 0xFFFF)
            {
                builder.Append(static_cast<char>(0xE0 | (codePoint >> 12)));
                builder.Append(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
                builder.Append(static_cast<char>(0x80 | (codePoint & 0x3F)));
            }
            else
            {
                builder.Append(static_cast<char>(0xF0 | (codePoint >> 18)));
                builder.Append(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
                builder.Append(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
                builder.Append(static_cast<char>(0x80 | (codePoint & 0x3F)));
            }
        }

        /// <summary>执行 <c>DecodeEntities</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="ok">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String DecodeEntities(const char* text, SizeType length, bool& ok)
        {
            ok = true;
            StringBuilder builder;
            SizeType index = 0;
            while (index < length)
            {
                char character = text[index];
                if (character != '&')
                {
                    builder.Append(character);
                    ++index;
                    continue;
                }
                SizeType end = index + 1;
                while (end < length && text[end] != ';' && end - index < 12)
                {
                    ++end;
                }
                if (end >= length || text[end] != ';')
                {
                    // 单独的 '&' 在 XML 里是非法的
                    ok = false;
                    builder.Append(character);
                    ++index;
                    continue;
                }
                String entity(text + index + 1, end - index - 1);
                if (entity == String("lt"))
                {
                    builder.Append('<');
                }
                else if (entity == String("gt"))
                {
                    builder.Append('>');
                }
                else if (entity == String("amp"))
                {
                    builder.Append('&');
                }
                else if (entity == String("quot"))
                {
                    builder.Append('"');
                }
                else if (entity == String("apos"))
                {
                    builder.Append('\'');
                }
                else if (!entity.IsEmpty() && entity[0] == '#')
                {
                    UInt32 codePoint = 0;
                    bool hexadecimal = entity.Length() > 1 &&
                                       (entity[1] == 'x' || entity[1] == 'X');
                    SizeType start = hexadecimal ? 2 : 1;
                    if (start >= entity.Length())
                    {
                        ok = false;
                    }
                    for (SizeType i = start; i < entity.Length(); ++i)
                    {
                        char digit = entity[i];
                        UInt32 value = 0;
                        if (digit >= '0' && digit <= '9')
                        {
                            value = static_cast<UInt32>(digit - '0');
                        }
                        else if (hexadecimal && digit >= 'a' && digit <= 'f')
                        {
                            value = static_cast<UInt32>(digit - 'a' + 10);
                        }
                        else if (hexadecimal && digit >= 'A' && digit <= 'F')
                        {
                            value = static_cast<UInt32>(digit - 'A' + 10);
                        }
                        else
                        {
                            ok = false;
                            break;
                        }
                        codePoint = codePoint * (hexadecimal ? 16u : 10u) + value;
                    }
                    AppendCodePoint(builder, codePoint);
                }
                else
                {
                    // 未定义的实体：保留原文，交由调用方决定
                    ok = false;
                    builder.Append('&');
                    builder.Append(entity.CStr(), entity.Length());
                    builder.Append(';');
                }
                index = end + 1;
            }
            return builder.ToStringMove();
        }

        /// <summary>判断 <c>IsXmlWhitespace</c> 描述的条件是否成立。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] inline bool IsXmlWhitespace(char character) noexcept
        {
            return character == ' ' || character == '\t' || character == '\r' || character == '\n';
        }

        /// <summary>判断 <c>IsNameStartChar</c> 描述的条件是否成立。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] inline bool IsNameStartChar(char character) noexcept
        {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   character == '_' || character == ':' || static_cast<unsigned char>(character) >= 0x80;
        }

        /// <summary>判断 <c>IsNameChar</c> 描述的条件是否成立。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] inline bool IsNameChar(char character) noexcept
        {
            return IsNameStartChar(character) || (character >= '0' && character <= '9') ||
                   character == '-' || character == '.';
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendEscapedText(StringBuilder& builder, const String& text)
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                switch (text[i])
                {
                case '&': builder.Append("&amp;"); break;
                case '<': builder.Append("&lt;"); break;
                case '>': builder.Append("&gt;"); break;
                default: builder.Append(text[i]); break;
                }
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendEscapedAttribute(StringBuilder& builder, const String& text)
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                switch (text[i])
                {
                case '&': builder.Append("&amp;"); break;
                case '<': builder.Append("&lt;"); break;
                case '>': builder.Append("&gt;"); break;
                case '"': builder.Append("&quot;"); break;
                default: builder.Append(text[i]); break;
                }
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="depth">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendIndent(StringBuilder& builder, SizeType depth)
        {
            for (SizeType i = 0; i < depth; ++i)
            {
                builder.Append("  ");
            }
        }

        /// <summary>文本 → 行列号（错误报告用）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="line">其类型与用途由方法签名决定。</param>
        /// <param name="column">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void LocatePosition(const char* text, SizeType offset, Int64& line, Int64& column)
        {
            line = 1;
            column = 1;
            for (SizeType i = 0; i < offset; ++i)
            {
                if (text[i] == '\n')
                {
                    ++line;
                    column = 1;
                }
                else
                {
                    ++column;
                }
            }
        }
    }  // namespace Implementation

    // ========================================================================
    //  XmlReader
    // ========================================================================
    /// <summary>类型 <c>XmlReader</c>：职责与用法见下列公开成员。</summary>
    class XmlReader
    {
    private:
        /// <summary>保存 <c>tokens</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Implementation::XmlToken> tokens;
        /// <summary>保存 <c>cursor</c> 的状态；类型与取值范围见声明。</summary>
        SizeType cursor;
        /// <summary>保存 <c>settings</c> 的状态；类型与取值范围见声明。</summary>
        XmlReaderSettings settings;
        /// <summary>保存 <c>documentText</c> 的状态；类型与取值范围见声明。</summary>
        String documentText;

        /// <summary>提供 <c>CurrentToken</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Implementation::XmlToken& CurrentToken() const
        {
            static const Implementation::XmlToken empty;
            if (cursor >= tokens.Count())
            {
                return empty;
            }
            return tokens[cursor];
        }

        // --------------------------------------------------------------------
        //  词法解析
        // --------------------------------------------------------------------
        /// <summary>从输入构造或解析出 <c>ParseDocument</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ParseDocument()
        {
            const char* text = documentText.CStr();
            SizeType length = documentText.Length();
            SizeType position = 0;

            // 跳过 UTF-8 BOM
            if (length >= 3 && static_cast<Byte>(text[0]) == 0xEF &&
                static_cast<Byte>(text[1]) == 0xBB && static_cast<Byte>(text[2]) == 0xBF)
            {
                position = 3;
            }

            SizeType depth = 0;
            Collections::List<String> openElements;

            while (position < length)
            {
                if (text[position] != '<')
                {
                    SizeType end = position;
                    while (end < length && text[end] != '<')
                    {
                        ++end;
                    }
                    bool ok = true;
                    String raw(text + position, end - position);
                    String decoded = Implementation::DecodeEntities(raw.CStr(), raw.Length(), ok);
                    if (!ok && settings.CheckCharacters)
                    {
                        Int64 line = 0;
                        Int64 column = 0;
                        Implementation::LocatePosition(text, position, line, column);
                        Runtime::ThrowHelper::Throw<XmlException>(String("Invalid entity in text"), line,
                                                                  column);
                    }
                    bool whiteOnly = true;
                    for (SizeType i = 0; i < decoded.Length(); ++i)
                    {
                        if (!Implementation::IsXmlWhitespace(decoded[i]))
                        {
                            whiteOnly = false;
                            break;
                        }
                    }
                    if (!(whiteOnly && settings.IgnoreWhitespace))
                    {
                        Implementation::XmlToken token;
                        token.Type = whiteOnly ? XmlNodeType::Whitespace : XmlNodeType::Text;
                        token.Value = decoded;
                        token.Depth = depth;
                        tokens.PushBack(std::move(token));
                    }
                    position = end;
                    continue;
                }

                // ---- 注释 ----
                if (position + 4 <= length && std::strncmp(text + position, "<!--", 4) == 0)
                {
                    SizeType end = FindSequence(text, position + 4, length, "-->");
                    if (end == InvalidIndex)
                    {
                        ThrowAt(text, position, "Unterminated comment");
                    }
                    if (!settings.IgnoreComments)
                    {
                        Implementation::XmlToken token;
                        token.Type = XmlNodeType::Comment;
                        token.Value = String(text + position + 4, end - position - 4);
                        token.Depth = depth;
                        tokens.PushBack(std::move(token));
                    }
                    position = end + 3;
                    continue;
                }

                // ---- CDATA ----
                if (position + 9 <= length && std::strncmp(text + position, "<![CDATA[", 9) == 0)
                {
                    SizeType end = FindSequence(text, position + 9, length, "]]>");
                    if (end == InvalidIndex)
                    {
                        ThrowAt(text, position, "Unterminated CDATA section");
                    }
                    Implementation::XmlToken token;
                    token.Type = XmlNodeType::CDATA;
                    token.Value = String(text + position + 9, end - position - 9);
                    token.Depth = depth;
                    tokens.PushBack(std::move(token));
                    position = end + 3;
                    continue;
                }

                // ---- 处理指令 / XML 声明 ----
                if (position + 2 <= length && text[position + 1] == '?')
                {
                    SizeType end = FindSequence(text, position + 2, length, "?>");
                    if (end == InvalidIndex)
                    {
                        ThrowAt(text, position, "Unterminated processing instruction");
                    }
                    String body(text + position + 2, end - position - 2);
                    SizeType space = body.IndexOf(' ');
                    String target = space == InvalidIndex ? body : body.SubString(0, space);
                    String data = space == InvalidIndex ? String() : body.SubString(space + 1);
                    bool isDeclaration = target == String("xml");
                    if (!(isDeclaration || settings.IgnoreProcessingInstructions))
                    {
                        Implementation::XmlToken token;
                        token.Type = isDeclaration ? XmlNodeType::XmlDeclaration
                                                   : XmlNodeType::ProcessingInstruction;
                        token.Name = target;
                        token.LocalName = target;
                        token.Value = data;
                        token.Depth = depth;
                        tokens.PushBack(std::move(token));
                    }
                    position = end + 2;
                    continue;
                }

                // ---- DOCTYPE ----
                if (position + 9 <= length && std::strncmp(text + position, "<!DOCTYPE", 9) == 0)
                {
                    if (settings.DtdProcessing == DtdProcessing::Prohibit)
                    {
                        ThrowAt(text, position, "DTD processing is prohibited");
                    }
                    SizeType end = position + 9;
                    Int32 bracketDepth = 0;
                    while (end < length)
                    {
                        if (text[end] == '[')
                        {
                            ++bracketDepth;
                        }
                        else if (text[end] == ']')
                        {
                            --bracketDepth;
                        }
                        else if (text[end] == '>' && bracketDepth <= 0)
                        {
                            break;
                        }
                        ++end;
                    }
                    if (end >= length)
                    {
                        ThrowAt(text, position, "Unterminated DOCTYPE");
                    }
                    if (!settings.IgnoreWhitespace)   // 用同一开关表示"是否保留结构节点"
                    {
                        Implementation::XmlToken token;
                        token.Type = XmlNodeType::DocumentType;
                        token.Name = String("DOCTYPE");
                        token.Depth = depth;
                        tokens.PushBack(std::move(token));
                    }
                    position = end + 1;
                    continue;
                }

                // ---- 结束标签 ----
                if (position + 2 <= length && text[position + 1] == '/')
                {
                    SizeType end = FindSequence(text, position + 2, length, ">");
                    if (end == InvalidIndex)
                    {
                        ThrowAt(text, position, "Unterminated end tag");
                    }
                    String name = Trim(text + position + 2, end - position - 2);
                    if (openElements.IsEmpty() || !(openElements[openElements.Count() - 1] == name))
                    {
                        StringBuilder builder;
                        builder.Append("Unexpected end tag ");
                        builder.Append(name.CStr(), name.Length());
                        ThrowAt(text, position, builder.ToString());
                    }
                    openElements.PopBack();
                    if (depth > 0)
                    {
                        --depth;
                    }
                    Implementation::XmlToken token;
                    token.Type = XmlNodeType::EndElement;
                    token.Name = name;
                    SplitQualifiedName(name, token.LocalName, token.Prefix);
                    token.Depth = depth;
                    tokens.PushBack(std::move(token));
                    position = end + 1;
                    continue;
                }

                // ---- 开始标签 ----
                {
                    Implementation::XmlToken token;
                    token.Type = XmlNodeType::Element;
                    token.Depth = depth;
                    SizeType cursorPosition = position + 1;
                    SizeType nameStart = cursorPosition;
                    while (cursorPosition < length && Implementation::IsNameChar(text[cursorPosition]))
                    {
                        ++cursorPosition;
                    }
                    if (cursorPosition == nameStart || !Implementation::IsNameStartChar(text[nameStart]))
                    {
                        ThrowAt(text, position, "Invalid element name");
                    }
                    token.Name = String(text + nameStart, cursorPosition - nameStart);
                    SplitQualifiedName(token.Name, token.LocalName, token.Prefix);

                    // 属性
                    while (cursorPosition < length)
                    {
                        while (cursorPosition < length &&
                               Implementation::IsXmlWhitespace(text[cursorPosition]))
                        {
                            ++cursorPosition;
                        }
                        if (cursorPosition >= length)
                        {
                            ThrowAt(text, position, "Unterminated start tag");
                        }
                        if (text[cursorPosition] == '>')
                        {
                            ++cursorPosition;
                            break;
                        }
                        if (text[cursorPosition] == '/' && cursorPosition + 1 < length &&
                            text[cursorPosition + 1] == '>')
                        {
                            token.IsEmptyElement = true;
                            cursorPosition += 2;
                            break;
                        }

                        SizeType attributeStart = cursorPosition;
                        while (cursorPosition < length && Implementation::IsNameChar(text[cursorPosition]))
                        {
                            ++cursorPosition;
                        }
                        if (cursorPosition == attributeStart)
                        {
                            ThrowAt(text, position, "Invalid attribute name");
                        }
                        String attributeName(text + attributeStart, cursorPosition - attributeStart);
                        while (cursorPosition < length &&
                               Implementation::IsXmlWhitespace(text[cursorPosition]))
                        {
                            ++cursorPosition;
                        }
                        if (cursorPosition >= length || text[cursorPosition] != '=')
                        {
                            ThrowAt(text, position, "Attribute value expected");
                        }
                        ++cursorPosition;
                        while (cursorPosition < length &&
                               Implementation::IsXmlWhitespace(text[cursorPosition]))
                        {
                            ++cursorPosition;
                        }
                        if (cursorPosition >= length ||
                            (text[cursorPosition] != '"' && text[cursorPosition] != '\''))
                        {
                            ThrowAt(text, position, "Attribute value must be quoted");
                        }
                        char quote = text[cursorPosition++];
                        SizeType valueStart = cursorPosition;
                        while (cursorPosition < length && text[cursorPosition] != quote)
                        {
                            ++cursorPosition;
                        }
                        if (cursorPosition >= length)
                        {
                            ThrowAt(text, position, "Unterminated attribute value");
                        }
                        bool ok = true;
                        String attributeValue = Implementation::DecodeEntities(
                            text + valueStart, cursorPosition - valueStart, ok);
                        if (!ok && settings.CheckCharacters)
                        {
                            ThrowAt(text, position, "Invalid entity in attribute");
                        }
                        ++cursorPosition;   // 跳过结束引号
                        token.AttributeNames.PushBack(attributeName);
                        token.AttributeValues.PushBack(attributeValue);
                    }

                    position = cursorPosition;
                    bool empty = token.IsEmptyElement;
                    tokens.PushBack(std::move(token));
                    if (!empty)
                    {
                        openElements.PushBack(tokens[tokens.Count() - 1].Name);
                        ++depth;
                    }
                    continue;
                }
            }

            if (!openElements.IsEmpty())
            {
                StringBuilder builder;
                builder.Append("Unclosed element ");
                builder.Append(openElements[openElements.Count() - 1].CStr());
                ThrowAt(text, length, builder.ToString());
            }
        }

        /// <summary>提供 <c>FindSequence</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="start">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="pattern">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static SizeType FindSequence(const char* text, SizeType start, SizeType length, const char* pattern)
        {
            SizeType patternLength = std::strlen(pattern);
            if (patternLength == 0 || start + patternLength > length)
            {
                return InvalidIndex;
            }
            for (SizeType i = start; i + patternLength <= length; ++i)
            {
                if (std::strncmp(text + i, pattern, patternLength) == 0)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

        /// <summary>提供 <c>Trim</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static String Trim(const char* text, SizeType length)
        {
            SizeType start = 0;
            SizeType end = length;
            while (start < end && Implementation::IsXmlWhitespace(text[start]))
            {
                ++start;
            }
            while (end > start && Implementation::IsXmlWhitespace(text[end - 1]))
            {
                --end;
            }
            return String(text + start, end - start);
        }

        /// <summary>提供 <c>SplitQualifiedName</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="localName">其类型与用途由方法签名决定。</param>
        /// <param name="prefix">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SplitQualifiedName(const String& name, String& localName, String& prefix)
        {
            SizeType colon = name.IndexOf(':');
            if (colon == InvalidIndex)
            {
                localName = name;
                prefix = String();
                return;
            }
            prefix = name.SubString(0, colon);
            localName = name.SubString(colon + 1);
        }

        /// <summary>提供 <c>ThrowAt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ThrowAt(const char* text, SizeType offset, const String& message)
        {
            Int64 line = 0;
            Int64 column = 0;
            Implementation::LocatePosition(text, offset, line, column);
            Runtime::ThrowHelper::Throw<XmlException>(message, line, column);
        }

    public:
        /// <summary>提供 <c>XmlReader</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="xml">其类型与用途由方法签名决定。</param>
        /// <param name="readerSettings">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit XmlReader(const String& xml, XmlReaderSettings readerSettings = XmlReaderSettings())
            : cursor(InvalidIndex)
            , settings(readerSettings)
            , documentText(xml)
        {
            ParseDocument();
        }

        // --------------------------------------------------------------------
        //  游标
        // --------------------------------------------------------------------
        /// <summary>前进到下一个记号；第一次调用停在第一个记号上（与 .NET 一致）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Read()
        {
            if (tokens.IsEmpty())
            {
                cursor = InvalidIndex;
                return false;
            }
            if (cursor == InvalidIndex)
            {
                cursor = 0;
                return true;
            }
            if (cursor + 1 >= tokens.Count())
            {
                cursor = tokens.Count();
                return false;
            }
            ++cursor;
            return true;
        }

        /// <summary>提供 <c>NodeType</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlNodeType NodeType() const
        {
            return cursor < tokens.Count() ? tokens[cursor].Type : XmlNodeType::None;
        }

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const
        {
            return CurrentToken().Name;
        }

        /// <summary>提供 <c>LocalName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& LocalName() const
        {
            return CurrentToken().LocalName;
        }

        /// <summary>提供 <c>Prefix</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Prefix() const
        {
            return CurrentToken().Prefix;
        }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Value() const
        {
            return CurrentToken().Value;
        }

        /// <summary>判断 <c>IsEmptyElement</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmptyElement() const
        {
            return CurrentToken().IsEmptyElement;
        }

        /// <summary>提供 <c>Depth</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Depth() const
        {
            return CurrentToken().Depth;
        }

        /// <summary>提供 <c>AttributeCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType AttributeCount() const
        {
            return CurrentToken().AttributeNames.Count();
        }

        /// <summary>获取 <c>GetAttribute</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetAttribute(const String& name) const
        {
            return CurrentToken().GetAttribute(name);
        }

        /// <summary>获取 <c>GetAttribute</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetAttribute(SizeType index) const
        {
            const Implementation::XmlToken& token = CurrentToken();
            return index < token.AttributeValues.Count() ? token.AttributeValues[index] : String();
        }

        /// <summary>获取 <c>GetAttributeName</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetAttributeName(SizeType index) const
        {
            const Implementation::XmlToken& token = CurrentToken();
            return index < token.AttributeNames.Count() ? token.AttributeNames[index] : String();
        }

        /// <summary>判断当前对象是否具有 <c>HasAttribute</c> 描述的特征或成员。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasAttribute(const String& name) const
        {
            return CurrentToken().HasAttribute(name);
        }

        /// <summary>读取当前元素的文本内容（连续 Text/CDATA 拼接）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String ReadElementContentAsString()
        {
            StringBuilder builder;
            while (Read())
            {
                XmlNodeType type = NodeType();
                if (type == XmlNodeType::Text || type == XmlNodeType::CDATA)
                {
                    builder.Append(Value().CStr(), Value().Length());
                }
                else if (type == XmlNodeType::EndElement)
                {
                    break;
                }
                else if (type == XmlNodeType::Element)
                {
                    // 子元素按原始形式跳过（简化处理：只累加其文本）
                    continue;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>TokenCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] SizeType TokenCount() const noexcept
        {
            return tokens.Count();
        }
    };
}  // namespace ASL::Xml
