#pragma once

// ============================================================================
//  ASL/Xml/Xsl/XslCompiledTransform.h
//  XSLT 1.0 子集 —— 对应 System.Xml.Xsl.XslCompiledTransform
//
//  支持范围
//  --------------------------------------------------------------------------
//  * 模板：`xsl:template match="..."`，匹配模式支持 `/`、元素名、`*`、`@attr`、
//    `text()`、`node()`、`foo/bar` 路径
//  * 指令：`xsl:apply-templates`、`xsl:call-template`、`xsl:apply-imports`、
//    `xsl:value-of`、`xsl:for-each`、`xsl:if`、`xsl:choose / when / otherwise`、
//    `xsl:text`、`xsl:copy-of`、`xsl:comment`、`xsl:attribute`、
//    `xsl:variable`、`xsl:param`、`xsl:with-param`、`xsl:sort`
//  * 字面结果元素（属性值模板 `{expr}`）、`xsl:output method="text|xml|html"`
//  * XPath 子集：
//      - 轴：child / attribute / self / parent / descendant / descendant-or-self
//      - 节点测试：名字、`*`、`@*`、`text()`、`node()`、`.`、`..`
//      - 谓词：`[n]`、`[last()]`、`[@a]`、`[@a='v']`、`[child]`
//      - 函数：count / name / string-length / normalize-space / concat /
//        contains / starts-with / substring / not / number / last / position
//      - 变量引用：`$name`
//      - 逻辑：`and` / `or`，比较：`= != < <= > >=`
//
//  不支持（显式说明）
//  --------------------------------------------------------------------------
//  * 命名空间感知（匹配按 local name）
//  * HTML 输出的特殊规则（本实现把 html 当 xml 处理）
//  * 变量作用域是"向后可见"的简化实现（不是完整的 XSLT 作用域规则）
//  * `xsl:key` 的 `key()` 只在路径开头生效（`key('k','v')/child` 这种组合不支持）
//  * `xsl:include` / `xsl:import` 的 href 按文件路径解析（不解析 xml:base）
//
//  用法
//  --------------------------------------------------------------------------
//      Xml::Xsl::XslCompiledTransform transform;
//      transform.Load(stylesheetXml);
//      String result = transform.Transform(document);
// ============================================================================

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../Runtime/Convert.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "../XmlNode.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <utility>

namespace ASL::Xml::Xsl
{
    /// <summary>类型 <c>XslTransformException</c>：职责与用法见下列公开成员。</summary>
    class XslTransformException : public Runtime::SystemException
    {
    public:
        /// <summary>提供 <c>XslTransformException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XslTransformException() noexcept
            : Runtime::SystemException(String("XSLT transform error"))
        {}

        /// <summary>提供 <c>XslTransformException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit XslTransformException(String text) noexcept
            : Runtime::SystemException(std::move(text))
        {}
    };

    namespace Implementation
    {
        /// <summary>执行 <c>TrimCopy</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String TrimCopy(const String& text)
        {
            return text.Trim();
        }

        /// <summary>判断 <c>IsWhitespaceOnly</c> 描述的条件是否成立。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] inline bool IsWhitespaceOnly(const String& text)
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char value = text[i];
                if (value != ' ' && value != '\t' && value != '\r' && value != '\n')
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>执行 <c>EscapeText</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String EscapeText(const String& text)
        {
            StringBuilder builder;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                switch (text[i])
                {
                case '&':  builder.Append("&amp;"); break;
                case '<':  builder.Append("&lt;"); break;
                case '>':  builder.Append("&gt;"); break;
                default:   builder.Append(text[i]); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>执行 <c>EscapeAttribute</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String EscapeAttribute(const String& text)
        {
            StringBuilder builder;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                switch (text[i])
                {
                case '&':  builder.Append("&amp;"); break;
                case '<':  builder.Append("&lt;"); break;
                case '>':  builder.Append("&gt;"); break;
                case '"':  builder.Append("&quot;"); break;
                default:   builder.Append(text[i]); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>判断 <c>IsIdentifierText</c> 描述的条件是否成立。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] inline bool IsIdentifierText(const String& text)
        {
            if (text.IsEmpty())
            {
                return false;
            }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char value = text[i];
                const bool valid = (value >= 'a' && value <= 'z') ||
                                   (value >= 'A' && value <= 'Z') ||
                                   (value >= '0' && value <= '9') || value == '_' || value == '-' ||
                                   value == ':';
                if (!valid)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>xsl:key 的定义（match 用模板匹配的同一套规则）</summary>
        struct KeyDefinition
        {
            /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
            String name;
            /// <summary>保存 <c>match</c> 的状态；类型与取值范围见声明。</summary>
            String match;
            /// <summary>保存 <c>use</c> 的状态；类型与取值范围见声明。</summary>
            String use;
        };

        // ====================================================================
        //  XPath 子集
        // ====================================================================
        /// <summary>类型 <c>XPathLite</c>：职责与用法见下列公开成员。</summary>
        class XPathLite
        {
        public:
            /// <summary>别名 <c>NodeSet</c>：等价于声明中的目标类型。</summary>
            using NodeSet = Collections::List<const XmlNode*>;

            /// <summary>当前转换的 xsl:key 定义与文档根（Transform 期间设置）</summary>
            static inline thread_local const Collections::List<KeyDefinition>* keyDefinitions = nullptr;
            /// <summary>保存 <c>keyDocumentRoot</c> 的状态；类型与取值范围见声明。</summary>
            static inline thread_local const XmlNode* keyDocumentRoot = nullptr;

            /// <summary>函数 <c>SetKeys</c>：按参数完成对应操作。</summary>
            /// <param name="definitions">输入参数 <c>definitions</c>。</param>
            /// <param name="documentRoot">输入参数 <c>documentRoot</c>。</param>
            /// <returns>操作结果。</returns>
            static void SetKeys(const Collections::List<KeyDefinition>* definitions,
                                const XmlNode* documentRoot) noexcept
            {
                keyDefinitions = definitions;
                keyDocumentRoot = documentRoot;
            }

            /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            static void ClearKeys() noexcept
            {
                keyDefinitions = nullptr;
                keyDocumentRoot = nullptr;
            }

            /// <summary>变量绑定（后进先出；快照回滚用于作用域）</summary>
            class Bindings
            {
            public:
                /// <summary>设置 <c>Set</c> 对应的值；校验与副作用见实现。</summary>
                /// <param name="name">名称标识。</param>
                /// <param name="value">要写入、比较或匹配的值。</param>
                /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
                void Set(const String& name, const String& value)
                {
                    entries.PushBack(Pair<String, String>(name, value));
                }

                /// <summary>提供 <c>Snapshot</c> 相关的功能；具体语义见实现。</summary>
                /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
                [[nodiscard]] SizeType Snapshot() const noexcept { return entries.Count(); }

                /// <summary>提供 <c>Restore</c> 相关的功能；具体语义见实现。</summary>
                /// <param name="snapshot">其类型与用途由方法签名决定。</param>
                /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
                void Restore(SizeType snapshot)
                {
                    while (entries.Count() > snapshot)
                    {
                        entries.PopBack();
                    }
                }

                /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
                /// <param name="name">名称标识。</param>
                /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
                [[nodiscard]] const String* Find(const String& name) const
                {
                    for (SizeType i = entries.Count(); i > 0; --i)
                    {
                        if (entries[i - 1].First.CompareTo(name) == 0)
                        {
                            return &entries[i - 1].Second;
                        }
                    }
                    return nullptr;
                }

            private:
                /// <summary>保存 <c>entries</c> 的状态；类型与取值范围见声明。</summary>
                Collections::List<Pair<String, String>> entries;
            };

            // ---- 选择 ------------------------------------------------------
            /// <summary>函数 <c>Select</c>：按参数完成对应操作。</summary>
            /// <param name="context">输入参数 <c>context</c>。</param>
            /// <param name="expression">输入参数 <c>expression</c>。</param>
            /// <param name="bindings">输入参数 <c>bindings</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static NodeSet Select(const XmlNode* context, const String& expression,
                                                const Bindings* bindings = nullptr)
            {
                NodeSet result;
                const String path = TrimCopy(expression);
                if (path.IsEmpty() || context == nullptr)
                {
                    return result;
                }
                if (path.CompareTo(String(".")) == 0)
                {
                    result.PushBack(context);
                    return result;
                }
                if (path.StartsWith(String("key(")))
                {
                    return EvaluateKey(context, path);
                }
                if (path.CompareTo(String("/")) == 0)
                {
                    AddDocumentNode(context, result);
                    return result;
                }

                NodeSet current;
                SizeType start = 0;
                if (path[0] == '/')
                {
                    AddDocumentNode(context, current);
                    start = 1;
                }
                else
                {
                    current.PushBack(context);
                }

                const Collections::List<String> steps =
                    SplitTopLevel(path.SubString(start, path.Length() - start), '/');
                for (SizeType i = 0; i < steps.Count(); ++i)
                {
                    const String step = TrimCopy(steps[i]);
                    if (step.IsEmpty())
                    {
                        continue;
                    }
                    current = ApplyStep(current, step, bindings);
                }
                return current;
            }

            /// <summary>节点集的字符串值（拼接各节点文本）</summary>
            /// <param name="nodes">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static String StringValue(const NodeSet& nodes)
            {
                StringBuilder builder;
                for (SizeType i = 0; i < nodes.Count(); ++i)
                {
                    builder.Append(NodeText(nodes[i]));
                }
                return builder.ToStringMove();
            }

            // ---- 求值 ------------------------------------------------------
            /// <summary>函数 <c>Evaluate</c>：按参数完成对应操作。</summary>
            /// <param name="context">输入参数 <c>context</c>。</param>
            /// <param name="expression">输入参数 <c>expression</c>。</param>
            /// <param name="bindings">输入参数 <c>bindings</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static String Evaluate(const XmlNode* context, const String& expression,
                                                 const Bindings* bindings = nullptr)
            {
                const String text = TrimCopy(expression);
                if (text.IsEmpty())
                {
                    return String();
                }
                if (text[0] == '$')
                {
                    const String name = TrimCopy(text.SubString(1, text.Length() - 1));
                    const String* value = bindings != nullptr ? bindings->Find(name) : nullptr;
                    return value != nullptr ? *value : String();
                }
                if (text.Length() >= 2 && (text[0] == '\'' || text[0] == '"') &&
                    text[text.Length() - 1] == text[0])
                {
                    return text.SubString(1, text.Length() - 2);
                }
                double numeric = 0.0;
                if (TryNumber(text, numeric))
                {
                    return text;
                }
                if (IsFunctionCall(text))
                {
                    const SizeType open = text.IndexOf('(');
                    const String name = TrimCopy(text.SubString(0, open));
                    const String arguments = text.SubString(open + 1, text.Length() - open - 2);
                    return CallFunction(context, name, SplitTopLevel(arguments, ','), bindings);
                }
                return StringValue(Select(context, text, bindings));
            }

            /// <summary>test 属性求值</summary>
            [[nodiscard]] static bool Test(const XmlNode* context, const String& expression,
                                           const Bindings* bindings = nullptr)
            {
                const String text = TrimCopy(expression);
                if (text.IsEmpty())
                {
                    return false;
                }

                SizeType position = FindTopLevelWord(text, " or ");
                if (position != InvalidIndex)
                {
                    return Test(context, text.SubString(0, position), bindings) ||
                           Test(context, text.SubString(position + 4, text.Length() - position - 4),
                                bindings);
                }
                position = FindTopLevelWord(text, " and ");
                if (position != InvalidIndex)
                {
                    return Test(context, text.SubString(0, position), bindings) &&
                           Test(context, text.SubString(position + 5, text.Length() - position - 5),
                                bindings);
                }

                if (text.StartsWith(String("not(")) && text[text.Length() - 1] == ')')
                {
                    return !Test(context, text.SubString(4, text.Length() - 5), bindings);
                }

                SizeType operatorIndex = InvalidIndex;
                SizeType operatorLength = 0;
                if (FindComparison(text, operatorIndex, operatorLength))
                {
                    const String left = TrimCopy(text.SubString(0, operatorIndex));
                    const String right = TrimCopy(text.SubString(operatorIndex + operatorLength,
                                                                 text.Length() - operatorIndex -
                                                                     operatorLength));
                    const String operation = text.SubString(operatorIndex, operatorLength);
                    const String leftValue = Evaluate(context, left, bindings);
                    const String rightValue = Evaluate(context, right, bindings);

                    if (operation.CompareTo(String("=")) == 0)
                    {
                        return leftValue.CompareTo(rightValue) == 0;
                    }
                    if (operation.CompareTo(String("!=")) == 0)
                    {
                        return leftValue.CompareTo(rightValue) != 0;
                    }

                    double leftNumber = 0.0;
                    double rightNumber = 0.0;
                    const bool numeric = TryNumber(leftValue, leftNumber) &&
                                         TryNumber(rightValue, rightNumber);
                    const int comparison = numeric
                                               ? (leftNumber < rightNumber
                                                      ? -1
                                                      : (leftNumber > rightNumber ? 1 : 0))
                                               : leftValue.CompareTo(rightValue);
                    if (operation.CompareTo(String("<")) == 0) { return comparison < 0; }
                    if (operation.CompareTo(String("<=")) == 0) { return comparison <= 0; }
                    if (operation.CompareTo(String(">")) == 0) { return comparison > 0; }
                    if (operation.CompareTo(String(">=")) == 0) { return comparison >= 0; }
                    return false;
                }

                if (IsFunctionCall(text))
                {
                    const String value = Evaluate(context, text, bindings);
                    return !value.IsEmpty() && value.CompareTo(String("false")) != 0 &&
                           value.CompareTo(String("0")) != 0;
                }
                return !Select(context, text, bindings).IsEmpty();
            }

            /// <summary>节点文本：元素/文档取 InnerText，属性取 Value</summary>
            /// <param name="node">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static String NodeText(const XmlNode* node)
            {
                if (node == nullptr)
                {
                    return String();
                }
                if (node->NodeType() == XmlNodeType::Attribute)
                {
                    return node->Value();
                }
                if (node->NodeType() == XmlNodeType::Text ||
                    node->NodeType() == XmlNodeType::CDATA ||
                    node->NodeType() == XmlNodeType::Comment)
                {
                    return node->Value();
                }
                return node->InnerText();
            }

        private:
            /// <summary>判断 <c>IsFunctionCall</c> 描述的条件是否成立。</summary>
            /// <param name="text">输入文本（UTF-8 编码）。</param>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] static bool IsFunctionCall(const String& text)
            {
                const SizeType open = text.IndexOf('(');
                if (open == InvalidIndex || text[text.Length() - 1] != ')')
                {
                    return false;
                }
                return IsIdentifierText(TrimCopy(text.SubString(0, open)));
            }

            /// <summary>尝试完成 <c>TryNumber</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
            /// <param name="text">输入文本（UTF-8 编码）。</param>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
            [[nodiscard]] static bool TryNumber(const String& text, double& value) noexcept
            {
                if (text.IsEmpty())
                {
                    return false;
                }
                char* end = nullptr;
                const double parsed = std::strtod(text.CStr(), &end);
                if (end == text.CStr() || *end != '\0')
                {
                    return false;
                }
                value = parsed;
                return true;
            }

            /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
            /// <param name="context">其类型与用途由方法签名决定。</param>
            /// <param name="output">输出缓冲；成功时被写入结果。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            static void AddDocumentNode(const XmlNode* context, NodeSet& output)
            {
                const XmlDocument* document = context->OwnerDocument();
                if (document != nullptr)
                {
                    output.PushBack(document);
                }
                else if (context->NodeType() == XmlNodeType::Document)
                {
                    output.PushBack(context);
                }
            }

            /// <summary>在顶层（跳过引号与括号）按分隔符切分</summary>
            [[nodiscard]] static Collections::List<String> SplitTopLevel(const String& text,
                                                                        char separator)
            {
                Collections::List<String> parts;
                bool inSingle = false;
                bool inDouble = false;
                Int32 depth = 0;
                SizeType start = 0;
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    const char value = text[i];
                    if (value == '\'' && !inDouble) { inSingle = !inSingle; continue; }
                    if (value == '"' && !inSingle) { inDouble = !inDouble; continue; }
                    if (inSingle || inDouble) { continue; }
                    if (value == '(' || value == '[') { ++depth; continue; }
                    if (value == ')' || value == ']') { --depth; continue; }
                    if (depth == 0 && value == separator)
                    {
                        parts.PushBack(text.SubString(start, i - start));
                        start = i + 1;
                    }
                }
                parts.PushBack(text.SubString(start, text.Length() - start));
                return parts;
            }

            /// <summary>查找顶层关键字（包含两侧空白的完整匹配）</summary>
            /// <param name="text">输入文本（UTF-8 编码）。</param>
            /// <param name="word">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static SizeType FindTopLevelWord(const String& text, const char* word)
            {
                const SizeType length = std::strlen(word);
                if (text.Length() < length)
                {
                    return InvalidIndex;
                }
                bool inSingle = false;
                bool inDouble = false;
                Int32 depth = 0;
                for (SizeType i = 0; i + length <= text.Length(); ++i)
                {
                    const char value = text[i];
                    if (value == '\'' && !inDouble) { inSingle = !inSingle; continue; }
                    if (value == '"' && !inSingle) { inDouble = !inDouble; continue; }
                    if (inSingle || inDouble) { continue; }
                    if (value == '(' || value == '[') { ++depth; continue; }
                    if (value == ')' || value == ']') { --depth; continue; }
                    if (depth != 0)
                    {
                        continue;
                    }
                    bool matched = true;
                    for (SizeType c = 0; c < length; ++c)
                    {
                        if (text[i + c] != word[c])
                        {
                            matched = false;
                            break;
                        }
                    }
                    if (matched)
                    {
                        return i;
                    }
                }
                return InvalidIndex;
            }

            /// <summary>找到顶层比较运算符（跳过引号与括号内部）</summary>
            [[nodiscard]] static bool FindComparison(const String& text, SizeType& index,
                                                     SizeType& length) noexcept
            {
                bool inSingle = false;
                bool inDouble = false;
                Int32 depth = 0;
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    const char value = text[i];
                    if (value == '\'' && !inDouble) { inSingle = !inSingle; continue; }
                    if (value == '"' && !inSingle) { inDouble = !inDouble; continue; }
                    if (inSingle || inDouble) { continue; }
                    if (value == '(' || value == '[') { ++depth; continue; }
                    if (value == ')' || value == ']') { --depth; continue; }
                    if (depth != 0)
                    {
                        continue;
                    }
                    if ((value == '!' || value == '<' || value == '>') && i + 1 < text.Length() &&
                        (text[i + 1] == '=' || (value == '<' && text[i + 1] == '>')))
                    {
                        index = i;
                        length = 2;
                        return true;
                    }
                    if (value == '=' || value == '<' || value == '>')
                    {
                        index = i;
                        length = 1;
                        return true;
                    }
                }
                return false;
            }

            // ---- 函数 ------------------------------------------------------
            [[nodiscard]] static String CallFunction(const XmlNode* context, const String& name,
                                                      const Collections::List<String>& arguments,
                                                      const Bindings* bindings)
            {
                auto argument = [&](SizeType index) -> String
                {
                    return index < arguments.Count() ? Evaluate(context, arguments[index], bindings)
                                                     : String();
                };

                if (name.CompareTo(String("count")) == 0)
                {
                    // count() 的参数是路径表达式：必须按原样再选一次，不能先求值成字符串
                    const NodeSet nodes = Select(context,
                                                 arguments.IsEmpty() ? String() : arguments[0],
                                                 bindings);
                    return Runtime::Convert::ToString(static_cast<Int64>(nodes.Count()));
                }
                if (name.CompareTo(String("name")) == 0)
                {
                    if (arguments.IsEmpty())
                    {
                        return context != nullptr ? context->LocalName() : String();
                    }
                    const NodeSet nodes = Select(context, arguments[0], bindings);
                    return nodes.IsEmpty() ? String() : nodes[0]->LocalName();
                }
                if (name.CompareTo(String("string-length")) == 0)
                {
                    const String value = arguments.IsEmpty() ? StringValue(NodeSet{ context })
                                                             : argument(0);
                    return Runtime::Convert::ToString(static_cast<Int64>(value.Length()));
                }
                if (name.CompareTo(String("normalize-space")) == 0)
                {
                    const String source = arguments.IsEmpty() ? StringValue(NodeSet{ context })
                                                              : argument(0);
                    const String trimmed = TrimCopy(source);
                    StringBuilder builder;
                    bool previousSpace = false;
                    for (SizeType i = 0; i < trimmed.Length(); ++i)
                    {
                        const char value = trimmed[i];
                        if (value == ' ' || value == '\t' || value == '\r' || value == '\n')
                        {
                            if (!previousSpace)
                            {
                                builder.Append(' ');
                                previousSpace = true;
                            }
                            continue;
                        }
                        builder.Append(value);
                        previousSpace = false;
                    }
                    return builder.ToStringMove();
                }
                if (name.CompareTo(String("concat")) == 0)
                {
                    StringBuilder builder;
                    for (SizeType i = 0; i < arguments.Count(); ++i)
                    {
                        builder.Append(argument(i));
                    }
                    return builder.ToStringMove();
                }
                if (name.CompareTo(String("contains")) == 0)
                {
                    return argument(0).Contains(argument(1)) ? String("true") : String("false");
                }
                if (name.CompareTo(String("starts-with")) == 0)
                {
                    return argument(0).StartsWith(argument(1)) ? String("true") : String("false");
                }
                if (name.CompareTo(String("substring")) == 0)
                {
                    const String source = argument(0);
                    double startValue = 1.0;
                    (void)TryNumber(argument(1), startValue);
                    const Int64 startIndex = static_cast<Int64>(startValue);
                    if (startIndex < 1)
                    {
                        return String();
                    }
                    const SizeType begin = static_cast<SizeType>(startIndex - 1);
                    if (begin >= source.Length())
                    {
                        return String();
                    }
                    if (arguments.Count() >= 3)
                    {
                        double lengthValue = 0.0;
                        (void)TryNumber(argument(2), lengthValue);
                        const Int64 count = static_cast<Int64>(lengthValue);
                        if (count <= 0)
                        {
                            return String();
                        }
                        const SizeType available = source.Length() - begin;
                        const SizeType take = static_cast<SizeType>(count) < available
                                              ? static_cast<SizeType>(count)
                                              : available;
                        return source.SubString(begin, take);
                    }
                    return source.SubString(begin, source.Length() - begin);
                }
                if (name.CompareTo(String("number")) == 0)
                {
                    const String value = arguments.IsEmpty() ? StringValue(NodeSet{ context })
                                                             : argument(0);
                    double parsed = 0.0;
                    if (!TryNumber(TrimCopy(value), parsed))
                    {
                        return String("NaN");
                    }
                    return Runtime::Convert::ToString(parsed);
                }
                if (name.CompareTo(String("not")) == 0)
                {
                    return Test(context, arguments.IsEmpty() ? String() : arguments[0], bindings)
                               ? String("false")
                               : String("true");
                }
                if (name.CompareTo(String("translate")) == 0)
                {
                    if (arguments.Count() < 3)
                    {
                        return String();
                    }
                    const String source = argument(0);
                    const String from = argument(1);
                    const String to = argument(2);
                    StringBuilder builder;
                    for (SizeType i = 0; i < source.Length(); ++i)
                    {
                        const char ch = source[i];
                        SizeType mapped = InvalidIndex;
                        for (SizeType k = 0; k < from.Length(); ++k)
                        {
                            if (from[k] == ch)
                            {
                                mapped = k;
                                break;
                            }
                        }
                        if (mapped == InvalidIndex)
                        {
                            builder.Append(ch);
                        }
                        else if (mapped < to.Length())
                        {
                            builder.Append(to[mapped]);
                        }
                    }
                    return builder.ToStringMove();
                }
                if (name.CompareTo(String("substring-before")) == 0 ||
                    name.CompareTo(String("substring-after")) == 0)
                {
                    if (arguments.Count() < 2)
                    {
                        return String();
                    }
                    const String source = argument(0);
                    const String needle = argument(1);
                    if (needle.IsEmpty())
                    {
                        return String();
                    }
                    const SizeType index = source.IndexOf(needle);
                    if (index == InvalidIndex)
                    {
                        return String();
                    }
                    if (name.CompareTo(String("substring-before")) == 0)
                    {
                        return source.SubString(0, index);
                    }
                    return source.SubString(index + needle.Length(),
                                            source.Length() - index - needle.Length());
                }
                if (name.CompareTo(String("sum")) == 0)
                {
                    const NodeSet nodes = Select(context, arguments.IsEmpty() ? String()
                                                                            : arguments[0],
                                                 bindings);
                    double total = 0.0;
                    for (SizeType i = 0; i < nodes.Count(); ++i)
                    {
                        double parsed = 0.0;
                        if (TryNumber(TrimCopy(StringValue(NodeSet{ nodes[i] })), parsed))
                        {
                            total += parsed;
                        }
                    }
                    return Runtime::Convert::ToString(total);
                }
                if (name.CompareTo(String("floor")) == 0 || name.CompareTo(String("ceiling")) == 0 ||
                    name.CompareTo(String("round")) == 0)
                {
                    double parsed = 0.0;
                    if (!TryNumber(TrimCopy(arguments.IsEmpty() ? StringValue(NodeSet{ context })
                                                                : argument(0)),
                                   parsed))
                    {
                        return String("NaN");
                    }
                    double result = parsed;
                    if (name.CompareTo(String("floor")) == 0)
                    {
                        result = std::floor(parsed);
                    }
                    else if (name.CompareTo(String("ceiling")) == 0)
                    {
                        result = std::ceil(parsed);
                    }
                    else
                    {
                        result = std::floor(parsed + 0.5);
                    }
                    return Runtime::Convert::ToString(result);
                }
                if (name.CompareTo(String("string")) == 0)
                {
                    return arguments.IsEmpty() ? StringValue(NodeSet{ context }) : argument(0);
                }
                if (name.CompareTo(String("boolean")) == 0)
                {
                    return Test(context, arguments.IsEmpty() ? String() : arguments[0], bindings)
                               ? String("true")
                               : String("false");
                }
                if (name.CompareTo(String("concat")) == 0)
                {
                    StringBuilder builder;
                    for (SizeType i = 0; i < arguments.Count(); ++i)
                    {
                        builder.Append(argument(i));
                    }
                    return builder.ToStringMove();
                }
                if (name.CompareTo(String("true")) == 0)
                {
                    return String("true");
                }
                if (name.CompareTo(String("false")) == 0)
                {
                    return String("false");
                }
                Runtime::ThrowHelper::Throw<XslTransformException>(String("Unsupported XPath function: ") + name);
            }

            // ---- 轴 --------------------------------------------------------
            /// <summary>提供 <c>CollectDescendants</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="node">其类型与用途由方法签名决定。</param>
            /// <param name="name">名称标识。</param>
            /// <param name="output">输出缓冲；成功时被写入结果。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            static void CollectDescendants(const XmlNode* node, const String& name, NodeSet& output)
            {
                for (XmlNode* child : node->ChildNodes())
                {
                    if (child == nullptr)
                    {
                        continue;
                    }
                    if (child->NodeType() == XmlNodeType::Element &&
                        (name.IsEmpty() || child->LocalName().CompareTo(name) == 0))
                    {
                        output.PushBack(child);
                    }
                    CollectDescendants(child, name, output);
                }
            }

            /// <summary>key('name', 'value')：遍历文档中匹配 match 的节点，比较 use 的值</summary>
            /// <param name="context">其类型与用途由方法签名决定。</param>
            /// <param name="expression">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static NodeSet EvaluateKey(const XmlNode* context, const String& expression)
            {
                NodeSet output;
                if (keyDefinitions == nullptr || keyDocumentRoot == nullptr)
                {
                    return output;
                }
                // 拆参数：key('name','value')
                const SizeType open = expression.IndexOf('(');
                const SizeType close = expression.LastIndexOf(')');
                if (open == InvalidIndex || close == InvalidIndex || close <= open)
                {
                    return output;
                }
                const String inner = expression.SubString(open + 1, close - open - 1);
                Collections::List<String> arguments;
                StringBuilder current;
                char quote = 0;
                for (SizeType i = 0; i < inner.Length(); ++i)
                {
                    const char ch = inner[i];
                    if (quote != 0)
                    {
                        if (ch == quote)
                        {
                            quote = 0;
                        }
                        else
                        {
                            current.Append(ch);
                        }
                        continue;
                    }
                    if (ch == '\'' || ch == '"')
                    {
                        quote = ch;
                        continue;
                    }
                    if (ch == ',')
                    {
                        arguments.PushBack(TrimCopy(current.ToString()));
                        current = StringBuilder();
                        continue;
                    }
                    current.Append(ch);
                }
                arguments.PushBack(TrimCopy(current.ToString()));
                if (arguments.Count() < 2)
                {
                    return output;
                }

                const KeyDefinition* definition = nullptr;
                for (SizeType i = 0; i < keyDefinitions->Count(); ++i)
                {
                    if ((*keyDefinitions)[i].name.CompareTo(arguments[0]) == 0)
                    {
                        definition = &(*keyDefinitions)[i];
                        break;
                    }
                }
                if (definition == nullptr)
                {
                    return output;
                }

                NodeSet candidates;
                CollectDescendants(keyDocumentRoot, String(), candidates);
                const String wanted = TrimCopy(arguments[1]);
                for (SizeType i = 0; i < candidates.Count(); ++i)
                {
                    const XmlNode* node = candidates[i];
                    if (!definition->match.IsEmpty() && definition->match.CompareTo(String("*")) != 0 &&
                        node->LocalName().CompareTo(definition->match) != 0)
                    {
                        continue;
                    }
                    const String value = TrimCopy(Evaluate(node, definition->use, nullptr));
                    if (value.CompareTo(wanted) == 0)
                    {
                        output.PushBack(node);
                    }
                }
                (void)context;
                return output;
            }

            /// <summary>提供 <c>CollectChildren</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="node">其类型与用途由方法签名决定。</param>
            /// <param name="name">名称标识。</param>
            /// <param name="output">输出缓冲；成功时被写入结果。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            static void CollectChildren(const XmlNode* node, const String& name, NodeSet& output)
            {
                for (XmlNode* child : node->ChildNodes())
                {
                    if (child == nullptr || child->NodeType() != XmlNodeType::Element)
                    {
                        continue;
                    }
                    if (name.IsEmpty() || child->LocalName().CompareTo(name) == 0)
                    {
                        output.PushBack(child);
                    }
                }
            }

            /// <summary>提供 <c>CollectAttributes</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="node">其类型与用途由方法签名决定。</param>
            /// <param name="name">名称标识。</param>
            /// <param name="output">输出缓冲；成功时被写入结果。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            static void CollectAttributes(const XmlNode* node, const String& name, NodeSet& output)
            {
                if (node->NodeType() != XmlNodeType::Element)
                {
                    return;
                }
                const XmlElement* element = static_cast<const XmlElement*>(node);
                for (XmlAttribute* attribute : element->Attributes())
                {
                    if (attribute == nullptr)
                    {
                        continue;
                    }
                    if (name.IsEmpty() || attribute->LocalName().CompareTo(name) == 0)
                    {
                        output.PushBack(attribute);
                    }
                }
            }

            [[nodiscard]] static NodeSet ApplyAxis(const XmlNode* node, const String& axis,
                                                    const String& name)
            {
                NodeSet output;
                if (node == nullptr)
                {
                    return output;
                }
                if (axis.CompareTo(String("self")) == 0)
                {
                    if (name.CompareTo(String("*")) == 0 || name.CompareTo(String("node()")) == 0 ||
                        node->LocalName().CompareTo(name) == 0)
                    {
                        output.PushBack(node);
                    }
                    return output;
                }
                if (axis.CompareTo(String("parent")) == 0)
                {
                    const XmlNode* parent = node->ParentNode();
                    if (parent != nullptr &&
                        (name.CompareTo(String("*")) == 0 || parent->LocalName().CompareTo(name) == 0))
                    {
                        output.PushBack(parent);
                    }
                    return output;
                }
                if (axis.CompareTo(String("attribute")) == 0)
                {
                    CollectAttributes(node, name.CompareTo(String("*")) == 0 ? String() : name,
                                      output);
                    return output;
                }
                if (axis.CompareTo(String("descendant")) == 0)
                {
                    CollectDescendants(node, name.CompareTo(String("*")) == 0 ? String() : name,
                                       output);
                    return output;
                }
                if (axis.CompareTo(String("ancestor")) == 0 ||
                    axis.CompareTo(String("ancestor-or-self")) == 0)
                {
                    if (axis.CompareTo(String("ancestor-or-self")) == 0 &&
                        (name.CompareTo(String("*")) == 0 ||
                         node->LocalName().CompareTo(name) == 0))
                    {
                        output.PushBack(node);
                    }
                    const XmlNode* current = node->ParentNode();
                    while (current != nullptr)
                    {
                        if (current->NodeType() == XmlNodeType::Element &&
                            (name.CompareTo(String("*")) == 0 ||
                             current->LocalName().CompareTo(name) == 0))
                        {
                            output.PushBack(current);
                        }
                        current = current->ParentNode();
                    }
                    return output;
                }
                if (axis.CompareTo(String("following-sibling")) == 0 ||
                    axis.CompareTo(String("preceding-sibling")) == 0)
                {
                    const XmlNode* parent = node->ParentNode();
                    if (parent == nullptr)
                    {
                        return output;
                    }
                    const bool following = axis.CompareTo(String("following-sibling")) == 0;
                    bool seen = false;
                    const Collections::List<XmlNode*>& siblings = parent->ChildNodes();
                    for (SizeType i = 0; i < siblings.Count(); ++i)
                    {
                        const XmlNode* sibling = siblings[i];
                        if (sibling == nullptr)
                        {
                            continue;
                        }
                        if (sibling == node)
                        {
                            seen = true;
                            continue;
                        }
                        if (following != seen)
                        {
                            continue;
                        }
                        if (sibling->NodeType() == XmlNodeType::Element &&
                            (name.CompareTo(String("*")) == 0 ||
                             sibling->LocalName().CompareTo(name) == 0))
                        {
                            output.PushBack(sibling);
                        }
                    }
                    return output;
                }
                if (axis.CompareTo(String("descendant-or-self")) == 0)
                {
                    if (node->NodeType() == XmlNodeType::Element)
                    {
                        output.PushBack(node);
                    }
                    CollectDescendants(node, name.CompareTo(String("*")) == 0 ? String() : name,
                                       output);
                    return output;
                }

                // child（默认）
                if (name.CompareTo(String("text()")) == 0)
                {
                    for (XmlNode* child : node->ChildNodes())
                    {
                        if (child != nullptr && (child->NodeType() == XmlNodeType::Text ||
                                                 child->NodeType() == XmlNodeType::CDATA))
                        {
                            output.PushBack(child);
                        }
                    }
                    return output;
                }
                if (name.CompareTo(String("node()")) == 0)
                {
                    for (XmlNode* child : node->ChildNodes())
                    {
                        if (child != nullptr)
                        {
                            output.PushBack(child);
                        }
                    }
                    return output;
                }
                if (name.CompareTo(String("*")) == 0)
                {
                    CollectChildren(node, String(), output);
                    return output;
                }
                CollectChildren(node, name, output);
                return output;
            }

            static void ApplyPredicate(const NodeSet& input, const String& predicate,
                                       const Bindings* bindings, NodeSet& output)
            {
                const String text = TrimCopy(predicate);
                Int64 numeric = 0;
                bool isNumeric = false;
                if (!text.IsEmpty())
                {
                    char* end = nullptr;
                    const long long parsed = std::strtoll(text.CStr(), &end, 10);
                    if (end != text.CStr() && *end == '\0')
                    {
                        numeric = static_cast<Int64>(parsed);
                        isNumeric = true;
                    }
                }
                const SizeType size = input.Count();
                for (SizeType i = 0; i < size; ++i)
                {
                    const SizeType position = i + 1;
                    bool keep = false;
                    if (isNumeric)
                    {
                        keep = static_cast<Int64>(position) == numeric;
                    }
                    else if (text.CompareTo(String("last()")) == 0)
                    {
                        keep = position == size;
                    }
                    else
                    {
                        keep = Test(input[i], text, bindings);
                    }
                    if (keep)
                    {
                        output.PushBack(input[i]);
                    }
                }
            }

            [[nodiscard]] static NodeSet ApplyStep(const NodeSet& input, const String& rawStep,
                                                   const Bindings* bindings)
            {
                // 分离谓词（支持多个连续谓词）
                String step = rawStep;
                Collections::List<String> predicates;
                SizeType bracket = step.IndexOf('[');
                while (bracket != InvalidIndex)
                {
                    const SizeType close = step.IndexOf(']', bracket + 1);
                    if (close == InvalidIndex)
                    {
                        break;
                    }
                    predicates.PushBack(step.SubString(bracket + 1, close - bracket - 1));
                    step = step.SubString(0, bracket) +
                           step.SubString(close + 1, step.Length() - close - 1);
                    bracket = step.IndexOf('[');
                }
                step = TrimCopy(step);

                String axis = String("child");
                const SizeType colon = step.IndexOf("::");
                if (colon != InvalidIndex)
                {
                    axis = TrimCopy(step.SubString(0, colon));
                    step = TrimCopy(step.SubString(colon + 2, step.Length() - colon - 2));
                }

                NodeSet output;
                for (SizeType i = 0; i < input.Count(); ++i)
                {
                    NodeSet matches;
                    if (step.CompareTo(String(".")) == 0)
                    {
                        matches.PushBack(input[i]);
                    }
                    else if (step.CompareTo(String("..")) == 0)
                    {
                        const XmlNode* parent = input[i]->ParentNode();
                        if (parent != nullptr)
                        {
                            matches.PushBack(parent);
                        }
                    }
                    else if (step.StartsWith(String("@")))
                    {
                        const String name = step.Length() > 1
                                                ? step.SubString(1, step.Length() - 1)
                                                : String("*");
                        CollectAttributes(input[i],
                                          name.CompareTo(String("*")) == 0 ? String() : name,
                                          matches);
                    }
                    else
                    {
                        matches = ApplyAxis(input[i], axis, step);
                    }

                    for (SizeType p = 0; p < predicates.Count(); ++p)
                    {
                        NodeSet filtered;
                        ApplyPredicate(matches, predicates[p], bindings, filtered);
                        matches = std::move(filtered);
                    }
                    for (SizeType m = 0; m < matches.Count(); ++m)
                    {
                        output.PushBack(matches[m]);
                    }
                }
                return output;
            }
        };

        // ====================================================================
        //  样式表指令树
        // ====================================================================
        /// <summary>类型 <c>XslInstruction</c>：职责与用法见下列公开成员。</summary>
        struct XslInstruction
        {
            /// <summary>类型 <c>Kind</c>：职责与用法见下列公开成员。</summary>
            enum class Kind : UInt8
            {
                /// <summary>枚举值 <c>LiteralElement</c>。</summary>
                LiteralElement = 0,
                /// <summary>枚举值 <c>LiteralText</c>。</summary>
                LiteralText,
                /// <summary>枚举值 <c>ValueOf</c>。</summary>
                ValueOf,
                /// <summary>枚举值 <c>ApplyTemplates</c>。</summary>
                ApplyTemplates,
                /// <summary>枚举值 <c>ForEach</c>。</summary>
                ForEach,
                /// <summary>枚举值 <c>If</c>。</summary>
                If,
                /// <summary>枚举值 <c>Choose</c>。</summary>
                Choose,
                /// <summary>枚举值 <c>When</c>。</summary>
                When,
                /// <summary>枚举值 <c>Otherwise</c>。</summary>
                Otherwise,
                /// <summary>枚举值 <c>CopyOf</c>。</summary>
                CopyOf,
                /// <summary>枚举值 <c>Comment</c>。</summary>
                Comment,
                /// <summary>枚举值 <c>Attribute</c>。</summary>
                Attribute,
                /// <summary>枚举值 <c>Variable</c>。</summary>
                Variable,
                /// <summary>枚举值 <c>Param</c>。</summary>
                Param,
                /// <summary>枚举值 <c>Sort</c>。</summary>
                Sort,
                /// <summary>枚举值 <c>CallTemplate</c>。</summary>
                CallTemplate,
                /// <summary>枚举值 <c>ApplyImports</c>。</summary>
                ApplyImports
            };

            /// <summary>保存 <c>kind</c> 的状态；类型与取值范围见声明。</summary>
            Kind kind = Kind::LiteralText;
            String name;          // 字面元素名 / 目标属性名 / 变量名
            /// <summary>字段 <c>test</c>：保存所属类型的状态。</summary>
            String select;        // select / test
            String text;          // 字面文本
            /// <summary>保存 <c>order</c> 的状态；类型与取值范围见声明。</summary>
            String order = String("ascending");
            /// <summary>保存 <c>dataType</c> 的状态；类型与取值范围见声明。</summary>
            String dataType = String("text");
            /// <summary>保存 <c>attributes</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Pair<String, String>> attributes;
            /// <summary>保存 <c>children</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<XslInstruction> children;
            /// <summary>保存 <c>sorts</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<XslInstruction> sorts;
        };

        /// <summary>类型 <c>XslTemplate</c>：职责与用法见下列公开成员。</summary>
        struct XslTemplate
        {
            /// <summary>保存 <c>match</c> 的状态；类型与取值范围见声明。</summary>
            String match;
            /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
            String name;
            /// <summary>保存 <c>body</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<XslInstruction> body;
        };

        /// <summary>把样式表 DOM 解析成指令树</summary>
        class StylesheetParser
        {
        public:
            /// <summary>函数 <c>Parse</c>：按参数完成对应操作。</summary>
            /// <param name="root">输入参数 <c>root</c>。</param>
            /// <param name="outputMethod">输入参数 <c>outputMethod</c>。</param>
            /// <param name="templates">输入参数 <c>templates</c>。</param>
            /// <param name="parameters">输入参数 <c>parameters</c>。</param>
            /// <returns>操作结果。</returns>
            void Parse(const XmlElement& root, String& outputMethod,
                       Collections::List<XslTemplate>& templates,
                       Collections::List<XslInstruction>& parameters)
            {
                outputMethod = String("xml");
                for (XmlNode* node : root.ChildNodes())
                {
                    if (node == nullptr || node->NodeType() != XmlNodeType::Element)
                    {
                        continue;
                    }
                    const XmlElement& element = *static_cast<XmlElement*>(node);
                    if (IsXsl(element, "output"))
                    {
                        const String method = element.GetAttribute(String("method"));
                        if (!method.IsEmpty())
                        {
                            outputMethod = method;
                        }
                    }
                    else if (IsXsl(element, "template"))
                    {
                        XslTemplate compiled;
                        compiled.match = TrimCopy(element.GetAttribute(String("match")));
                        compiled.name = element.GetAttribute(String("name"));
                        ParseBody(element, compiled.body);
                        templates.PushBack(std::move(compiled));
                    }
                    else if (IsXsl(element, "param") || IsXsl(element, "variable"))
                    {
                        XslInstruction parameter;
                        parameter.kind = IsXsl(element, "param")
                                             ? XslInstruction::Kind::Param
                                             : XslInstruction::Kind::Variable;
                        parameter.name = element.GetAttribute(String("name"));
                        parameter.select = element.GetAttribute(String("select"));
                        parameter.text = element.InnerText();
                        parameters.PushBack(std::move(parameter));
                    }
                }
            }

        private:
            /// <summary>判断 <c>IsXsl</c> 描述的条件是否成立。</summary>
            /// <param name="element">其类型与用途由方法签名决定。</param>
            /// <param name="localName">其类型与用途由方法签名决定。</param>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] static bool IsXsl(const XmlElement& element, const char* localName)
            {
                const String& prefix = element.Prefix();
                const bool xslPrefix = prefix.CompareTo(String("xsl")) == 0 ||
                                       prefix.CompareTo(String("xslt")) == 0 ||
                                       prefix.CompareTo(String("xsltransform")) == 0;
                return xslPrefix && element.LocalName().CompareTo(String(localName)) == 0;
            }

            static void ParseSorts(const XmlElement& parent,
                                   Collections::List<XslInstruction>& sorts)
            {
                for (XmlNode* node : parent.ChildNodes())
                {
                    if (node == nullptr || node->NodeType() != XmlNodeType::Element)
                    {
                        continue;
                    }
                    XmlElement& element = *static_cast<XmlElement*>(node);
                    if (!IsXsl(element, "sort"))
                    {
                        continue;
                    }
                    XslInstruction sort;
                    sort.kind = XslInstruction::Kind::Sort;
                    sort.select = element.GetAttribute(String("select"));
                    const String order = element.GetAttribute(String("order"));
                    if (!order.IsEmpty())
                    {
                        sort.order = order;
                    }
                    const String dataType = element.GetAttribute(String("data-type"));
                    if (!dataType.IsEmpty())
                    {
                        sort.dataType = dataType;
                    }
                    sorts.PushBack(std::move(sort));
                }
            }

            /// <summary>从输入构造或解析出 <c>ParseBody</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
            /// <param name="parent">其类型与用途由方法签名决定。</param>
            /// <param name="body">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            static void ParseBody(const XmlElement& parent, Collections::List<XslInstruction>& body)
            {
                for (XmlNode* node : parent.ChildNodes())
                {
                    if (node == nullptr)
                    {
                        continue;
                    }
                    if (node->NodeType() == XmlNodeType::Text ||
                        node->NodeType() == XmlNodeType::CDATA)
                    {
                        if (IsWhitespaceOnly(node->Value()))
                        {
                            continue;
                        }
                        XslInstruction instruction;
                        instruction.kind = XslInstruction::Kind::LiteralText;
                        instruction.text = node->Value();
                        body.PushBack(std::move(instruction));
                        continue;
                    }
                    if (node->NodeType() != XmlNodeType::Element)
                    {
                        continue;
                    }
                    XmlElement& element = *static_cast<XmlElement*>(node);
                    XslInstruction instruction;
                    if (!IsXsl(element, "value-of") && !IsXsl(element, "apply-templates") &&
                        !IsXsl(element, "for-each") && !IsXsl(element, "if") &&
                        !IsXsl(element, "choose") && !IsXsl(element, "when") &&
                        !IsXsl(element, "otherwise") && !IsXsl(element, "text") &&
                        !IsXsl(element, "copy-of") && !IsXsl(element, "comment") &&
                        !IsXsl(element, "attribute") && !IsXsl(element, "variable") &&
                        !IsXsl(element, "param") && !IsXsl(element, "call-template") &&
                        !IsXsl(element, "apply-imports") && !IsXsl(element, "with-param"))
                    {
                        if (element.Prefix().CompareTo(String("xsl")) == 0 ||
                            element.Prefix().CompareTo(String("xslt")) == 0)
                        {
                            // 其它 xsl 指令（key / include / sort …）暂不支持，跳过
                            continue;
                        }
                        instruction.kind = XslInstruction::Kind::LiteralElement;
                        instruction.name = element.LocalName();
                        for (XmlAttribute* attribute : element.Attributes())
                        {
                            if (attribute == nullptr)
                            {
                                continue;
                            }
                            if (attribute->Prefix().CompareTo(String("xmlns")) == 0 ||
                                attribute->LocalName().CompareTo(String("xmlns")) == 0)
                            {
                                continue;
                            }
                            instruction.attributes.PushBack(
                                Pair<String, String>(attribute->LocalName(), attribute->Value()));
                        }
                        ParseBody(element, instruction.children);
                        body.PushBack(std::move(instruction));
                        continue;
                    }

                    if (IsXsl(element, "value-of"))
                    {
                        instruction.kind = XslInstruction::Kind::ValueOf;
                        instruction.select = element.GetAttribute(String("select"));
                    }
                    else if (IsXsl(element, "apply-templates"))
                    {
                        instruction.kind = XslInstruction::Kind::ApplyTemplates;
                        instruction.select = element.GetAttribute(String("select"));
                        ParseSorts(element, instruction.sorts);
                    }
                    else if (IsXsl(element, "for-each"))
                    {
                        instruction.kind = XslInstruction::Kind::ForEach;
                        instruction.select = element.GetAttribute(String("select"));
                        ParseSorts(element, instruction.sorts);
                        ParseBody(element, instruction.children);
                    }
                    else if (IsXsl(element, "if"))
                    {
                        instruction.kind = XslInstruction::Kind::If;
                        instruction.select = element.GetAttribute(String("test"));
                        ParseBody(element, instruction.children);
                    }
                    else if (IsXsl(element, "choose"))
                    {
                        instruction.kind = XslInstruction::Kind::Choose;
                        ParseBody(element, instruction.children);
                    }
                    else if (IsXsl(element, "when"))
                    {
                        instruction.kind = XslInstruction::Kind::When;
                        instruction.select = element.GetAttribute(String("test"));
                        ParseBody(element, instruction.children);
                    }
                    else if (IsXsl(element, "otherwise"))
                    {
                        instruction.kind = XslInstruction::Kind::Otherwise;
                        ParseBody(element, instruction.children);
                    }
                    else if (IsXsl(element, "text"))
                    {
                        instruction.kind = XslInstruction::Kind::LiteralText;
                        instruction.text = element.InnerText();
                    }
                    else if (IsXsl(element, "call-template"))
                    {
                        instruction.kind = XslInstruction::Kind::CallTemplate;
                        instruction.name = element.GetAttribute(String("name"));
                        // 子元素只有 xsl:with-param，解析成 Param 指令
                        ParseBody(element, instruction.children);
                    }
                    else if (IsXsl(element, "apply-imports"))
                    {
                        instruction.kind = XslInstruction::Kind::ApplyImports;
                    }
                    else if (IsXsl(element, "copy-of"))
                    {
                        instruction.kind = XslInstruction::Kind::CopyOf;
                        instruction.select = element.GetAttribute(String("select"));
                    }
                    else if (IsXsl(element, "comment"))
                    {
                        instruction.kind = XslInstruction::Kind::Comment;
                        instruction.text = element.InnerText();
                    }
                    else if (IsXsl(element, "attribute"))
                    {
                        instruction.kind = XslInstruction::Kind::Attribute;
                        instruction.name = element.GetAttribute(String("name"));
                        instruction.select = element.GetAttribute(String("select"));
                        ParseBody(element, instruction.children);
                    }
                    else
                    {
                        instruction.kind = IsXsl(element, "variable")
                                               ? XslInstruction::Kind::Variable
                                               : XslInstruction::Kind::Param;
                        instruction.name = element.GetAttribute(String("name"));
                        instruction.select = element.GetAttribute(String("select"));
                        instruction.text = element.InnerText();
                    }
                    body.PushBack(std::move(instruction));
                }
            }
        };
    }  // namespace Implementation

    namespace Implementation
    {
        class Transformer;
    }

    // ========================================================================
    //  XslCompiledTransform
    // ========================================================================
    /// <summary>类型 <c>XslCompiledTransform</c>：职责与用法见下列公开成员。</summary>
    class XslCompiledTransform
    {
    public:
        /// <summary>提供 <c>XslCompiledTransform</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XslCompiledTransform() = default;

        /// <summary>解析样式表；失败抛 XslTransformException</summary>
        /// <param name="stylesheetXml">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Load(const String& stylesheetXml)
        {
            XmlDocument document;
            // 样式表里的空白有意义（例如 <xsl:text>&#10;</xsl:text>），不能忽略
            XmlReaderSettings settings;
            settings.IgnoreWhitespace = false;
            document.LoadXml(stylesheetXml, settings);

            XmlElement* root = document.DocumentElement();
            if (root == nullptr)
            {
                Runtime::ThrowHelper::Throw<XslTransformException>(String("Stylesheet has no root element."));
            }
            const String& local = root->LocalName();
            if (local.CompareTo(String("stylesheet")) != 0 &&
                local.CompareTo(String("transform")) != 0)
            {
                Runtime::ThrowHelper::Throw<XslTransformException>(
                    String("Root element must be xsl:stylesheet or xsl:transform."));
            }

            templates.Clear();
            parameters.Clear();
            keys.Clear();
            outputMethod = String("xml");
            loaded = false;

            // xsl:include / xsl:import：先递归展开（import 的排在最前，优先级最低）
            AppendForeignStylesheets(*root, fileBaseDirectory, 0);
            CollectKeys(*root);

            Implementation::StylesheetParser parser;
            parser.Parse(*root, outputMethod, templates, parameters);
            loaded = true;
        }

        /// <summary>指定 include / import 的相对路径基准目录（默认当前目录）</summary>
        /// <param name="directory">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetBaseDirectory(const String& directory) { fileBaseDirectory = directory; }

        /// <summary>提供 <c>KeyCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType KeyCount() const noexcept { return keys.Count(); }

        /// <summary>判断 <c>IsLoaded</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsLoaded() const noexcept { return loaded; }
        /// <summary>提供 <c>OutputMethod</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& OutputMethod() const noexcept { return outputMethod; }
        /// <summary>提供 <c>TemplateCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType TemplateCount() const noexcept { return templates.Count(); }
        /// <summary>提供 <c>ParamCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ParamCount() const noexcept { return parameters.Count(); }

        /// <summary>执行转换，返回序列化后的结果</summary>
        /// <param name="input">输入数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Transform(const XmlDocument& input) const;

        /// <summary>提供 <c>TransformToFile</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="input">输入数据。</param>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool TransformToFile(const XmlDocument& input, const String& path) const;

    private:
        friend class Implementation::Transformer;

        /// <summary>保存 <c>templates</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Implementation::XslTemplate> templates;
        /// <summary>保存 <c>parameters</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Implementation::XslInstruction> parameters;
        /// <summary>保存 <c>keys</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Implementation::KeyDefinition> keys;
        /// <summary>保存 <c>outputMethod</c> 的状态；类型与取值范围见声明。</summary>
        String outputMethod;
        /// <summary>保存 <c>fileBaseDirectory</c> 的状态；类型与取值范围见声明。</summary>
        String fileBaseDirectory;
        /// <summary>保存 <c>loaded</c> 的状态；类型与取值范围见声明。</summary>
        bool loaded = false;

        /// <summary>判断 <c>IsXslElement</c> 描述的条件是否成立。</summary>
        /// <param name="element">其类型与用途由方法签名决定。</param>
        /// <param name="localName">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsXslElement(const XmlElement& element, const char* localName)
        {
            const String& prefix = element.Prefix();
            const bool xslPrefix = prefix.CompareTo(String("xsl")) == 0 ||
                                   prefix.CompareTo(String("xslt")) == 0 ||
                                   prefix.CompareTo(String("xsltransform")) == 0;
            return xslPrefix && element.LocalName().CompareTo(String(localName)) == 0;
        }

        /// <summary>提供 <c>CollectKeys</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="root">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CollectKeys(const XmlElement& root)
        {
            for (XmlNode* node : root.ChildNodes())
            {
                if (node == nullptr || node->NodeType() != XmlNodeType::Element)
                {
                    continue;
                }
                XmlElement& element = *static_cast<XmlElement*>(node);
                if (!IsXslElement(element, "key"))
                {
                    continue;
                }
                Implementation::KeyDefinition definition;
                definition.name = element.GetAttribute(String("name"));
                definition.match = element.GetAttribute(String("match"));
                definition.use = element.GetAttribute(String("use"));
                if (!definition.name.IsEmpty())
                {
                    keys.PushBack(definition);
                }
            }
        }

        /// <summary>递归读取 xsl:include / xsl:import 指向的样式表，并把模板追加进来</summary>
        void AppendForeignStylesheets(const XmlElement& root, const String& baseDirectory,
                                      Int32 depth)
        {
            if (depth > 16)
            {
                Runtime::ThrowHelper::Throw<XslTransformException>(String("xsl:include depth limit exceeded."));
            }
            for (XmlNode* node : root.ChildNodes())
            {
                if (node == nullptr || node->NodeType() != XmlNodeType::Element)
                {
                    continue;
                }
                XmlElement& element = *static_cast<XmlElement*>(node);
                const bool included = IsXslElement(element, "include");
                const bool imported = IsXslElement(element, "import");
                if (!included && !imported)
                {
                    continue;
                }
                String href = element.GetAttribute(String("href"));
                if (href.IsEmpty())
                {
                    continue;
                }
                if (!baseDirectory.IsEmpty() && !href.StartsWith(String("/")) &&
                    !(href.Length() > 1 && href[1] == ':'))
                {
                    href = IO::Path::Combine(baseDirectory, href);
                }
                String content;
                if (!IO::File::ReadAllText(href, content))
                {
                    Runtime::ThrowHelper::Throw<XslTransformException>(String("Cannot read stylesheet '") + href +
                                                String("'."));
                }
                XmlDocument includedDocument;
                XmlReaderSettings settings;
                settings.IgnoreWhitespace = false;
                includedDocument.LoadXml(content, settings);
                XmlElement* includedRoot = includedDocument.DocumentElement();
                if (includedRoot == nullptr)
                {
                    continue;
                }
                String directory;
                const SizeType slash = href.LastIndexOf('\\');
                const SizeType forward = href.LastIndexOf('/');
                const SizeType cut = slash == InvalidIndex ? forward
                                                       : (forward == InvalidIndex ? slash
                                                                                  : (slash > forward
                                                                                         ? slash
                                                                                         : forward));
                if (cut != InvalidIndex)
                {
                    directory = href.SubString(0, cut);
                }
                else
                {
                    directory = baseDirectory;
                }
                AppendForeignStylesheets(*includedRoot, directory, depth + 1);

                Collections::List<Implementation::XslTemplate> importedTemplates;
                Collections::List<Implementation::XslInstruction> importedParameters;
                String importedMethod = String("xml");
                Implementation::StylesheetParser parser;
                parser.Parse(*includedRoot, importedMethod, importedTemplates,
                             importedParameters);
                // import 的模板插到最前面（同分时后声明者优先，于是 import 优先级最低）
                if (imported)
                {
                    for (SizeType i = importedTemplates.Count(); i > 0; --i)
                    {
                        templates.Insert(templates.Begin(),
                                         importedTemplates[i - 1]);
                    }
                }
                else
                {
                    for (SizeType i = 0; i < importedTemplates.Count(); ++i)
                    {
                        templates.PushBack(importedTemplates[i]);
                    }
                }
                for (SizeType i = 0; i < importedParameters.Count(); ++i)
                {
                    parameters.PushBack(importedParameters[i]);
                }
            }
        }
    };

    namespace Implementation
    {
        // --------------------------------------------------------------------
        //  执行器
        // --------------------------------------------------------------------
        /// <summary>类型 <c>Transformer</c>：职责与用法见下列公开成员。</summary>
        class Transformer
        {
        public:
            /// <summary>提供 <c>Transformer</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="compiled">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit Transformer(const XslCompiledTransform& compiled)
                : transform(compiled)
            {}

            /// <summary>提供 <c>Run</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="input">输入数据。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String Run(const XmlDocument& input)
            {
                textMethod = transform.outputMethod.CompareTo(String("text")) == 0;
                output.Clear();

                // 顶层 param / variable 作为默认绑定
                for (SizeType i = 0; i < transform.parameters.Count(); ++i)
                {
                    const XslInstruction& parameter = transform.parameters[i];
                    const String value = !parameter.select.IsEmpty()
                                             ? XPathLite::Evaluate(&input, parameter.select, &bindings)
                                             : TrimCopy(parameter.text);
                    bindings.Set(parameter.name, value);
                }

                XPathLite::SetKeys(&transform.keys, &input);
                ApplyTemplate(&input);
                XPathLite::ClearKeys();
                return output.ToStringMove();
            }

        private:
            /// <summary>提供 <c>ApplyTemplate</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="node">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void ApplyTemplate(const XmlNode* node)
            {
                if (node == nullptr)
                {
                    return;
                }
                if (++depth > 256)
                {
                    --depth;
                    Runtime::ThrowHelper::Throw<XslTransformException>(String("Template recursion limit exceeded."));
                }

                const XslTemplate* matched = FindTemplate(node);
                if (matched != nullptr)
                {
                    const SizeType snapshot = bindings.Snapshot();
                    ExecuteBody(matched->body, node);
                    bindings.Restore(snapshot);
                }
                else
                {
                    ApplyDefaultRule(node);
                }
                --depth;
            }

            /// <summary>提供 <c>FindTemplateByName</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="name">名称标识。</param>
            /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
            [[nodiscard]] const XslTemplate* FindTemplateByName(const String& name) const
            {
                for (SizeType i = 0; i < transform.templates.Count(); ++i)
                {
                    if (!transform.templates[i].name.IsEmpty() &&
                        transform.templates[i].name.CompareTo(name) == 0)
                    {
                        return &transform.templates[i];
                    }
                }
                return nullptr;
            }

            /// <summary>apply-imports：取当前模板之前（import 进来的）同分模板</summary>
            /// <param name="node">其类型与用途由方法签名决定。</param>
            /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
            [[nodiscard]] const XslTemplate* FindImportedTemplate(const XmlNode* node) const
            {
                Int32 currentScore = -1;
                SizeType currentIndex = InvalidIndex;
                for (SizeType i = 0; i < transform.templates.Count(); ++i)
                {
                    const Int32 score = MatchScore(transform.templates[i].match, node);
                    if (score > currentScore)
                    {
                        currentScore = score;
                        currentIndex = i;
                    }
                }
                if (currentIndex == InvalidIndex)
                {
                    return nullptr;
                }
                for (SizeType i = 0; i < currentIndex; ++i)
                {
                    if (MatchScore(transform.templates[i].match, node) == currentScore)
                    {
                        return &transform.templates[i];
                    }
                }
                return nullptr;
            }

            /// <summary>提供 <c>FindTemplate</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="node">其类型与用途由方法签名决定。</param>
            /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
            [[nodiscard]] const XslTemplate* FindTemplate(const XmlNode* node) const
            {
                const XslTemplate* best = nullptr;
                Int32 bestScore = -1;
                for (SizeType i = 0; i < transform.templates.Count(); ++i)
                {
                    const XslTemplate& candidate = transform.templates[i];
                    // 只有带 match 的模板参与匹配（命名模板靠 call-template 调用）
                    if (candidate.match.IsEmpty())
                    {
                        continue;
                    }
                    const Int32 score = MatchScore(candidate.match, node);
                    if (score >= bestScore && score >= 0)
                    {
                        bestScore = score;
                        best = &candidate;
                    }
                }
                return bestScore >= 0 ? best : nullptr;
            }

            /// <summary>3 = 精确元素名，2 = 属性/文本匹配，1 = 通配，0 = 根，-1 = 不匹配</summary>
            /// <param name="pattern">其类型与用途由方法签名决定。</param>
            /// <param name="node">其类型与用途由方法签名决定。</param>
            /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
            [[nodiscard]] static Int32 MatchScore(const String& pattern, const XmlNode* node)
            {
                if (pattern.IsEmpty())
                {
                    return -1;
                }
                if (pattern.CompareTo(String("/")) == 0)
                {
                    return node->NodeType() == XmlNodeType::Document ? 0 : -1;
                }
                if (pattern.CompareTo(String("*")) == 0)
                {
                    return node->NodeType() == XmlNodeType::Element ? 1 : -1;
                }
                if (pattern.CompareTo(String("text()")) == 0)
                {
                    return (node->NodeType() == XmlNodeType::Text ||
                            node->NodeType() == XmlNodeType::CDATA)
                               ? 2
                               : -1;
                }
                if (pattern.CompareTo(String("node()")) == 0)
                {
                    return 2;
                }
                if (pattern.StartsWith(String("@")))
                {
                    if (node->NodeType() != XmlNodeType::Attribute)
                    {
                        return -1;
                    }
                    const String name = pattern.SubString(1, pattern.Length() - 1);
                    if (name.CompareTo(String("*")) == 0)
                    {
                        return 1;
                    }
                    return node->LocalName().CompareTo(name) == 0 ? 3 : -1;
                }
                if (node->NodeType() != XmlNodeType::Element)
                {
                    return -1;
                }
                return node->LocalName().CompareTo(pattern) == 0 ? 3 : -1;
            }

            /// <summary>提供 <c>ApplyDefaultRule</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="node">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void ApplyDefaultRule(const XmlNode* node)
            {
                switch (node->NodeType())
                {
                case XmlNodeType::Document:
                case XmlNodeType::Element:
                    for (XmlNode* child : node->ChildNodes())
                    {
                        ApplyTemplate(child);
                    }
                    break;
                case XmlNodeType::Text:
                case XmlNodeType::CDATA:
                    OutputText(node->Value());
                    break;
                case XmlNodeType::Attribute:
                    OutputText(node->Value());
                    break;
                default:
                    break;
                }
            }

            /// <summary>提供 <c>ExecuteBody</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="body">其类型与用途由方法签名决定。</param>
            /// <param name="context">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void ExecuteBody(const Collections::List<XslInstruction>& body, const XmlNode* context)
            {
                for (SizeType i = 0; i < body.Count(); ++i)
                {
                    ExecuteInstruction(body[i], context);
                }
            }

            /// <summary>提供 <c>ExecuteInstruction</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="instruction">其类型与用途由方法签名决定。</param>
            /// <param name="context">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void ExecuteInstruction(const XslInstruction& instruction, const XmlNode* context)
            {
                switch (instruction.kind)
                {
                case XslInstruction::Kind::LiteralText:
                    OutputText(instruction.text);
                    break;

                case XslInstruction::Kind::ValueOf:
                    OutputText(XPathLite::Evaluate(context, instruction.select, &bindings));
                    break;

                case XslInstruction::Kind::Variable:
                case XslInstruction::Kind::Param:
                {
                    // xsl:param 已由调用方的 xsl:with-param 绑定时不覆盖
                    if (instruction.kind == XslInstruction::Kind::Param &&
                        bindings.Find(instruction.name) != nullptr)
                    {
                        break;
                    }
                    const String value =
                        !instruction.select.IsEmpty()
                            ? XPathLite::Evaluate(context, instruction.select, &bindings)
                            : TrimCopy(instruction.text);
                    bindings.Set(instruction.name, value);
                    break;
                }

                case XslInstruction::Kind::ApplyTemplates:
                {
                    const String expression =
                        instruction.select.IsEmpty() ? String("node()") : instruction.select;
                    XPathLite::NodeSet nodes = XPathLite::Select(context, expression, &bindings);
                    ApplySorts(instruction.sorts, nodes);
                    for (SizeType i = 0; i < nodes.Count(); ++i)
                    {
                        ApplyTemplate(nodes[i]);
                    }
                    break;
                }

                case XslInstruction::Kind::ForEach:
                {
                    XPathLite::NodeSet nodes = XPathLite::Select(context, instruction.select, &bindings);
                    ApplySorts(instruction.sorts, nodes);
                    for (SizeType i = 0; i < nodes.Count(); ++i)
                    {
                        const SizeType snapshot = bindings.Snapshot();
                        ExecuteBody(instruction.children, nodes[i]);
                        bindings.Restore(snapshot);
                    }
                    break;
                }

                case XslInstruction::Kind::If:
                    if (XPathLite::Test(context, instruction.select, &bindings))
                    {
                        ExecuteBody(instruction.children, context);
                    }
                    break;

                case XslInstruction::Kind::Choose:
                    ExecuteChoose(instruction, context);
                    break;

                case XslInstruction::Kind::CopyOf:
                {
                    const XPathLite::NodeSet nodes =
                        XPathLite::Select(context, instruction.select, &bindings);
                    for (SizeType i = 0; i < nodes.Count(); ++i)
                    {
                        if (textMethod)
                        {
                            OutputRawText(XPathLite::NodeText(nodes[i]));
                        }
                        else
                        {
                            output.Append(nodes[i]->OuterXml());
                        }
                    }
                    break;
                }

                case XslInstruction::Kind::Comment:
                    if (!textMethod)
                    {
                        output.Append("<!--");
                        output.Append(instruction.text);
                        output.Append("-->");
                    }
                    break;

                case XslInstruction::Kind::Attribute:
                    if (!textMethod)
                    {
                        pendingAttributes.PushBack(Pair<String, String>(
                            instruction.name, ResolveAttributeValue(instruction, context)));
                    }
                    break;

                case XslInstruction::Kind::LiteralElement:
                {
                    if (textMethod)
                    {
                        ExecuteBody(instruction.children, context);
                        break;
                    }
                    output.Append("<");
                    output.Append(instruction.name);
                    for (SizeType a = 0; a < instruction.attributes.Count(); ++a)
                    {
                        output.Append(" ");
                        output.Append(instruction.attributes[a].First);
                        output.Append("=\"");
                        output.Append(EscapeAttribute(
                            Interpolate(instruction.attributes[a].Second, context)));
                        output.Append("\"");
                    }
                    for (SizeType p = 0; p < pendingAttributes.Count(); ++p)
                    {
                        output.Append(" ");
                        output.Append(pendingAttributes[p].First);
                        output.Append("=\"");
                        output.Append(EscapeAttribute(pendingAttributes[p].Second));
                        output.Append("\"");
                    }
                    pendingAttributes.Clear();
                    output.Append(">");
                    ExecuteBody(instruction.children, context);
                    output.Append("</");
                    output.Append(instruction.name);
                    output.Append(">");
                    break;
                }

                case XslInstruction::Kind::CallTemplate:
                {
                    const XslTemplate* target = FindTemplateByName(instruction.name);
                    if (target == nullptr)
                    {
                        Runtime::ThrowHelper::Throw<XslTransformException>(String("No template named '") +
                                                    instruction.name + String("'."));
                    }
                    if (++depth > 256)
                    {
                        --depth;
                        Runtime::ThrowHelper::Throw<XslTransformException>(String("Template recursion limit exceeded."));
                    }
                    const SizeType snapshot = bindings.Snapshot();
                    // with-param 在调用者上下文里求值
                    for (SizeType i = 0; i < instruction.children.Count(); ++i)
                    {
                        const XslInstruction& parameter = instruction.children[i];
                        const String value =
                            !parameter.select.IsEmpty()
                                ? XPathLite::Evaluate(context, parameter.select, &bindings)
                                : TrimCopy(parameter.text);
                        bindings.Set(parameter.name, value);
                    }
                    ExecuteBody(target->body, context);
                    bindings.Restore(snapshot);
                    --depth;
                    break;
                }

                case XslInstruction::Kind::ApplyImports:
                {
                    const XslTemplate* imported = FindImportedTemplate(context);
                    if (imported != nullptr)
                    {
                        const SizeType snapshot = bindings.Snapshot();
                        ExecuteBody(imported->body, context);
                        bindings.Restore(snapshot);
                    }
                    break;
                }

                case XslInstruction::Kind::When:
                case XslInstruction::Kind::Otherwise:
                case XslInstruction::Kind::Sort:
                    // 只能出现在 choose / for-each 中，单独遇到时按子体执行
                    ExecuteBody(instruction.children, context);
                    break;
                }
            }

            /// <summary>提供 <c>ExecuteChoose</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="choose">其类型与用途由方法签名决定。</param>
            /// <param name="context">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void ExecuteChoose(const XslInstruction& choose, const XmlNode* context)
            {
                for (SizeType i = 0; i < choose.children.Count(); ++i)
                {
                    const XslInstruction& branch = choose.children[i];
                    if (branch.kind == XslInstruction::Kind::When)
                    {
                        if (XPathLite::Test(context, branch.select, &bindings))
                        {
                            ExecuteBody(branch.children, context);
                            return;
                        }
                    }
                    else if (branch.kind == XslInstruction::Kind::Otherwise)
                    {
                        ExecuteBody(branch.children, context);
                        return;
                    }
                }
            }

            /// <summary>按 xsl:sort 排序（稳定排序，多个键依次比较）</summary>
            void ApplySorts(const Collections::List<XslInstruction>& sorts,
                            XPathLite::NodeSet& nodes)
            {
                if (sorts.IsEmpty() || nodes.Count() < 2)
                {
                    return;
                }
                const XslInstruction* keys = sorts.Data();
                const SizeType keyCount = sorts.Count();
                const XPathLite::Bindings* currentBindings = &bindings;

                const XmlNode** data = nodes.Data();
                std::stable_sort(data, data + nodes.Count(),
                                 [keys, keyCount, currentBindings](const XmlNode* left,
                                                                   const XmlNode* right)
                {
                    for (SizeType k = 0; k < keyCount; ++k)
                    {
                        const String leftValue =
                            XPathLite::Evaluate(left, keys[k].select, currentBindings);
                        const String rightValue =
                            XPathLite::Evaluate(right, keys[k].select, currentBindings);

                        int comparison = 0;
                        if (keys[k].dataType.CompareTo(String("number")) == 0)
                        {
                            const double leftNumber = std::strtod(leftValue.CStr(), nullptr);
                            const double rightNumber = std::strtod(rightValue.CStr(), nullptr);
                            comparison = leftNumber < rightNumber
                                             ? -1
                                             : (leftNumber > rightNumber ? 1 : 0);
                        }
                        else
                        {
                            comparison = leftValue.CompareTo(rightValue);
                        }
                        if (comparison != 0)
                        {
                            return keys[k].order.CompareTo(String("descending")) == 0
                                       ? comparison > 0
                                       : comparison < 0;
                        }
                    }
                    return false;
                });
            }

            /// <summary>属性值模板：把 {expr} 替换成表达式结果</summary>
            /// <param name="pattern">其类型与用途由方法签名决定。</param>
            /// <param name="context">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String Interpolate(const String& pattern, const XmlNode* context) const
            {
                if (pattern.IndexOf('{') == InvalidIndex)
                {
                    return pattern;
                }
                StringBuilder builder;
                SizeType index = 0;
                while (index < pattern.Length())
                {
                    const char value = pattern[index];
                    if (value == '{')
                    {
                        const SizeType close = pattern.IndexOf('}', index + 1);
                        if (close == InvalidIndex)
                        {
                            builder.Append(pattern.SubString(index, pattern.Length() - index));
                            break;
                        }
                        const String expression = pattern.SubString(index + 1, close - index - 1);
                        builder.Append(XPathLite::Evaluate(context, expression, &bindings));
                        index = close + 1;
                        continue;
                    }
                    builder.Append(value);
                    ++index;
                }
                return builder.ToStringMove();
            }

            [[nodiscard]] String ResolveAttributeValue(const XslInstruction& instruction,
                                                       const XmlNode* context) const
            {
                if (!instruction.select.IsEmpty())
                {
                    return XPathLite::Evaluate(context, instruction.select, &bindings);
                }
                StringBuilder builder;
                for (SizeType i = 0; i < instruction.children.Count(); ++i)
                {
                    const XslInstruction& child = instruction.children[i];
                    if (child.kind == XslInstruction::Kind::LiteralText)
                    {
                        builder.Append(child.text);
                    }
                    else if (child.kind == XslInstruction::Kind::ValueOf)
                    {
                        builder.Append(XPathLite::Evaluate(context, child.select, &bindings));
                    }
                }
                return builder.ToStringMove();
            }

            void OutputText(const String& text)
            {
                output.Append(textMethod ? text : EscapeText(text));
            }

            void OutputRawText(const String& text)
            {
                output.Append(text);
            }

            const XslCompiledTransform& transform;
            StringBuilder output;
            XPathLite::Bindings bindings;
            Collections::List<Pair<String, String>> pendingAttributes;
            bool textMethod = false;
            SizeType depth = 0;
        };
    }  // namespace Implementation

    /// <summary>函数 <c>Transform</c>：按参数完成对应操作。</summary>
    /// <param name="input">输入参数 <c>input</c>。</param>
    /// <returns>操作结果。</returns>
    inline String XslCompiledTransform::Transform(const XmlDocument& input) const
    {
        if (!loaded)
        {
            Runtime::ThrowHelper::Throw<XslTransformException>(String("No stylesheet has been loaded."));
        }
        Implementation::Transformer transformer(*this);
        return transformer.Run(input);
    }

    /// <summary>函数 <c>TransformToFile</c>：按参数完成对应操作。</summary>
    /// <param name="input">输入参数 <c>input</c>。</param>
    /// <param name="path">输入参数 <c>path</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool XslCompiledTransform::TransformToFile(const XmlDocument& input,
                                                     const String& path) const
    {
        return IO::File::WriteAllText(path, Transform(input));
    }

}  // namespace ASL::Xml::Xsl
