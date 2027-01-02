#pragma once

// ============================================================================
//  ASL/Xml/Serialization/XmlSerializer.h
//  XML 序列化 —— 对应 System.Xml.Serialization.XmlSerializer
//
//  为什么不是"全自动反射"
//  --------------------------------------------------------------------------
//  C++ 没有运行期元数据，ASL 的反射表（Reflection::TypeInfo）需要显式登记。
//  这里采用**契约特化**的方式，把"成员 -> XML 节点"的映射写清楚：
//
//      struct Person
//      {
//          Int32 id = 0;
//          String name;
//          double score = 0.0;
//          Collections::List<String> tags;
//      };
//
//      template <>
//      struct ASL::Xml::Serialization::XmlTypeContract<Person>
//      {
//          static constexpr bool IsDefined = true;
//          static constexpr const char* RootName = "Person";
//          static auto Members()
//          {
//              using Self = Person;
//              return std::make_tuple(
//                  Mapping::Attribute("id", &Self::id),
//                  Mapping::Element("Name", &Self::name),
//                  Mapping::Element("Score", &Self::score),
//                  Mapping::Element("Tag", &Self::tags));
//          }
//      };
//
//      Person person;
//      XmlSerializer<Person> serializer;
//      String xml = serializer.Serialize(person);
//      serializer.Deserialize(xml, person);
//
//  支持
//  --------------------------------------------------------------------------
//  * 成员映射：Mapping::Element / Mapping::Attribute（不想序列化的成员不写进 Members）
//  * 值类型：整数家族 / 浮点 / bool / String / 嵌套契约类型 / List<T>
//  * List<T> 平铺为同名重复元素（<Tag>a</Tag><Tag>b</Tag>）
//  * 根元素名可覆盖；反序列化对缺失元素保持成员默认值
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Utility.h"
#include "../../Core/Traits.h"
#include "../../Runtime/Exceptions.h"
#include "../../Runtime/Convert.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "../XmlNode.h"

#include <cstdlib>
#include <cstring>
#include <array>
#include <tuple>
#include <type_traits>
#include <utility>

namespace ASL::Xml::Serialization
{
    // ========================================================================
    //  映射描述
    // ========================================================================
    /// <summary>类型 <c>XmlMappingKind</c>：职责与用法见下列公开成员。</summary>
    enum class XmlMappingKind : UInt8
    {
        /// <summary>枚举值 <c>Element</c>。</summary>
        Element = 0,
        /// <summary>枚举值 <c>Attribute</c>。</summary>
        Attribute,
        /// <summary>对应 [XmlText]：直接写进父元素的文本节点。</summary>
        Text,
        /// <summary>对应 [XmlArray] / [XmlArrayItem]：容器元素 + 项元素各自取名。</summary>
        Array,
        /// <summary>对应 [XmlIgnore]：完全不参与序列化。</summary>
        Ignore
    };

    template <typename TOwner, typename TMember>
    /// <summary>类型 <c>XmlMember</c>：职责与用法见下列公开成员。</summary>
    struct XmlMember
    {
        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        const char* Name;
        /// <summary>保存 <c>Pointer</c> 的状态；类型与取值范围见声明。</summary>
        TMember TOwner::* Pointer;
        /// <summary>保存 <c>Kind</c> 的状态；类型与取值范围见声明。</summary>
        XmlMappingKind Kind;
        /// <summary>集合项的元素名（仅 <c>Array</c> 用；其余可留空）。</summary>
        const char* ItemName = nullptr;
        /// <summary>
        /// 对应 [DefaultValue]：序列化时若值等于它（按文本比较）就整个省略。
        /// 仅对标量成员生效，集合与嵌套契约类型忽略此字段。
        /// </summary>
        const char* Default = nullptr;
    };

    /// <summary>枚举项：值 ↔ 文本名。</summary>
    template <typename T>
    struct XmlEnumEntry
    {
        T Value;           ///< 枚举值
        const char* Name;  ///< 序列化时用的名字
    };

    /// <summary>
    /// 枚举的序列化契约。默认为"未定义"——C++ 无法在编译期枚举一个枚举的取值，
    /// 所以要序列化某个枚举，必须为它特化本模板并提供 <c>Entries()</c>。
    /// </summary>
    /// <remarks>
    /// 用法：
    /// <code>
    /// template &lt;&gt;
    /// struct ASL::Xml::Serialization::XmlEnumTraits&lt;Color&gt;
    /// {
    ///     static constexpr bool IsDefined = true;
    ///     static constexpr auto Entries()
    ///     {
    ///         return std::array{
    ///             XmlEnumEntry&lt;Color&gt;{ Color::Red,   "Red"   },
    ///             XmlEnumEntry&lt;Color&gt;{ Color::Green, "Green" }
    ///         };
    ///     }
    /// };
    /// </code>
    /// </remarks>
    template <typename T>
    struct XmlEnumTraits
    {
        /// <summary>是否已为该枚举提供映射。</summary>
        static constexpr bool IsDefined = false;
    };

    /// <summary>映射工厂（放在子命名空间，避免与 Xml::XmlElement 类型重名）</summary>
    namespace Mapping
    {
        template <typename TOwner, typename TMember>
        /// <summary>函数 <c>Element</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="pointer">输入参数 <c>pointer</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr XmlMember<TOwner, TMember> Element(const char* name,
                                                                  TMember TOwner::* pointer)
        {
            return XmlMember<TOwner, TMember>{ name, pointer, XmlMappingKind::Element };
        }

        template <typename TOwner, typename TMember>
        /// <summary>
        /// 对应 [XmlElement] + [DefaultValue]：值等于 <paramref name="defaultValue"/>
        /// （按序列化后的文本比较）时整个元素省略。
        /// </summary>
        /// <param name="name">元素名。</param>
        /// <param name="pointer">成员指针。</param>
        /// <param name="defaultValue">默认值的文本形式。</param>
        /// <returns>映射描述。</returns>
        [[nodiscard]] constexpr XmlMember<TOwner, TMember> Element(const char* name,
                                                                  TMember TOwner::* pointer,
                                                                  const char* defaultValue)
        {
            return XmlMember<TOwner, TMember>{ name, pointer, XmlMappingKind::Element, nullptr,
                                               defaultValue };
        }

        template <typename TOwner, typename TMember>
        /// <summary>函数 <c>Attribute</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="pointer">输入参数 <c>pointer</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr XmlMember<TOwner, TMember> Attribute(const char* name,
                                                                    TMember TOwner::* pointer)
        {
            return XmlMember<TOwner, TMember>{ name, pointer, XmlMappingKind::Attribute };
        }

        template <typename TOwner, typename TMember>
        /// <summary>
        /// 对应 [XmlText]：成员值直接成为父元素的文本，不再包一层子元素。
        /// </summary>
        /// <param name="pointer">成员指针。</param>
        /// <returns>映射描述。</returns>
        /// <remarks>
        /// 一个元素最多只能有一个 Text 成员；与其它 Element 成员共存时，
        /// 读取走的 <c>InnerText()</c> 会把子元素的文本一并拼进来——.NET 的
        /// <c>XmlSerializer</c> 同样只允许"文本 + 属性"这种组合，这里保持一致。
        /// </remarks>
        [[nodiscard]] constexpr XmlMember<TOwner, TMember> Text(TMember TOwner::* pointer)
        {
            return XmlMember<TOwner, TMember>{ nullptr, pointer, XmlMappingKind::Text };
        }

        template <typename TOwner, typename TMember>
        /// <summary>
        /// 对应 [XmlArray] + [XmlArrayItem]：外层容器元素叫 <paramref name="name"/>，
        /// 每个元素再包一层 <paramref name="itemName"/>。
        /// </summary>
        /// <param name="name">容器元素名。</param>
        /// <param name="itemName">项元素名。</param>
        /// <param name="pointer">成员指针（必须是 List&lt;T&gt;）。</param>
        /// <returns>映射描述。</returns>
        [[nodiscard]] constexpr XmlMember<TOwner, TMember> Array(const char* name,
                                                                 const char* itemName,
                                                                 TMember TOwner::* pointer)
        {
            return XmlMember<TOwner, TMember>{ name, pointer, XmlMappingKind::Array, itemName };
        }

        template <typename TOwner, typename TMember>
        /// <summary>对应 [XmlIgnore]：该成员既不写也不读。</summary>
        /// <returns>映射描述。</returns>
        [[nodiscard]] constexpr XmlMember<TOwner, TMember> Ignore()
        {
            return XmlMember<TOwner, TMember>{ nullptr, nullptr, XmlMappingKind::Ignore };
        }
    }  // namespace Mapping

    /// <summary>契约主模板：未特化表示"该类型不能直接序列化"</summary>
    template <typename T>
    struct XmlTypeContract
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = false;
        /// <summary>保存 <c>RootName</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr const char* RootName = "";
    };

    /// <summary>判定是否为 ASL 的 List&lt;T&gt;</summary>
    template <typename T>
    struct IsListType : std::false_type
    {
    };

    template <typename TElement>
    /// <summary>类型 <c>IsListType</c>：职责与用法见下列公开成员。</summary>
    struct IsListType<Collections::List<TElement>> : std::true_type
    {
    };

    // ========================================================================
    //  前置声明
    // ========================================================================
    template <typename T, typename Enable = void>
    struct XmlValueCodec;

    template <typename T>
    /// <summary>执行 <c>WriteObjectMembers</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
    /// <param name="element">其类型与用途由方法签名决定。</param>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    void WriteObjectMembers(XmlElement& element, const T& value);

    template <typename T>
    /// <summary>执行 <c>ReadObjectMembers</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
    /// <param name="element">其类型与用途由方法签名决定。</param>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    bool ReadObjectMembers(const XmlElement& element, T& value);

    // ========================================================================
    //  值编解码
    // ========================================================================
    namespace Implementation
    {
        /// <summary>尝试完成 <c>TryParseInt64Text</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] inline bool TryParseInt64Text(const String& text, Int64& result) noexcept
        {
            const char* begin = text.CStr();
            if (begin == nullptr || *begin == '\0')
            {
                return false;
            }
            char* end = nullptr;
            const long long parsed = std::strtoll(begin, &end, 10);
            if (end == begin || *end != '\0')
            {
                return false;
            }
            result = static_cast<Int64>(parsed);
            return true;
        }

        /// <summary>尝试完成 <c>TryParseDoubleText</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] inline bool TryParseDoubleText(const String& text, double& result) noexcept
        {
            const char* begin = text.CStr();
            if (begin == nullptr || *begin == '\0')
            {
                return false;
            }
            char* end = nullptr;
            const double parsed = std::strtod(begin, &end);
            if (end == begin || *end != '\0')
            {
                return false;
            }
            result = parsed;
            return true;
        }

        /// <summary>执行 <c>EncodeBoolean</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String EncodeBoolean(bool value)
        {
            return value ? String("true") : String("false");
        }

        /// <summary>执行 <c>DecodeBoolean</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline bool DecodeBoolean(const String& text, bool& value) noexcept
        {
            if (text.CompareTo(String("true")) == 0 || text.CompareTo(String("1")) == 0)
            {
                value = true;
                return true;
            }
            if (text.CompareTo(String("false")) == 0 || text.CompareTo(String("0")) == 0)
            {
                value = false;
                return true;
            }
            return false;
        }

        /// <summary>函数 <c>FindChildElement</c>：按参数完成对应操作。</summary>
        /// <param name="parent">输入参数 <c>parent</c>。</param>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] inline const XmlElement* FindChildElement(const XmlElement& parent,
                                                               const String& name)
        {
            for (XmlNode* node : parent.ChildNodes())
            {
                if (node == nullptr || node->NodeType() != XmlNodeType::Element)
                {
                    continue;
                }
                if (node->LocalName().CompareTo(name) == 0)
                {
                    return static_cast<const XmlElement*>(node);
                }
            }
            return nullptr;
        }

        /// <summary>函数 <c>CollectChildElements</c>：按参数完成对应操作。</summary>
        /// <param name="parent">输入参数 <c>parent</c>。</param>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <returns>操作结果。</returns>
        inline void CollectChildElements(const XmlElement& parent, const String& name,
                                         Collections::List<const XmlElement*>& output)
        {
            for (XmlNode* node : parent.ChildNodes())
            {
                if (node == nullptr || node->NodeType() != XmlNodeType::Element)
                {
                    continue;
                }
                if (node->LocalName().CompareTo(name) == 0)
                {
                    output.PushBack(static_cast<const XmlElement*>(node));
                }
            }
        }

        /// <summary>构造并返回 <c>CreateChild</c> 描述的新实例或结果。</summary>
        /// <param name="parent">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline XmlElement* CreateChild(XmlElement& parent, const String& name)
        {
            XmlDocument* document = parent.OwnerDocument();
            if (document == nullptr)
            {
                return nullptr;
            }
            XmlElement* child = document->CreateElement(name);
            parent.AppendChild(child);
            return child;
        }
    }  // namespace Implementation

    // ========================================================================
    //  文本形式读写（所有标量编解码器共用）
    // ========================================================================
    namespace Implementation
    {
        template <typename T>
        /// <summary>执行 <c>WriteTextElement</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="parent">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteTextElement(XmlElement& parent, const String& name, const T& value)
        {
            XmlElement* child = CreateChild(parent, name);
            if (child == nullptr)
            {
                return;
            }
            XmlDocument* document = parent.OwnerDocument();
            child->AppendChild(document->CreateTextNode(XmlValueCodec<T>::Encode(value)));
        }

        template <typename T>
        /// <summary>执行 <c>ReadTextElement</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="parent">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ReadTextElement(const XmlElement& parent, const String& name, T& value)
        {
            const XmlElement* child = FindChildElement(parent, name);
            if (child == nullptr)
            {
                return false;
            }
            return XmlValueCodec<T>::Decode(child->InnerText(), value);
        }
    }  // namespace Implementation

    /// <summary>标量编解码器的公共基类：把 Encode / Decode 包装成元素读写</summary>
    template <typename T>
    struct XmlTextCodec
    {
        /// <summary>执行 <c>WriteElement</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="parent">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteElement(XmlElement& parent, const String& name, const T& value)
        {
            Implementation::WriteTextElement(parent, name, value);
        }

        /// <summary>执行 <c>ReadElement</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="parent">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool ReadElement(const XmlElement& parent, const String& name, T& value)
        {
            return Implementation::ReadTextElement(parent, name, value);
        }
    };

    /// <summary>基础编解码器：算术 / bool / String</summary>
    template <typename T, typename Enable>
    struct XmlValueCodec
    {
        static_assert(sizeof(T) == 0,
                      "XmlValueCodec<T> is not defined; specialize XmlValueCodec or declare an "
                      "XmlTypeContract<T>.");
    };

    template <typename T>
    /// <summary>类型 <c>XmlValueCodec</c>：职责与用法见下列公开成员。</summary>
    struct XmlValueCodec<T, EnableIf<std::is_integral_v<T> && !std::is_same_v<T, bool>>>
        : XmlTextCodec<T>
    {
        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const T& value)
        {
            return Runtime::Convert::ToString(static_cast<Int64>(value));
        }

        /// <summary>提供 <c>Decode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool Decode(const String& text, T& value)
        {
            Int64 parsed = 0;
            if (!Implementation::TryParseInt64Text(text.Trim(), parsed))
            {
                return false;
            }
            value = static_cast<T>(parsed);
            return true;
        }
    };

    template <typename T>
    /// <summary>类型 <c>XmlValueCodec</c>：职责与用法见下列公开成员。</summary>
    struct XmlValueCodec<T, EnableIf<std::is_floating_point_v<T>>>
        : XmlTextCodec<T>
    {
        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const T& value)
        {
            return Runtime::Convert::ToString(static_cast<double>(value));
        }

        /// <summary>提供 <c>Decode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool Decode(const String& text, T& value)
        {
            double parsed = 0.0;
            if (!Implementation::TryParseDoubleText(text.Trim(), parsed))
            {
                return false;
            }
            value = static_cast<T>(parsed);
            return true;
        }
    };

    /// <summary>枚举编解码器（需要 XmlEnumTraits&lt;T&gt; 特化）</summary>
    template <typename T>
    struct XmlValueCodec<T, EnableIf<std::is_enum_v<T> && XmlEnumTraits<T>::IsDefined>>
        : XmlTextCodec<T>
    {
        /// <summary>把枚举值写成它的映射名。</summary>
        /// <param name="value">枚举值。</param>
        /// <returns>名字。</returns>
        static String Encode(const T& value)
        {
            for (const XmlEnumEntry<T>& entry : XmlEnumTraits<T>::Entries())
            {
                if (entry.Value == value)
                {
                    return String(entry.Name);
                }
            }
            Runtime::ThrowHelpers::ThrowInvalidOperation(
                "XmlEnumTraits<T>::Entries() has no entry for this enum value.");
        }

        /// <summary>按映射名解析枚举值。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出：枚举值（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        static bool Decode(const String& text, T& value)
        {
            for (const XmlEnumEntry<T>& entry : XmlEnumTraits<T>::Entries())
            {
                if (text.CompareTo(String(entry.Name)) == 0)
                {
                    value = entry.Value;
                    return true;
                }
            }
            return false;
        }
    };

    template <>
    /// <summary>类型 <c>XmlValueCodec</c>：职责与用法见下列公开成员。</summary>
    struct XmlValueCodec<bool, void> : XmlTextCodec<bool>
    {
        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const bool& value)
        {
            return Implementation::EncodeBoolean(value);
        }

        /// <summary>提供 <c>Decode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool Decode(const String& text, bool& value)
        {
            return Implementation::DecodeBoolean(text.Trim(), value);
        }
    };

    template <>
    /// <summary>类型 <c>XmlValueCodec</c>：职责与用法见下列公开成员。</summary>
    struct XmlValueCodec<String, void> : XmlTextCodec<String>
    {
        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const String& value)
        {
            return value;
        }

        /// <summary>提供 <c>Decode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool Decode(const String& text, String& value)
        {
            value = text;
            return true;
        }
    };

    /// <summary>契约类型：嵌套对象</summary>
    template <typename T>
    struct XmlValueCodec<T, EnableIf<XmlTypeContract<T>::IsDefined>>
    {
        /// <summary>函数 <c>Encode</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const T&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static String Encode(const T&)
        {
            // 嵌套对象不能压成属性值
            Runtime::ThrowHelpers::ThrowInvalidOperation(
                "A type with XmlTypeContract cannot be encoded as an attribute value.");
        }

        /// <summary>函数 <c>Decode</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const String&amp;</c>。</param>
        /// <param name="arg2">输入参数 <c>T&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        static bool Decode(const String&, T&)
        {
            return false;
        }

        /// <summary>执行 <c>WriteElement</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="parent">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteElement(XmlElement& parent, const String& name, const T& value)
        {
            XmlElement* child = Implementation::CreateChild(parent, name);
            if (child != nullptr)
            {
                WriteObjectMembers(*child, value);
            }
        }

        /// <summary>执行 <c>ReadElement</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="parent">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool ReadElement(const XmlElement& parent, const String& name, T& value)
        {
            const XmlElement* child = Implementation::FindChildElement(parent, name);
            if (child == nullptr)
            {
                return false;
            }
            return ReadObjectMembers(*child, value);
        }
    };

    /// <summary>列表：平铺为同名重复元素</summary>
    template <typename TElement>
    struct XmlValueCodec<Collections::List<TElement>, void>
    {
        /// <summary>函数 <c>Encode</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Collections::List&lt;TElement&gt;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static String Encode(const Collections::List<TElement>&)
        {
            Runtime::ThrowHelpers::ThrowInvalidOperation(
                "A List cannot be encoded as an attribute value.");
        }

        /// <summary>函数 <c>Decode</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const String&amp;</c>。</param>
        /// <param name="arg2">输入参数 <c>Collections::List&lt;TElement&gt;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        static bool Decode(const String&, Collections::List<TElement>&)
        {
            return false;
        }

        /// <summary>函数 <c>WriteElement</c>：按参数完成对应操作。</summary>
        /// <param name="parent">输入参数 <c>parent</c>。</param>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        static void WriteElement(XmlElement& parent, const String& name,
                                 const Collections::List<TElement>& value)
        {
            for (SizeType i = 0; i < value.Count(); ++i)
            {
                XmlValueCodec<TElement>::WriteElement(parent, name, value[i]);
            }
        }

        /// <summary>函数 <c>ReadElement</c>：按参数完成对应操作。</summary>
        /// <param name="parent">输入参数 <c>parent</c>。</param>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        static bool ReadElement(const XmlElement& parent, const String& name,
                                Collections::List<TElement>& value)
        {
            Collections::List<const XmlElement*> children;
            Implementation::CollectChildElements(parent, name, children);
            value.Clear();
            value.Reserve(name.Length());
            for (SizeType i = 0; i < children.Count(); ++i)
            {
                TElement item{};
                if constexpr (XmlTypeContract<TElement>::IsDefined)
                {
                    (void)ReadObjectMembers(*children[i], item);
                    value.PushBack(std::move(item));
                }
                else
                {
                    if (XmlValueCodec<TElement>::Decode(children[i]->InnerText(), item))
                    {
                        value.PushBack(std::move(item));
                    }
                }
            }
            return !children.IsEmpty();
        }
    };

    // ========================================================================
    //  成员读写
    // ========================================================================
    template <typename TOwner, typename TMember, typename TObject>
    /// <summary>函数 <c>WriteMember</c>：按参数完成对应操作。</summary>
    /// <param name="element">输入参数 <c>element</c>。</param>
    /// <param name="member">输入参数 <c>member</c>。</param>
    /// <param name="object">输入参数 <c>object</c>。</param>
    /// <returns>操作结果。</returns>
    void WriteMember(XmlElement& element, const XmlMember<TOwner, TMember>& member,
                     const TObject& object)
    {
        if (member.Kind == XmlMappingKind::Ignore)
        {
            return;
        }

        const TMember& value = object.*(member.Pointer);

        // [DefaultValue]：序列化文本与默认值相同时整个成员省略。
        // 集合与嵌套契约类型没有"单一文本形式"，这里不对它们生效。
        if (member.Default != nullptr)
        {
            if constexpr (!IsListType<TMember>::value && !XmlTypeContract<TMember>::IsDefined)
            {
                if (XmlValueCodec<TMember>::Encode(value).CompareTo(String(member.Default)) == 0)
                {
                    return;
                }
            }
        }

        if (member.Kind == XmlMappingKind::Attribute)
        {
            if constexpr (XmlTypeContract<TMember>::IsDefined || IsListType<TMember>::value)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "Only scalar members can be mapped to XML attributes.");
            }
            else
            {
                element.SetAttribute(String(member.Name), XmlValueCodec<TMember>::Encode(value));
            }
            return;
        }

        if (member.Kind == XmlMappingKind::Text)
        {
            if constexpr (XmlTypeContract<TMember>::IsDefined || IsListType<TMember>::value)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "Only scalar members can be mapped to XML text.");
            }
            else
            {
                XmlDocument* document = element.OwnerDocument();
                element.AppendChild(
                    document->CreateTextNode(XmlValueCodec<TMember>::Encode(value)));
            }
            return;
        }

        if (member.Kind == XmlMappingKind::Array)
        {
            if constexpr (!IsListType<TMember>::value)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "XmlMappingKind::Array requires a List<T> member.");
            }
            else
            {
                XmlElement* container = Implementation::CreateChild(element, String(member.Name));
                if (container == nullptr)
                {
                    return;
                }
                const char* itemName = (member.ItemName != nullptr) ? member.ItemName : member.Name;
                for (SizeType index = 0; index < value.Count(); ++index)
                {
                    XmlValueCodec<typename TMember::ValueType>::WriteElement(
                        *container, String(itemName), value[index]);
                }
            }
            return;
        }

        XmlValueCodec<TMember>::WriteElement(element, String(member.Name), value);
    }

    template <typename TOwner, typename TMember, typename TObject>
    /// <summary>函数 <c>ReadMember</c>：按参数完成对应操作。</summary>
    /// <param name="element">输入参数 <c>element</c>。</param>
    /// <param name="member">输入参数 <c>member</c>。</param>
    /// <param name="object">输入参数 <c>object</c>。</param>
    /// <returns>操作结果。</returns>
    void ReadMember(const XmlElement& element, const XmlMember<TOwner, TMember>& member,
                    TObject& object)
    {
        if (member.Kind == XmlMappingKind::Ignore)
        {
            return;
        }

        TMember& value = object.*(member.Pointer);

        if (member.Kind == XmlMappingKind::Attribute)
        {
            if (element.HasAttribute(String(member.Name)))
            {
                XmlValueCodec<TMember>::Decode(element.GetAttribute(String(member.Name)), value);
            }
            return;
        }

        if (member.Kind == XmlMappingKind::Text)
        {
            XmlValueCodec<TMember>::Decode(element.InnerText(), value);
            return;
        }

        if (member.Kind == XmlMappingKind::Array)
        {
            if constexpr (!IsListType<TMember>::value)
            {
                return;
            }
            else
            {
                const XmlElement* container =
                    Implementation::FindChildElement(element, String(member.Name));
                if (container == nullptr)
                {
                    return;
                }
                const char* itemName = (member.ItemName != nullptr) ? member.ItemName : member.Name;
                Collections::List<const XmlElement*> children;
                Implementation::CollectChildElements(*container, String(itemName), children);
                value.Clear();
                for (SizeType index = 0; index < children.Count(); ++index)
                {
                    typename TMember::ValueType item{};
                    if constexpr (XmlTypeContract<typename TMember::ValueType>::IsDefined)
                    {
                        (void)ReadObjectMembers(*children[index], item);
                    }
                    else
                    {
                        (void)XmlValueCodec<typename TMember::ValueType>::Decode(
                            children[index]->InnerText(), item);
                    }
                    value.PushBack(std::move(item));
                }
            }
            return;
        }

        XmlValueCodec<TMember>::ReadElement(element, String(member.Name), value);
    }

    template <typename T, typename TTuple, SizeType... Indices>
    /// <summary>函数 <c>WriteMembersImpl</c>：按参数完成对应操作。</summary>
    /// <param name="element">输入参数 <c>element</c>。</param>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <param name="members">输入参数 <c>members</c>。</param>
    /// <param name="arg4">输入参数 <c>std::index_sequence&lt;Indices...&gt;</c>。</param>
    /// <returns>操作结果。</returns>
    void WriteMembersImpl(XmlElement& element, const T& value, const TTuple& members,
                          std::index_sequence<Indices...>)
    {
        (WriteMember(element, std::get<Indices>(members), value), ...);
    }

    template <typename T, typename TTuple, SizeType... Indices>
    /// <summary>函数 <c>ReadMembersImpl</c>：按参数完成对应操作。</summary>
    /// <param name="element">输入参数 <c>element</c>。</param>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <param name="members">输入参数 <c>members</c>。</param>
    /// <param name="arg4">输入参数 <c>std::index_sequence&lt;Indices...&gt;</c>。</param>
    /// <returns>操作结果。</returns>
    void ReadMembersImpl(const XmlElement& element, T& value, const TTuple& members,
                         std::index_sequence<Indices...>)
    {
        (ReadMember(element, std::get<Indices>(members), value), ...);
    }

    template <typename T>
    /// <summary>执行 <c>WriteObjectMembers</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
    /// <param name="element">其类型与用途由方法签名决定。</param>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    void WriteObjectMembers(XmlElement& element, const T& value)
    {
        static_assert(XmlTypeContract<T>::IsDefined,
                      "XmlTypeContract<T> must be specialized before serializing T.");
        const auto members = XmlTypeContract<T>::Members();
        WriteMembersImpl(element, value, members,
                         std::make_index_sequence<std::tuple_size_v<decltype(members)>>{});
    }

    template <typename T>
    /// <summary>执行 <c>ReadObjectMembers</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
    /// <param name="element">其类型与用途由方法签名决定。</param>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    bool ReadObjectMembers(const XmlElement& element, T& value)
    {
        static_assert(XmlTypeContract<T>::IsDefined,
                      "XmlTypeContract<T> must be specialized before deserializing T.");
        const auto members = XmlTypeContract<T>::Members();
        ReadMembersImpl(element, value, members,
                        std::make_index_sequence<std::tuple_size_v<decltype(members)>>{});
        return true;
    }

    // ========================================================================
    //  XmlSerializer<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>XmlSerializer</c>：职责与用法见下列公开成员。</summary>
    class XmlSerializer
    {
    public:
        /// <summary>提供 <c>XmlSerializer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlSerializer() = default;
        /// <summary>提供 <c>XmlSerializer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="rootName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit XmlSerializer(String rootName) : rootName(std::move(rootName)) {}

        /// <summary>提供 <c>RootName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String RootName() const
        {
            if (!rootName.IsEmpty())
            {
                return rootName;
            }
            /// <summary>字段 <c>declared</c>：保存所属类型的状态。</summary>
            const char* declared = XmlTypeContract<T>::RootName;
            if (declared != nullptr && *declared != '\0')
            {
                return String(declared);
            }
            return String("Root");
        }

        /// <summary>设置 <c>SetRootName</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetRootName(const String& value) { rootName = value; }

        /// <summary>序列化为 XML 文本（含 XML 声明）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Serialize(const T& value) const
        {
            XmlDocument document;
            XmlElement* root = document.CreateElement(RootName());
            document.AppendChild(root);
            WriteObjectMembers(*root, value);
            return String("<?xml version=\"1.0\" encoding=\"utf-8\"?>") + document.OuterXml();
        }

        /// <summary>序列化到文件（失败返回 false）</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool SerializeToFile(const String& path, const T& value) const
        {
            return IO::File::WriteAllText(path, Serialize(value));
        }

        /// <summary>从 XML 文本反序列化</summary>
        /// <param name="xml">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Deserialize(const String& xml, T& value) const
        {
            XmlDocument document;
            try
            {
                document.LoadXml(xml);
            }
            catch (const Runtime::Exception&)
            {
                return false;
            }
            XmlElement* root = document.DocumentElement();
            if (root == nullptr)
            {
                return false;
            }
            return ReadObjectMembers(*root, value);
        }

        /// <summary>反序列化并返回新对象（失败抛 XmlException）</summary>
        /// <param name="xml">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Deserialize(const String& xml) const
        {
            T value{};
            if (!Deserialize(xml, value))
            {
                Runtime::ThrowHelpers::ThrowException("Failed to deserialize the XML document.");
            }
            return value;
        }

        /// <summary>提供 <c>DeserializeFromFile</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool DeserializeFromFile(const String& path, T& value) const
        {
            if (!IO::File::Exists(path))
            {
                return false;
            }
            return Deserialize(IO::File::ReadAllText(path), value);
        }

    private:
        /// <summary>保存 <c>rootName</c> 的状态；类型与取值范围见声明。</summary>
        String rootName;
    };

}  // namespace ASL::Xml::Serialization
