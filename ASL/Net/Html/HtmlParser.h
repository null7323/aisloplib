#pragma once

// ============================================================================
//  ASL/Net/Html/HtmlParser.h
//  轻量 HTML5 风格解析器（HtmlAgilityPack / DOMParser 的常用子集）
//
//    * HtmlEntity   —— 命名 / 数字实体解码（&amp; &nbsp; &#65; &#x41; …）
//    * HtmlToken    —— 分词结果（开始 / 结束标签、文本、注释、DOCTYPE）
//    * HtmlTokenizer—— 流式分词器（容错：未闭合引号 / 未知实体原样保留）
//    * HtmlNode     —— 树节点（元素带属性，文本节点带文本）
//    * HtmlDocument —— 解析为树 + 按名称查找 + 纯文本抽取
//
//  设计取舍：
//    * 不做完整的 HTML5 tree-construction 规范（无 auto-close 语法树修正），
//      但对未闭合标签、大写标签名、属性引号缺失保持宽容；
//    * script / style 的内容按 CDATA 处理（内部文本不做标签解析）；
//    * 实体解码覆盖常用命名实体 + 全部数字（十进制 / 十六进制）形式。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Memory/Pointer.h"
#include "../../String.h"
#include "../../Text/Unicode.h"

#include <cstring>

namespace ASL::Net::Html
{
    // ========================================================================
    //  HtmlEntity —— 实体解码
    // ========================================================================
    /// <summary>类型 <c>HtmlEntity</c>：职责与用法见下列公开成员。</summary>
    class HtmlEntity final
    {
    public:
        /// <summary>禁用实例化，实体表与解码都是静态函数。</summary>
        HtmlEntity() = delete;

        /// <summary>解码一段 HTML 文本中的所有实体（命名 + 数字）；未知实体原样保留。</summary>
        /// <param name="text">含实体的文本。</param>
        /// <returns>解码后的 UTF-8 文本。</returns>
        [[nodiscard]] static String Decode(const StringView& text)
        {
            String result;
            SizeType index = 0;
            while (index < text.Length())
            {
                if (text[index] != '&')
                {
                    result.Append(text[index]);
                    ++index;
                    continue;
                }
                // 找分号（限制长度：命名实体最长 10 字符，数字最长 8 位）
                const SizeType start = index + 1;
                SizeType end = start;
                while (end < text.Length() && text[end] != ';' &&
                       end - start < 12)
                {
                    ++end;
                }
                if (end >= text.Length() || text[end] != ';')
                {
                    result.Append('&');   // 无分号：原样保留 '&'
                    ++index;
                    continue;
                }
                const StringView body = text.SubView(start, end - start);
                String decoded;
                if (!TryDecodeEntityBody(body, decoded))
                {
                    // 未知实体：原样保留整个 "&...;"
                    result.Append('&');
                    result.Append(body);
                    result.Append(';');
                }
                else
                {
                    result.Append(decoded);
                }
                index = end + 1;
            }
            return result;
        }

        /// <summary>解码单个实体体（不含 <c>&amp;</c> 与 <c>;</c>）。</summary>
        /// <param name="body">如 "amp" / "#65" / "#x41"。</param>
        /// <param name="output">输出 UTF-8 文本。</param>
        /// <returns>识别成功时 true。</returns>
        [[nodiscard]] static bool TryDecodeEntityBody(const StringView& body, String& output)
        {
            if (body.IsEmpty())
            {
                return false;
            }
            // 数字形式
            if (body[0] == '#')
            {
                UInt32 codePoint = 0;
                bool valid = false;
                if (body.Length() > 1 && (body[1] == 'x' || body[1] == 'X'))
                {
                    valid = TryParseRadix(body.SubView(2, body.Length() - 2), 16, codePoint);
                }
                else
                {
                    valid = TryParseRadix(body.SubView(1, body.Length() - 1), 10, codePoint);
                }
                if (!valid || codePoint > 0x10FFFFu || (codePoint >= 0xD800u && codePoint <= 0xDFFFu))
                {
                    return false;
                }
                char encoded[4];
                const SizeType written = Text::Utf8Codec::EncodeUtf8(codePoint, encoded);
                if (written == 0)
                {
                    return false;
                }
                output = String(encoded, written);
                return true;
            }
            // 命名形式
            static const struct NamedEntity
            {
                /// <summary>实体名。</summary>
                const char* Name;
                /// <summary>UTF-8 字节。</summary>
                const char* Bytes;
                /// <summary>字节数。</summary>
                SizeType ByteCount;
            } table[] = {
                { "amp",      "&",  1 },
                { "lt",       "<",  1 },
                { "gt",       ">",  1 },
                { "quot",     "\"", 1 },
                { "apos",     "'",  1 },
                { "nbsp",     "\xC2\xA0", 2 },
                { "copy",     "\xC2\xA9", 2 },
                { "reg",      "\xC2\xAE", 2 },
                { "trade",    "\xE2\x84\xA2", 3 },
                { "hellip",   "\xE2\x80\xA6", 3 },
                { "mdash",    "\xE2\x80\x94", 3 },
                { "ndash",    "\xE2\x80\x93", 3 },
                { "lsquo",    "\xE2\x80\x98", 3 },
                { "rsquo",    "\xE2\x80\x99", 3 },
                { "ldquo",    "\xE2\x80\x9C", 3 },
                { "rdquo",    "\xE2\x80\x9D", 3 },
                { "laquo",    "\xC2\xAB", 2 },
                { "raquo",    "\xC2\xBB", 2 },
                { "times",    "\xC3\x97", 2 },
                { "divide",   "\xC3\xB7", 2 },
                { "middot",   "\xC2\xB7", 2 },
                { "bull",     "\xE2\x80\xA2", 3 },
                { "deg",      "\xC2\xB0", 2 },
                { "plusmn",   "\xC2\xB1", 2 },
                { "micro",    "\xC2\xB5", 2 },
                { "para",     "\xC2\xB6", 2 },
                { "sect",     "\xC2\xA7", 2 },
                { "eacute",   "\xC3\xA9", 2 },
                { "egrave",   "\xC3\xA8", 2 },
                { "agrave",   "\xC3\xA0", 2 },
                { "ccedil",   "\xC3\xA7", 2 },
                { "uuml",     "\xC3\xBC", 2 },
                { "ouml",     "\xC3\xB6", 2 },
                { "auml",     "\xC3\xA4", 2 },
                { "szlig",    "\xC3\x9F", 2 },
                { "ntilde",   "\xC3\xB1", 2 },
                { "euro",     "\xE2\x82\xAC", 3 },
                { "pound",    "\xC2\xA3", 2 },
                { "yen",      "\xC2\xA5", 2 },
                { "cent",     "\xC2\xA2", 2 }
            };
            for (const NamedEntity& entry : table)
            {
                if (body == entry.Name)
                {
                    output = String(entry.Bytes, entry.ByteCount);
                    return true;
                }
            }
            return false;
        }

    private:
        /// <summary>按进制解析数字实体。</summary>
        /// <param name="digits">数字文本。</param>
        /// <param name="radix">10 或 16。</param>
        /// <param name="value">输出码点。</param>
        /// <returns>是否非空且全部合法。</returns>
        [[nodiscard]] static bool TryParseRadix(const StringView& digits, int radix, UInt32& value)
        {
            if (digits.IsEmpty())
            {
                return false;
            }
            // 用 64 位累加并钳制到「超范围哨兵」：32 位累加在长数字上会绕回，
            // 把 &#99999999999; 这类无效实体误解码成某个合法码点。
            UInt64 result = 0;
            constexpr UInt64 OverflowSentinel = 0x110000ull;
            for (SizeType index = 0; index < digits.Length(); ++index)
            {
                const char current = digits[index];
                int digit = -1;
                if (current >= '0' && current <= '9')
                {
                    digit = current - '0';
                }
                else if (radix == 16 && current >= 'a' && current <= 'f')
                {
                    digit = current - 'a' + 10;
                }
                else if (radix == 16 && current >= 'A' && current <= 'F')
                {
                    digit = current - 'A' + 10;
                }
                if (digit < 0)
                {
                    return false;
                }
                if (result <= OverflowSentinel)
                {
                    result = result * static_cast<UInt64>(radix) + static_cast<UInt64>(digit);
                    if (result > OverflowSentinel)
                    {
                        result = OverflowSentinel + 1u;
                    }
                }
            }
            value = static_cast<UInt32>(result > OverflowSentinel ? OverflowSentinel + 1u : result);
            return true;
        }
    };

    // ========================================================================
    //  HtmlTokenizer —— 流式分词器
    // ========================================================================

    /// <summary>分词类型。</summary>
    enum class HtmlTokenType : UInt8
    {
        /// <summary>DOCTYPE 声明。</summary>
        Doctype,
        /// <summary>开始标签（含自闭合）。</summary>
        OpenTag,
        /// <summary>结束标签。</summary>
        CloseTag,
        /// <summary>文本（含实体，未解码）。</summary>
        Text,
        /// <summary>注释（内容不含 --  边界）。</summary>
        Comment
    };

    /// <summary>单个分词。</summary>
    struct HtmlToken
    {
        /// <summary>分词类型。</summary>
        HtmlTokenType Type = HtmlTokenType::Text;
        /// <summary>标签名（小写化）或空。</summary>
        String Name;
        /// <summary>属性（开始标签专用）。</summary>
        Collections::List<ASL::Pair<String, String>> Attributes;
        /// <summary>是否自闭合（&lt;br/&gt;）。</summary>
        bool SelfClosing = false;
        /// <summary>文本 / 注释 / DOCTYPE 的内容（未解码）。</summary>
        String Content;
    };

    /// <summary>流式 HTML 分词器（视图输入，边走边切）。</summary>
    class HtmlTokenizer final
    {
    public:
        /// <summary>构造（text 必须在分词期间保持有效）。</summary>
        /// <param name="text">HTML 文本。</param>
        explicit HtmlTokenizer(const StringView& text) noexcept
            : text(text)
            , position(0)
        {}

        /// <summary>是否还有更多分词（含待吐出的原始文本）。</summary>
        /// <returns>还有内容时 true。</returns>
        [[nodiscard]] bool HasMore() const noexcept
        {
            return position < text.Length() || !pendingRawText.Content.IsEmpty();
        }

        /// <summary>读取下一个分词。</summary>
        /// <param name="output">输出分词。</param>
        /// <returns>是否成功读到（输入耗尽返回 false）。</returns>
        bool ReadToken(HtmlToken& output)
        {
            // 先吐出 script/style 的原始文本
            if (!pendingRawText.Content.IsEmpty())
            {
                output = std::move(pendingRawText);
                pendingRawText = HtmlToken();
                return true;
            }
            if (!HasMore())
            {
                return false;
            }
            if (text[position] != '<')
            {
                // 文本：读到下一个 '<' 或结尾
                const SizeType start = position;
                while (position < text.Length() && text[position] != '<')
                {
                    ++position;
                }
                output = HtmlToken();
                output.Type = HtmlTokenType::Text;
                output.Content = String(text.SubView(start, position - start));
                return true;
            }
            // '<' 开头的结构
            if (MatchComment())
            {
                const SizeType start = position + 4;
                const SizeType end = text.SubView(start).IndexOf("-->");
                const SizeType commentEnd =
                    (end == StringView::NPos) ? text.Length() : (start + end);
                output = HtmlToken();
                output.Type = HtmlTokenType::Comment;
                output.Content = String(text.SubView(start, commentEnd - start));
                position = (end == StringView::NPos) ? text.Length()
                                                     : (commentEnd + 3);
                return true;
            }
            if (MatchDoctype())
            {
                const SizeType start = position + 9;
                const SizeType end = text.SubView(start).IndexOf('>');
                const SizeType close =
                    (end == StringView::NPos) ? text.Length() : (start + end);
                output = HtmlToken();
                output.Type = HtmlTokenType::Doctype;
                output.Content = String(text.SubView(start, close - start));
                position = (end == StringView::NPos) ? text.Length() : (close + 1);
                return true;
            }
            // 标签
            const bool isClose = (position + 1 < text.Length() && text[position + 1] == '/');
            SizeType cursor = position + (isClose ? 2 : 1);
            if (cursor >= text.Length())
            {
                // 只有孤立的 '<'：当文本
                output = HtmlToken();
                output.Type = HtmlTokenType::Text;
                output.Content = String("<", 1);
                ++position;
                return true;
            }
            const SizeType nameStart = cursor;
            while (cursor < text.Length() &&
                   !IsWhitespace(text[cursor]) && text[cursor] != '>' &&
                   text[cursor] != '/')
            {
                ++cursor;
            }
            String name = String(text.SubView(nameStart, cursor - nameStart)).ToLower();

            HtmlToken token;
            token.Type = isClose ? HtmlTokenType::CloseTag : HtmlTokenType::OpenTag;
            token.Name = name;

            if (isClose)
            {
                // 结束标签：跳到 '>'
                const SizeType close = text.SubView(cursor).IndexOf('>');
                position = (close == StringView::NPos) ? text.Length() : (cursor + close + 1);
                output = std::move(token);
                return true;
            }
            // script / style 内部按原始文本处理：一次性吞到 </name
            if (!isClose && (name == "script" || name == "style"))
            {
                const SizeType close = text.SubView(cursor).IndexOf('>');
                const SizeType afterOpen =
                    (close == StringView::NPos) ? text.Length() : (cursor + close + 1);
                // 找 </name（大小写不敏感）
                const StringView rest = text.SubView(afterOpen);
                String lowerRest = String(rest).ToLower();
                const SizeType closeIndex = lowerRest.IndexOf(String("</") + name);
                const SizeType rawEnd =
                    (closeIndex == StringView::NPos) ? rest.Length() : closeIndex;
                // 原始文本作为子文本节点返回
                HtmlToken rawText;
                rawText.Type = HtmlTokenType::Text;
                rawText.Content = String(rest.SubView(0, rawEnd));
                position = (closeIndex == StringView::NPos)
                               ? text.Length()
                               : (afterOpen + closeIndex);
                // 先吐出开始标签，原始文本下一拍再给
                output.Type = HtmlTokenType::OpenTag;
                output.Name = name;
                output.SelfClosing = false;
                pendingRawText = std::move(rawText);
                return true;
            }
            // 开始标签：解析属性直到 '>' 或 '/>'
            bool selfClosing = false;
            while (cursor < text.Length())
            {
                while (cursor < text.Length() && IsWhitespace(text[cursor]))
                {
                    ++cursor;
                }
                if (cursor >= text.Length())
                {
                    break;
                }
                if (text[cursor] == '>')
                {
                    ++cursor;
                    break;
                }
                if (text[cursor] == '/')
                {
                    if (cursor + 1 < text.Length() && text[cursor + 1] == '>')
                    {
                        selfClosing = true;
                        cursor += 2;
                        break;
                    }
                    ++cursor;
                    continue;
                }
                // 属性名
                const SizeType attributeStart = cursor;
                while (cursor < text.Length() && text[cursor] != '=' &&
                       text[cursor] != '>' && !IsWhitespace(text[cursor]) &&
                       text[cursor] != '/')
                {
                    ++cursor;
                }
                String attributeName =
                    String(text.SubView(attributeStart, cursor - attributeStart)).ToLower();
                String attributeValue;
                // 可选 = 值
                while (cursor < text.Length() && IsWhitespace(text[cursor]))
                {
                    ++cursor;
                }
                if (cursor < text.Length() && text[cursor] == '=')
                {
                    ++cursor;
                    while (cursor < text.Length() && IsWhitespace(text[cursor]))
                    {
                        ++cursor;
                    }
                    if (cursor < text.Length() &&
                        (text[cursor] == '"' || text[cursor] == '\''))
                    {
                        const char quote = text[cursor];
                        ++cursor;
                        const SizeType valueStart = cursor;
                        while (cursor < text.Length() && text[cursor] != quote)
                        {
                            ++cursor;
                        }
                        attributeValue = String(text.SubView(valueStart, cursor - valueStart));
                        if (cursor < text.Length())
                        {
                            ++cursor;   // 越过引号
                        }
                    }
                    else
                    {
                        // 未加引号的值
                        const SizeType valueStart = cursor;
                        while (cursor < text.Length() && !IsWhitespace(text[cursor]) &&
                               text[cursor] != '>')
                        {
                            ++cursor;
                        }
                        attributeValue = String(text.SubView(valueStart, cursor - valueStart));
                    }
                }
                if (!attributeName.IsEmpty())
                {
                    token.Attributes.PushBack(
                        ASL::Pair<String, String>(attributeName, attributeValue));
                }
            }
            position = cursor;
            token.SelfClosing = selfClosing;
            output = std::move(token);
            return true;
        }

    private:
        /// <summary>当前位置是否以 <c>&lt;!--</c> 开头。</summary>
        /// <returns>是注释时 true。</returns>
        [[nodiscard]] bool MatchComment() const noexcept
        {
            return position + 4 <= text.Length() &&
                   text[position] == '<' && text[position + 1] == '!' &&
                   text[position + 2] == '-' && text[position + 3] == '-';
        }

        /// <summary>当前位置是否以 <c>&lt;!DOCTYPE</c> 开头（大小写不敏感）。</summary>
        /// <returns>是 DOCTYPE 时 true。</returns>
        [[nodiscard]] bool MatchDoctype() const noexcept
        {
            if (position + 9 > text.Length() || text[position] != '<' || text[position + 1] != '!')
            {
                return false;
            }
            const String head = String(text.SubView(position + 2, 7)).ToLower();
            return head == String("doctype");
        }

        /// <summary>判断空白字符。</summary>
        /// <param name="character">字符。</param>
        /// <returns>是空白时 true。</returns>
        [[nodiscard]] static bool IsWhitespace(char character) noexcept
        {
            return character == ' ' || character == '\t' || character == '\n' ||
                   character == '\r' || character == '\f';
        }

        /// <summary>保存 <c>text</c> 的状态；类型与取值范围见声明。</summary>
        StringView text;
        /// <summary>保存 <c>position</c> 的状态；类型与取值范围见声明。</summary>
        SizeType position;
        /// <summary>字段 <c>pendingRawText</c>（script/style 的 CDATA 文本，下一拍吐出）。</summary>
        HtmlToken pendingRawText;
    };

    // ========================================================================
    //  HtmlNode / HtmlDocument —— 树
    // ========================================================================

    /// <summary>HTML 树节点。</summary>
    class HtmlNode
    {
    public:
        /// <summary>提供 <c>HtmlNode</c> 相关的功能；具体语义见实现。</summary>
        HtmlNode() = default;

        /// <summary>元素名（小写；文本节点为空）。</summary>
        String Name;
        /// <summary>属性（键已小写）。</summary>
        Collections::List<ASL::Pair<String, String>> Attributes;
        /// <summary>文本内容（文本节点；未解码）。</summary>
        String Text;
        /// <summary>子节点。</summary>
        Collections::List<Memory::UniquePointer<HtmlNode>> Children;

        /// <summary>取第一个同名属性值。</summary>
        /// <param name="attributeName">属性名（小写）。</param>
        /// <returns>属性值；不存在返回空串。</returns>
        [[nodiscard]] String GetAttribute(const StringView& attributeName) const
        {
            const SizeType AttributesCount = Attributes.Count();
            for (SizeType index = 0; index < AttributesCount; ++index)
            {
                if (Attributes[index].First == attributeName)
                {
                    return Attributes[index].Second;
                }
            }
            return String();
        }

        /// <summary>是否拥有某属性。</summary>
        /// <param name="attributeName">属性名。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool HasAttribute(const StringView& attributeName) const noexcept
        {
            const SizeType AttributesCount = Attributes.Count();
            for (SizeType index = 0; index < AttributesCount; ++index)
            {
                if (Attributes[index].First == attributeName)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>递归抽取该子树的纯文本（实体已解码，标签剔除；script/style 跳过）。</summary>
        /// <param name="output">输出文本（追加）。</param>
        static void CollectText(const HtmlNode& node, String& output)
        {
            if (node.Name.IsEmpty())
            {
                output.Append(HtmlEntity::Decode(node.Text));
                return;
            }
            if (node.Name == "script" || node.Name == "style")
            {
                return;
            }
            for (SizeType index = 0; index < node.Children.Count(); ++index)
            {
                CollectText(*node.Children[index], output);
            }
        }
    };

    /// <summary>HTML 文档（树）。</summary>
    class HtmlDocument final
    {
    public:
        /// <summary>根节点（虚拟根，children 为顶层节点序列）。</summary>
        HtmlNode Root;

        /// <summary>提供 <c>HtmlDocument</c> 相关的功能；具体语义见实现。</summary>
        HtmlDocument() = default;

        /// <summary>解析 HTML 文本为树。</summary>
        /// <param name="html">HTML 文本。</param>
        /// <returns>文档对象；解析本身总是成功（容错）。</returns>
        [[nodiscard]] static HtmlDocument Parse(const StringView& html)
        {
            HtmlDocument document;
            HtmlTokenizer tokenizer(html);
            HtmlToken token;
            // 未闭合元素的栈（持有父节点指针）
            Collections::List<HtmlNode*> openElements;
            openElements.PushBack(&document.Root);

            while (tokenizer.ReadToken(token))
            {
                switch (token.Type)
                {
                case HtmlTokenType::Text:
                {
                    HtmlNode* parent = openElements[openElements.Count() - 1];
                    Memory::UniquePointer<HtmlNode> node = Memory::MakeUnique<HtmlNode>();
                    node->Text = token.Content;
                    parent->Children.PushBack(std::move(node));
                    break;
                }
                case HtmlTokenType::OpenTag:
                {
                    HtmlNode* parent = openElements[openElements.Count() - 1];
                    Memory::UniquePointer<HtmlNode> node = Memory::MakeUnique<HtmlNode>();
                    node->Name = token.Name;
                    node->Attributes = std::move(token.Attributes);
                    if (token.SelfClosing || IsVoidElement(node->Name))
                    {
                        parent->Children.PushBack(std::move(node));
                    }
                    else
                    {
                        parent->Children.PushBack(std::move(node));
                        // UniquePointer 的堆对象地址稳定，列表重排不影响它
                        openElements.PushBack(
                            parent->Children[parent->Children.Count() - 1].Get());
                    }
                    break;
                }
                case HtmlTokenType::CloseTag:
                {
                    // 从栈顶向下找同名元素；找到则弹出（含中间未闭合元素）
                    for (SizeType index = openElements.Count(); index > 1; --index)
                    {
                        if (openElements[index - 1]->Name == token.Name)
                        {
                            // 弹出到该层（含）
                            while (openElements.Count() > index)
                            {
                                openElements.RemoveAt(static_cast<Int32>(openElements.Count() - 1));
                            }
                            openElements.RemoveAt(static_cast<Int32>(openElements.Count() - 1));
                            break;
                        }
                    }
                    break;
                }
                case HtmlTokenType::Comment:
                case HtmlTokenType::Doctype:
                default:
                    break;   // 注释与 DOCTYPE 不入树
                }
            }
            return document;
        }

        /// <summary>整篇文档的纯文本（实体解码、剔除标签与 script/style）。</summary>
        /// <returns>纯文本。</returns>
        [[nodiscard]] String GetTextContent() const
        {
            String output;
            // Root 是虚拟根（Name 为空），直接遍历其子节点
            for (SizeType index = 0; index < Root.Children.Count(); ++index)
            {
                HtmlNode::CollectText(*Root.Children[index], output);
            }
            return output;
        }

        /// <summary>按元素名深度优先查找全部元素。</summary>
        /// <param name="name">元素名（小写）。</param>
        /// <param name="output">输出元素指针列表（树仍持有所有权）。</param>
        void FindAll(const StringView& name, Collections::List<const HtmlNode*>& output) const
        {
            FindAllIn(Root, name, output);
        }

        /// <summary>按元素名查找第一个元素。</summary>
        /// <param name="name">元素名（小写）。</param>
        /// <returns>元素指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const HtmlNode* FindFirst(const StringView& name) const
        {
            Collections::List<const HtmlNode*> all;
            FindAllIn(Root, name, all);
            return all.IsEmpty() ? nullptr : all[0];
        }

    private:
        /// <summary>递归查找。</summary>
        /// <param name="node">当前节点。</param>
        /// <param name="name">元素名。</param>
        /// <param name="output">输出列表。</param>
        static void FindAllIn(const HtmlNode& node, const StringView& name,
                              Collections::List<const HtmlNode*>& output)
        {
            for (SizeType index = 0; index < node.Children.Count(); ++index)
            {
                const HtmlNode& child = *node.Children[index];
                if (child.Name == name)
                {
                    output.PushBack(&child);
                }
                FindAllIn(child, name, output);
            }
        }

        /// <summary>HTML5 void 元素（无结束标签）。</summary>
        /// <param name="name">元素名。</param>
        /// <returns>是 void 元素时 true。</returns>
        [[nodiscard]] static bool IsVoidElement(const StringView& name) noexcept
        {
            static const char* voids[] = { "area", "base", "br", "col", "embed", "hr",
                                           "img", "input", "link", "meta", "param",
                                           "source", "track", "wbr" };
            for (const char* entry : voids)
            {
                if (name == StringView(entry))
                {
                    return true;
                }
            }
            return false;
        }
    };
}  // namespace ASL::Net::Html
