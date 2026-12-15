#pragma once

// ============================================================================
//  ASL/Xml/XmlNode.h
//  XML DOM（对应 System.Xml.XmlNode / XmlElement / XmlDocument）
//
//  所有权模型
//  --------------------------------------------------------------------------
//  * 所有节点都由 XmlDocument 的"竞技场"（arena）持有：CreateElement /
//    CreateTextNode 等工厂函数把节点分配进去，文档析构时统一释放；
//  * 节点之间的 parent / children 指针都是裸指针，不参与所有权，
//    因此不存在 shared_ptr 循环引用导致的泄漏；
//  * 节点一旦从文档移除，内存仍由文档持有（与 .NET 的托管堆语义一致：
//    移除节点不会立刻回收，但不再出现在树里）。
//
//  序列化
//  --------------------------------------------------------------------------
//  OuterXml() 输出紧凑形式（无缩进），XmlDocument::ToIndentedString() 输出
//  带两空格缩进的可读形式；文本与属性值按 XML 规则转义。
// ============================================================================

#include "../Collections/List.h"
#include "../IO/File.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../String.h"
#include "XmlReader.h"

namespace ASL::Xml
{
    class XmlDocument;



    // ========================================================================
    //  XmlNode
    // ========================================================================
    class XmlNode
    {
    protected:
        /// <summary>保存 <c>nodeType</c> 的状态；类型与取值范围见声明。</summary>
        XmlNodeType nodeType;
        /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
        String name;
        /// <summary>保存 <c>prefix</c> 的状态；类型与取值范围见声明。</summary>
        String prefix;
        /// <summary>保存 <c>localName</c> 的状态；类型与取值范围见声明。</summary>
        String localName;
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        String value;
        /// <summary>保存 <c>parent</c> 的状态；类型与取值范围见声明。</summary>
        XmlNode* parent;
        /// <summary>保存 <c>ownerDocument</c> 的状态；类型与取值范围见声明。</summary>
        XmlDocument* ownerDocument;
        /// <summary>保存 <c>children</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<XmlNode*> children;

    public:
        /// <summary>提供 <c>XmlNode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="type">类型标识。</param>
        /// <param name="owner">其类型与用途由方法签名决定。</param>
        /// <param name="nodeName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlNode(XmlNodeType type, XmlDocument* owner, String nodeName) noexcept
            : nodeType(type)
            , name(std::move(nodeName))
            , parent(nullptr)
            , ownerDocument(owner)
        {
            SplitName();
        }

        /// <summary>提供 <c>~XmlNode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~XmlNode() = default;

        /// <summary>函数 <c>XmlNode</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const XmlNode&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        XmlNode(const XmlNode&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        XmlNode& operator=(const XmlNode&) = delete;

        // --------------------------------------------------------------------
        // 基本信息
        // --------------------------------------------------------------------
        /// <summary>提供 <c>NodeType</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlNodeType NodeType() const noexcept
        {
            return nodeType;
        }

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept
        {
            return name;
        }

        /// <summary>提供 <c>LocalName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& LocalName() const noexcept
        {
            return localName;
        }

        /// <summary>提供 <c>Prefix</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Prefix() const noexcept
        {
            return prefix;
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
        virtual void SetValue(const String& newValue)
        {
            value = newValue;
        }

        /// <summary>提供 <c>ParentNode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlNode* ParentNode() const noexcept
        {
            return parent;
        }

        /// <summary>提供 <c>OwnerDocument</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlDocument* OwnerDocument() const noexcept
        {
            return ownerDocument;
        }

        // --------------------------------------------------------------------
        // 子节点
        // --------------------------------------------------------------------
        /// <summary>判断当前对象是否具有 <c>HasChildNodes</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasChildNodes() const noexcept
        {
            return !children.IsEmpty();
        }

        /// <summary>提供 <c>ChildNodes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<XmlNode*>& ChildNodes() const noexcept
        {
            return children;
        }

        /// <summary>提供 <c>FirstChild</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlNode* FirstChild() const noexcept
        {
            return children.IsEmpty() ? nullptr : children[0];
        }

        /// <summary>提供 <c>LastChild</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlNode* LastChild() const noexcept
        {
            return children.IsEmpty() ? nullptr : children[children.Count() - 1];
        }

        /// <summary>提供 <c>NextSibling</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlNode* NextSibling() const noexcept
        {
            if (parent == nullptr)
            {
                return nullptr;
            }
            const Collections::List<XmlNode*>& siblings = parent->children;
            for (SizeType i = 0; i + 1 < siblings.Count(); ++i)
            {
                if (siblings[i] == this)
                {
                    return siblings[i + 1];
                }
            }
            return nullptr;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="child">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlNode* AppendChild(XmlNode* child)
        {
            if (child == nullptr || child == this)
            {
                return nullptr;
            }
            // 从原来的父节点上摘下来，避免一个节点出现在两棵树里
            if (child->parent != nullptr)
            {
                (void)child->parent->RemoveChild(child);
            }
            child->parent = this;
            children.PushBack(child);
            return child;
        }

        /// <summary>提供 <c>PrependChild</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="child">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlNode* PrependChild(XmlNode* child)
        {
            if (child == nullptr || child == this)
            {
                return nullptr;
            }
            if (child->parent != nullptr)
            {
                (void)child->parent->RemoveChild(child);
            }
            child->parent = this;
            children.Insert(children.Begin(), child);
            return child;
        }

        /// <summary>移除 <c>RemoveChild</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="child">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool RemoveChild(XmlNode* child)
        {
            for (SizeType i = 0; i < children.Count(); ++i)
            {
                if (children[i] == child)
                {
                    children.Erase(children.Begin() + i);
                    child->parent = nullptr;
                    return true;
                }
            }
            return false;
        }

        /// <summary>移除 <c>RemoveAll</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RemoveAll()
        {
            for (XmlNode* child : children)
            {
                if (child != nullptr)
                {
                    child->parent = nullptr;
                }
            }
            children.Clear();
        }

        // --------------------------------------------------------------------
        // 内容
        // --------------------------------------------------------------------
        /// <summary>所有后代文本拼接（Element / Document 覆写行为更精确）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual String InnerText() const
        {
            StringBuilder builder;
            for (XmlNode* child : children)
            {
                if (child != nullptr)
                {
                    String text = child->InnerText();
                    builder.Append(text.CStr(), text.Length());
                }
            }
            if (builder.Length() == 0)
            {
                return value;
            }
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>InnerXml</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String InnerXml() const
        {
            StringBuilder builder;
            for (XmlNode* child : children)
            {
                if (child != nullptr)
                {
                    builder.Append(child->OuterXml().CStr());
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>OuterXml</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual String OuterXml() const
        {
            switch (nodeType)
            {
            case XmlNodeType::Text:
            {
                StringBuilder builder;
                Implementation::AppendEscapedText(builder, value);
                return builder.ToStringMove();
            }
            case XmlNodeType::CDATA:
                return String("<![CDATA[") + value + String("]]>");
            case XmlNodeType::Comment:
                return String("<!--") + value + String("-->");
            case XmlNodeType::ProcessingInstruction:
            {
                StringBuilder builder;
                builder.Append("<?");
                builder.Append(name.CStr(), name.Length());
                if (!value.IsEmpty())
                {
                    builder.Append(' ');
                    builder.Append(value.CStr(), value.Length());
                }
                builder.Append("?>");
                return builder.ToStringMove();
            }
            case XmlNodeType::XmlDeclaration:
                return String("<?xml ") + value + String("?>");
            case XmlNodeType::DocumentType:
                return String("<!DOCTYPE ") + value + String(">");
            default:
                return InnerXml();
            }
        }

        /// <summary>找第一个指定类型的子节点</summary>
        /// <param name="type">类型标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlNode* ChildOfType(XmlNodeType type) const
        {
            for (XmlNode* child : children)
            {
                if (child != nullptr && child->NodeType() == type)
                {
                    return child;
                }
            }
            return nullptr;
        }

    protected:
        /// <summary>提供 <c>SplitName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SplitName()
        {
            SizeType colon = name.IndexOf(':');
            if (colon == InvalidIndex)
            {
                prefix = String();
                localName = name;
                return;
            }
            prefix = name.SubString(0, colon);
            localName = name.SubString(colon + 1);
        }
    };

    // ========================================================================
    //  XmlAttribute
    // ========================================================================
    /// <summary>类型 <c>XmlAttribute</c>：职责与用法见下列公开成员。</summary>
    class XmlAttribute : public XmlNode
    {
    private:
        /// <summary>保存 <c>ownerElement</c> 的状态；类型与取值范围见声明。</summary>
        XmlNode* ownerElement;

    public:
        /// <summary>提供 <c>XmlAttribute</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="owner">其类型与用途由方法签名决定。</param>
        /// <param name="attributeName">其类型与用途由方法签名决定。</param>
        /// <param name="attributeValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlAttribute(XmlDocument* owner, String attributeName, String attributeValue)
            : XmlNode(XmlNodeType::Attribute, owner, std::move(attributeName))
            , ownerElement(nullptr)
        {
            value = std::move(attributeValue);
        }

        /// <summary>提供 <c>OwnerElement</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlNode* OwnerElement() const noexcept
        {
            return ownerElement;
        }

        /// <summary>设置 <c>SetOwnerElement</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="element">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetOwnerElement(XmlNode* element) noexcept
        {
            ownerElement = element;
        }

        /// <summary>提供 <c>OuterXml</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String OuterXml() const override
        {
            StringBuilder builder;
            builder.Append(name.CStr(), name.Length());
            builder.Append("=\"");
            Implementation::AppendEscapedAttribute(builder, value);
            builder.Append('"');
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>InnerText</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String InnerText() const override
        {
            return value;
        }
    };

    // ========================================================================
    //  XmlElement
    // ========================================================================
    /// <summary>类型 <c>XmlElement</c>：职责与用法见下列公开成员。</summary>
    class XmlElement : public XmlNode
    {
    private:
        /// <summary>保存 <c>attributes</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<XmlAttribute*> attributes;

    public:
        /// <summary>提供 <c>XmlElement</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="owner">其类型与用途由方法签名决定。</param>
        /// <param name="elementName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlElement(XmlDocument* owner, String elementName)
            : XmlNode(XmlNodeType::Element, owner, std::move(elementName))
        {}

        /// <summary>提供 <c>Attributes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<XmlAttribute*>& Attributes() const noexcept
        {
            return attributes;
        }

        /// <summary>获取 <c>GetAttributeNode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="attributeName">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] XmlAttribute* GetAttributeNode(const String& attributeName) const
        {
            for (XmlAttribute* attribute : attributes)
            {
                if (attribute != nullptr && attribute->Name() == attributeName)
                {
                    return attribute;
                }
            }
            return nullptr;
        }

        /// <summary>判断当前对象是否具有 <c>HasAttribute</c> 描述的特征或成员。</summary>
        /// <param name="attributeName">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasAttribute(const String& attributeName) const
        {
            return GetAttributeNode(attributeName) != nullptr;
        }

        /// <summary>属性值；不存在时返回空串</summary>
        /// <param name="attributeName">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String GetAttribute(const String& attributeName) const
        {
            XmlAttribute* attribute = GetAttributeNode(attributeName);
            return attribute == nullptr ? String() : attribute->Value();
        }

        /// <summary>设置 <c>SetAttribute</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="attributeName">其类型与用途由方法签名决定。</param>
        /// <param name="attributeValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAttribute(const String& attributeName, const String& attributeValue);

        /// <summary>移除 <c>RemoveAttribute</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="attributeName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool RemoveAttribute(const String& attributeName)
        {
            for (SizeType i = 0; i < attributes.Count(); ++i)
            {
                if (attributes[i] != nullptr && attributes[i]->Name() == attributeName)
                {
                    attributes[i]->SetOwnerElement(nullptr);
                    attributes.Erase(attributes.Begin() + i);
                    return true;
                }
            }
            return false;
        }

        /// <summary>按标签名查找后代元素；name 为 "*" 时匹配全部</summary>
        /// <param name="tagName">其类型与用途由方法签名决定。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CollectElements(const String& tagName, Collections::List<XmlElement*>& output) const
        {
            for (XmlNode* node : children)
            {
                // 不用 dynamic_cast：库允许以 -fno-rtti 编译，节点类型由 NodeType() 判定
                if (node == nullptr || node->NodeType() != XmlNodeType::Element)
                {
                    continue;
                }
                XmlElement* element = static_cast<XmlElement*>(node);
                if (tagName == String("*") || element->Name() == tagName)
                {
                    output.PushBack(element);
                }
                element->CollectElements(tagName, output);
            }
        }

        /// <summary>获取 <c>GetElementsByTagName</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="tagName">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Collections::List<XmlElement*> GetElementsByTagName(const String& tagName) const
        {
            Collections::List<XmlElement*> output;
            CollectElements(tagName, output);
            return output;
        }

        /// <summary>提供 <c>SelectSingleNode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="xpath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlNode* SelectSingleNode(const String& xpath) const;

        /// <summary>提供 <c>SelectNodes</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="xpath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<XmlNode*> SelectNodes(const String& xpath) const;

        /// <summary>元素的文本内容：所有后代 Text / CDATA 的拼接</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String InnerText() const override
        {
            StringBuilder builder;
            for (XmlNode* child : children)
            {
                if (child == nullptr)
                {
                    continue;
                }
                XmlNodeType type = child->NodeType();
                if (type == XmlNodeType::Text || type == XmlNodeType::CDATA)
                {
                    builder.Append(child->Value().CStr(), child->Value().Length());
                }
                else if (type == XmlNodeType::Element)
                {
                    String nested = child->InnerText();
                    builder.Append(nested.CStr(), nested.Length());
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>OuterXml</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String OuterXml() const override
        {
            StringBuilder builder;
            builder.Append('<');
            builder.Append(name.CStr(), name.Length());
            for (XmlAttribute* attribute : attributes)
            {
                if (attribute != nullptr)
                {
                    builder.Append(' ');
                    builder.Append(attribute->OuterXml().CStr());
                }
            }
            if (children.IsEmpty())
            {
                builder.Append("/>");
                return builder.ToStringMove();
            }
            builder.Append('>');
            for (XmlNode* child : children)
            {
                if (child != nullptr)
                {
                    builder.Append(child->OuterXml().CStr());
                }
            }
            builder.Append("</");
            builder.Append(name.CStr(), name.Length());
            builder.Append('>');
            return builder.ToStringMove();
        }
    };

    // ========================================================================
    //  XmlDocument
    // ========================================================================
    /// <summary>类型 <c>XmlDocument</c>：职责与用法见下列公开成员。</summary>
    class XmlDocument : public XmlNode
    {
    private:
        /// <summary>保存 <c>arena</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Memory::SharedPointer<XmlNode>> arena;
        /// <summary>保存 <c>attributeArena</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Memory::SharedPointer<XmlAttribute>> attributeArena;
        /// <summary>保存 <c>root</c> 的状态；类型与取值范围见声明。</summary>
        XmlElement* root;

        friend class XmlElement;

        /// <summary>属性节点登记（XmlElement::SetAttribute 调用）</summary>
        /// <param name="attribute">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AdoptAttribute(XmlAttribute* attribute)
        {
            attributeArena.PushBack(Memory::SharedPointer<XmlAttribute>(attribute));
        }

    public:
        /// <summary>提供 <c>XmlDocument</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlDocument() noexcept
            : XmlNode(XmlNodeType::Document, nullptr, String("#document"))
            , root(nullptr)
        {
            ownerDocument = this;
        }

        /// <summary>构造 <c>XmlDocument</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const XmlDocument&amp;</c>。</param>
        XmlDocument(const XmlDocument&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        XmlDocument& operator=(const XmlDocument&) = delete;

        // --------------------------------------------------------------------
        // 工厂
        // --------------------------------------------------------------------
        /// <summary>构造并返回 <c>CreateElement</c> 描述的新实例或结果。</summary>
        /// <param name="elementName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlElement* CreateElement(const String& elementName)
        {
            XmlElement* element = new XmlElement(this, elementName);
            arena.PushBack(Memory::SharedPointer<XmlNode>(element));
            return element;
        }

        /// <summary>构造并返回 <c>CreateTextNode</c> 描述的新实例或结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlNode* CreateTextNode(const String& text)
        {
            XmlNode* node = new XmlNode(XmlNodeType::Text, this, String("#text"));
            node->SetValue(text);
            arena.PushBack(Memory::SharedPointer<XmlNode>(node));
            return node;
        }

        /// <summary>构造并返回 <c>CreateCDataSection</c> 描述的新实例或结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlNode* CreateCDataSection(const String& text)
        {
            XmlNode* node = new XmlNode(XmlNodeType::CDATA, this, String("#cdata-section"));
            node->SetValue(text);
            arena.PushBack(Memory::SharedPointer<XmlNode>(node));
            return node;
        }

        /// <summary>构造并返回 <c>CreateComment</c> 描述的新实例或结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlNode* CreateComment(const String& text)
        {
            XmlNode* node = new XmlNode(XmlNodeType::Comment, this, String("#comment"));
            node->SetValue(text);
            arena.PushBack(Memory::SharedPointer<XmlNode>(node));
            return node;
        }

        /// <summary>构造并返回 <c>CreateProcessingInstruction</c> 描述的新实例或结果。</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlNode* CreateProcessingInstruction(const String& target, const String& data)
        {
            XmlNode* node = new XmlNode(XmlNodeType::ProcessingInstruction, this, target);
            node->SetValue(data);
            arena.PushBack(Memory::SharedPointer<XmlNode>(node));
            return node;
        }

        /// <summary>函数 <c>CreateXmlDeclaration</c>：按参数完成对应操作。</summary>
        /// <param name="version">输入参数 <c>version</c>。</param>
        /// <param name="encoding">输入参数 <c>encoding</c>。</param>
        /// <returns>操作结果。</returns>
        XmlNode* CreateXmlDeclaration(const String& version = String("1.0"),
                                      const String& encoding = String("utf-8"))
        {
            XmlNode* node = new XmlNode(XmlNodeType::XmlDeclaration, this, String("xml"));
            node->SetValue(String("version=\"") + version + String("\" encoding=\"") + encoding +
                           String("\""));
            arena.PushBack(Memory::SharedPointer<XmlNode>(node));
            return node;
        }

        // --------------------------------------------------------------------
        // 文档结构
        // --------------------------------------------------------------------
        /// <summary>提供 <c>DocumentElement</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] XmlElement* DocumentElement() const noexcept
        {
            return root;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="child">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlNode* AppendChild(XmlNode* child)
        {
            XmlNode* appended = XmlNode::AppendChild(child);
            if (appended != nullptr && appended->NodeType() == XmlNodeType::Element && root == nullptr)
            {
                root = static_cast<XmlElement*>(appended);
            }
            return appended;
        }

        // --------------------------------------------------------------------
        // 解析 / 保存
        // --------------------------------------------------------------------
        /// <summary>执行 <c>LoadXml</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="xml">其类型与用途由方法签名决定。</param>
        /// <param name="settings">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void LoadXml(const String& xml, XmlReaderSettings settings = XmlReaderSettings())
        {
            RemoveAll();
            root = nullptr;

            XmlReader reader(xml, settings);
            XmlNode* current = this;
            while (reader.Read())
            {
                switch (reader.NodeType())
                {
                case XmlNodeType::Element:
                {
                    XmlElement* element = CreateElement(reader.Name());
                    for (SizeType i = 0; i < reader.AttributeCount(); ++i)
                    {
                        element->SetAttribute(reader.GetAttributeName(i), reader.GetAttribute(i));
                    }
                    if (current == this)
                    {
                        AppendChild(element);   // 根元素要走文档自己的 AppendChild 才会登记 root
                    }
                    else
                    {
                        current->AppendChild(element);
                    }
                    if (!reader.IsEmptyElement())
                    {
                        current = element;
                    }
                    break;
                }
                case XmlNodeType::EndElement:
                    if (current->ParentNode() != nullptr)
                    {
                        current = current->ParentNode();
                    }
                    break;
                case XmlNodeType::Text:
                case XmlNodeType::Whitespace:
                    current->AppendChild(CreateTextNode(reader.Value()));
                    break;
                case XmlNodeType::CDATA:
                    current->AppendChild(CreateCDataSection(reader.Value()));
                    break;
                case XmlNodeType::Comment:
                    current->AppendChild(CreateComment(reader.Value()));
                    break;
                case XmlNodeType::ProcessingInstruction:
                    current->AppendChild(CreateProcessingInstruction(reader.Name(), reader.Value()));
                    break;
                case XmlNodeType::XmlDeclaration:
                {
                    XmlNode* declaration = CreateXmlDeclaration();
                    declaration->SetValue(reader.Value());
                    AppendChild(declaration);
                    break;
                }
                case XmlNodeType::DocumentType:
                    break;
                default:
                    break;
                }
            }
        }

        /// <summary>执行 <c>Load</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="settings">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Load(const String& path, XmlReaderSettings settings = XmlReaderSettings())
        {
            String content = IO::File::ReadAllText(path);
            if (content.IsEmpty() && !IO::File::Exists(path))
            {
                return false;
            }
            LoadXml(content, settings);
            return true;
        }

        /// <summary>执行 <c>Save</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Save(const String& path) const
        {
            return IO::File::WriteAllText(path, ToIndentedString());
        }

        /// <summary>提供 <c>OuterXml</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String OuterXml() const override
        {
            StringBuilder builder;
            for (XmlNode* child : children)
            {
                if (child != nullptr)
                {
                    builder.Append(child->OuterXml().CStr());
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>InnerText</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String InnerText() const override
        {
            StringBuilder builder;
            for (XmlNode* child : children)
            {
                if (child != nullptr && child->NodeType() == XmlNodeType::Element)
                {
                    String text = child->InnerText();
                    builder.Append(text.CStr(), text.Length());
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>带缩进的可读形式</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ToIndentedString() const
        {
            StringBuilder builder;
            for (XmlNode* child : children)
            {
                AppendIndented(builder, child, 0);
            }
            return builder.ToStringMove();
        }

    private:
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="node">其类型与用途由方法签名决定。</param>
        /// <param name="depth">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendIndented(StringBuilder& builder, const XmlNode* node, SizeType depth)
        {
            if (node == nullptr)
            {
                return;
            }
            switch (node->NodeType())
            {
            case XmlNodeType::Element:
            {
                const XmlElement* element = static_cast<const XmlElement*>(node);
                Implementation::AppendIndent(builder, depth);
                builder.Append('<');
                builder.Append(element->Name().CStr(), element->Name().Length());
                for (const XmlAttribute* attribute : element->Attributes())
                {
                    if (attribute != nullptr)
                    {
                        builder.Append(' ');
                        builder.Append(attribute->OuterXml().CStr());
                    }
                }
                if (!element->HasChildNodes())
                {
                    builder.Append("/>\n");
                    return;
                }
                builder.Append(">\n");
                for (const XmlNode* child : element->ChildNodes())
                {
                    AppendIndented(builder, child, depth + 1);
                }
                Implementation::AppendIndent(builder, depth);
                builder.Append("</");
                builder.Append(element->Name().CStr(), element->Name().Length());
                builder.Append(">\n");
                break;
            }
            case XmlNodeType::Text:
            case XmlNodeType::CDATA:
            case XmlNodeType::Comment:
            case XmlNodeType::ProcessingInstruction:
            case XmlNodeType::XmlDeclaration:
                Implementation::AppendIndent(builder, depth);
                builder.Append(node->OuterXml().CStr());
                builder.Append('\n');
                break;
            default:
                break;
            }
        }
    };

    // XmlElement::SetAttribute 需要 XmlDocument 的完整定义（属性由文档竞技场托管），
    // 因此放在两个类之后定义。
    /// <summary>函数 <c>SetAttribute</c>：按参数完成对应操作。</summary>
    /// <param name="attributeName">输入参数 <c>attributeName</c>。</param>
    /// <param name="attributeValue">输入参数 <c>attributeValue</c>。</param>
    /// <returns>操作结果。</returns>
    inline void XmlElement::SetAttribute(const String& attributeName, const String& attributeValue)
    {
        XmlAttribute* existing = GetAttributeNode(attributeName);
        if (existing != nullptr)
        {
            existing->SetValue(attributeValue);
            return;
        }
        if (ownerDocument == nullptr)
        {
            return;
        }
        XmlAttribute* created = new XmlAttribute(ownerDocument, attributeName, attributeValue);
        created->SetOwnerElement(this);
        attributes.PushBack(created);
        ownerDocument->AdoptAttribute(created);
    }
}  // namespace ASL::Xml
