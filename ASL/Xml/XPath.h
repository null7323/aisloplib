#pragma once

// ============================================================================
//  ASL/Xml/XPath.h
//  XPath 1.0 的一个实用子集（对应 System.Xml.XPath）
//
//  支持的语法
//  --------------------------------------------------------------------------
//    /a/b            绝对路径（从文档节点开始）
//    a/b             相对路径
//    //a             后代元素（descendant-or-self::node()/child::a）
//    *               通配元素
//    @attr  @*       属性轴
//    text() node()   文本 / 全部子节点
//    .  ..           self / parent
//    [1] [last()] [position()=2]          位置谓词
//    [@id] [@id='v'] [@id!='v']           属性谓词
//    [name()='v'] [text()='v']            名称 / 文本谓词
//    [contains(@class,'x')]               字符串函数（contains / starts-with）
//
//  不支持：命名空间前缀解析、数值/布尔完整表达式、union（|）、函数库全量。
//  这些在需要时可以基于 SelectNodes 的结果在 C++ 层组合，而不必扩写解释器。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "XmlNode.h"

namespace ASL::Xml
{
    // ========================================================================
    //  XPathNodeIterator
    // ========================================================================
    /// <summary>类型 <c>XPathNodeIterator</c>：职责与用法见下列公开成员。</summary>
    class XPathNodeIterator
    {
    private:
        /// <summary>保存 <c>nodes</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<XmlNode*> nodes;
        SizeType cursor;    // InvalidIndex 表示尚未 MoveNext

    public:
        /// <summary>提供 <c>XPathNodeIterator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XPathNodeIterator() noexcept
            : cursor(InvalidIndex)
        {}

        /// <summary>提供 <c>XPathNodeIterator</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="results">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit XPathNodeIterator(Collections::List<XmlNode*> results)
            : nodes(std::move(results))
            , cursor(InvalidIndex)
        {}

        /// <summary>提供 <c>MoveNext</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool MoveNext() noexcept
        {
            if (cursor + 1 < nodes.Count())
            {
                ++cursor;
                return true;
            }
            cursor = nodes.Count() == 0 ? InvalidIndex : nodes.Count() - 1;
            return false;
        }

        /// <summary>提供 <c>Current</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlNode* Current() const noexcept
        {
            return cursor < nodes.Count() ? nodes[cursor] : nullptr;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return nodes.Count();
        }

        /// <summary>提供 <c>Nodes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<XmlNode*>& Nodes() const noexcept
        {
            return nodes;
        }

        /// <summary>提供 <c>Clone</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XPathNodeIterator Clone() const
        {
            return XPathNodeIterator(nodes);
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            cursor = InvalidIndex;
        }

        /// <summary>取第一个结果（没有则 nullptr）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlNode* First() const noexcept
        {
            return nodes.IsEmpty() ? nullptr : nodes[0];
        }
    };

    // ========================================================================
    //  XPathExpression
    // ========================================================================
    /// <summary>类型 <c>XPathExpression</c>：职责与用法见下列公开成员。</summary>
    class XPathExpression
    {
    private:
        /// <summary>保存 <c>text</c> 的状态；类型与取值范围见声明。</summary>
        String text;

        /// <summary>提供 <c>XPathExpression</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="expression">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit XPathExpression(String expression)
            : text(std::move(expression))
        {}

    public:
        /// <summary>提供 <c>XPathExpression</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XPathExpression() = default;

        /// <summary>提供 <c>Compile</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="expression">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static XPathExpression Compile(const String& expression)
        {
            return XPathExpression(expression);
        }

        /// <summary>提供 <c>Expression</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Expression() const noexcept
        {
            return text;
        }
    };

    namespace Implementation
    {
        /// <summary>类型 <c>XPathAxis</c>：职责与用法见下列公开成员。</summary>
        enum class XPathAxis : UInt8
        {
            /// <summary>枚举值 <c>Child</c>。</summary>
            Child,
            /// <summary>枚举值 <c>Attribute</c>。</summary>
            Attribute,
            /// <summary>枚举值 <c>Self</c>。</summary>
            Self,
            /// <summary>枚举值 <c>Parent</c>。</summary>
            Parent,
            /// <summary>枚举值 <c>Text</c>。</summary>
            Text,
            /// <summary>枚举值 <c>Node</c>。</summary>
            Node
        };

        /// <summary>类型 <c>XPathStep</c>：职责与用法见下列公开成员。</summary>
        struct XPathStep
        {
            bool Descendant;          ///< 该步前是否带 "//"
            /// <summary>保存 <c>Axis</c> 的状态；类型与取值范围见声明。</summary>
            XPathAxis Axis;
            String Test;              ///< 名称或 "*"；Text/Node 轴忽略
            /// <summary>保存 <c>Predicates</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<String> Predicates;

            /// <summary>提供 <c>XPathStep</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            XPathStep() noexcept
                : Descendant(false)
                , Axis(XPathAxis::Child)
            {}
        };

        /// <summary>执行 <c>TrimCopy</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline String TrimCopy(const String& text)
        {
            return text.Trim();
        }

        /// <summary>判断 <c>IsAllDigits</c> 描述的条件是否成立。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        inline bool IsAllDigits(const String& text)
        {
            if (text.IsEmpty())
            {
                return false;
            }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9')
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>从输入构造或解析出 <c>ParseInt64</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline Int64 ParseInt64(const String& text)
        {
            Int64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9')
                {
                    break;
                }
                value = value * 10 + (text[i] - '0');
            }
            return value;
        }

        /// <summary>去掉谓词里的引号："'v'" → "v"</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline String Unquote(const String& text)
        {
            String trimmed = TrimCopy(text);
            if (trimmed.Length() >= 2 &&
                ((trimmed[0] == '\'' && trimmed[trimmed.Length() - 1] == '\'') ||
                 (trimmed[0] == '"' && trimmed[trimmed.Length() - 1] == '"')))
            {
                return trimmed.SubString(1, trimmed.Length() - 2);
            }
            return trimmed;
        }

        /// <summary>拆分路径为若干步；返回 false 表示语法非法</summary>
        inline bool ParseXPath(const String& expression, Collections::List<XPathStep>& steps,
                               bool& absolute)
        {
            steps.Clear();
            steps.Reserve(expression.Length());
            absolute = false;

            String path = TrimCopy(expression);
            if (path.IsEmpty())
            {
                return false;
            }
            if (path == String("."))
            {
                XPathStep step;
                step.Axis = XPathAxis::Self;
                step.Test = String("*");
                steps.PushBack(step);
                return true;
            }

            SizeType index = 0;
            if (path.Length() >= 2 && path[0] == '/' && path[1] == '/')
            {
                absolute = true;
                XPathStep first;
                first.Descendant = true;
                first.Axis = XPathAxis::Self;
                first.Test = String("*");
                steps.PushBack(first);
                index = 2;
            }
            else if (path[0] == '/')
            {
                absolute = true;
                index = 1;
            }

            while (index < path.Length())
            {
                XPathStep step;
                if (index + 1 < path.Length() && path[index] == '/' && path[index + 1] == '/')
                {
                    step.Descendant = true;
                    index += 2;
                }
                else if (path[index] == '/')
                {
                    ++index;
                    continue;
                }

                // ---- 读取一步（直到下一个未加括号的 '/'）----
                SizeType start = index;
                Int32 bracketDepth = 0;
                char quote = '\0';
                while (index < path.Length())
                {
                    char character = path[index];
                    if (quote != '\0')
                    {
                        if (character == quote)
                        {
                            quote = '\0';
                        }
                    }
                    else if (character == '\'' || character == '"')
                    {
                        quote = character;
                    }
                    else if (character == '[')
                    {
                        ++bracketDepth;
                    }
                    else if (character == ']')
                    {
                        --bracketDepth;
                    }
                    else if (character == '/' && bracketDepth == 0)
                    {
                        break;
                    }
                    ++index;
                }

                String segment = path.SubString(start, index - start);
                if (segment.IsEmpty())
                {
                    continue;
                }

                // ---- 谓词 ----
                SizeType bracket = segment.IndexOf('[');
                String head = bracket == InvalidIndex ? segment : segment.SubString(0, bracket);
                if (bracket != InvalidIndex)
                {
                    SizeType cursor = bracket;
                    while (cursor < segment.Length())
                    {
                        if (segment[cursor] != '[')
                        {
                            ++cursor;
                            continue;
                        }
                        Int32 depth = 1;
                        SizeType begin = cursor + 1;
                        SizeType end = begin;
                        char innerQuote = '\0';
                        while (end < segment.Length() && depth > 0)
                        {
                            char character = segment[end];
                            if (innerQuote != '\0')
                            {
                                if (character == innerQuote)
                                {
                                    innerQuote = '\0';
                                }
                            }
                            else if (character == '\'' || character == '"')
                            {
                                innerQuote = character;
                            }
                            else if (character == '[')
                            {
                                ++depth;
                            }
                            else if (character == ']')
                            {
                                --depth;
                            }
                            ++end;
                        }
                        if (depth != 0)
                        {
                            return false;
                        }
                        step.Predicates.PushBack(segment.SubString(begin, end - begin - 1));
                        cursor = end;
                    }
                }

                head = TrimCopy(head);
                if (head.IsEmpty())
                {
                    return false;
                }

                if (head[0] == '@')
                {
                    step.Axis = XPathAxis::Attribute;
                    step.Test = head.SubString(1);
                }
                else if (head == String("."))
                {
                    step.Axis = XPathAxis::Self;
                    step.Test = String("*");
                }
                else if (head == String(".."))
                {
                    step.Axis = XPathAxis::Parent;
                    step.Test = String("*");
                }
                else if (head == String("text()"))
                {
                    step.Axis = XPathAxis::Text;
                }
                else if (head == String("node()"))
                {
                    step.Axis = XPathAxis::Node;
                }
                else
                {
                    step.Axis = XPathAxis::Child;
                    step.Test = head;
                    // 允许 "text()" 之外的函数写法出现在名称位置（例如 "a[1]" 已剥离）
                }
                steps.PushBack(step);
            }

            return !steps.IsEmpty();
        }

        /// <summary>执行 <c>NameMatches</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <param name="test">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline bool NameMatches(const XmlNode* node, const String& test)
        {
            if (test.IsEmpty() || test == String("*"))
            {
                return true;
            }
            return node->Name() == test;
        }

        /// <summary>执行 <c>CollectSubtree</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void CollectSubtree(XmlNode* node, Collections::List<XmlNode*>& output)
        {
            output.PushBack(node);
            for (XmlNode* child : node->ChildNodes())
            {
                if (child != nullptr)
                {
                    CollectSubtree(child, output);
                }
            }
        }

        /// <summary>求值一个谓词：position / size 为该步在当前上下文节点下的序号与总数</summary>
        inline bool EvaluatePredicate(const XmlNode* node, const String& predicate,
                                      SizeType position, SizeType size)
        {
            String text = TrimCopy(predicate);
            if (text.IsEmpty())
            {
                return true;
            }
            if (IsAllDigits(text))
            {
                return static_cast<Int64>(position) == ParseInt64(text);
            }
            if (text == String("last()"))
            {
                return position == size;
            }

            // position()=n
            if (text.StartsWith(String("position()")))
            {
                SizeType equals = text.IndexOf('=');
                if (equals == InvalidIndex)
                {
                    return false;
                }
                return static_cast<Int64>(position) == ParseInt64(TrimCopy(text.SubString(equals + 1)));
            }

            // contains(@a,'x') / starts-with(@a,'x')
            if (text.StartsWith(String("contains(")) || text.StartsWith(String("starts-with(")))
            {
                bool isContains = text.StartsWith(String("contains("));
                SizeType comma = text.IndexOf(',');
                if (comma == InvalidIndex)
                {
                    return false;
                }
                String attributePart = TrimCopy(text.SubString(text.IndexOf('(') + 1,
                                                               comma - text.IndexOf('(') - 1));
                String needle = Unquote(text.SubString(comma + 1,
                                                       text.Length() - comma - 2));
                if (attributePart.IsEmpty() || attributePart[0] != '@')
                {
                    return false;
                }
                if (node->NodeType() != XmlNodeType::Element)
                {
                    return false;
                }
                const XmlElement* element = static_cast<const XmlElement*>(node);
                String value = element->GetAttribute(attributePart.SubString(1));
                if (value.IsEmpty())
                {
                    return false;
                }
                return isContains ? value.Contains(needle) : value.StartsWith(needle);
            }

            SizeType equals = text.IndexOf('=');
            if (equals != InvalidIndex)
            {
                bool negate = equals > 0 && text[equals - 1] == '!';
                SizeType valueStart = equals + 1;
                String left = TrimCopy(text.SubString(0, negate ? equals - 1 : equals));
                String right = Unquote(text.SubString(valueStart));
                bool matched = false;

                if (!left.IsEmpty() && left[0] == '@')
                {
                    if (node->NodeType() == XmlNodeType::Element)
                    {
                        const XmlElement* element = static_cast<const XmlElement*>(node);
                        matched = element->GetAttribute(left.SubString(1)) == right;
                    }
                    else if (node->NodeType() == XmlNodeType::Attribute)
                    {
                        matched = node->Name() == left.SubString(1) && node->Value() == right;
                    }
                }
                else if (left == String("name()"))
                {
                    matched = node->Name() == right;
                }
                else if (left == String("text()"))
                {
                    matched = node->InnerText() == right;
                }
                else
                {
                    // [child='v']：按"存在同名子元素且文本相等"解释
                    for (XmlNode* child : node->ChildNodes())
                    {
                        if (child != nullptr && child->Name() == left &&
                            child->InnerText() == right)
                        {
                            matched = true;
                            break;
                        }
                    }
                }
                return negate ? !matched : matched;
            }

            // [@attr]：属性存在
            if (text[0] == '@')
            {
                if (node->NodeType() != XmlNodeType::Element)
                {
                    return false;
                }
                return static_cast<const XmlElement*>(node)->HasAttribute(text.SubString(1));
            }

            // 其它表达式保守处理为"不匹配"
            return false;
        }
    }  // namespace Implementation

    // ========================================================================
    //  XPath
    // ========================================================================
    /// <summary>类型 <c>XPath</c>：职责与用法见下列公开成员。</summary>
    class XPath
    {
    public:
        /// <summary>在 context 节点上求值，返回节点集合</summary>
        /// <param name="context">其类型与用途由方法签名决定。</param>
        /// <param name="expression">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static XPathNodeIterator Select(XmlNode* context, const String& expression)
        {
            Collections::List<XmlNode*> results;
            if (context == nullptr)
            {
                return XPathNodeIterator(results);
            }

            Collections::List<Implementation::XPathStep> steps;
            bool absolute = false;
            if (!Implementation::ParseXPath(expression, steps, absolute))
            {
                return XPathNodeIterator(results);
            }

            Collections::List<XmlNode*> current;
            if (absolute)
            {
                XmlNode* start = context->NodeType() == XmlNodeType::Document
                                     ? context
                                     : context->OwnerDocument();
                current.PushBack(start == nullptr ? context : start);
            }
            else
            {
                current.PushBack(context);
            }

            for (const Implementation::XPathStep& step : steps)
            {
                Collections::List<XmlNode*> next;
                // 每步先在"当前集合"里展开；谓词按每个上下文节点分别求值
                Collections::List<XmlNode*> contexts;
                for (XmlNode* node : current)
                {
                    if (node == nullptr)
                    {
                        continue;
                    }
                    if (step.Descendant)
                    {
                        Implementation::CollectSubtree(node, contexts);
                    }
                    else
                    {
                        contexts.PushBack(node);
                    }
                }

                for (XmlNode* node : contexts)
                {
                    Collections::List<XmlNode*> candidates;
                    switch (step.Axis)
                    {
                    case Implementation::XPathAxis::Child:
                        for (XmlNode* child : node->ChildNodes())
                        {
                            if (child != nullptr && child->NodeType() == XmlNodeType::Element &&
                                Implementation::NameMatches(child, step.Test))
                            {
                                candidates.PushBack(child);
                            }
                        }
                        break;
                    case Implementation::XPathAxis::Attribute:
                        if (node->NodeType() == XmlNodeType::Element)
                        {
                            for (XmlAttribute* attribute : static_cast<XmlElement*>(node)->Attributes())
                            {
                                if (attribute != nullptr &&
                                    Implementation::NameMatches(attribute, step.Test))
                                {
                                    candidates.PushBack(attribute);
                                }
                            }
                        }
                        break;
                    case Implementation::XPathAxis::Self:
                        if (Implementation::NameMatches(node, step.Test))
                        {
                            candidates.PushBack(node);
                        }
                        break;
                    case Implementation::XPathAxis::Parent:
                        if (node->ParentNode() != nullptr)
                        {
                            candidates.PushBack(node->ParentNode());
                        }
                        break;
                    case Implementation::XPathAxis::Text:
                        for (XmlNode* child : node->ChildNodes())
                        {
                            if (child != nullptr && child->NodeType() == XmlNodeType::Text)
                            {
                                candidates.PushBack(child);
                            }
                        }
                        break;
                    case Implementation::XPathAxis::Node:
                        for (XmlNode* child : node->ChildNodes())
                        {
                            if (child != nullptr)
                            {
                                candidates.PushBack(child);
                            }
                        }
                        break;
                    }

                    // 依次应用谓词
                    for (const String& predicate : step.Predicates)
                    {
                        Collections::List<XmlNode*> filtered;
                        SizeType size = candidates.Count();
                        for (SizeType i = 0; i < size; ++i)
                        {
                            if (Implementation::EvaluatePredicate(candidates[i], predicate, i + 1, size))
                            {
                                filtered.PushBack(candidates[i]);
                            }
                        }
                        candidates = filtered;
                    }

                    for (XmlNode* candidate : candidates)
                    {
                        next.PushBack(candidate);
                    }
                }

                current = next;
                if (current.IsEmpty())
                {
                    break;
                }
            }

            return XPathNodeIterator(current);
        }

        /// <summary>提供 <c>SelectSingleNode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="context">其类型与用途由方法签名决定。</param>
        /// <param name="expression">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static XmlNode* SelectSingleNode(XmlNode* context, const String& expression)
        {
            return Select(context, expression).First();
        }

        /// <summary>第一个结果的文本值</summary>
        /// <param name="context">其类型与用途由方法签名决定。</param>
        /// <param name="expression">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String SelectValue(XmlNode* context, const String& expression)
        {
            XmlNode* node = SelectSingleNode(context, expression);
            return node == nullptr ? String() : node->InnerText();
        }

        /// <summary>函数 <c>SelectList</c>：按参数完成对应操作。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <param name="expression">输入参数 <c>expression</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Collections::List<XmlNode*> SelectList(XmlNode* context,
                                                                    const String& expression)
        {
            return Select(context, expression).Nodes();
        }
    };

    // ========================================================================
    //  XmlElement 上的便捷方法（声明在 XmlNode.h）
    // ========================================================================
    /// <summary>函数 <c>SelectNodes</c>：按参数完成对应操作。</summary>
    /// <param name="xpath">输入参数 <c>xpath</c>。</param>
    /// <returns>操作结果。</returns>
    inline Collections::List<XmlNode*> XmlElement::SelectNodes(const String& xpath) const
    {
        return XPath::SelectList(const_cast<XmlElement*>(this), xpath);
    }

    /// <summary>函数 <c>SelectSingleNode</c>：按参数完成对应操作。</summary>
    /// <param name="xpath">输入参数 <c>xpath</c>。</param>
    /// <returns>操作结果。</returns>
    inline XmlNode* XmlElement::SelectSingleNode(const String& xpath) const
    {
        return XPath::SelectSingleNode(const_cast<XmlElement*>(this), xpath);
    }
}  // namespace ASL::Xml
