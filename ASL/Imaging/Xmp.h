#pragma once

// ============================================================================
//  ASL/Imaging/Xmp.h
//  XMP（Adobe XMP / ISO 16684-1）轻量属性提取（只读）
//
//  格式依据
//  --------------------------------------------------------------------------
//  1. 在 JPEG 中 XMP 寄生于 APP1 段（FF E1）：段长是 2 字节**大端**且包含
//     长度字段自身（JPEG ISO 10918-1 B.2.4.6，与 Exif.h 的段扫描一致），
//     负载以 28 字节的 "http://ns.adobe.com/xap/1.0/" 加一个 0x00 开头
//     ——这是 ISO 16684-1 的 JPEG 存储映射；NUL 之后才是 XMP 包。
//  2. XMP 包（packet）由 <?xpacket ...?> 处理指令包裹，元数据本体是一段
//     RDF/XML：<x:xmpmeta> / <rdf:RDF> / <rdf:Description>。ISO 16684-1
//     把"描述某个资源的一组属性"定义为 RDF 描述块，属性有两种等价写法：
//       * rdf:Description 的 XML 属性：xmp:CreatorTool="ASL"
//       * rdf:Description 的子元素：<dc:title>Hello</dc:title>
//     本模块两种都支持，且保留原始限定名（"dc:title"），不做命名空间 URI 解析。
//  3. 数组值在 RDF/XML 中表示为 rdf:Bag / rdf:Seq / rdf:Alt 容器，成员是
//     rdf:li。本模块把成员文本按 "; " 连接为一个属性值（如 "A; B"）。
//  4. 文本与属性值中的 XML 实体遵循 XML 1.0 §4.6：
//     &amp; &lt; &gt; &quot; &apos; 与字符引用 &#NN; / &#xHH;。
//  5. XMP 包是 UTF-8 字节流，允许以 UTF-8 BOM（EF BB BF）开头（ISO 16684-1
//     要求 XMP 包用 UTF-8 编码）；JPEG 负载里 NUL 之后也允许填充空白。
//
//  为什么不复用 ASL/Xml/XmlReader.h
//  --------------------------------------------------------------------------
//  XmlReader 是通用拉取式读取器：构造阶段把整份文档词法化，遇到未闭合标签
//  或非法实体就抛 XmlException（依赖 Runtime/Exceptions.h）。这与本模块的
//  定位冲突：
//    * 这里只需要"属性提取"，不需要 DOM / 游标 / 命名空间解析这类重接口；
//    * XMP 来自不可信的文件字节，畸形输入必须返回 false 或跳过单个属性，
//      绝不能抛异常；异常路径也会把依赖面扩大到 Runtime/Exceptions.h；
//    * 依赖面被限定为 Core/Types.h、String.h、Collections/List.h。
//  因此这里用 Implementation 中的容错扫描器：每个标签扫描先查边界，单个
//  属性出错只跳过该属性，整份包里找不到 rdf:Description 才判定失败。
//
//  明确的范围限制
//  --------------------------------------------------------------------------
//  * 只做属性提取，**不验证 RDF 图语义**：不解析 xmlns URI、不检查 rdf:about
//    指向、不展开 rdf:resource 链接、不校验属性类型限定词（/lang、/Date 等）。
//    限定名保留原始前缀，URI 到前缀的映射交给调用方。
//  * 不持有输入缓冲：解析结果自持内存，可跨线程只读共享，也可立刻释放 JPEG 字节。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

namespace ASL::Imaging
{
    // ------------------------------------------------------------------------
    //  内部实现细节
    //
    //  扫描器在原始字节上以"区间（start, length）"工作，不去拷贝片段；只有
    //  最终产出属性时才构造 String。每次读取前都先做边界判断，越界即置
    //  malformed 并停止当前层解析，绝不触碰输入缓冲之外的内存。
    // ------------------------------------------------------------------------
    namespace Implementation
    {
        /// <summary>XMP APP1 负载标识长度：28 字节 URI + 1 字节 NUL（ISO 16684-1 JPEG 映射）。</summary>
        inline constexpr SizeType XmpSignatureLength = 29;

        /// <summary>递归深度上限，仅用于阻断畸形/恶意嵌套导致的栈溢出；正常 XMP 远小于此值。</summary>
        inline constexpr SizeType XmpMaxDepth = 32;

        /// <summary>输入缓冲中的一段字节区间；解析期不拷贝，输出时才物化成 String。</summary>
        struct XmpSpan final
        {
            /// <summary>字段 <c>start</c>：保存所属类型的状态。</summary>
            SizeType start = 0;
            /// <summary>字段 <c>length</c>：保存所属类型的状态。</summary>
            SizeType length = 0;
        };

        /// <summary>开始标签里的一个属性：名字区间与（已去掉引号的）值区间。</summary>
        struct XmpAttribute final
        {
            /// <summary>字段 <c>name</c>：保存所属类型的状态。</summary>
            XmpSpan name;
            /// <summary>字段 <c>value</c>：保存所属类型的状态。</summary>
            XmpSpan value;
        };

        /// <summary>解析中间产物；XmpMetadata::Property 是它的对外等价表示。</summary>
        struct XmpPropertyRecord final
        {
            /// <summary>字段 <c>QualifiedName</c>：保存所属类型的状态。</summary>
            String QualifiedName;
            /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
            String Value;
        };

        /// <summary>[offset, offset+size) 是否完整落在 [0, total) 内，且不会因加法溢出而失效。</summary>
        [[nodiscard]] inline bool IsXmpRangeInside(SizeType offset, SizeType size, SizeType total) noexcept
        {
            return offset <= total && size <= total - offset;
        }

        /// <summary>逐字节比较，避免为一次签名判断引入 &lt;cstring&gt;。</summary>
        [[nodiscard]] inline bool BytesEqual(const Byte* left, const Byte* right, SizeType count) noexcept
        {
            for (SizeType index = 0; index < count; ++index)
            {
                if (left[index] != right[index])
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>XML 空白（XML 1.0 §2.3：空格 / 制表 / 回车 / 换行）。</summary>
        [[nodiscard]] inline bool IsXmlSpace(int character) noexcept
        {
            return character == ' ' || character == '\t' || character == '\r' || character == '\n';
        }

        /// <summary>限定名首字符：字母 / '_' / ':' 或非 ASCII 字节。</summary>
        [[nodiscard]] inline bool IsNameStart(int character) noexcept
        {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   character == '_' || character == ':' || character >= 0x80;
        }

        /// <summary>限定名后续字符：首字符集合加数字 / '-' / '.'。</summary>
        [[nodiscard]] inline bool IsNameChar(int character) noexcept
        {
            return IsNameStart(character) || (character >= '0' && character <= '9') ||
                   character == '-' || character == '.';
        }

        /// <summary>取限定名的 local part（最后一个 ':' 之后），用于容忍非 rdf 前缀写法。</summary>
        [[nodiscard]] inline XmpSpan LocalNameOf(const char* text, XmpSpan name) noexcept
        {
            for (SizeType index = name.length; index > 0; --index)
            {
                if (text[name.start + index - 1] == ':')
                {
                    return XmpSpan{name.start + index, name.length - index};
                }
            }
            return name;
        }

        /// <summary>区间文本是否与裸字面量相等（字面量不含 NUL）。</summary>
        [[nodiscard]] inline bool SpanEquals(const char* text, XmpSpan span,
                                             const char* literal, SizeType literalLength) noexcept
        {
            if (span.length != literalLength)
            {
                return false;
            }
            for (SizeType index = 0; index < literalLength; ++index)
            {
                if (static_cast<unsigned char>(text[span.start + index]) !=
                    static_cast<unsigned char>(literal[index]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>区间文本是否以某前缀开头。</summary>
        [[nodiscard]] inline bool SpanStartsWith(const char* text, XmpSpan span,
                                                 const char* prefix, SizeType prefixLength) noexcept
        {
            if (span.length < prefixLength)
            {
                return false;
            }
            for (SizeType index = 0; index < prefixLength; ++index)
            {
                if (static_cast<unsigned char>(text[span.start + index]) !=
                    static_cast<unsigned char>(prefix[index]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>
        /// rdf:Description 上的属性哪些是 RDF/XML 结构性语法、而非 XMP 属性。
        /// xmlns / xmlns:* 是命名空间声明；rdf:* 是 about / ID / parseType / resource 等
        /// 语法属性；xml:lang / xml:space 是限定词而不是属性本身。
        /// </summary>
        [[nodiscard]] inline bool IsStructuralAttribute(const char* text, XmpSpan name) noexcept
        {
            if (SpanEquals(text, name, "xmlns", 5))
            {
                return true;
            }
            if (name.length > 6 && SpanStartsWith(text, name, "xmlns:", 6))
            {
                return true;
            }
            if (name.length > 4 && SpanStartsWith(text, name, "rdf:", 4))
            {
                return true;
            }
            if (name.length > 4 && SpanStartsWith(text, name, "xml:", 4))
            {
                return true;
            }
            return false;
        }

        /// <summary>把 Unicode 码点编码成 UTF-8；非法码点（代理项 / 超范围 / NUL）用 '?' 兜底，保证不崩溃。</summary>
        inline void AppendCodePoint(String& output, UInt32 codePoint)
        {
            if (codePoint == 0 || codePoint > 0x10FFFF ||
                (codePoint >= 0xD800 && codePoint <= 0xDFFF))
            {
                output.Append('?');
                return;
            }
            if (codePoint <= 0x7F)
            {
                output.Append(static_cast<char>(codePoint));
            }
            else if (codePoint <= 0x7FF)
            {
                output.Append(static_cast<char>(0xC0 | (codePoint >> 6)));
                output.Append(static_cast<char>(0x80 | (codePoint & 0x3F)));
            }
            else if (codePoint <= 0xFFFF)
            {
                output.Append(static_cast<char>(0xE0 | (codePoint >> 12)));
                output.Append(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
                output.Append(static_cast<char>(0x80 | (codePoint & 0x3F)));
            }
            else
            {
                output.Append(static_cast<char>(0xF0 | (codePoint >> 18)));
                output.Append(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
                output.Append(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
                output.Append(static_cast<char>(0x80 | (codePoint & 0x3F)));
            }
        }

        /// <summary>
        /// 容错实体解码：已知 5 个命名实体与 &amp;#NN; / &amp;#xHH; 字符引用都展开；
        /// 未知实体、缺 ';'、非法数字一律保留原文（多余的 '&amp;' 原样留下），
        /// 因为 XMP 只要求"必要解码"，不值得为单个坏实体否决整个属性。
        /// </summary>
        inline void DecodeEntities(const char* text, XmpSpan span, String& output)
        {
            const SizeType end = span.start + span.length;
            SizeType index = span.start;
            while (index < end)
            {
                const char character = text[index];
                if (character != '&')
                {
                    output.Append(character);
                    ++index;
                    continue;
                }

                // 实体名很短（&apos; 5 字符，&#x10FFFF; 10 字符），窗口限 16 即可。
                SizeType semicolon = index + 1;
                const SizeType limit = (end - index < 16) ? end : index + 16;
                while (semicolon < limit && text[semicolon] != ';')
                {
                    ++semicolon;
                }
                if (semicolon >= limit || text[semicolon] != ';')
                {
                    output.Append('&');
                    ++index;
                    continue;
                }

                const XmpSpan entity{index + 1, semicolon - index - 1};
                if (SpanEquals(text, entity, "amp", 3))
                {
                    output.Append('&');
                }
                else if (SpanEquals(text, entity, "lt", 2))
                {
                    output.Append('<');
                }
                else if (SpanEquals(text, entity, "gt", 2))
                {
                    output.Append('>');
                }
                else if (SpanEquals(text, entity, "quot", 4))
                {
                    output.Append('"');
                }
                else if (SpanEquals(text, entity, "apos", 5))
                {
                    output.Append('\'');
                }
                else if (entity.length > 1 && text[entity.start] == '#')
                {
                    const bool hexadecimal = entity.length > 2 &&
                                             (text[entity.start + 1] == 'x' || text[entity.start + 1] == 'X');
                    const SizeType digitsStart = entity.start + (hexadecimal ? 2 : 1);
                    UInt32 codePoint = 0;
                    bool valid = digitsStart < entity.start + entity.length;
                    for (SizeType digit = digitsStart; digit < entity.start + entity.length; ++digit)
                    {
                        const char raw = text[digit];
                        UInt32 value = 0;
                        if (raw >= '0' && raw <= '9')
                        {
                            value = static_cast<UInt32>(raw - '0');
                        }
                        else if (hexadecimal && raw >= 'a' && raw <= 'f')
                        {
                            value = static_cast<UInt32>(raw - 'a' + 10);
                        }
                        else if (hexadecimal && raw >= 'A' && raw <= 'F')
                        {
                            value = static_cast<UInt32>(raw - 'A' + 10);
                        }
                        else
                        {
                            valid = false;
                            break;
                        }
                        const UInt32 base = hexadecimal ? 16u : 10u;
                        // 溢出即判非法，保留原文，避免码点回绕成别的字符。
                        if (codePoint > (0x10FFFFu - value) / base)
                        {
                            valid = false;
                            break;
                        }
                        codePoint = codePoint * base + value;
                    }
                    if (valid)
                    {
                        AppendCodePoint(output, codePoint);
                    }
                    else
                    {
                        output.Append(text + index, semicolon - index + 1);
                    }
                }
                else
                {
                    output.Append(text + index, semicolon - index + 1);
                }
                index = semicolon + 1;
            }
        }

        /// <summary>去掉元素文本首尾的 XML 空白，避免排版缩进混进属性值。</summary>
        inline void TrimXmlWhitespace(String& value)
        {
            const SizeType total = value.Length();
            if (total == 0)
            {
                return;
            }
            const char* text = value.CStr();
            SizeType start = 0;
            SizeType end = total;
            while (start < end && IsXmlSpace(static_cast<unsigned char>(text[start])))
            {
                ++start;
            }
            while (end > start && IsXmlSpace(static_cast<unsigned char>(text[end - 1])))
            {
                --end;
            }
            if (start > 0 || end < total)
            {
                value = String(text + start, end - start);
            }
        }

        /// <summary>
        /// XMP 包的容错扫描器。foundDescription 决定整包是否算解析成功；
        /// malformed 记录明确的截断/结构错误，用于让畸形输入返回 false。
        /// </summary>
        class XmpScanner final
        {
        private:
            const char* text = nullptr;
            SizeType length = 0;
            SizeType position = 0;
            bool foundDescription = false;
            bool malformed = false;
            Collections::List<XmpPropertyRecord>& output;

            [[nodiscard]] int CharAt(SizeType offset) const noexcept
            {
                return offset < length ? static_cast<unsigned char>(text[offset]) : -1;
            }

            [[nodiscard]] bool Has(SizeType offset, SizeType count) const noexcept
            {
                return IsXmpRangeInside(offset, count, length);
            }

            [[nodiscard]] bool Matches(SizeType offset, const char* pattern, SizeType count) const noexcept
            {
                if (!Has(offset, count))
                {
                    return false;
                }
                for (SizeType index = 0; index < count; ++index)
                {
                    if (static_cast<unsigned char>(text[offset + index]) !=
                        static_cast<unsigned char>(pattern[index]))
                    {
                        return false;
                    }
                }
                return true;
            }

            void SkipSpace()
            {
                while (position < length && IsXmlSpace(CharAt(position)))
                {
                    ++position;
                }
            }

            /// <summary>跳到并越过终止串；找不到就把当前层标记为畸形并停在末尾。</summary>
            void SkipUntil(const char* terminator, SizeType count)
            {
                while (position < length && !Matches(position, terminator, count))
                {
                    ++position;
                }
                if (position >= length)
                {
                    malformed = true;
                    return;
                }
                position += count;
            }

            [[nodiscard]] bool ReadNameToken(XmpSpan& span)
            {
                const SizeType start = position;
                if (position >= length || !IsNameStart(CharAt(position)))
                {
                    return false;
                }
                ++position;
                while (position < length && IsNameChar(CharAt(position)))
                {
                    ++position;
                }
                span = XmpSpan{start, position - start};
                return true;
            }

            /// <summary>读取从 '&lt;' 开始（且不是 &lt;/ &lt;! &lt;?）的开始标签及其属性。</summary>
            [[nodiscard]] bool ReadStartTag(XmpSpan& name, Collections::List<XmpAttribute>& attributes,
                                            bool& selfClosing)
            {
                attributes.Clear();
                ++position;  // 越过 '<'
                if (!ReadNameToken(name))
                {
                    malformed = true;
                    return false;
                }

                while (true)
                {
                    SkipSpace();
                    if (position >= length)
                    {
                        malformed = true;
                        return false;
                    }
                    const int character = CharAt(position);
                    if (character == '>')
                    {
                        ++position;
                        selfClosing = false;
                        return true;
                    }
                    if (character == '/' && CharAt(position + 1) == '>')
                    {
                        position += 2;
                        selfClosing = true;
                        return true;
                    }

                    XmpSpan attributeName;
                    if (!ReadNameToken(attributeName))
                    {
                        malformed = true;
                        return false;
                    }
                    SkipSpace();
                    if (CharAt(position) != '=')
                    {
                        malformed = true;
                        return false;
                    }
                    ++position;
                    SkipSpace();
                    const int quote = CharAt(position);
                    if (quote != '"' && quote != '\'')
                    {
                        malformed = true;
                        return false;
                    }
                    ++position;
                    const SizeType valueStart = position;
                    while (position < length && CharAt(position) != quote)
                    {
                        ++position;
                    }
                    if (position >= length)
                    {
                        malformed = true;
                        return false;
                    }
                    attributes.Add(XmpAttribute{attributeName, XmpSpan{valueStart, position - valueStart}});
                    ++position;
                }
            }

            /// <summary>跳过一个结束标签；对名字一致性不做要求（容错优先于严格）。</summary>
            void ReadEndTag()
            {
                position += 2;  // 越过 "</"
                while (position < length && CharAt(position) != '>')
                {
                    ++position;
                }
                if (position >= length)
                {
                    malformed = true;
                    return;
                }
                ++position;
            }

            /// <summary>解码一段文本区间并追加到输出。</summary>
            void AppendDecoded(XmpSpan span, String& output)
            {
                DecodeEntities(text, span, output);
            }

            /// <summary>
            /// 收集元素内容文本；遇到 rdf:li（含 rdf:Bag / rdf:Seq / rdf:Alt 内的任意深度）
            /// 时把文本收进 items。任意结束标签视为当前元素的结束，因此畸形嵌套不会跑飞。
            /// </summary>
            void CollectContent(String& value, Collections::List<String>& items, SizeType depth)
            {
                while (position < length)
                {
                    if (CharAt(position) != '<')
                    {
                        const SizeType start = position;
                        while (position < length && CharAt(position) != '<')
                        {
                            ++position;
                        }
                        AppendDecoded(XmpSpan{start, position - start}, value);
                        continue;
                    }

                    if (Matches(position, "<!--", 4))
                    {
                        SkipUntil("-->", 3);
                        continue;
                    }
                    if (Matches(position, "<![CDATA[", 9))
                    {
                        // CDATA 不做实体解码（XML 规范如此），直接原样追加。
                        const SizeType start = position + 9;
                        position += 9;
                        while (position < length && !Matches(position, "]]>", 3))
                        {
                            ++position;
                        }
                        if (position >= length)
                        {
                            malformed = true;
                            return;
                        }
                        if (position > start)
                        {
                            value.Append(text + start, position - start);
                        }
                        position += 3;
                        continue;
                    }
                    if (Matches(position, "<?", 2))
                    {
                        SkipUntil("?>", 2);
                        continue;
                    }
                    if (Matches(position, "</", 2))
                    {
                        ReadEndTag();
                        return;
                    }
                    if (Matches(position, "<!", 2))
                    {
                        SkipUntil(">", 1);
                        continue;
                    }

                    if (depth >= XmpMaxDepth)
                    {
                        malformed = true;
                        return;
                    }
                    XmpSpan childName;
                    Collections::List<XmpAttribute> ignored;
                    bool selfClosing = false;
                    if (!ReadStartTag(childName, ignored, selfClosing))
                    {
                        return;
                    }
                    const XmpSpan local = LocalNameOf(text, childName);
                    if (SpanEquals(text, local, "li", 2))
                    {
                        if (selfClosing)
                        {
                            items.Add(String());
                        }
                        else
                        {
                            String itemText;
                            Collections::List<String> nested;
                            CollectContent(itemText, nested, depth + 1);
                            TrimXmlWhitespace(itemText);
                            items.Add(itemText);
                        }
                    }
                    else if (!selfClosing)
                    {
                        // rdf:Bag / rdf:Seq / rdf:Alt 等容器：继续向同一 items 收集 li。
                        String discarded;
                        CollectContent(discarded, items, depth + 1);
                    }
                }
                malformed = true;  // 未遇到结束标签就到了末尾：截断的 XML
            }

            /// <summary>解析 rdf:Description 的一个子元素属性，生成一个 XmpPropertyRecord。</summary>
            void ParseDescriptionChild(SizeType depth)
            {
                XmpSpan name;
                Collections::List<XmpAttribute> ignored;
                bool selfClosing = false;
                if (!ReadStartTag(name, ignored, selfClosing))
                {
                    return;
                }

                String value;
                if (!selfClosing)
                {
                    Collections::List<String> items;
                    CollectContent(value, items, depth + 1);
                    if (!items.IsEmpty())
                    {
                        // rdf:Bag / rdf:Seq / rdf:Alt：成员文本用 "; " 连接（XMP 常见展示形式）。
                        String joined;
                        for (SizeType index = 0; index < items.Count(); ++index)
                        {
                            if (index > 0)
                            {
                                joined.Append("; ");
                            }
                            joined.Append(items[index]);
                        }
                        value = joined;
                    }
                    else
                    {
                        TrimXmlWhitespace(value);
                    }
                }

                output.Add(XmpPropertyRecord{String(text + name.start, name.length), value});
            }

            /// <summary>跳过一个结构性子元素（rdf:type 等），仍要把它的内容吃掉以保持边界同步。</summary>
            void SkipElement(SizeType depth)
            {
                XmpSpan name;
                Collections::List<XmpAttribute> ignored;
                bool selfClosing = false;
                if (!ReadStartTag(name, ignored, selfClosing) || selfClosing)
                {
                    return;
                }
                String discarded;
                Collections::List<String> items;
                CollectContent(discarded, items, depth + 1);
            }

            /// <summary>
            /// 解析一个元素。对 rdf:Description 提取属性形式的属性，并把子元素当属性；
            /// 对其它元素（x:xmpmeta / rdf:RDF）只做递归下钻。
            /// </summary>
            void ParseElement(SizeType depth)
            {
                if (depth > XmpMaxDepth)
                {
                    malformed = true;
                    return;
                }
                XmpSpan name;
                Collections::List<XmpAttribute> attributes;
                bool selfClosing = false;
                if (!ReadStartTag(name, attributes, selfClosing))
                {
                    return;
                }
                const XmpSpan local = LocalNameOf(text, name);
                const bool isDescription = SpanEquals(text, local, "Description", 11);

                if (isDescription)
                {
                    foundDescription = true;
                    for (SizeType index = 0; index < attributes.Count(); ++index)
                    {
                        const XmpAttribute& attribute = attributes[index];
                        if (IsStructuralAttribute(text, attribute.name))
                        {
                            continue;
                        }
                        String decoded;
                        AppendDecoded(attribute.value, decoded);
                        output.Add(XmpPropertyRecord{
                            String(text + attribute.name.start, attribute.name.length), decoded});
                    }
                }

                if (selfClosing)
                {
                    return;
                }

                while (position < length)
                {
                    if (CharAt(position) != '<')
                    {
                        while (position < length && CharAt(position) != '<')
                        {
                            ++position;
                        }
                        continue;
                    }
                    if (Matches(position, "<!--", 4))
                    {
                        SkipUntil("-->", 3);
                        continue;
                    }
                    if (Matches(position, "<![CDATA[", 9))
                    {
                        SkipUntil("]]>", 3);
                        continue;
                    }
                    if (Matches(position, "<?", 2))
                    {
                        SkipUntil("?>", 2);
                        continue;
                    }
                    if (Matches(position, "</", 2))
                    {
                        ReadEndTag();
                        return;
                    }
                    if (Matches(position, "<!", 2))
                    {
                        SkipUntil(">", 1);
                        continue;
                    }
                    if (depth >= XmpMaxDepth)
                    {
                        malformed = true;
                        return;
                    }

                    // 预先看一眼子元素名，决定是"属性元素"还是"结构元素"。
                    const SizeType saved = position;
                    XmpSpan childName;
                    Collections::List<XmpAttribute> probeAttributes;
                    bool probeSelfClosing = false;
                    if (!ReadStartTag(childName, probeAttributes, probeSelfClosing))
                    {
                        return;
                    }
                    const bool structural = isDescription &&
                        SpanStartsWith(text, childName, "rdf:", 4);
                    position = saved;  // 回退，交给下面正式解析

                    if (structural)
                    {
                        SkipElement(depth + 1);
                    }
                    else if (isDescription)
                    {
                        ParseDescriptionChild(depth + 1);
                    }
                    else
                    {
                        ParseElement(depth + 1);
                    }
                }
                malformed = true;
            }

        public:
            /// <summary>扫描器绑定一段 XMP 文本与输出表。</summary>
            XmpScanner(const char* source, SizeType sourceLength, Collections::List<XmpPropertyRecord>& result)
                : text(source)
                , length(sourceLength)
                , output(result)
            {}

            /// <summary>扫描整个包；<?xpacket?> 处理指令与文本节点都被跳过。</summary>
            void ParseTopLevel()
            {
                while (position < length)
                {
                    if (CharAt(position) != '<')
                    {
                        ++position;
                        continue;
                    }
                    if (Matches(position, "<!--", 4))
                    {
                        SkipUntil("-->", 3);
                        continue;
                    }
                    if (Matches(position, "<![CDATA[", 9))
                    {
                        SkipUntil("]]>", 3);
                        continue;
                    }
                    if (Matches(position, "<?", 2))
                    {
                        SkipUntil("?>", 2);
                        continue;
                    }
                    if (Matches(position, "<!", 2))
                    {
                        SkipUntil(">", 1);
                        continue;
                    }
                    if (Matches(position, "</", 2))
                    {
                        ReadEndTag();
                        continue;
                    }
                    ParseElement(0);
                }
            }

            /// <summary>解析成功条件：至少出现一个 rdf:Description，且没有明确的结构性截断。</summary>
            [[nodiscard]] bool Succeeded() const noexcept
            {
                return foundDescription && !malformed;
            }
        };

        /// <summary>解析一段 XMP 文本（允许 UTF-8 BOM 与前导空白）；输出失败时保持原样。</summary>
        [[nodiscard]] inline bool ParsePacketText(const char* text, SizeType length,
                                                  Collections::List<XmpPropertyRecord>& output)
        {
            output.Clear();
            if (text == nullptr || length == 0)
            {
                return false;
            }

            SizeType start = 0;
            // UTF-8 BOM：ISO 16684-1 规定包以 UTF-8 编码，BOM 可有可无。
            if (length >= 3 && static_cast<Byte>(text[0]) == 0xEF &&
                static_cast<Byte>(text[1]) == 0xBB && static_cast<Byte>(text[2]) == 0xBF)
            {
                start = 3;
            }
            while (start < length && IsXmlSpace(static_cast<unsigned char>(text[start])))
            {
                ++start;
            }
            if (start >= length)
            {
                return false;
            }

            XmpScanner scanner(text + start, length - start, output);
            scanner.ParseTopLevel();
            return scanner.Succeeded();
        }

        /// <summary>在整段 JPEG 中定位 XMP APP1 段，输出 NUL 之后的包字节区间。</summary>
        [[nodiscard]] inline bool FindXmpSegment(const Byte* jpeg, SizeType length,
                                                 SizeType& packetOffset, SizeType& packetLength)
        {
            if (jpeg == nullptr || length < 4)
            {
                return false;
            }
            if (jpeg[0] != 0xFF || jpeg[1] != 0xD8)
            {
                return false;  // 不是 SOI，不浪费时间猜测
            }

            static const Byte signature[XmpSignatureLength] = {
                0x68, 0x74, 0x74, 0x70, 0x3A, 0x2F, 0x2F, 0x6E, 0x73, 0x2E,
                0x61, 0x64, 0x6F, 0x62, 0x65, 0x2E, 0x63, 0x6F, 0x6D, 0x2F,
                0x78, 0x61, 0x70, 0x2F, 0x31, 0x2E, 0x30, 0x2F, 0x00
            };  // "http://ns.adobe.com/xap/1.0/\0"

            SizeType position = 2;
            while (position < length)
            {
                if (jpeg[position] != 0xFF)
                {
                    return false;  // 段标记失去同步，文件已损坏
                }
                // 允许任意数量 FF 填充字节（ISO 10918-1 B.1.1.2）。
                while (position < length && jpeg[position] == 0xFF)
                {
                    ++position;
                }
                if (position >= length)
                {
                    return false;
                }

                const Byte marker = jpeg[position++];
                // EOI / SOS 之后是熵编码数据，里面的 FF 只是字节填充，按段解析必然跑飞。
                if (marker == 0xD9 || marker == 0xDA)
                {
                    return false;
                }
                // TEM 与 RST0..RST7 没有长度字段。
                if (marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7))
                {
                    continue;
                }
                if (!IsXmpRangeInside(position, 2, length))
                {
                    return false;
                }
                const UInt16 segmentLength = Endianness::ReadInteger<UInt16>(jpeg + position, Endian::Big);
                if (segmentLength < 2)
                {
                    return false;  // 长度字段必须包含它自己
                }
                const SizeType payloadOffset = position + 2;
                const SizeType segmentEnd = position + segmentLength;
                if (segmentEnd > length || segmentEnd < payloadOffset)
                {
                    return false;
                }

                if (marker == 0xE1 && segmentEnd - payloadOffset >= XmpSignatureLength &&
                    BytesEqual(jpeg + payloadOffset, signature, XmpSignatureLength))
                {
                    SizeType packetStart = payloadOffset + XmpSignatureLength;
                    // 有的写表器会在 NUL 之后补 NUL / 空白填充；一律跳过。
                    while (packetStart < segmentEnd && IsXmlSpace(static_cast<unsigned char>(jpeg[packetStart])))
                    {
                        ++packetStart;
                    }
                    while (packetStart < segmentEnd && jpeg[packetStart] == 0x00)
                    {
                        ++packetStart;
                    }
                    packetOffset = packetStart;
                    packetLength = segmentEnd - packetStart;
                    return packetLength > 0;
                }

                position = segmentEnd;  // APP0(JFIF) / Exif APP1 等：继续往后找
            }
            return false;
        }
    }  // namespace Implementation

    // ------------------------------------------------------------------------
    //  XmpMetadata
    // ------------------------------------------------------------------------
    /// <summary>
    /// 只读的 XMP 属性表：一次解析，多次按限定名取值。
    /// </summary>
    /// <remarks>
    /// 仅做属性提取，不验证 RDF 图语义（不解析命名空间 URI、不检查 rdf:about、
    /// 不展开 rdf:resource、不校验类型限定词）。解析成功后不再持有输入缓冲，
    /// 可安全跨线程只读共享，也可立即释放 JPEG 字节。
    /// </remarks>
    class XmpMetadata final
    {
    public:
        /// <summary>一个 XMP 属性：限定名保留原始前缀，值是解码后的文本。</summary>
        struct Property final
        {
            /// <summary>限定名，如 "dc:title" / "xmp:CreatorTool" / "photoshop:DateCreated"。</summary>
            String QualifiedName;
            /// <summary>属性值；rdf:Bag / rdf:Seq 的成员以 "; " 连接。</summary>
            String Value;
        };

    private:
        /// <summary>已解析属性，按出现顺序保存；TryGet 返回第一个匹配项。</summary>
        Collections::List<Property> properties;

        /// <summary>按限定名查找属性，未找到返回 nullptr。</summary>
        [[nodiscard]] const Property* FindProperty(const StringView& qualifiedName) const
        {
            const SizeType propertiesCount = properties.Count();
            for (SizeType index = 0; index < propertiesCount; ++index)
            {
                if (properties[index].QualifiedName.Equals(qualifiedName))
                {
                    return &properties[index];
                }
            }
            return nullptr;
        }

    public:
        /// <summary>构造空表（0 个属性）。</summary>
        XmpMetadata() = default;

        /// <summary>从整段 JPEG 字节里找 APP1 XMP 段并解析；失败时 result 保持原样。</summary>
        /// <param name="jpeg">JPEG 文件起始地址（必须以 FF D8 开头）。</param>
        /// <param name="length">文件字节数。</param>
        /// <param name="result">输出：解析成功时被整体替换。</param>
        /// <returns>找到并成功解析 XMP 返回 true。</returns>
        [[nodiscard]] static bool TryParseJpeg(const Byte* jpeg, SizeType length, XmpMetadata& result);

        /// <summary>直接从 XMP 包字节解析（可带 UTF-8 BOM / 前导空白）；失败时 result 保持原样。</summary>
        /// <param name="data">XMP 包字节起始地址。</param>
        /// <param name="length">可用字节数。</param>
        /// <param name="result">输出：解析成功时被整体替换。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool TryParsePacket(const Byte* data, SizeType length, XmpMetadata& result);

        /// <summary>从 UTF-8 文本解析；失败时 result 保持原样。</summary>
        /// <param name="xml">XMP 包文本。</param>
        /// <param name="result">输出：解析成功时被整体替换。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool TryParseText(StringView xml, XmpMetadata& result);

        /// <summary>按限定名读取属性值；未找到时不写 value。</summary>
        /// <param name="qualifiedName">限定名，如 "dc:title"。</param>
        /// <param name="value">输出：属性值。</param>
        /// <returns>属性存在返回 true。</returns>
        [[nodiscard]] bool TryGet(const StringView& qualifiedName, String& value) const;

        /// <summary>判断某个限定名是否被解析到。</summary>
        /// <param name="qualifiedName">限定名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(const StringView& qualifiedName) const;

        /// <summary>已解析属性总数。</summary>
        [[nodiscard]] SizeType PropertyCount() const noexcept { return properties.Count(); }

        /// <summary>按解析顺序返回全部属性。</summary>
        [[nodiscard]] const Collections::List<Property>& Properties() const noexcept { return properties; }

        /// <summary>诊断用展示文本："key=value; key2=value2"。</summary>
        [[nodiscard]] String ToString() const;
    };

    // ------------------------------------------------------------------------
    //  解析入口
    // ------------------------------------------------------------------------
    /// <summary>函数 <c>TryParseText</c>：按参数完成对应操作。</summary>
    /// <param name="xml">输入参数 <c>xml</c>。</param>
    /// <param name="result">输入参数 <c>result</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool XmpMetadata::TryParseText(StringView xml, XmpMetadata& result)
    {
        Collections::List<Implementation::XmpPropertyRecord> parsed;
        if (!Implementation::ParsePacketText(xml.Data(), xml.Length(), parsed))
        {
            return false;
        }

        // 先构造再整体赋值：失败路径上 result 保持调用方原值。
        XmpMetadata built;
        built.properties.Reserve(parsed.Count());
        for (SizeType index = 0; index < parsed.Count(); ++index)
        {
            built.properties.Add(Property{parsed[index].QualifiedName, parsed[index].Value});
        }
        result = built;
        return true;
    }

    /// <summary>函数 <c>TryParsePacket</c>：按参数完成对应操作。</summary>
    /// <param name="data">输入参数 <c>data</c>。</param>
    /// <param name="length">输入参数 <c>length</c>。</param>
    /// <param name="result">输入参数 <c>result</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool XmpMetadata::TryParsePacket(const Byte* data, SizeType length, XmpMetadata& result)
    {
        if (data == nullptr || length == 0)
        {
            return false;
        }
        // XMP 包是 UTF-8 字节流，直接按 char 解释即可（BOM 由 ParsePacketText 处理）。
        return TryParseText(StringView(reinterpret_cast<const char*>(data), length), result);
    }

    /// <summary>函数 <c>TryParseJpeg</c>：按参数完成对应操作。</summary>
    /// <param name="jpeg">输入参数 <c>jpeg</c>。</param>
    /// <param name="length">输入参数 <c>length</c>。</param>
    /// <param name="result">输入参数 <c>result</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool XmpMetadata::TryParseJpeg(const Byte* jpeg, SizeType length, XmpMetadata& result)
    {
        SizeType packetOffset = 0;
        SizeType packetLength = 0;
        if (!Implementation::FindXmpSegment(jpeg, length, packetOffset, packetLength))
        {
            return false;
        }
        return TryParsePacket(jpeg + packetOffset, packetLength, result);
    }

    // ------------------------------------------------------------------------
    //  取值 / 展示
    // ------------------------------------------------------------------------
    /// <summary>函数 <c>TryGet</c>：按参数完成对应操作。</summary>
    /// <param name="qualifiedName">输入参数 <c>qualifiedName</c>。</param>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool XmpMetadata::TryGet(const StringView& qualifiedName, String& value) const
    {
        const Property* property = FindProperty(qualifiedName);
        if (property == nullptr)
        {
            return false;
        }
        value = property->Value;
        return true;
    }

    /// <summary>函数 <c>Contains</c>：按参数完成对应操作。</summary>
    /// <param name="qualifiedName">输入参数 <c>qualifiedName</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool XmpMetadata::Contains(const StringView& qualifiedName) const
    {
        return FindProperty(qualifiedName) != nullptr;
    }

    /// <summary>函数 <c>ToString</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String XmpMetadata::ToString() const
    {
        String text;
        for (SizeType index = 0; index < properties.Count(); ++index)
        {
            if (index > 0)
            {
                text.Append("; ");
            }
            text.Append(properties[index].QualifiedName);
            text.Append('=');
            text.Append(properties[index].Value);
        }
        return text;
    }
}  // namespace ASL::Imaging
