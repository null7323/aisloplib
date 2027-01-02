#pragma once

#include "../../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Xml/Linq/XDocument.h
//  LINQ to XML 风格的元素模型（对应 System.Xml.Linq）
//
//  与 DOM 的区别
//  --------------------------------------------------------------------------
//  * 值语义：XElement 是可拷贝的值类型，子元素直接存放在元素内部，
//    没有父指针、没有文档竞技场——构造和传递都比 DOM 轻；
//  * 构造式 API：XElement(name).Add(attr).Add(child) 可以链式拼装文档；
//  * 查询式 API：Elements() / Descendants() 返回 List，可直接交给
//    ASL::Linq 的 Where / Select / OrderBy 等操作符继续组合。
//
//  已知简化
//  --------------------------------------------------------------------------
//  * 文本内容保存在元素自身的 text 字段里，子元素单独列表存放：这丢失了
//    "文本-子元素-文本"的精确交错顺序（同层混合内容会被合并到两端）；
//    对配置、数据交换这类以元素为主的结构没有影响；
//  * 命名空间只保留名字（不参与前缀解析与作用域校验）。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../IO/File.h"
#include "../../String.h"
#include "../XmlNode.h"

namespace ASL::Xml::Linq
{
    // ========================================================================
    //  XName
    // ========================================================================
    /// <summary>类型 <c>XName</c>：职责与用法见下列公开成员。</summary>
    class XName
    {
    private:
        /// <summary>保存 <c>localName</c> 的状态；类型与取值范围见声明。</summary>
        String localName;
        /// <summary>保存 <c>namespaceName</c> 的状态；类型与取值范围见声明。</summary>
        String namespaceName;

    public:
        /// <summary>提供 <c>XName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XName() = default;

        /// <summary>提供 <c>XName</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="local">其类型与用途由方法签名决定。</param>
        /// <param name="nameSpace">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit XName(String local, String nameSpace = String())
            : localName(std::move(local))
            , namespaceName(std::move(nameSpace))
        {}

        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="expandedName">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static XName Get(const String& expandedName)
        {
            SizeType colon = expandedName.IndexOf(':');
            if (colon == InvalidIndex)
            {
                return XName(expandedName);
            }
            return XName(expandedName.SubString(colon + 1), expandedName.SubString(0, colon));
        }

        /// <summary>获取 <c>Get</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="local">其类型与用途由方法签名决定。</param>
        /// <param name="nameSpace">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static XName Get(const String& local, const String& nameSpace)
        {
            return XName(local, nameSpace);
        }

        /// <summary>提供 <c>LocalName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& LocalName() const noexcept
        {
            return localName;
        }

        /// <summary>提供 <c>NamespaceName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& NamespaceName() const noexcept
        {
            return namespaceName;
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            if (namespaceName.IsEmpty())
            {
                return localName;
            }
            return namespaceName + String(":") + localName;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const XName& other) const noexcept
        {
            return localName == other.localName && namespaceName == other.namespaceName;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const XName& other) const noexcept
        {
            return !(*this == other);
        }
    };

    // ========================================================================
    //  XAttribute
    // ========================================================================
    /// <summary>类型 <c>XAttribute</c>：职责与用法见下列公开成员。</summary>
    class XAttribute
    {
    private:
        /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
        XName name;
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        String value;

    public:
        /// <summary>提供 <c>XAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XAttribute() = default;

        /// <summary>提供 <c>XAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="attributeName">其类型与用途由方法签名决定。</param>
        /// <param name="attributeValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XAttribute(XName attributeName, String attributeValue)
            : name(std::move(attributeName))
            , value(std::move(attributeValue))
        {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const XName& Name() const noexcept
        {
            return name;
        }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Value() const noexcept
        {
            return value;
        }

        /// <summary>设置 <c>SetValue</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="newValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetValue(const String& newValue)
        {
            value = newValue;
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append(name.ToString());
            builder.Append("=\"");
            Implementation::AppendEscapedAttribute(builder, value);
            builder.Append('"');
            return builder.ToStringMove();
        }
    };

    // ========================================================================
    //  XElement
    // ========================================================================
    /// <summary>类型 <c>XElement</c>：职责与用法见下列公开成员。</summary>
    class XElement
    {
    private:
        /// <summary>保存 <c>elementName</c> 的状态；类型与取值范围见声明。</summary>
        XName elementName;
        /// <summary>保存 <c>attributes</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<XAttribute> attributes;
        /// <summary>保存 <c>children</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<XElement> children;
        /// <summary>保存 <c>text</c> 的状态；类型与取值范围见声明。</summary>
        String text;

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="depth">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AppendIndented(StringBuilder& builder, SizeType depth) const
        {
            for (SizeType i = 0; i < depth; ++i)
            {
                builder.Append("  ");
            }
            builder.Append('<');
            builder.Append(elementName.ToString());
            for (const XAttribute& attribute : attributes)
            {
                builder.Append(' ');
                builder.Append(attribute.ToString());
            }
            if (children.IsEmpty() && text.IsEmpty())
            {
                builder.Append("/>\n");
                return;
            }
            builder.Append('>');
            if (children.IsEmpty())
            {
                Implementation::AppendEscapedText(builder, text);
                builder.Append("</");
                builder.Append(elementName.ToString());
                builder.Append(">\n");
                return;
            }
            builder.Append('\n');
            if (!text.IsEmpty())
            {
                for (SizeType i = 0; i < depth + 1; ++i)
                {
                    builder.Append("  ");
                }
                Implementation::AppendEscapedText(builder, text);
                builder.Append('\n');
            }
            for (const XElement& child : children)
            {
                child.AppendIndented(builder, depth + 1);
            }
            for (SizeType i = 0; i < depth; ++i)
            {
                builder.Append("  ");
            }
            builder.Append("</");
            builder.Append(elementName.ToString());
            builder.Append(">\n");
        }

        /// <summary>提供 <c>CollectDescendants</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CollectDescendants(Collections::List<XElement*>& output)
        {
            for (XElement& child : children)
            {
                output.PushBack(&child);
                child.CollectDescendants(output);
            }
        }

    public:
        /// <summary>提供 <c>XElement</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XElement() = default;

        /// <summary>提供 <c>XElement</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit XElement(XName name, String value = String())
            : elementName(std::move(name))
            , text(std::move(value))
        {}

        /// <summary>提供 <c>XElement</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XElement(const String& name, const String& value = String())
            : elementName(XName::Get(name))
            , text(value)
        {}

        // --------------------------------------------------------------------
        // 基本信息
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const XName& Name() const noexcept
        {
            return elementName;
        }

        /// <summary>设置 <c>SetName</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetName(const XName& name)
        {
            elementName = name;
        }

        /// <summary>所有后代文本（含子元素文本）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Value() const
        {
            if (children.IsEmpty())
            {
                return text;
            }
            StringBuilder builder;
            builder.Append(text.CStr(), text.Length());
            for (const XElement& child : children)
            {
                String childValue = child.Value();
                builder.Append(childValue.CStr(), childValue.Length());
            }
            return builder.ToStringMove();
        }

        /// <summary>设置 <c>SetValue</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetValue(const String& value)
        {
            text = value;
            children.Clear();
        }

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Attributes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<XAttribute>& Attributes() const noexcept
        {
            return attributes;
        }

        /// <summary>提供 <c>Attribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XAttribute* Attribute(const XName& name)
        {
            for (XAttribute& attribute : attributes)
            {
                if (attribute.Name() == name)
                {
                    return &attribute;
                }
            }
            return nullptr;
        }

        /// <summary>提供 <c>AttributeValue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String AttributeValue(const String& name) const
        {
            XName wanted = XName::Get(name);
            for (const XAttribute& attribute : attributes)
            {
                if (attribute.Name() == wanted)
                {
                    return attribute.Value();
                }
            }
            return String();
        }

        /// <summary>设置 <c>SetAttributeValue</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XElement& SetAttributeValue(const String& name, const String& value)
        {
            XName wanted = XName::Get(name);
            for (XAttribute& attribute : attributes)
            {
                if (attribute.Name() == wanted)
                {
                    attribute.SetValue(value);
                    return *this;
                }
            }
            attributes.PushBack(XAttribute(wanted, value));
            return *this;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="attribute">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XElement& Add(const XAttribute& attribute)
        {
            attributes.PushBack(attribute);
            return *this;
        }

        // --------------------------------------------------------------------
        // 子元素
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="child">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XElement& Add(const XElement& child)
        {
            children.PushBack(child);
            return *this;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XElement& Add(const String& value)
        {
            text = text + value;
            return *this;
        }

        /// <summary>判断当前对象是否具有 <c>HasElements</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasElements() const noexcept
        {
            return !children.IsEmpty();
        }

        /// <summary>提供 <c>ElementCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ElementCount() const noexcept
        {
            return children.Count();
        }

        /// <summary>提供 <c>Elements</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<XElement>& Elements() noexcept
        {
            return children;
        }

        /// <summary>提供 <c>Elements</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<XElement>& Elements() const noexcept
        {
            return children;
        }

        /// <summary>提供 <c>Elements</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<XElement> Elements(const String& name) const
        {
            XName wanted = XName::Get(name);
            Collections::List<XElement> result;
            for (const XElement& child : children)
            {
                if (child.Name() == wanted)
                {
                    result.PushBack(child);
                }
            }
            return result;
        }

        /// <summary>提供 <c>Element</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XElement* Element(const String& name)
        {
            XName wanted = XName::Get(name);
            for (XElement& child : children)
            {
                if (child.Name() == wanted)
                {
                    return &child;
                }
            }
            return nullptr;
        }

        /// <summary>所有后代元素（深度优先，不含自身）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<XElement*> Descendants()
        {
            Collections::List<XElement*> result;
            CollectDescendants(result);
            return result;
        }

        /// <summary>提供 <c>Descendants</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<XElement*> Descendants(const String& name)
        {
            XName wanted = XName::Get(name);
            Collections::List<XElement*> all = Descendants();
            Collections::List<XElement*> result;
            for (XElement* element : all)
            {
                if (element->Name() == wanted)
                {
                    result.PushBack(element);
                }
            }
            return result;
        }

        // --------------------------------------------------------------------
        // 序列化 / 解析
        // --------------------------------------------------------------------
        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            return ToIndentedString();
        }

        /// <summary>提供 <c>ToIndentedString</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToIndentedString() const
        {
            StringBuilder builder;
            AppendIndented(builder, 0);
            return builder.ToStringMove();
        }

        /// <summary>紧凑输出（无换行缩进）</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToCompactString() const
        {
            StringBuilder builder;
            builder.Append('<');
            builder.Append(elementName.ToString());
            for (const XAttribute& attribute : attributes)
            {
                builder.Append(' ');
                builder.Append(attribute.ToString());
            }
            if (children.IsEmpty() && text.IsEmpty())
            {
                builder.Append("/>");
                return builder.ToStringMove();
            }
            builder.Append('>');
            Implementation::AppendEscapedText(builder, text);
            for (const XElement& child : children)
            {
                builder.Append(child.ToCompactString().CStr());
            }
            builder.Append("</");
            builder.Append(elementName.ToString());
            builder.Append('>');
            return builder.ToStringMove();
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="xml">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static XElement Parse(const String& xml)
        {
            XmlDocument document;
            document.LoadXml(xml);
            XmlElement* root = document.DocumentElement();
            if (root == nullptr)
            {
                Runtime::ThrowHelper::Throw<XmlException>(String("Document has no root element"));
            }
            return FromDom(*root);
        }

        /// <summary>从 DOM 元素转换</summary>
        /// <param name="element">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static XElement FromDom(const XmlElement& element)
        {
            XElement result(XName::Get(element.Name()));
            for (const XmlAttribute* attribute : element.Attributes())
            {
                if (attribute != nullptr)
                {
                    result.attributes.PushBack(XAttribute(XName::Get(attribute->Name()),
                                                          attribute->Value()));
                }
            }
            for (const XmlNode* child : element.ChildNodes())
            {
                if (child == nullptr)
                {
                    continue;
                }
                if (child->NodeType() == XmlNodeType::Element)
                {
                    result.children.PushBack(FromDom(*static_cast<const XmlElement*>(child)));
                }
                else if (child->NodeType() == XmlNodeType::Text ||
                         child->NodeType() == XmlNodeType::CDATA)
                {
                    result.text = result.text + child->Value();
                }
            }
            return result;
        }

        /// <summary>执行 <c>Save</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Save(const String& path) const
        {
            return IO::File::WriteAllText(path, ToIndentedString());
        }
    };

    // ========================================================================
    //  XDocument
    // ========================================================================
    /// <summary>类型 <c>XDocument</c>：职责与用法见下列公开成员。</summary>
    class XDocument
    {
    private:
        /// <summary>保存 <c>roots</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<XElement> roots;

    public:
        /// <summary>提供 <c>XDocument</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XDocument() = default;

        /// <summary>提供 <c>XDocument</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="root">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit XDocument(const XElement& root)
        {
            roots.PushBack(root);
        }

        /// <summary>提供 <c>Root</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XElement* Root()
        {
            return roots.IsEmpty() ? nullptr : &roots[0];
        }

        /// <summary>提供 <c>Root</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const XElement* Root() const
        {
            return roots.IsEmpty() ? nullptr : &roots[0];
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="element">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const XElement& element)
        {
            roots.PushBack(element);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n");
            for (const XElement& element : roots)
            {
                builder.Append(element.ToIndentedString().CStr());
            }
            return builder.ToStringMove();
        }

        /// <summary>执行 <c>Save</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Save(const String& path) const
        {
            return IO::File::WriteAllText(path, ToString());
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="xml">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static XDocument Parse(const String& xml)
        {
            XmlDocument document;
            document.LoadXml(xml);
            XDocument result;
            for (const XmlNode* child : document.ChildNodes())
            {
                if (child != nullptr && child->NodeType() == XmlNodeType::Element)
                {
                    result.roots.PushBack(XElement::FromDom(*static_cast<const XmlElement*>(child)));
                }
            }
            return result;
        }

        /// <summary>执行 <c>Load</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static XDocument Load(const String& path)
        {
            return Parse(IO::File::ReadAllText(path));
        }
    };
}  // namespace ASL::Xml::Linq
