#pragma once

// ============================================================================
//  ASL/Xml/Schema/XmlSchema.h
//  XML Schema（XSD 1.0 子集）——对应 System.Xml.Schema
//
//  支持范围
//  --------------------------------------------------------------------------
//  * 全局 / 局部 element、attribute，minOccurs / maxOccurs、nillable、
//    default / fixed、ref（按名字解析到全局声明）
//  * complexType：sequence / choice / all（单层分组）、attribute、
//    anyAttribute、mixed 标记
//  * simpleType：restriction + enumeration / pattern / length / minLength /
//    maxLength / minInclusive / maxInclusive / minExclusive / maxExclusive /
//    totalDigits / fractionDigits
//  * 内建类型：string / normalizedString / token / boolean / decimal / float /
//    double / integer 家族 / date / dateTime / time / duration / anyURI /
//    hexBinary / base64Binary
//  * 校验：结构（元素顺序与出现次数、必需属性、未声明属性）+ 文本值
//    （词法 + 面元 facet），错误通过事件回调逐条上报
//
//  不支持（保持显式）
//  --------------------------------------------------------------------------
//  * xs:import / xs:include / 命名空间感知（本库的 XmlDocument 不做命名空间
//    解析，校验按 local name 匹配）
//  * substitutionGroup、key / keyref / unique、complexContent 派生、
//    simpleContent 扩展、xs:list / xs:union
//
//  用法
//  --------------------------------------------------------------------------
//      XmlSchemaSet schemas;
//      schemas.Add(String("urn:demo"), String(xsdText));
//      schemas.Compile();
//
//      schemas.Validate(document, [](const XmlSchemaValidationException& error)
//      {
//          std::printf("%s\n", error.Message().CStr());
//      });
// ============================================================================

#include "../../Collections/Dictionary.h"
#include "../../Collections/List.h"
#include "../../Core/Delegate.h"
#include "../../Core/Types.h"
#include "../../Core/Utility.h"
#include "../../Runtime/Convert.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Text/RegularExpressions.h"
#include "../XmlNode.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <utility>

namespace ASL::Xml::Schema
{
    // ========================================================================
    //  异常与事件
    // ========================================================================
    /// <summary>类型 <c>XmlSchemaException</c>：职责与用法见下列公开成员。</summary>
    class XmlSchemaException : public Runtime::SystemException
    {
    public:
        /// <summary>构造默认 schema 异常，消息为 "XML schema error"、行列号为 0。用于 schema 解析或编译失败但无具体位置信息的场合。</summary>
        XmlSchemaException() noexcept : Runtime::SystemException(String("XML schema error")) {}

        /// <summary>构造带诊断消息与出错位置的 schema 异常。位置信息在源文档不记录行号时可为 0；校验回调抛出的异常通常通过事件而非 throw 上报。</summary>
        /// <param name="text">人类可读的错误描述；按值传入并移入基类。</param>
        /// <param name="line">出错行号，1 基；未知时传 0。</param>
        /// <param name="position">出错列号，1 基；未知时传 0。</param>
        explicit XmlSchemaException(String text, Int64 line = 0, Int64 position = 0) noexcept
            : Runtime::SystemException(std::move(text))
            , lineNumber(line)
            , linePosition(position)
        {}

        /// <summary>返回异常关联的行号，对应 XSD 源文档或待校验 XML 中出错的位置。</summary>
        /// <returns>1 基行号；位置未知时为 0。</returns>
        [[nodiscard]] Int64 LineNumber() const noexcept { return lineNumber; }
        /// <summary>返回异常关联的列号（行内位置）。</summary>
        /// <returns>1 基列号；位置未知时为 0。</returns>
        [[nodiscard]] Int64 LinePosition() const noexcept { return linePosition; }

    private:
        /// <summary>出错行号，1 基；源不提供位置时保持 0。</summary>
        Int64 lineNumber = 0;
        /// <summary>出错列号，1 基；源不提供位置时保持 0。</summary>
        Int64 linePosition = 0;
    };

    /// <summary>类型 <c>XmlSchemaValidationException</c>：职责与用法见下列公开成员。</summary>
    class XmlSchemaValidationException : public XmlSchemaException
    {
    public:
        /// <summary>别名 <c>XmlSchemaException::XmlSchemaException</c>：等价于声明中的目标类型。</summary>
        using XmlSchemaException::XmlSchemaException;
    };

    /// <summary>别名 <c>XmlSchemaValidationEventHandler</c>：等价于声明中的目标类型。</summary>
    using XmlSchemaValidationEventHandler = Delegate<void(const XmlSchemaValidationException&)>;

    // ========================================================================
    //  XmlTypeCode —— 内建类型编号（与 System.Xml.Schema.XmlTypeCode 对齐）
    // ========================================================================
    /// <summary>类型 <c>XmlTypeCode</c>：职责与用法见下列公开成员。</summary>
    enum class XmlTypeCode : Int32
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Item</c>。</summary>
        Item,
        /// <summary>枚举值 <c>Node</c>。</summary>
        Node,
        /// <summary>枚举值 <c>Document</c>。</summary>
        Document,
        /// <summary>枚举值 <c>Element</c>。</summary>
        Element,
        /// <summary>枚举值 <c>Attribute</c>。</summary>
        Attribute,
        /// <summary>枚举值 <c>Namespace</c>。</summary>
        Namespace,
        /// <summary>枚举值 <c>ProcessingInstruction</c>。</summary>
        ProcessingInstruction,
        /// <summary>枚举值 <c>Comment</c>。</summary>
        Comment,
        /// <summary>枚举值 <c>Text</c>。</summary>
        Text,
        /// <summary>枚举值 <c>AnyAtomicType</c>。</summary>
        AnyAtomicType,
        /// <summary>枚举值 <c>UntypedAtomic</c>。</summary>
        UntypedAtomic,
        /// <summary>枚举值 <c>String</c>。</summary>
        String,
        /// <summary>枚举值 <c>Boolean</c>。</summary>
        Boolean,
        /// <summary>枚举值 <c>Decimal</c>。</summary>
        Decimal,
        /// <summary>枚举值 <c>Float</c>。</summary>
        Float,
        /// <summary>枚举值 <c>Double</c>。</summary>
        Double,
        /// <summary>枚举值 <c>Duration</c>。</summary>
        Duration,
        /// <summary>枚举值 <c>DateTime</c>。</summary>
        DateTime,
        /// <summary>枚举值 <c>Time</c>。</summary>
        Time,
        /// <summary>枚举值 <c>Date</c>。</summary>
        Date,
        /// <summary>枚举值 <c>GYearMonth</c>。</summary>
        GYearMonth,
        /// <summary>枚举值 <c>GYear</c>。</summary>
        GYear,
        /// <summary>枚举值 <c>GMonthDay</c>。</summary>
        GMonthDay,
        /// <summary>枚举值 <c>GDay</c>。</summary>
        GDay,
        /// <summary>枚举值 <c>GMonth</c>。</summary>
        GMonth,
        /// <summary>枚举值 <c>HexBinary</c>。</summary>
        HexBinary,
        /// <summary>枚举值 <c>Base64Binary</c>。</summary>
        Base64Binary,
        /// <summary>枚举值 <c>AnyUri</c>。</summary>
        AnyUri,
        /// <summary>枚举值 <c>QName</c>。</summary>
        QName,
        /// <summary>枚举值 <c>Notation</c>。</summary>
        Notation,
        /// <summary>枚举值 <c>NormalizedString</c>。</summary>
        NormalizedString,
        /// <summary>枚举值 <c>Token</c>。</summary>
        Token,
        /// <summary>枚举值 <c>Language</c>。</summary>
        Language,
        /// <summary>枚举值 <c>Name</c>。</summary>
        Name,
        /// <summary>枚举值 <c>NCName</c>。</summary>
        NCName,
        /// <summary>枚举值 <c>Id</c>。</summary>
        Id,
        /// <summary>枚举值 <c>Idref</c>。</summary>
        Idref,
        /// <summary>枚举值 <c>Entity</c>。</summary>
        Entity,
        /// <summary>枚举值 <c>Integer</c>。</summary>
        Integer,
        /// <summary>枚举值 <c>NonPositiveInteger</c>。</summary>
        NonPositiveInteger,
        /// <summary>枚举值 <c>NegativeInteger</c>。</summary>
        NegativeInteger,
        /// <summary>枚举值 <c>Long</c>。</summary>
        Long,
        /// <summary>枚举值 <c>Int</c>。</summary>
        Int,
        /// <summary>枚举值 <c>Short</c>。</summary>
        Short,
        /// <summary>枚举值 <c>Byte</c>。</summary>
        Byte,
        /// <summary>枚举值 <c>NonNegativeInteger</c>。</summary>
        NonNegativeInteger,
        /// <summary>枚举值 <c>UnsignedLong</c>。</summary>
        UnsignedLong,
        /// <summary>枚举值 <c>UnsignedInt</c>。</summary>
        UnsignedInt,
        /// <summary>枚举值 <c>UnsignedShort</c>。</summary>
        UnsignedShort,
        /// <summary>枚举值 <c>UnsignedByte</c>。</summary>
        UnsignedByte,
        /// <summary>枚举值 <c>PositiveInteger</c>。</summary>
        PositiveInteger
    };

    /// <summary>把内建类型编号映射回其规范名称字符串（如 XmlTypeCode::Int → "Int"），与 System.Xml.Schema.XmlTypeCode 的枚举名一致。用于错误消息与诊断输出。</summary>
    /// <param name="code">要转换的类型编号。</param>
    /// <returns>类型名的静态 C 字符串；未知或 None 时返回 "None"。返回指针指向静态存储，无需释放。</returns>
    [[nodiscard]] inline const char* XmlTypeCodeName(XmlTypeCode code) noexcept
    {
        switch (code)
        {
        case XmlTypeCode::None:                return "None";
        case XmlTypeCode::Item:                return "Item";
        case XmlTypeCode::Node:                return "Node";
        case XmlTypeCode::Document:            return "Document";
        case XmlTypeCode::Element:             return "Element";
        case XmlTypeCode::Attribute:           return "Attribute";
        case XmlTypeCode::Namespace:           return "Namespace";
        case XmlTypeCode::ProcessingInstruction: return "ProcessingInstruction";
        case XmlTypeCode::Comment:             return "Comment";
        case XmlTypeCode::Text:                return "Text";
        case XmlTypeCode::AnyAtomicType:       return "AnyAtomicType";
        case XmlTypeCode::UntypedAtomic:       return "UntypedAtomic";
        case XmlTypeCode::String:              return "String";
        case XmlTypeCode::Boolean:             return "Boolean";
        case XmlTypeCode::Decimal:             return "Decimal";
        case XmlTypeCode::Float:               return "Float";
        case XmlTypeCode::Double:              return "Double";
        case XmlTypeCode::Duration:            return "Duration";
        case XmlTypeCode::DateTime:            return "DateTime";
        case XmlTypeCode::Time:                return "Time";
        case XmlTypeCode::Date:                return "Date";
        case XmlTypeCode::GYearMonth:          return "GYearMonth";
        case XmlTypeCode::GYear:               return "GYear";
        case XmlTypeCode::GMonthDay:           return "GMonthDay";
        case XmlTypeCode::GDay:                return "GDay";
        case XmlTypeCode::GMonth:              return "GMonth";
        case XmlTypeCode::HexBinary:           return "HexBinary";
        case XmlTypeCode::Base64Binary:        return "Base64Binary";
        case XmlTypeCode::AnyUri:              return "AnyUri";
        case XmlTypeCode::QName:               return "QName";
        case XmlTypeCode::Notation:            return "Notation";
        case XmlTypeCode::NormalizedString:    return "NormalizedString";
        case XmlTypeCode::Token:               return "Token";
        case XmlTypeCode::Language:            return "Language";
        case XmlTypeCode::Name:                return "Name";
        case XmlTypeCode::NCName:              return "NCName";
        case XmlTypeCode::Id:                  return "Id";
        case XmlTypeCode::Idref:               return "Idref";
        case XmlTypeCode::Entity:              return "Entity";
        case XmlTypeCode::Integer:             return "Integer";
        case XmlTypeCode::NonPositiveInteger:  return "NonPositiveInteger";
        case XmlTypeCode::NegativeInteger:     return "NegativeInteger";
        case XmlTypeCode::Long:                return "Long";
        case XmlTypeCode::Int:                 return "Int";
        case XmlTypeCode::Short:               return "Short";
        case XmlTypeCode::Byte:                return "Byte";
        case XmlTypeCode::NonNegativeInteger:  return "NonNegativeInteger";
        case XmlTypeCode::UnsignedLong:        return "UnsignedLong";
        case XmlTypeCode::UnsignedInt:         return "UnsignedInt";
        case XmlTypeCode::UnsignedShort:       return "UnsignedShort";
        case XmlTypeCode::UnsignedByte:        return "UnsignedByte";
        case XmlTypeCode::PositiveInteger:     return "PositiveInteger";
        }
        return "None";
    }

    /// <summary>把 XSD 类型名解析为内建类型编号，支持带命名空间前缀（xs:/xsd: 等）与不带前缀两种写法，按最后一个冒号后的本地名匹配。"anyType"/"anySimpleType" 归一为 Item/AnyAtomicType。</summary>
    /// <param name="name">类型名字符串，可含命名空间前缀；为空或不认识时返回 None。</param>
    /// <returns>匹配的内建 XmlTypeCode；未识别的名称返回 XmlTypeCode::None。</returns>
    [[nodiscard]] inline XmlTypeCode TypeCodeFromName(const String& name) noexcept
    {
        SizeType start = 0;
        const SizeType colon = name.LastIndexOf(':');
        if (colon != InvalidIndex)
        {
            start = colon + 1;
        }
        const String local = name.SubString(start, name.Length() - start);

        struct Entry
        {
            /// <summary>XSD 内建类型的本地名（不含命名空间前缀）。</summary>
            const char* name;
            /// <summary>该名称对应的内建类型编号。</summary>
            XmlTypeCode code;
        };
        static const Entry entries[] = {
            { "string", XmlTypeCode::String },
            { "normalizedString", XmlTypeCode::NormalizedString },
            { "token", XmlTypeCode::Token },
            { "language", XmlTypeCode::Language },
            { "Name", XmlTypeCode::Name },
            { "NCName", XmlTypeCode::NCName },
            { "ID", XmlTypeCode::Id },
            { "IDREF", XmlTypeCode::Idref },
            { "ENTITY", XmlTypeCode::Entity },
            { "anyURI", XmlTypeCode::AnyUri },
            { "boolean", XmlTypeCode::Boolean },
            { "decimal", XmlTypeCode::Decimal },
            { "float", XmlTypeCode::Float },
            { "double", XmlTypeCode::Double },
            { "duration", XmlTypeCode::Duration },
            { "dateTime", XmlTypeCode::DateTime },
            { "time", XmlTypeCode::Time },
            { "date", XmlTypeCode::Date },
            { "gYearMonth", XmlTypeCode::GYearMonth },
            { "gYear", XmlTypeCode::GYear },
            { "gMonthDay", XmlTypeCode::GMonthDay },
            { "gDay", XmlTypeCode::GDay },
            { "gMonth", XmlTypeCode::GMonth },
            { "hexBinary", XmlTypeCode::HexBinary },
            { "base64Binary", XmlTypeCode::Base64Binary },
            { "QName", XmlTypeCode::QName },
            { "NOTATION", XmlTypeCode::Notation },
            { "integer", XmlTypeCode::Integer },
            { "nonPositiveInteger", XmlTypeCode::NonPositiveInteger },
            { "negativeInteger", XmlTypeCode::NegativeInteger },
            { "long", XmlTypeCode::Long },
            { "int", XmlTypeCode::Int },
            { "short", XmlTypeCode::Short },
            { "byte", XmlTypeCode::Byte },
            { "nonNegativeInteger", XmlTypeCode::NonNegativeInteger },
            { "unsignedLong", XmlTypeCode::UnsignedLong },
            { "unsignedInt", XmlTypeCode::UnsignedInt },
            { "unsignedShort", XmlTypeCode::UnsignedShort },
            { "unsignedByte", XmlTypeCode::UnsignedByte },
            { "positiveInteger", XmlTypeCode::PositiveInteger },
            { "anyType", XmlTypeCode::Item },
            { "anySimpleType", XmlTypeCode::AnyAtomicType }
        };

        for (const Entry& entry : entries)
        {
            if (local.CompareTo(String(entry.name)) == 0)
            {
                return entry.code;
            }
        }
        return XmlTypeCode::None;
    }

    // ========================================================================
    //  基础组件
    // ========================================================================
    /// <summary>类型 <c>XmlSchemaObject</c>：职责与用法见下列公开成员。</summary>
    class XmlSchemaObject
    {
    public:
        /// <summary>构造 schema 对象，Id 为空串、位置为 0。所有 XSD 组件（element、type、facet 等）的公共基类。</summary>
        XmlSchemaObject() = default;
        /// <summary>虚析构，保证通过基类指针删除派生 schema 组件时行为正确。</summary>
        virtual ~XmlSchemaObject() = default;

        /// <summary>返回组件的 xs:ID 属性值，用于在 schema 内唯一标识该组件；未设置时为空串。</summary>
        /// <returns>Id 字符串的常量引用。</returns>
        [[nodiscard]] const String& Id() const noexcept { return id; }
        /// <summary>设置组件的 xs:ID 标识，schema 对象中应全局唯一。</summary>
        /// <param name="value">要设置的 ID 字符串；空串表示无 ID。</param>
        void SetId(const String& value) { id = value; }

        /// <summary>返回该组件在 XSD 源文档中的行号，用于定位校验或解析错误。</summary>
        /// <returns>1 基行号；未记录时为 0。</returns>
        [[nodiscard]] Int64 LineNumber() const noexcept { return lineNumber; }
        /// <summary>返回该组件在 XSD 源文档中的列号。</summary>
        /// <returns>1 基列号；未记录时为 0。</returns>
        [[nodiscard]] Int64 LinePosition() const noexcept { return linePosition; }

    protected:
        /// <summary>xs:ID 标识字符串。</summary>
        String id;
        /// <summary>XSD 源中的行号，1 基；当前解析器未填充时保持 0。</summary>
        Int64 lineNumber = 0;
        /// <summary>XSD 源中的列号，1 基；当前解析器未填充时保持 0。</summary>
        Int64 linePosition = 0;
    };

    /// <summary>类型 <c>XmlSchemaAnnotated</c>：职责与用法见下列公开成员。</summary>
    class XmlSchemaAnnotated : public XmlSchemaObject
    {
    public:
        /// <summary>返回组件的 xs:annotation 文档文本，供工具生成文档用，不参与校验语义。</summary>
        /// <returns>注解字符串的常量引用；未设置时为空串。</returns>
        [[nodiscard]] const String& Annotation() const noexcept { return annotation; }
        /// <summary>设置组件的 xs:annotation 文档文本。</summary>
        /// <param name="value">注解文本；空串表示无注解。</param>
        void SetAnnotation(const String& value) { annotation = value; }

    protected:
        /// <summary>xs:annotation 的文档文本。</summary>
        String annotation;
    };

    /// <summary>类型 <c>XmlSchemaFacetType</c>：职责与用法见下列公开成员。</summary>
    enum class XmlSchemaFacetType : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Enumeration</c>。</summary>
        Enumeration,
        /// <summary>枚举值 <c>Pattern</c>。</summary>
        Pattern,
        /// <summary>枚举值 <c>Length</c>。</summary>
        Length,
        /// <summary>枚举值 <c>MinLength</c>。</summary>
        MinLength,
        /// <summary>枚举值 <c>MaxLength</c>。</summary>
        MaxLength,
        /// <summary>枚举值 <c>MinInclusive</c>。</summary>
        MinInclusive,
        /// <summary>枚举值 <c>MaxInclusive</c>。</summary>
        MaxInclusive,
        /// <summary>枚举值 <c>MinExclusive</c>。</summary>
        MinExclusive,
        /// <summary>枚举值 <c>MaxExclusive</c>。</summary>
        MaxExclusive,
        /// <summary>枚举值 <c>TotalDigits</c>。</summary>
        TotalDigits,
        /// <summary>枚举值 <c>FractionDigits</c>。</summary>
        FractionDigits,
        /// <summary>枚举值 <c>WhiteSpace</c>。</summary>
        WhiteSpace
    };

    /// <summary>类型 <c>XmlSchemaFacet</c>：职责与用法见下列公开成员。</summary>
    class XmlSchemaFacet : public XmlSchemaAnnotated
    {
    public:
        /// <summary>构造一个未指定类型的空面元（facet），类型默认为 None。校验时应避免将此类面元加入简单类型。</summary>
        XmlSchemaFacet() = default;
        /// <summary>构造指定类型与取值的面元，对应 XSD 中 restriction 下的一个约束子节点（如 enumeration value="..."）。</summary>
        /// <param name="type">面元种类（枚举、模式、长度、边界等）。</param>
        /// <param name="value">面元的 value 属性文本，按值传入并移入存储。</param>
        XmlSchemaFacet(XmlSchemaFacetType type, String value)
            : facetType(type)
            , facetValue(std::move(value))
        {}

        /// <summary>返回面元种类，决定校验时按枚举、正则、长度还是数值边界解释 Value。</summary>
        /// <returns>面元类型枚举；默认构造的对象为 None。</returns>
        [[nodiscard]] XmlSchemaFacetType FacetType() const noexcept { return facetType; }
        /// <summary>返回面元的 value 属性文本，其语义随 FacetType 变化（模式串、边界数、枚举值等）。</summary>
        /// <returns>面元取值字符串的常量引用。</returns>
        [[nodiscard]] const String& Value() const noexcept { return facetValue; }
        /// <summary>返回该面元是否被标记为 fixed（xs:fixed），即派生类型不可覆盖它。</summary>
        /// <returns>为 true 表示该约束固定不可重写；当前校验器不强制此约束。</returns>
        [[nodiscard]] bool IsFixed() const noexcept { return isFixed; }

        /// <summary>设置面元的 fixed 标记，对应 XSD 的 fixed 属性。</summary>
        /// <param name="value">true 表示该面元不可被派生类型覆盖。</param>
        void SetFixed(bool value) noexcept { isFixed = value; }

    private:
        /// <summary>面元种类。</summary>
        XmlSchemaFacetType facetType = XmlSchemaFacetType::None;
        /// <summary>面元的 value 属性文本。</summary>
        String facetValue;
        /// <summary>面元的 fixed 标记。</summary>
        bool isFixed = false;
    };

    // ---- 简单类型 ----------------------------------------------------------
    /// <summary>类型 <c>XmlSchemaSimpleType</c>：职责与用法见下列公开成员。</summary>
    class XmlSchemaSimpleType : public XmlSchemaAnnotated
    {
    public:
        /// <summary>构造一个简单类型定义（xs:simpleType），其类型名为空表示匿名类型，需由调用方设置基类型与面元。</summary>
        XmlSchemaSimpleType() = default;

        /// <summary>返回简单类型的名称（xs:simpleType 的 name 属性）；匿名类型返回空串。</summary>
        /// <returns>类型名字符串的常量引用。</returns>
        [[nodiscard]] const String& TypeName() const noexcept { return typeName; }
        /// <summary>设置简单类型名，对应 xs:simpleType 的 name 属性。</summary>
        /// <param name="value">类型名；空串表示匿名。</param>
        void SetTypeName(const String& value) { typeName = value; }

        /// <summary>返回该类型 restriction 的基类型名，可能是内建类型（如 xs:string），也可能是 schema 中的另一个命名简单类型。空串表示回退到 xs:string。</summary>
        /// <returns>基类型名字符串；未设置时为空。</returns>
        [[nodiscard]] const String& BaseTypeName() const noexcept { return baseTypeName; }
        /// <summary>设置 restriction 的基类型名。</summary>
        /// <param name="value">基类型名，可带前缀（如 xs:int）或为另一命名简单类型。</param>
        void SetBaseTypeName(const String& value) { baseTypeName = value; }

        /// <summary>返回该简单类型上所有约束面元（enumeration、pattern、length、边界等），供校验器逐条应用。</summary>
        /// <returns>面元列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<XmlSchemaFacet>& Facets() const noexcept
        {
            return facets;
        }

        /// <summary>追加一个约束面元到该简单类型，对应 restriction 中的一个约束子节点。面元按加入顺序应用。</summary>
        /// <param name="facet">要加入的面元，按值复制。</param>
        void AddFacet(const XmlSchemaFacet& facet) { facets.PushBack(facet); }

        /// <summary>判断该简单类型是否匿名（未设置名称），匿名类型通常内嵌在元素或属性声明中，不能通过名字被引用。</summary>
        /// <returns>类型名为空时返回 true。</returns>
        [[nodiscard]] bool IsAnonymous() const noexcept { return typeName.IsEmpty(); }

    private:
        /// <summary>简单类型名；空串表示匿名。</summary>
        String typeName;
        /// <summary>restriction 的基类型名；空串表示 xs:string。</summary>
        String baseTypeName;
        /// <summary>该类型上的约束面元列表。</summary>
        Collections::List<XmlSchemaFacet> facets;
    };

    // ---- 属性 --------------------------------------------------------------
    /// <summary>类型 <c>XmlSchemaUse</c>：职责与用法见下列公开成员。</summary>
    enum class XmlSchemaUse : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Optional</c>。</summary>
        Optional,
        /// <summary>枚举值 <c>Required</c>。</summary>
        Required,
        /// <summary>枚举值 <c>Prohibited</c>。</summary>
        Prohibited
    };

    /// <summary>类型 <c>XmlSchemaAttribute</c>：职责与用法见下列公开成员。</summary>
    class XmlSchemaAttribute : public XmlSchemaAnnotated
    {
    public:
        /// <summary>构造属性声明（xs:attribute），默认类型为 xs:string、use 为 None、非全局。</summary>
        XmlSchemaAttribute() = default;

        /// <summary>返回属性名（xs:attribute 的 name 属性），校验时按本地名匹配 XML 属性。</summary>
        /// <returns>属性名字符串；使用 ref 时由解析器从引用中提取。</returns>
        [[nodiscard]] const String& AttributeName() const noexcept { return name; }
        /// <summary>设置属性名。</summary>
        /// <param name="value">属性名，应与 XML 中的属性本地名一致。</param>
        void SetAttributeName(const String& value) { name = value; }

        /// <summary>返回属性的类型名，可为内建类型或命名简单类型；默认为 xs:string。</summary>
        /// <returns>类型名字符串；默认值为 "xs:string"。</returns>
        [[nodiscard]] const String& AttributeTypeName() const noexcept { return typeName; }
        /// <summary>设置属性类型名。</summary>
        /// <param name="value">类型名，可带 xs: 前缀；空串可能导致校验时报未知类型。</param>
        void SetAttributeTypeName(const String& value) { typeName = value; }

        /// <summary>返回属性的使用约束（可选/必需/禁止），对应 xs:attribute 的 use 属性。</summary>
        /// <returns>XmlSchemaUse 枚举值；默认 None。</returns>
        [[nodiscard]] XmlSchemaUse Use() const noexcept { return use; }
        /// <summary>设置属性是否必需、可选或禁止。</summary>
        /// <param name="value">Optional 表示可缺省，Required 表示必须出现，Prohibited 表示禁止出现。</param>
        void SetUse(XmlSchemaUse value) noexcept { use = value; }

        /// <summary>返回属性的默认值（xs:attribute 的 default 属性），当 XML 中未出现该属性时采用，不能与 fixed 同时有效。</summary>
        /// <returns>默认值字符串；未设置时为空串。</returns>
        [[nodiscard]] const String& DefaultValue() const noexcept { return defaultValue; }
        /// <summary>设置属性默认值。</summary>
        /// <param name="value">默认词法值；空串表示无默认值。</param>
        void SetDefaultValue(const String& value) { defaultValue = value; }

        /// <summary>返回属性的固定值（fixed 属性）：若属性出现，其值必须严格等于此字符串，否则上报校验错误。</summary>
        /// <returns>固定值字符串；未设置时为空串。</returns>
        [[nodiscard]] const String& FixedValue() const noexcept { return fixedValue; }
        /// <summary>设置属性固定值。</summary>
        /// <param name="value">必须匹配的词法值；空串表示无约束。</param>
        void SetFixedValue(const String& value) { fixedValue = value; }

        /// <summary>判断该属性是否为全局声明（schema 根下的 attribute），全局属性可被其他声明通过 ref 引用。</summary>
        /// <returns>为 true 表示全局属性。</returns>
        [[nodiscard]] bool IsGlobal() const noexcept { return global; }
        /// <summary>设置属性的全局/局部标记。</summary>
        /// <param name="value">true 表示全局声明。</param>
        void SetGlobal(bool value) noexcept { global = value; }

        /// <summary>返回属性引用的名称（ref 属性），解析器按本地名解析到全局属性声明。</summary>
        /// <returns>被引用属性名；未使用 ref 时为空串。</returns>
        [[nodiscard]] const String& RefName() const noexcept { return refName; }
        /// <summary>设置属性 ref 引用名。</summary>
        /// <param name="value">被引用全局属性的名称，可带前缀；空串表示不使用 ref。</param>
        void SetRefName(const String& value) { refName = value; }

    private:
        /// <summary>属性名。</summary>
        String name;
        /// <summary>属性类型名，默认 xs:string。</summary>
        String typeName = String("xs:string");
        /// <summary>ref 引用的全局属性名。</summary>
        String refName;
        /// <summary>使用约束（可选/必需/禁止）。</summary>
        XmlSchemaUse use = XmlSchemaUse::None;
        /// <summary>属性默认值。</summary>
        String defaultValue;
        /// <summary>属性固定值。</summary>
        String fixedValue;
        /// <summary>是否为全局属性声明。</summary>
        bool global = false;
    };

    // ---- 粒子 --------------------------------------------------------------
    /// <summary>类型 <c>XmlSchemaParticleKind</c>：职责与用法见下列公开成员。</summary>
    enum class XmlSchemaParticleKind : UInt8
    {
        /// <summary>枚举值 <c>Element</c>。</summary>
        Element = 0,
        /// <summary>枚举值 <c>Sequence</c>。</summary>
        Sequence,
        /// <summary>枚举值 <c>Choice</c>。</summary>
        Choice,
        /// <summary>枚举值 <c>All</c>。</summary>
        All
    };

    /// <summary>类型 <c>XmlSchemaParticle</c>：职责与用法见下列公开成员。</summary>
    class XmlSchemaParticle : public XmlSchemaAnnotated
    {
    public:
        /// <summary>返回粒子的最小出现次数（minOccurs），对应 XSD 中该元素或分组在内容模型中必须出现的次数。默认为 1。</summary>
        /// <returns>最小出现次数；0 表示该粒子可选。</returns>
        [[nodiscard]] SizeType MinOccurs() const noexcept { return minOccurs; }
        /// <summary>设置粒子的最小出现次数。</summary>
        /// <param name="value">最小次数；0 表示可缺省。应不大于 MaxOccurs。</param>
        void SetMinOccurs(SizeType value) noexcept { minOccurs = value; }

        /// <summary>返回粒子的最大出现次数（maxOccurs），等于 Unbounded 常量时表示无上限。默认为 1。</summary>
        /// <returns>最大出现次数，或 Unbounded 哨兵值。</returns>
        [[nodiscard]] SizeType MaxOccurs() const noexcept { return maxOccurs; }
        /// <summary>设置粒子的最大出现次数。</summary>
        /// <param name="value">最大次数；用 Unbounded 表示 xs:unbounded（不限次数）。</param>
        void SetMaxOccurs(SizeType value) noexcept { maxOccurs = value; }
        /// <summary>判断最大出现次数是否为无界（xs:maxOccurs="unbounded"）。</summary>
        /// <returns>maxOccurs 等于 Unbounded 时返回 true。</returns>
        [[nodiscard]] bool IsUnbounded() const noexcept { return maxOccurs == Unbounded; }

        /// <summary>表示 xs:maxOccurs="unbounded" 的哨兵值（SizeType 最大值），校验时不限制出现次数。</summary>
        static constexpr SizeType Unbounded = static_cast<SizeType>(-1);

    protected:
        /// <summary>最小出现次数，默认 1。</summary>
        SizeType minOccurs = 1;
        /// <summary>最大出现次数，默认 1；Unbounded 表示不限。</summary>
        SizeType maxOccurs = 1;
    };

    /// <summary>类型 <c>XmlSchemaElement</c>：职责与用法见下列公开成员。</summary>
    class XmlSchemaElement : public XmlSchemaParticle
    {
    public:
        /// <summary>构造元素声明（xs:element），继承粒子的出现次数约束，默认非 nillable、非全局、类型未指定。</summary>
        XmlSchemaElement() = default;

        /// <summary>返回元素名（xs:element 的 name 属性），校验时按本地名与 XML 元素匹配。使用 ref 时解析器会从引用中提取名称。</summary>
        /// <returns>元素名字符串；未设置时为空。</returns>
        [[nodiscard]] const String& ElementName() const noexcept { return name; }
        /// <summary>设置元素名。</summary>
        /// <param name="value">元素本地名。</param>
        void SetElementName(const String& value) { name = value; }

        /// <summary>返回元素声明的类型名，可指向内建类型或 schema 中的命名简单/复杂类型。空串表示 anyType：只校验子结构而不校验文本内容。</summary>
        /// <returns>类型名字符串；空串表示 anyType。</returns>
        [[nodiscard]] const String& ElementTypeName() const noexcept { return typeName; }
        /// <summary>设置元素类型名。</summary>
        /// <param name="value">类型名，可带 xs: 前缀或指向命名类型；空串表示 anyType。</param>
        void SetElementTypeName(const String& value) { typeName = value; }

        /// <summary>返回元素是否可被声明为 xsi:nil="true"（nillable 属性）。非 nillable 元素出现 xsi:nil 时上报校验错误。</summary>
        /// <returns>为 true 表示允许 nil；默认 false。</returns>
        [[nodiscard]] bool IsNillable() const noexcept { return nillable; }
        /// <summary>设置元素的 nillable 标记。</summary>
        /// <param name="value">true 表示允许 xsi:nil="true"。</param>
        void SetNillable(bool value) noexcept { nillable = value; }

        /// <summary>返回元素的默认值（default 属性），当元素为空时按此值参与校验；未设置时为空串。</summary>
        /// <returns>默认值字符串。</returns>
        [[nodiscard]] const String& DefaultValue() const noexcept { return defaultValue; }
        /// <summary>设置元素默认值。</summary>
        /// <param name="value">默认词法值；空串表示无默认值。</param>
        void SetDefaultValue(const String& value) { defaultValue = value; }

        /// <summary>返回元素的固定值（fixed 属性）：元素文本内容必须严格等于此值，否则上报校验错误。</summary>
        /// <returns>固定值字符串；未设置时为空串。</returns>
        [[nodiscard]] const String& FixedValue() const noexcept { return fixedValue; }
        /// <summary>设置元素固定值。</summary>
        /// <param name="value">必须匹配的文本值；空串表示无约束。</param>
        void SetFixedValue(const String& value) { fixedValue = value; }

        /// <summary>判断元素是否为全局声明（schema 根下的 element），全局元素构成文档根元素的合法入口。</summary>
        /// <returns>为 true 表示全局元素。</returns>
        [[nodiscard]] bool IsGlobal() const noexcept { return global; }
        /// <summary>设置元素的全局/局部标记。</summary>
        /// <param name="value">true 表示全局声明。</param>
        void SetGlobal(bool value) noexcept { global = value; }

        /// <summary>返回 ref 引用中元素的本地名（去掉前缀后），用于解析到全局元素声明。</summary>
        /// <returns>被引用元素名；未使用 ref 时为空串。</returns>
        [[nodiscard]] const String& RefName() const noexcept { return refName; }
        /// <summary>设置元素 ref 引用名。</summary>
        /// <param name="value">被引用全局元素名，可带前缀；空串表示不使用 ref。</param>
        void SetRefName(const String& value) { refName = value; }

    private:
        /// <summary>元素名。</summary>
        String name;
        /// <summary>类型名；空串表示 anyType。</summary>
        String typeName;
        /// <summary>元素默认值。</summary>
        String defaultValue;
        /// <summary>元素固定值。</summary>
        String fixedValue;
        /// <summary>ref 引用的元素名。</summary>
        String refName;
        /// <summary>是否允许 xsi:nil。</summary>
        bool nillable = false;
        /// <summary>是否为全局元素声明。</summary>
        bool global = false;
    };

    // ---- 复杂类型 ----------------------------------------------------------
    /// <summary>类型 <c>XmlSchemaContentType</c>：职责与用法见下列公开成员。</summary>
    enum class XmlSchemaContentType : UInt8
    {
        /// <summary>枚举值 <c>Empty</c>。</summary>
        Empty = 0,
        /// <summary>枚举值 <c>TextOnly</c>。</summary>
        TextOnly,
        /// <summary>枚举值 <c>ElementOnly</c>。</summary>
        ElementOnly,
        /// <summary>枚举值 <c>Mixed</c>。</summary>
        Mixed
    };

    /// <summary>类型 <c>XmlSchemaComplexType</c>：职责与用法见下列公开成员。</summary>
    class XmlSchemaComplexType : public XmlSchemaAnnotated
    {
    public:
        /// <summary>构造复杂类型定义（xs:complexType），默认内容模型为 sequence、无属性、非混合。</summary>
        XmlSchemaComplexType() = default;

        /// <summary>返回复杂类型名；匿名类型（内嵌在元素声明中）返回空串。</summary>
        /// <returns>类型名字符串。</returns>
        [[nodiscard]] const String& TypeName() const noexcept { return typeName; }
        /// <summary>设置复杂类型名。</summary>
        /// <param name="value">类型名；空串表示匿名。</param>
        void SetTypeName(const String& value) { typeName = value; }

        /// <summary>返回内容模型中分组的种类（sequence/choice/all），决定子元素如何匹配：顺序、择一或任意顺序各一次。</summary>
        /// <returns>粒子种类枚举，默认 Sequence。</returns>
        [[nodiscard]] XmlSchemaParticleKind ParticleKind() const noexcept { return particleKind; }
        /// <summary>设置内容模型的分组种类。</summary>
        /// <param name="value">Sequence 顺序匹配、Choice 择一、All 任意顺序各一次。</param>
        void SetParticleKind(XmlSchemaParticleKind value) noexcept { particleKind = value; }

        /// <summary>返回该复杂类型的子元素声明列表（只读视图），对应内容模型中的 xs:element。</summary>
        /// <returns>元素声明列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<XmlSchemaElement>& Elements() const noexcept
        {
            return elements;
        }
        /// <summary>返回可修改的子元素声明列表，供 schema 解析器构建内容模型。</summary>
        /// <returns>元素声明列表的可写引用。</returns>
        Collections::List<XmlSchemaElement>& Elements() noexcept { return elements; }

        /// <summary>返回该复杂类型的属性声明列表（只读视图）。</summary>
        /// <returns>属性声明列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<XmlSchemaAttribute>& Attributes() const noexcept
        {
            return attributes;
        }
        /// <summary>返回可修改的属性声明列表，供解析器添加属性。</summary>
        /// <returns>属性声明列表的可写引用。</returns>
        Collections::List<XmlSchemaAttribute>& Attributes() noexcept { return attributes; }

        /// <summary>返回该复杂类型是否允许混合内容（mixed="true"），即子元素之间可夹带文本；不允许时非空白文本会触发校验错误。</summary>
        /// <returns>为 true 表示允许混合内容。</returns>
        [[nodiscard]] bool IsMixed() const noexcept { return mixed; }
        /// <summary>设置是否允许混合内容。</summary>
        /// <param name="value">true 表示元素间允许文本内容。</param>
        void SetMixed(bool value) noexcept { mixed = value; }

        /// <summary>返回是否存在 xs:anyAttribute 声明，为 true 时未声明的属性不会因"不允许"而上报错。</summary>
        /// <returns>为 true 表示接受任意属性。</returns>
        [[nodiscard]] bool AnyAttributeAllowed() const noexcept { return anyAttribute; }
        /// <summary>设置是否允许任意属性。</summary>
        /// <param name="value">true 表示接受未声明的属性。</param>
        void SetAnyAttributeAllowed(bool value) noexcept { anyAttribute = value; }

        /// <summary>判断复杂类型是否匿名（未设置名称），匿名类型仅在其声明的元素处生效。</summary>
        /// <returns>类型名为空时返回 true。</returns>
        [[nodiscard]] bool IsAnonymous() const noexcept { return typeName.IsEmpty(); }

        /// <summary>根据子元素列表与 mixed 标记推导内容类型：无子元素为 Empty，否则 Mixed 或 ElementOnly。注意本实现不支持纯文本（TextOnly）。</summary>
        /// <returns>推导出的 XmlSchemaContentType。</returns>
        [[nodiscard]] XmlSchemaContentType ContentType() const noexcept
        {
            if (elements.IsEmpty())
            {
                return XmlSchemaContentType::Empty;
            }
            return mixed ? XmlSchemaContentType::Mixed : XmlSchemaContentType::ElementOnly;
        }

    private:
        /// <summary>复杂类型名；空串表示匿名。</summary>
        String typeName;
        /// <summary>内容模型分组种类，默认 Sequence。</summary>
        XmlSchemaParticleKind particleKind = XmlSchemaParticleKind::Sequence;
        /// <summary>子元素声明列表。</summary>
        Collections::List<XmlSchemaElement> elements;
        /// <summary>属性声明列表。</summary>
        Collections::List<XmlSchemaAttribute> attributes;
        /// <summary>是否允许混合内容。</summary>
        bool mixed = false;
        /// <summary>是否允许任意属性（xs:anyAttribute）。</summary>
        bool anyAttribute = false;
    };

    // ========================================================================
    //  XmlSchema —— 一份 XSD 文档
    // ========================================================================
    /// <summary>类型 <c>XmlSchema</c>：职责与用法见下列公开成员。</summary>
    class XmlSchema : public XmlSchemaAnnotated
    {
    public:
        /// <summary>构造一份空的 XSD schema 文档对象，默认 schema 命名空间为 W3C XMLSchema 命名空间；调用后可填充全局声明。</summary>
        XmlSchema() = default;

        /// <summary>返回该 schema 的 targetNamespace（xs:schema 的 targetNamespace 属性），声明的全局组件属于此命名空间。空串表示无目标命名空间。</summary>
        /// <returns>目标命名空间 URI 字符串。</returns>
        [[nodiscard]] const String& TargetNamespace() const noexcept { return targetNamespace; }
        /// <summary>设置目标命名空间。</summary>
        /// <param name="value">命名空间 URI；空串表示无命名空间。当前实现不做命名空间感知校验，仅按本地名匹配。</param>
        void SetTargetNamespace(const String& value) { targetNamespace = value; }

        /// <summary>返回该文档使用的 schema 命名空间前缀所绑定的 URI（如 http://www.w3.org/2001/XMLSchema），默认即 W3C XSD 2001 命名空间。</summary>
        /// <returns>schema 命名空间 URI 字符串。</returns>
        [[nodiscard]] const String& SchemaNamespace() const noexcept { return schemaNamespace; }
        /// <summary>设置 schema 命名空间 URI。</summary>
        /// <param name="value">XSD 命名空间 URI；解析器从 xmlns:xs 读取并覆盖默认值。</param>
        void SetSchemaNamespace(const String& value) { schemaNamespace = value; }

        /// <summary>返回该 schema 的来源 URI 或文件路径，用于诊断信息中标识来源；不参与校验语义。</summary>
        /// <returns>来源标识字符串；未设置时为空。</returns>
        [[nodiscard]] const String& SourceUri() const noexcept { return sourceUri; }
        /// <summary>设置 schema 来源标识。</summary>
        /// <param name="value">来源 URI 或文件路径；空串表示未知。</param>
        void SetSourceUri(const String& value) { sourceUri = value; }

        /// <summary>返回全局元素声明列表（只读），它们构成 XML 文档根元素的合法入口。</summary>
        /// <returns>全局元素列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<XmlSchemaElement>& Elements() const noexcept
        {
            return globalElements;
        }
        /// <summary>返回可修改的全局元素声明列表，供解析器或调用方添加声明。</summary>
        /// <returns>全局元素列表的可写引用。</returns>
        [[nodiscard]] Collections::List<XmlSchemaElement>& Elements() noexcept
        {
            return globalElements;
        }

        /// <summary>返回全局属性声明列表（只读），可被局部属性通过 ref 引用。</summary>
        /// <returns>全局属性列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<XmlSchemaAttribute>& Attributes() const noexcept
        {
            return globalAttributes;
        }
        /// <summary>返回可修改的全局属性声明列表。</summary>
        /// <returns>全局属性列表的可写引用。</returns>
        [[nodiscard]] Collections::List<XmlSchemaAttribute>& Attributes() noexcept
        {
            return globalAttributes;
        }

        /// <summary>返回全局复杂类型定义列表（只读）。</summary>
        /// <returns>复杂类型列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<XmlSchemaComplexType>& ComplexTypes() const noexcept
        {
            return complexTypes;
        }
        /// <summary>返回可修改的全局复杂类型定义列表。</summary>
        /// <returns>复杂类型列表的可写引用。</returns>
        [[nodiscard]] Collections::List<XmlSchemaComplexType>& ComplexTypes() noexcept
        {
            return complexTypes;
        }

        /// <summary>返回全局简单类型定义列表（只读）。</summary>
        /// <returns>简单类型列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<XmlSchemaSimpleType>& SimpleTypes() const noexcept
        {
            return simpleTypes;
        }
        /// <summary>返回可修改的全局简单类型定义列表。</summary>
        /// <returns>简单类型列表的可写引用。</returns>
        [[nodiscard]] Collections::List<XmlSchemaSimpleType>& SimpleTypes() noexcept
        {
            return simpleTypes;
        }

        /// <summary>按名称在本 schema 的全局元素中线性查找声明，供根元素校验与 ref 解析使用。</summary>
        /// <param name="elementName">要查找的元素本地名；应已去除命名空间前缀。</param>
        /// <returns>匹配的全局元素指针；未找到时返回 nullptr，指针指向列表内部元素，列表修改后失效。</returns>
        [[nodiscard]] const XmlSchemaElement* FindElement(const String& elementName) const
        {
            const SizeType globalElementsCount = globalElements.Count();
            for (SizeType i = 0; i < globalElementsCount; ++i)
            {
                if (globalElements[i].ElementName().CompareTo(elementName) == 0)
                {
                    return &globalElements[i];
                }
            }
            return nullptr;
        }

        /// <summary>按名称在本 schema 的全局属性中线性查找声明，供属性 ref 解析使用。</summary>
        /// <param name="attributeName">要查找的属性本地名。</param>
        /// <returns>匹配的全局属性指针；未找到时返回 nullptr。</returns>
        [[nodiscard]] const XmlSchemaAttribute* FindAttribute(const String& attributeName) const
        {
            const SizeType globalAttributesCount = globalAttributes.Count();
            for (SizeType i = 0; i < globalAttributesCount; ++i)
            {
                if (globalAttributes[i].AttributeName().CompareTo(attributeName) == 0)
                {
                    return &globalAttributes[i];
                }
            }
            return nullptr;
        }

        /// <summary>按名称在本 schema 的全局复杂类型中线性查找定义，供元素类型解析使用。</summary>
        /// <param name="typeName">要查找的类型名。</param>
        /// <returns>匹配的复杂类型指针；未找到时返回 nullptr。</returns>
        [[nodiscard]] const XmlSchemaComplexType* FindComplexType(const String& typeName) const
        {
            const SizeType complexTypesCount = complexTypes.Count();
            for (SizeType i = 0; i < complexTypesCount; ++i)
            {
                if (complexTypes[i].TypeName().CompareTo(typeName) == 0)
                {
                    return &complexTypes[i];
                }
            }
            return nullptr;
        }

        /// <summary>按名称在本 schema 的全局简单类型中线性查找定义，供元素与属性类型解析使用。</summary>
        /// <param name="typeName">要查找的类型名。</param>
        /// <returns>匹配的简单类型指针；未找到时返回 nullptr。</returns>
        [[nodiscard]] const XmlSchemaSimpleType* FindSimpleType(const String& typeName) const
        {
            for (SizeType i = 0; i < simpleTypes.Count(); ++i)
            {
                if (simpleTypes[i].TypeName().CompareTo(typeName) == 0)
                {
                    return &simpleTypes[i];
                }
            }
            return nullptr;
        }

    private:
        /// <summary>目标命名空间 URI。</summary>
        String targetNamespace;
        /// <summary>schema 命名空间 URI，默认 W3C XMLSchema 2001。</summary>
        String schemaNamespace = String("http://www.w3.org/2001/XMLSchema");
        /// <summary>schema 来源标识。</summary>
        String sourceUri;
        /// <summary>全局元素声明列表。</summary>
        Collections::List<XmlSchemaElement> globalElements;
        /// <summary>全局属性声明列表。</summary>
        Collections::List<XmlSchemaAttribute> globalAttributes;
        /// <summary>全局复杂类型定义列表。</summary>
        Collections::List<XmlSchemaComplexType> complexTypes;
        /// <summary>全局简单类型定义列表。</summary>
        Collections::List<XmlSchemaSimpleType> simpleTypes;
    };

    // ========================================================================
    //  词法校验（内建类型）
    // ========================================================================
    namespace Implementation
    {
        /// <summary>判断一个字节字符是否为 ASCII 数字 '0'..'9'，用于内建类型的词法扫描，避免依赖可能受区域设置影响的 std::isdigit。</summary>
        /// <param name="value">待判定的字符字节。</param>
        /// <returns>位于 '0' 到 '9' 之间时返回 true，否则 false。</returns>
        [[nodiscard]] inline bool IsAsciiDigit(char value) noexcept
        {
            return value >= '0' && value <= '9';
        }

        /// <summary>去除 XSD 文本值两端的空白，作为词法校验前的规范化步骤（对应多数内建类型的 whiteSpace=collapse 处理的第一阶段）。</summary>
        /// <param name="text">原始文本词法值。</param>
        /// <returns>去掉首尾空白后的新字符串；无空白时返回等价副本。</returns>
        [[nodiscard]] inline String TrimSchemaText(const String& text)
        {
            return text.Trim();
        }

        /// <summary>函数 <c>ValidateIntegerLexical</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <param name="low">输入参数 <c>low</c>。</param>
        /// <param name="high">输入参数 <c>high</c>。</param>
        /// <param name="typeName">输入参数 <c>typeName</c>。</param>
        /// <param name="error">输入参数 <c>error</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] inline bool ValidateIntegerLexical(const String& text, Int64 low, Int64 high,
                                                         const char* typeName, String& error)
        {
            const String trimmed = TrimSchemaText(text);
            if (trimmed.IsEmpty())
            {
                error = String(typeName) + String(": empty value");
                return false;
            }
            const char* begin = trimmed.CStr();
            char* end = nullptr;
            const long long parsed = std::strtoll(begin, &end, 10);
            if (end == begin || *end != '\0')
            {
                error = String("Invalid ") + String(typeName) + String(" lexical value: ") + trimmed;
                return false;
            }
            if (parsed < low || parsed > high)
            {
                error = String(typeName) + String(" out of range: ") + trimmed;
                return false;
            }
            return true;
        }

        /// <summary>校验字符串是否符合 xs:decimal 的词法形式：可选正负号，整数与小数部分至少有一位数字，允许以小数点开头或结尾（如 ".5"、"5."），不允许指数记法。先做 TrimSchemaText 规范化。</summary>
        /// <param name="text">待校验的 decimal 文本。</param>
        /// <param name="error">输出参数：失败时写入描述性错误消息，成功时不修改。</param>
        /// <returns>词法合法返回 true；空串、无数字或含非法字符时返回 false 并填充 error。</returns>
        [[nodiscard]] inline bool ValidateDecimalLexical(const String& text, String& error)
        {
            const String trimmed = TrimSchemaText(text);
            if (trimmed.IsEmpty())
            {
                error = String("decimal: empty value");
                return false;
            }
            SizeType index = 0;
            if (trimmed[index] == '+' || trimmed[index] == '-')
            {
                ++index;
            }
            bool digitsBefore = false;
            bool digitsAfter = false;
            while (index < trimmed.Length() && IsAsciiDigit(trimmed[index]))
            {
                digitsBefore = true;
                ++index;
            }
            if (index < trimmed.Length() && trimmed[index] == '.')
            {
                ++index;
                while (index < trimmed.Length() && IsAsciiDigit(trimmed[index]))
                {
                    digitsAfter = true;
                    ++index;
                }
            }
            if (index != trimmed.Length() || (!digitsBefore && !digitsAfter))
            {
                error = String("Invalid decimal lexical value: ") + trimmed;
                return false;
            }
            return true;
        }

        /// <summary>校验 xs:double/float 的词法形式：接受 strtod 可解析的浮点字面量，以及 XSD 专用的 "INF"、"-INF"、"NaN"。先做 TrimSchemaText 规范化。</summary>
        /// <param name="text">待校验的浮点文本。</param>
        /// <param name="error">输出参数：失败时写入错误消息，成功时不修改。</param>
        /// <returns>词法合法返回 true；空串或含无法解析内容时返回 false 并填充 error。</returns>
        [[nodiscard]] inline bool ValidateDoubleLexical(const String& text, String& error)
        {
            const String trimmed = TrimSchemaText(text);
            if (trimmed.CompareTo(String("INF")) == 0 || trimmed.CompareTo(String("-INF")) == 0 ||
                trimmed.CompareTo(String("NaN")) == 0)
            {
                return true;
            }
            if (trimmed.IsEmpty())
            {
                error = String("double: empty value");
                return false;
            }
            const char* begin = trimmed.CStr();
            char* end = nullptr;
            (void)std::strtod(begin, &end);
            if (end == begin || *end != '\0')
            {
                error = String("Invalid double lexical value: ") + trimmed;
                return false;
            }
            return true;
        }

        /// <summary>校验 xs:date 的词法形式 YYYY-MM-DD，允许末尾 Z 或 ±hh:mm 时区；检查月 1..12、日 1..该月天数（闰年按 2 月 29 天宽松处理），年份非负。先做 TrimSchemaText 规范化。</summary>
        /// <param name="text">待校验的日期文本。</param>
        /// <param name="error">输出参数：失败时写入错误消息，成功时不修改。</param>
        /// <returns>格式与范围均合法返回 true；否则返回 false 并填充 error。</returns>
        [[nodiscard]] inline bool ValidateDateLexical(const String& text, String& error)
        {
            const String trimmed = TrimSchemaText(text);
            // 允许末尾时区：Z / +hh:mm / -hh:mm
            SizeType length = trimmed.Length();
            if (length > 0 && trimmed[length - 1] == 'Z')
            {
                length -= 1;
            }
            else if (length >= 6 && (trimmed[length - 6] == '+' || trimmed[length - 6] == '-'))
            {
                length -= 6;
            }
            if (length != 10 || trimmed[4] != '-' || trimmed[7] != '-')
            {
                error = String("Invalid date lexical value: ") + trimmed;
                return false;
            }
            for (SizeType i = 0; i < 10; ++i)
            {
                if (i == 4 || i == 7)
                {
                    continue;
                }
                if (!IsAsciiDigit(trimmed[i]))
                {
                    error = String("Invalid date lexical value: ") + trimmed;
                    return false;
                }
            }
            const int year = std::atoi(trimmed.SubString(0, 4).CStr());
            const int month = std::atoi(trimmed.SubString(5, 2).CStr());
            const int day = std::atoi(trimmed.SubString(8, 2).CStr());
            if (month < 1 || month > 12 || day < 1 || day > 31 || year < 0)
            {
                error = String("Date component out of range: ") + trimmed;
                return false;
            }
            static const int daysInMonth[] = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
            if (day > daysInMonth[month - 1])
            {
                error = String("Date component out of range: ") + trimmed;
                return false;
            }
            return true;
        }

        /// <summary>校验 xs:time 的词法形式 hh:mm:ss，允许末尾 Z 或 ±hh:mm 时区；检查时 0..23、分 0..59、秒 0..60（容纳闰秒）。先做 TrimSchemaText 规范化。</summary>
        /// <param name="text">待校验的时间文本。</param>
        /// <param name="error">输出参数：失败时写入错误消息，成功时不修改。</param>
        /// <returns>格式与范围均合法返回 true；否则返回 false 并填充 error。</returns>
        [[nodiscard]] inline bool ValidateTimeLexical(const String& text, String& error)
        {
            const String trimmed = TrimSchemaText(text);
            SizeType length = trimmed.Length();
            if (length > 0 && trimmed[length - 1] == 'Z')
            {
                length -= 1;
            }
            else if (length >= 6 && (trimmed[length - 6] == '+' || trimmed[length - 6] == '-'))
            {
                length -= 6;
            }
            if (length < 8 || trimmed[2] != ':' || trimmed[5] != ':')
            {
                error = String("Invalid time lexical value: ") + trimmed;
                return false;
            }
            const int hour = std::atoi(trimmed.SubString(0, 2).CStr());
            const int minute = std::atoi(trimmed.SubString(3, 2).CStr());
            const int second = std::atoi(trimmed.SubString(6, 2).CStr());
            if (hour > 23 || minute > 59 || second > 60)
            {
                error = String("Time component out of range: ") + trimmed;
                return false;
            }
            return true;
        }

        /// <summary>校验 xs:dateTime：必须以 'T' 分隔日期与时间两部分，再分别交给 ValidateDateLexical 与 ValidateTimeLexical（时区约定由两部分各自处理）。先做 TrimSchemaText 规范化。</summary>
        /// <param name="text">待校验的日期时间文本，如 2024-01-01T10:00:00Z。</param>
        /// <param name="error">输出参数：失败时写入错误消息，成功时不修改。</param>
        /// <returns>两部分均合法返回 true；缺少 'T' 或任一成分非法时返回 false。</returns>
        [[nodiscard]] inline bool ValidateDateTimeLexical(const String& text, String& error)
        {
            const String trimmed = TrimSchemaText(text);
            const SizeType separator = trimmed.IndexOf('T');
            if (separator == InvalidIndex)
            {
                error = String("Invalid dateTime lexical value: ") + trimmed;
                return false;
            }
            return ValidateDateLexical(trimmed.SubString(0, separator), error) &&
                   ValidateTimeLexical(trimmed.SubString(separator + 1, trimmed.Length() - separator - 1),
                                       error);
        }

        /// <summary>校验 xs:duration 的 ISO 8601 词法形式：可选前导负号，以 'P' 开头，日期部分用 Y/M/D、时间部分（'T' 后）用 H/M/S，各成分需跟在数字后且至少一个成分。先做 TrimSchemaText 规范化。</summary>
        /// <param name="text">待校验的持续时间文本，如 P1Y2M3DT4H5M6S。</param>
        /// <param name="error">输出参数：失败时写入错误消息，成功时不修改。</param>
        /// <returns>词法合法返回 true；缺少 P、单位非法或无成分时返回 false。</returns>
        [[nodiscard]] inline bool ValidateDurationLexical(const String& text, String& error)
        {
            const String trimmed = TrimSchemaText(text);
            SizeType index = 0;
            if (index < trimmed.Length() && trimmed[index] == '-')
            {
                ++index;
            }
            if (index >= trimmed.Length() || trimmed[index] != 'P')
            {
                error = String("Invalid duration lexical value: ") + trimmed;
                return false;
            }
            ++index;
            bool seenComponent = false;
            bool inTime = false;
            while (index < trimmed.Length())
            {
                const char value = trimmed[index];
                if (value == 'T')
                {
                    inTime = true;
                    ++index;
                    continue;
                }
                SizeType start = index;
                while (index < trimmed.Length() && IsAsciiDigit(trimmed[index]))
                {
                    ++index;
                }
                if (index < trimmed.Length() && trimmed[index] == '.')
                {
                    ++index;
                    while (index < trimmed.Length() && IsAsciiDigit(trimmed[index]))
                    {
                        ++index;
                    }
                }
                if (index == start || index >= trimmed.Length())
                {
                    error = String("Invalid duration lexical value: ") + trimmed;
                    return false;
                }
                const char unit = trimmed[index];
                const bool validUnit = inTime ? (unit == 'H' || unit == 'M' || unit == 'S')
                                              : (unit == 'Y' || unit == 'M' || unit == 'D');
                if (!validUnit)
                {
                    error = String("Invalid duration unit: ") + trimmed;
                    return false;
                }
                seenComponent = true;
                ++index;
            }
            if (!seenComponent)
            {
                error = String("Invalid duration lexical value: ") + trimmed;
                return false;
            }
            return true;
        }

        /// <summary>内建类型的词法 + 取值域校验</summary>
        [[nodiscard]] inline bool ValidateBuiltinValue(XmlTypeCode code, const String& text,
                                                       String& error)
        {
            switch (code)
            {
            case XmlTypeCode::String:
            case XmlTypeCode::NormalizedString:
            case XmlTypeCode::Token:
            case XmlTypeCode::AnyUri:
            case XmlTypeCode::Name:
            case XmlTypeCode::NCName:
            case XmlTypeCode::QName:
            case XmlTypeCode::Language:
            case XmlTypeCode::Id:
            case XmlTypeCode::Idref:
            case XmlTypeCode::Entity:
            case XmlTypeCode::AnyAtomicType:
            case XmlTypeCode::UntypedAtomic:
            case XmlTypeCode::Item:
                return true;
            case XmlTypeCode::Boolean:
            {
                const String trimmed = TrimSchemaText(text);
                if (trimmed.CompareTo(String("true")) == 0 || trimmed.CompareTo(String("false")) == 0 ||
                    trimmed.CompareTo(String("1")) == 0 || trimmed.CompareTo(String("0")) == 0)
                {
                    return true;
                }
                error = String("Invalid boolean lexical value: ") + trimmed;
                return false;
            }
            case XmlTypeCode::Byte:
                return ValidateIntegerLexical(text, -128, 127, "byte", error);
            case XmlTypeCode::Short:
                return ValidateIntegerLexical(text, -32768, 32767, "short", error);
            case XmlTypeCode::Int:
                return ValidateIntegerLexical(text, -2147483647LL - 1, 2147483647LL, "int", error);
            case XmlTypeCode::Long:
                return ValidateIntegerLexical(text, NumericLimits::MinValue<Int64>(),
                                              NumericLimits::MaxValue<Int64>(), "long", error);
            case XmlTypeCode::Integer:
                return ValidateIntegerLexical(text, NumericLimits::MinValue<Int64>(),
                                              NumericLimits::MaxValue<Int64>(), "integer", error);
            case XmlTypeCode::NonPositiveInteger:
                return ValidateIntegerLexical(text, NumericLimits::MinValue<Int64>(), 0,
                                              "nonPositiveInteger", error);
            case XmlTypeCode::NegativeInteger:
                return ValidateIntegerLexical(text, NumericLimits::MinValue<Int64>(), -1,
                                              "negativeInteger", error);
            case XmlTypeCode::NonNegativeInteger:
                return ValidateIntegerLexical(text, 0, NumericLimits::MaxValue<Int64>(),
                                              "nonNegativeInteger", error);
            case XmlTypeCode::PositiveInteger:
                return ValidateIntegerLexical(text, 1, NumericLimits::MaxValue<Int64>(),
                                              "positiveInteger", error);
            case XmlTypeCode::UnsignedByte:
                return ValidateIntegerLexical(text, 0, 255, "unsignedByte", error);
            case XmlTypeCode::UnsignedShort:
                return ValidateIntegerLexical(text, 0, 65535, "unsignedShort", error);
            case XmlTypeCode::UnsignedInt:
                return ValidateIntegerLexical(text, 0, 4294967295LL, "unsignedInt", error);
            case XmlTypeCode::UnsignedLong:
                return ValidateIntegerLexical(text, 0, NumericLimits::MaxValue<Int64>(),
                                              "unsignedLong", error);
            case XmlTypeCode::Decimal:
                return ValidateDecimalLexical(text, error);
            case XmlTypeCode::Float:
            case XmlTypeCode::Double:
                return ValidateDoubleLexical(text, error);
            case XmlTypeCode::Date:
                return ValidateDateLexical(text, error);
            case XmlTypeCode::Time:
                return ValidateTimeLexical(text, error);
            case XmlTypeCode::DateTime:
                return ValidateDateTimeLexical(text, error);
            case XmlTypeCode::Duration:
                return ValidateDurationLexical(text, error);
            case XmlTypeCode::HexBinary:
            {
                const String trimmed = TrimSchemaText(text);
                if (trimmed.Length() % 2 != 0)
                {
                    error = String("hexBinary length must be even: ") + trimmed;
                    return false;
                }
                for (SizeType i = 0; i < trimmed.Length(); ++i)
                {
                    const char value = trimmed[i];
                    const bool hex = IsAsciiDigit(value) || (value >= 'a' && value <= 'f') ||
                                     (value >= 'A' && value <= 'F');
                    if (!hex)
                    {
                        error = String("Invalid hexBinary character: ") + trimmed;
                        return false;
                    }
                }
                return true;
            }
            case XmlTypeCode::Base64Binary:
            case XmlTypeCode::GYear:
            case XmlTypeCode::GYearMonth:
            case XmlTypeCode::GMonth:
            case XmlTypeCode::GMonthDay:
            case XmlTypeCode::GDay:
            case XmlTypeCode::Notation:
            case XmlTypeCode::None:
            default:
                return true;
            }
        }

        /// <summary>判断内建类型编号是否属于数值类型（decimal/float/double 及整数家族）。校验器据此决定面元比较是按数值大小还是按字符串词法进行。</summary>
        /// <param name="code">要判定的内建类型编号。</param>
        /// <returns>数值类型返回 true，其余（字符串、日期、布尔等）返回 false。</returns>
        [[nodiscard]] inline bool IsNumericTypeCode(XmlTypeCode code) noexcept
        {
            switch (code)
            {
            case XmlTypeCode::Decimal:
            case XmlTypeCode::Float:
            case XmlTypeCode::Double:
            case XmlTypeCode::Integer:
            case XmlTypeCode::NonPositiveInteger:
            case XmlTypeCode::NegativeInteger:
            case XmlTypeCode::Long:
            case XmlTypeCode::Int:
            case XmlTypeCode::Short:
            case XmlTypeCode::Byte:
            case XmlTypeCode::NonNegativeInteger:
            case XmlTypeCode::UnsignedLong:
            case XmlTypeCode::UnsignedInt:
            case XmlTypeCode::UnsignedShort:
            case XmlTypeCode::UnsignedByte:
            case XmlTypeCode::PositiveInteger:
                return true;
            default:
                return false;
            }
        }
    }  // namespace Implementation

    namespace Implementation
    {
        class SchemaValidatorAccess;
    }

    // ========================================================================
    //  XmlSchemaSet
    // ========================================================================
    /// <summary>类型 <c>XmlSchemaSet</c>：职责与用法见下列公开成员。</summary>
    class XmlSchemaSet
    {
    public:
        /// <summary>构造空的 schema 集合，尚未编译。典型流程：Add 一份或多份 schema 后调用 Compile，再用 Validate 校验文档。</summary>
        XmlSchemaSet() = default;

        /// <summary>构造 <c>XmlSchemaSet</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const XmlSchemaSet&amp;</c>。</param>
        XmlSchemaSet(const XmlSchemaSet&) = delete;
        /// <summary>禁止拷贝赋值：集合内 schema 组件的指针在拷贝后会失效，故改为显式删除。</summary>
        XmlSchemaSet& operator=(const XmlSchemaSet&) = delete;

        /// <summary>解析一份 XSD 文本并加入集合（返回新加入的 schema）。加入后应调用 Compile 以检查类型引用；解析失败且无根元素时抛 XmlSchemaException。</summary>
        /// <param name="targetNamespace">目标命名空间，非空时覆盖 XSD 中的 targetNamespace 属性；空串则从 XSD 读取。</param>
        /// <param name="xsdText">XSD 文档文本，须有根元素；解析器仅支持 XSD 1.0 子集。</param>
        /// <returns>指向新加入 schema 的指针；集合后续扩容可能使其失效。</returns>
        XmlSchema* Add(const String& targetNamespace, const String& xsdText);

        /// <summary>直接加入一个已构造好的 schema 对象（按值复制），并把集合标记为未编译，需重新 Compile。</summary>
        /// <param name="schema">要加入的 schema，按值传入并复制进列表。</param>
        void Add(XmlSchema schema)
        {
            schemas.PushBack(schema);
            compiled = false;
        }

        /// <summary>建立跨 schema 的引用索引并检查类型名是否存在，结果写入 CompileErrors。任何新增 schema 后都应重新调用；未编译直接校验可能导致未知类型误报。</summary>
        void Compile();

        /// <summary>返回集合是否已成功编译（Compile 无错误）。新增 schema 后会重置为 false。</summary>
        /// <returns>编译通过返回 true；未编译或存在 CompileErrors 时返回 false。</returns>
        [[nodiscard]] bool IsCompiled() const noexcept { return compiled; }
        /// <summary>返回集合中 schema 文档的数量。</summary>
        /// <returns>schema 个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return schemas.Count(); }

        /// <summary>返回可修改的 schema 列表，供直接操作底层声明。</summary>
        /// <returns>schema 列表的可写引用；修改后需重新 Compile。</returns>
        [[nodiscard]] Collections::List<XmlSchema>& Schemas() noexcept { return schemas; }
        /// <summary>返回 schema 列表的只读视图。</summary>
        /// <returns>schema 列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<XmlSchema>& Schemas() const noexcept { return schemas; }

        /// <summary>按目标命名空间URI在整个集合中查找 schema 文档，用于 Add 时检测重复命名空间。</summary>
        /// <param name="targetNamespace">要查找的目标命名空间 URI。</param>
        /// <returns>匹配的 schema 可写指针；未找到时返回 nullptr。</returns>
        [[nodiscard]] XmlSchema* Find(const String& targetNamespace)
        {
            for (SizeType i = 0; i < schemas.Count(); ++i)
            {
                if (schemas[i].TargetNamespace().CompareTo(targetNamespace) == 0)
                {
                    return &schemas[i];
                }
            }
            return nullptr;
        }

        /// <summary>在所有 schema 中按本地名查找全局元素声明，供根元素校验与 ref 解析使用。</summary>
        /// <param name="elementName">元素本地名，应已去除命名空间前缀。</param>
        /// <returns>匹配的元素指针；任何 schema 中都未找到时返回 nullptr。</returns>
        [[nodiscard]] const XmlSchemaElement* FindElement(const String& elementName) const;
        /// <summary>在所有 schema 中按本地名查找全局属性声明。</summary>
        /// <param name="attributeName">属性本地名。</param>
        /// <returns>匹配的属性指针；未找到时返回 nullptr。</returns>
        [[nodiscard]] const XmlSchemaAttribute* FindAttribute(const String& attributeName) const;
        /// <summary>在所有 schema 中按名称查找全局复杂类型定义。</summary>
        /// <param name="typeName">类型名。</param>
        /// <returns>匹配的复杂类型指针；未找到时返回 nullptr。</returns>
        [[nodiscard]] const XmlSchemaComplexType* FindComplexType(const String& typeName) const;
        /// <summary>在所有 schema 中按名称查找全局简单类型定义。</summary>
        /// <param name="typeName">类型名。</param>
        /// <returns>匹配的简单类型指针；未找到时返回 nullptr。</returns>
        [[nodiscard]] const XmlSchemaSimpleType* FindSimpleType(const String& typeName) const;

        /// <summary>按集合中的 schema 校验整份 XML 文档：逐条把结构与取值错误通过 handler 回调上报。handler 为空时仅返回是否存在错误，不收集详情。</summary>
        /// <param name="document">待校验的 XML 文档，须有根元素。</param>
        /// <param name="handler">校验事件回调，每个错误调用一次；默认 nullptr 表示忽略错误详情。</param>
        /// <returns>全部校验通过返回 true；只要出现任一错误即返回 false，错误会持续上报而非首错即停。</returns>
        [[nodiscard]] bool Validate(const XmlDocument& document,
                                    XmlSchemaValidationEventHandler handler = nullptr) const;

        /// <summary>校验文档并把全部错误消息文本收集到 errors，无需事件回调的便捷重载。</summary>
        /// <param name="document">待校验的 XML 文档。</param>
        /// <param name="errors">输出列表：调用前会被追加全部错误文本；建议传入空列表。</param>
        /// <returns>无错误返回 true；有错误时返回 false 且 errors 包含对应消息。</returns>
        [[nodiscard]] bool TryValidate(const XmlDocument& document,
                                       Collections::List<String>& errors) const;

        /// <summary>校验单个元素节点（按其本地名匹配全局元素声明），适合对子树做局部校验。</summary>
        /// <param name="element">待校验的元素节点。</param>
        /// <param name="handler">校验事件回调；默认 nullptr 表示忽略错误详情。</param>
        /// <returns>该元素及其子树全部通过返回 true；否则返回 false。无匹配全局声明时上报错误并返回 false。</returns>
        [[nodiscard]] bool ValidateElement(const XmlElement& element,
                                          XmlSchemaValidationEventHandler handler = nullptr) const;

        /// <summary>返回最近一次 Compile 收集的错误消息列表（未知类型引用等），供诊断 schema 定义问题。</summary>
        /// <returns>编译错误文本列表；编译成功时为空。</returns>
        [[nodiscard]] Collections::List<String> CompileErrors() const { return compileErrors; }

    private:
        friend class Implementation::SchemaValidatorAccess;
        /// <summary>集合中的 schema 文档列表。</summary>
        Collections::List<XmlSchema> schemas;
        /// <summary>最近一次 Compile 产生的错误消息。</summary>
        Collections::List<String> compileErrors;
        /// <summary>是否已成功编译，新增 schema 后重置为 false。</summary>
        bool compiled = false;
    };

    // ========================================================================
    //  实现：XSD 解析
    // ========================================================================
    namespace Implementation
    {
        /// <summary>类型 <c>SchemaParser</c>：职责与用法见下列公开成员。</summary>
        class SchemaParser
        {
        public:
            /// <summary>构造解析器，指向要填充的目标 schema 对象。解析器不持有所有权，目标须在解析期间保持有效。</summary>
            /// <param name="schema">要写入解析结果的目标 schema，原地修改。</param>
            SchemaParser(XmlSchema& schema) : target(schema) {}

            /// <summary>从 xs:schema 根元素开始解析：读取 targetNamespace 与 xmlns:xs 绑定，然后遍历子节点构建全局声明。未识别的节点（如 annotation/import/include）被忽略。</summary>
            /// <param name="root">XSD 文档的根元素，通常名为 schema。</param>
            void Parse(const XmlElement& root)
            {
                /// <summary>函数 <c>SetTargetNamespace</c>：按参数完成对应操作。</summary>
                /// <param name="arg1">输入参数 <c>root.GetAttribute(String("targetNamespace"))</c>。</param>
                /// <returns>操作结果。</returns>
                target.SetTargetNamespace(root.GetAttribute(String("targetNamespace")));
                /// <summary>函数 <c>HasAttribute</c>：按参数完成对应操作。</summary>
                /// <param name="arg1">输入参数 <c>String("xmlns:xs")</c>。</param>
                /// <returns>操作结果。</returns>
                const String schemaNamespace =
                    root.HasAttribute(String("xmlns:xs")) ? root.GetAttribute(String("xmlns:xs"))
                                                          : String();
                if (!schemaNamespace.IsEmpty())
                {
                    /// <summary>函数 <c>SetSchemaNamespace</c>：按参数完成对应操作。</summary>
                    /// <param name="schemaNamespace">输入参数 <c>schemaNamespace</c>。</param>
                    /// <returns>操作结果。</returns>
                    target.SetSchemaNamespace(schemaNamespace);
                }
                /// <summary>函数 <c>ParseChildren</c>：按参数完成对应操作。</summary>
                /// <param name="root">输入参数 <c>root</c>。</param>
                /// <returns>操作结果。</returns>
                ParseChildren(root);
            }

        private:
            /// <summary>按本地名判断元素是否为指定的 XSD 组件（忽略命名空间前缀），因为本实现不做命名空间解析。</summary>
            /// <param name="element">待判定的 XML 元素。</param>
            /// <param name="expected">期望的本地名，如 "element"、"sequence"。</param>
            /// <returns>本地名相同时返回 true。</returns>
            [[nodiscard]] static bool IsSchemaElement(const XmlElement& element, const char* expected)
            {
                return element.LocalName().CompareTo(String(expected)) == 0;
            }

            /// <summary>读取元素属性的便捷函数，属性不存在时返回空串而非抛异常，简化可选的 XSD 属性处理。</summary>
            /// <param name="element">要读取属性的元素。</param>
            /// <param name="name">属性名（按本地名匹配）。</param>
            /// <returns>属性值字符串；属性不存在时为空串。</returns>
            [[nodiscard]] static String AttributeOrEmpty(const XmlElement& element, const char* name)
            {
                return element.GetAttribute(String(name));
            }

            /// <summary>遍历父节点的子元素并分派给相应解析器：element/attribute/complexType/simpleType 加入全局声明列表，其他节点忽略。</summary>
            /// <param name="parent">其子元素将被解析的父元素（通常是 xs:schema 根）。</param>
            void ParseChildren(const XmlElement& parent)
            {
                for (XmlNode* node : parent.ChildNodes())
                {
                    if (node == nullptr || node->NodeType() != XmlNodeType::Element)
                    {
                        continue;
                    }
                    XmlElement& child = *static_cast<XmlElement*>(node);
                    if (IsSchemaElement(child, "element"))
                    {
                        XmlSchemaElement element;
                        ParseElement(child, element, true);
                        target.Elements().PushBack(std::move(element));
                    }
                    else if (IsSchemaElement(child, "attribute"))
                    {
                        XmlSchemaAttribute attribute;
                        ParseAttribute(child, attribute, true);
                        target.Attributes().PushBack(std::move(attribute));
                    }
                    else if (IsSchemaElement(child, "complexType"))
                    {
                        XmlSchemaComplexType type;
                        ParseComplexType(child, type);
                        target.ComplexTypes().PushBack(std::move(type));
                    }
                    else if (IsSchemaElement(child, "simpleType"))
                    {
                        XmlSchemaSimpleType type;
                        ParseSimpleType(child, type);
                        target.SimpleTypes().PushBack(std::move(type));
                    }
                    // annotation / import / include 等：忽略
                }
            }

            /// <summary>解析 xs:element 声明：读取 name/ref/type/nillable/default/fixed 及 minOccurs/maxOccurs；ref 时从引用中提取本地名；若含匿名 complexType/simpleType 则生成合成类型名并注册到 schema。</summary>
            /// <param name="node">要解析的 xs:element 元素节点。</param>
            /// <param name="element">接收解析结果的元素声明，原地修改。</param>
            /// <param name="global">true 表示这是 schema 根下的全局元素，false 表示内容模型中的局部元素。</param>
            void ParseElement(const XmlElement& node, XmlSchemaElement& element, bool global)
            {
                element.SetGlobal(global);
                element.SetElementName(AttributeOrEmpty(node, "name"));
                element.SetRefName(AttributeOrEmpty(node, "ref"));
                if (element.ElementName().IsEmpty() && !element.RefName().IsEmpty())
                {
                    const SizeType colon = element.RefName().LastIndexOf(':');
                    element.SetElementName(element.RefName().SubString(
                        colon == InvalidIndex ? 0 : colon + 1,
                        colon == InvalidIndex ? element.RefName().Length()
                                              : element.RefName().Length() - colon - 1));
                }
                element.SetElementTypeName(AttributeOrEmpty(node, "type"));
                element.SetNillable(AttributeOrEmpty(node, "nillable").CompareTo(String("true")) == 0);
                element.SetDefaultValue(AttributeOrEmpty(node, "default"));
                element.SetFixedValue(AttributeOrEmpty(node, "fixed"));

                const String minOccurs = AttributeOrEmpty(node, "minOccurs");
                if (!minOccurs.IsEmpty())
                {
                    element.SetMinOccurs(static_cast<SizeType>(std::atoi(minOccurs.CStr())));
                }
                const String maxOccurs = AttributeOrEmpty(node, "maxOccurs");
                if (!maxOccurs.IsEmpty())
                {
                    element.SetMaxOccurs(maxOccurs.CompareTo(String("unbounded")) == 0
                                             ? XmlSchemaParticle::Unbounded
                                             : static_cast<SizeType>(std::atoi(maxOccurs.CStr())));
                }

                for (XmlNode* childNode : node.ChildNodes())
                {
                    if (childNode == nullptr || childNode->NodeType() != XmlNodeType::Element)
                    {
                        continue;
                    }
                    XmlElement& child = *static_cast<XmlElement*>(childNode);
                    if (IsSchemaElement(child, "complexType"))
                    {
                        XmlSchemaComplexType type;
                        ParseComplexType(child, type);
                        const String synthetic = MakeAnonymousName("complexType");
                        type.SetTypeName(synthetic);
                        target.ComplexTypes().PushBack(std::move(type));
                        element.SetElementTypeName(synthetic);
                    }
                    else if (IsSchemaElement(child, "simpleType"))
                    {
                        XmlSchemaSimpleType type;
                        ParseSimpleType(child, type);
                        const String synthetic = MakeAnonymousName("simpleType");
                        type.SetTypeName(synthetic);
                        target.SimpleTypes().PushBack(std::move(type));
                        element.SetElementTypeName(synthetic);
                    }
                }
            }

            /// <summary>解析 xs:attribute 声明：读取 name/ref/type/use/default/fixed。use 取值 required/prohibited 分别映射为 Required/Prohibited，其余（含 optional 与缺省）归为 Optional。</summary>
            /// <param name="node">要解析的 xs:attribute 元素节点。</param>
            /// <param name="attribute">接收解析结果的属性声明。</param>
            /// <param name="global">true 表示全局属性声明。</param>
            void ParseAttribute(const XmlElement& node, XmlSchemaAttribute& attribute, bool global)
            {
                attribute.SetGlobal(global);
                attribute.SetAttributeName(AttributeOrEmpty(node, "name"));
                attribute.SetRefName(AttributeOrEmpty(node, "ref"));
                const String typeName = AttributeOrEmpty(node, "type");
                if (!typeName.IsEmpty())
                {
                    attribute.SetAttributeTypeName(typeName);
                }
                const String use = AttributeOrEmpty(node, "use");
                if (use.CompareTo(String("required")) == 0)
                {
                    attribute.SetUse(XmlSchemaUse::Required);
                }
                else if (use.CompareTo(String("prohibited")) == 0)
                {
                    attribute.SetUse(XmlSchemaUse::Prohibited);
                }
                else
                {
                    attribute.SetUse(XmlSchemaUse::Optional);
                }
                attribute.SetDefaultValue(AttributeOrEmpty(node, "default"));
                attribute.SetFixedValue(AttributeOrEmpty(node, "fixed"));
            }

            /// <summary>解析 xs:complexType：读取 name/mixed，并把 sequence/choice/all 映射为粒子种类后交给 ParseGroup；attribute 与 anyAttribute 子句分别加入属性列表与设置允许任意属性标记。</summary>
            /// <param name="node">要解析的 xs:complexType 元素节点。</param>
            /// <param name="type">接收解析结果的复杂类型。</param>
            void ParseComplexType(const XmlElement& node, XmlSchemaComplexType& type)
            {
                type.SetTypeName(AttributeOrEmpty(node, "name"));
                type.SetMixed(AttributeOrEmpty(node, "mixed").CompareTo(String("true")) == 0);

                for (XmlNode* childNode : node.ChildNodes())
                {
                    if (childNode == nullptr || childNode->NodeType() != XmlNodeType::Element)
                    {
                        continue;
                    }
                    XmlElement& child = *static_cast<XmlElement*>(childNode);
                    if (IsSchemaElement(child, "sequence"))
                    {
                        type.SetParticleKind(XmlSchemaParticleKind::Sequence);
                        ParseGroup(child, type);
                    }
                    else if (IsSchemaElement(child, "choice"))
                    {
                        type.SetParticleKind(XmlSchemaParticleKind::Choice);
                        ParseGroup(child, type);
                    }
                    else if (IsSchemaElement(child, "all"))
                    {
                        type.SetParticleKind(XmlSchemaParticleKind::All);
                        ParseGroup(child, type);
                    }
                    else if (IsSchemaElement(child, "attribute"))
                    {
                        XmlSchemaAttribute attribute;
                        ParseAttribute(child, attribute, false);
                        type.Attributes().PushBack(std::move(attribute));
                    }
                    else if (IsSchemaElement(child, "anyAttribute"))
                    {
                        type.SetAnyAttributeAllowed(true);
                    }
                }
            }

            /// <summary>解析内容模型分组中的子元素并加入复杂类型。嵌套分组被"展开"：保留其元素与出现次数，但语义退化为顺序匹配，不保留嵌套的 choice 分支结构。</summary>
            /// <param name="group">分组元素节点（sequence/choice/all）。</param>
            /// <param name="type">接收子元素声明的复杂类型。</param>
            void ParseGroup(const XmlElement& group, XmlSchemaComplexType& type)
            {
                for (XmlNode* childNode : group.ChildNodes())
                {
                    if (childNode == nullptr || childNode->NodeType() != XmlNodeType::Element)
                    {
                        continue;
                    }
                    XmlElement& child = *static_cast<XmlElement*>(childNode);
                    if (IsSchemaElement(child, "element"))
                    {
                        XmlSchemaElement element;
                        ParseElement(child, element, false);
                        type.Elements().PushBack(std::move(element));
                    }
                    else if (IsSchemaElement(child, "sequence") ||
                             IsSchemaElement(child, "choice") ||
                             IsSchemaElement(child, "all"))
                    {
                        // 嵌套分组按"展开"处理：保留元素与其次数，语义退化为顺序匹配
                        ParseGroup(child, type);
                    }
                }
            }

            /// <summary>解析 xs:simpleType：读取 name 与 restriction 的 base；遍历 restriction 的子节点识别 enumeration/pattern/length/minLength/maxLength/minInclusive/maxInclusive/minExclusive/maxExclusive/totalDigits/fractionDigits/whiteSpace 面元，并读取其 value 与 fixed 属性。</summary>
            /// <param name="node">要解析的 xs:simpleType 元素节点。</param>
            /// <param name="type">接收解析结果的简单类型。</param>
            void ParseSimpleType(const XmlElement& node, XmlSchemaSimpleType& type)
            {
                type.SetTypeName(AttributeOrEmpty(node, "name"));
                type.SetBaseTypeName(AttributeOrEmpty(node, "base"));

                for (XmlNode* childNode : node.ChildNodes())
                {
                    if (childNode == nullptr || childNode->NodeType() != XmlNodeType::Element)
                    {
                        continue;
                    }
                    XmlElement& child = *static_cast<XmlElement*>(childNode);
                    if (!IsSchemaElement(child, "restriction"))
                    {
                        continue;
                    }
                    const String baseName = AttributeOrEmpty(child, "base");
                    if (!baseName.IsEmpty())
                    {
                        type.SetBaseTypeName(baseName);
                    }
                    for (XmlNode* facetNode : child.ChildNodes())
                    {
                        if (facetNode == nullptr || facetNode->NodeType() != XmlNodeType::Element)
                        {
                            continue;
                        }
                        XmlElement& facet = *static_cast<XmlElement*>(facetNode);
                        const String& local = facet.LocalName();
                        XmlSchemaFacetType facetType = XmlSchemaFacetType::None;
                        if (local.CompareTo(String("enumeration")) == 0) { facetType = XmlSchemaFacetType::Enumeration; }
                        else if (local.CompareTo(String("pattern")) == 0) { facetType = XmlSchemaFacetType::Pattern; }
                        else if (local.CompareTo(String("length")) == 0) { facetType = XmlSchemaFacetType::Length; }
                        else if (local.CompareTo(String("minLength")) == 0) { facetType = XmlSchemaFacetType::MinLength; }
                        else if (local.CompareTo(String("maxLength")) == 0) { facetType = XmlSchemaFacetType::MaxLength; }
                        else if (local.CompareTo(String("minInclusive")) == 0) { facetType = XmlSchemaFacetType::MinInclusive; }
                        else if (local.CompareTo(String("maxInclusive")) == 0) { facetType = XmlSchemaFacetType::MaxInclusive; }
                        else if (local.CompareTo(String("minExclusive")) == 0) { facetType = XmlSchemaFacetType::MinExclusive; }
                        else if (local.CompareTo(String("maxExclusive")) == 0) { facetType = XmlSchemaFacetType::MaxExclusive; }
                        else if (local.CompareTo(String("totalDigits")) == 0) { facetType = XmlSchemaFacetType::TotalDigits; }
                        else if (local.CompareTo(String("fractionDigits")) == 0) { facetType = XmlSchemaFacetType::FractionDigits; }
                        else if (local.CompareTo(String("whiteSpace")) == 0) { facetType = XmlSchemaFacetType::WhiteSpace; }
                        if (facetType == XmlSchemaFacetType::None)
                        {
                            continue;
                        }
                        XmlSchemaFacet created(facetType, facet.GetAttribute(String("value")));
                        created.SetFixed(facet.GetAttribute(String("fixed")).CompareTo(String("true")) == 0);
                        type.AddFacet(created);
                    }
                }
            }

            /// <summary>为内嵌的匿名类型生成以 '#' 开头的合成名称（如 #complexType_1），使其可被元素类型名引用并避免与合法 XSD 名称冲突。</summary>
            /// <param name="kind">类型种类标签，如 "complexType" 或 "simpleType"。</param>
            /// <returns>唯一合成名称；每次调用计数器加一。</returns>
            [[nodiscard]] String MakeAnonymousName(const char* kind)
            {
                ++anonymousCounter;
                return String("#") + String(kind) + String("_") + Runtime::Convert::ToString(
                    static_cast<Int64>(anonymousCounter));
            }

            /// <summary>解析结果写入的目标 schema 引用。</summary>
            XmlSchema& target;
            /// <summary>匿名类型合成名计数器。</summary>
            SizeType anonymousCounter = 0;
        };

        // --------------------------------------------------------------------
        //  结构 + 取值校验
        // --------------------------------------------------------------------
        /// <summary>类型 <c>SchemaValidator</c>：职责与用法见下列公开成员。</summary>
        class SchemaValidator
        {
        public:
            /// <summary>构造校验器，持有 schema 集合的引用与错误回调。集合须在校验期间保持有效；回调可为空表示只关心通过与否。</summary>
            /// <param name="schemaSet">提供全局声明的 schema 集合，按引用持有。</param>
            /// <param name="eventHandler">校验事件回调，按值移入；为空时不收集错误详情。</param>
            SchemaValidator(const XmlSchemaSet& schemaSet, XmlSchemaValidationEventHandler eventHandler)
                : set(schemaSet)
                , handler(std::move(eventHandler))
            {}

            /// <summary>校验整份 XML 文档：取根元素并匹配全局元素声明后递归校验其子树。无根元素时上报错误并返回失败。</summary>
            /// <param name="document">待校验的 XML 文档。</param>
            /// <returns>无错误返回 true；出现任一错误返回 false（错误经回调上报）。</returns>
            [[nodiscard]] bool ValidateDocument(const XmlDocument& document)
            {
                const XmlNode* root = document.DocumentElement();
                if (root == nullptr || root->NodeType() != XmlNodeType::Element)
                {
                    Report(nullptr, String("The document has no root element."));
                    return !failed;
                }
                (void)ValidateRootElement(*static_cast<const XmlElement*>(root));
                return !failed;
            }

            /// <summary>校验单个元素作为文档根：按本地名查找全局元素声明，无声明时上报 "No global element declaration" 错误，否则递归校验该元素及其子树。</summary>
            /// <param name="element">作为根的元素节点。</param>
            /// <returns>通过返回 true；无匹配声明或子树有错返回 false。</returns>
            [[nodiscard]] bool ValidateRootElement(const XmlElement& element)
            {
                const XmlSchemaElement* declaration = set.FindElement(element.LocalName());
                if (declaration == nullptr)
                {
                    Report(&element, String("No global element declaration for <") +
                                          element.LocalName() + String(">."));
                    return !failed;
                }
                ValidateElement(element, *declaration, 0);
                return !failed;
            }

        private:
            /// <summary>上报一条校验错误：置 failed 标记为 true，并在 handler 非空时构造 XmlSchemaValidationException 调用回调。当前 XmlDocument 不记录行列号，故位置恒为 0。</summary>
            /// <param name="node">出错节点指针，可为 nullptr（如全局性错误）；目前仅占位，不影响位置值。</param>
            /// <param name="message">错误描述文本。</param>
            void Report(const XmlNode* node, const String& message)
            {
                failed = true;
                if (handler == nullptr)
                {
                    return;
                }
                Int64 line = 0;
                Int64 position = 0;
                if (node != nullptr)
                {
                    // XmlDocument 当前不记录行号，占位为 0
                    line = 0;
                    position = 0;
                }
                XmlSchemaValidationException error(message, line, position);
                handler(error);
            }

            /// <summary>在 schema 集合中按名称查找简单类型定义，供简单值校验时沿基类型链递归解析。</summary>
            /// <param name="typeName">简单类型名。</param>
            /// <returns>匹配的简单类型指针；未找到时返回 nullptr（可能是内建类型或未定义）。</returns>
            [[nodiscard]] const XmlSchemaSimpleType* ResolveSimpleType(const String& typeName) const
            {
                return set.FindSimpleType(typeName);
            }

            /// <summary>校验一个简单值（沿基类型链递归 + 逐层面元）</summary>
            [[nodiscard]] bool ValidateSimpleValue(const String& typeName, const String& text,
                                                   const String& path, SizeType depth)
            {
                if (depth > 32)
                {
                    Report(nullptr, String("Simple type chain too deep at ") + path);
                    return false;
                }

                const XmlTypeCode builtin = TypeCodeFromName(typeName);
                if (builtin != XmlTypeCode::None)
                {
                    String error;
                    if (!Implementation::ValidateBuiltinValue(builtin, text, error))
                    {
                        Report(nullptr, path + String(": ") + error);
                        return false;
                    }
                    return true;
                }

                const XmlSchemaSimpleType* simpleType = ResolveSimpleType(typeName);
                if (simpleType == nullptr)
                {
                    Report(nullptr, String("Unknown simple type '") + typeName + String("' at ") + path);
                    return false;
                }

                const String& baseName = simpleType->BaseTypeName();
                const String effectiveBase = baseName.IsEmpty() ? String("xs:string") : baseName;
                if (!ValidateSimpleValue(effectiveBase, text, path, depth + 1))
                {
                    return false;
                }
                return ValidateFacets(*simpleType, effectiveBase, text, path);
            }

            [[nodiscard]] bool ValidateFacets(const XmlSchemaSimpleType& simpleType,
                                              const String& baseTypeName, const String& text,
                                              const String& path)
            {
                const XmlTypeCode baseCode = TypeCodeFromName(baseTypeName);
                const String normalized = Implementation::IsNumericTypeCode(baseCode)
                                              ? Implementation::TrimSchemaText(text)
                                              : text;

                for (SizeType i = 0; i < simpleType.Facets().Count(); ++i)
                {
                    const XmlSchemaFacet& facet = simpleType.Facets()[i];
                    switch (facet.FacetType())
                    {
                    case XmlSchemaFacetType::Enumeration:
                        if (normalized.CompareTo(facet.Value()) != 0)
                        {
                            Report(nullptr, path + String(": value '") + text +
                                                String("' is not in the enumeration set (expected '") +
                                                facet.Value() + String("')."));
                            return false;
                        }
                        break;
                    case XmlSchemaFacetType::Pattern:
                    {
                        const String anchored = String("^(?:") + facet.Value() + String(")$");
                        if (!Text::Regex::IsMatch(normalized, anchored))
                        {
                            Report(nullptr, path + String(": value '") + text +
                                                String("' does not match pattern '") + facet.Value() +
                                                String("'."));
                            return false;
                        }
                        break;
                    }
                    case XmlSchemaFacetType::Length:
                    case XmlSchemaFacetType::MinLength:
                    case XmlSchemaFacetType::MaxLength:
                    {
                        const SizeType expected = static_cast<SizeType>(std::atoi(facet.Value().CStr()));
                        const SizeType actual = normalized.Length();
                        const bool ok = facet.FacetType() == XmlSchemaFacetType::Length
                                            ? actual == expected
                                            : (facet.FacetType() == XmlSchemaFacetType::MinLength
                                                   ? actual >= expected
                                                   : actual <= expected);
                        if (!ok)
                        {
                            Report(nullptr, path + String(": length ") +
                                                Runtime::Convert::ToString(static_cast<Int64>(actual)) +
                                                String(" violates ") +
                                                Runtime::Convert::ToString(static_cast<Int64>(expected)) +
                                                String("."));
                            return false;
                        }
                        break;
                    }
                    case XmlSchemaFacetType::MinInclusive:
                    case XmlSchemaFacetType::MaxInclusive:
                    case XmlSchemaFacetType::MinExclusive:
                    case XmlSchemaFacetType::MaxExclusive:
                    {
                        const String bound = facet.Value();
                        const int comparison = CompareValues(normalized, bound, baseCode);
                        bool ok = true;
                        switch (facet.FacetType())
                        {
                        case XmlSchemaFacetType::MinInclusive: ok = comparison >= 0; break;
                        case XmlSchemaFacetType::MaxInclusive: ok = comparison <= 0; break;
                        case XmlSchemaFacetType::MinExclusive: ok = comparison > 0; break;
                        default: ok = comparison < 0; break;
                        }
                        if (!ok)
                        {
                            Report(nullptr, path + String(": value '") + text +
                                                String("' violates range facet."));
                            return false;
                        }
                        break;
                    }
                    case XmlSchemaFacetType::TotalDigits:
                    case XmlSchemaFacetType::FractionDigits:
                    case XmlSchemaFacetType::WhiteSpace:
                    case XmlSchemaFacetType::None:
                        break;
                    }
                }
                return true;
            }

            [[nodiscard]] static int CompareValues(const String& left, const String& right,
                                                   XmlTypeCode code)
            {
                if (Implementation::IsNumericTypeCode(code))
                {
                    const double a = std::strtod(left.CStr(), nullptr);
                    const double b = std::strtod(right.CStr(), nullptr);
                    if (a < b) { return -1; }
                    return a > b ? 1 : 0;
                }
                return left.CompareTo(right);
            }

            [[nodiscard]] const XmlSchemaAttribute* FindAttributeDeclaration(
                const XmlSchemaComplexType& type, const String& attributeName) const
            {
                for (SizeType i = 0; i < type.Attributes().Count(); ++i)
                {
                    if (type.Attributes()[i].AttributeName().CompareTo(attributeName) == 0)
                    {
                        return &type.Attributes()[i];
                    }
                }
                // 全局属性声明（attribute ref）
                return set.FindAttribute(attributeName);
            }

            void ValidateAttributes(const XmlElement& element, const XmlSchemaComplexType& type,
                                    const String& path)
            {
                for (XmlAttribute* attribute : element.Attributes())
                {
                    if (attribute == nullptr)
                    {
                        continue;
                    }
                    const String& attributeName = attribute->LocalName();
                    if (attributeName.CompareTo(String("xmlns")) == 0 ||
                        attribute->Prefix().CompareTo(String("xmlns")) == 0 ||
                        attribute->Prefix().CompareTo(String("xsi")) == 0 ||
                        attribute->Prefix().CompareTo(String("xml")) == 0)
                    {
                        continue;
                    }

                    const XmlSchemaAttribute* declaration =
                        FindAttributeDeclaration(type, attributeName);
                    if (declaration == nullptr)
                    {
                        if (!type.AnyAttributeAllowed())
                        {
                            Report(&element, path + String(": attribute '") + attributeName +
                                                  String("' is not allowed."));
                        }
                        continue;
                    }
                    if (declaration->Use() == XmlSchemaUse::Prohibited)
                    {
                        Report(&element, path + String(": attribute '") + attributeName +
                                              String("' is prohibited."));
                        continue;
                    }
                    if (!declaration->FixedValue().IsEmpty() &&
                        attribute->Value().CompareTo(declaration->FixedValue()) != 0)
                    {
                        Report(&element, path + String(": attribute '") + attributeName +
                                              String("' must equal fixed value '") +
                                              declaration->FixedValue() + String("'."));
                    }
                    (void)ValidateSimpleValue(declaration->AttributeTypeName(), attribute->Value(),
                                              path + String("/@") + attributeName, 0);
                }

                for (SizeType i = 0; i < type.Attributes().Count(); ++i)
                {
                    const XmlSchemaAttribute& declaration = type.Attributes()[i];
                    if (declaration.Use() != XmlSchemaUse::Required)
                    {
                        continue;
                    }
                    if (!element.HasAttribute(declaration.AttributeName()))
                    {
                        Report(&element, path + String(": required attribute '") +
                                              declaration.AttributeName() + String("' is missing."));
                    }
                }
            }

            void ValidateElement(const XmlElement& element, const XmlSchemaElement& declaration,
                                 SizeType depth)
            {
                if (depth > 64)
                {
                    Report(&element, String("Element nesting too deep."));
                    return;
                }

                const String path = String("/") + element.LocalName();

                // xsi:nil
                const String nil = element.GetAttribute(String("xsi:nil"));
                if (nil.CompareTo(String("true")) == 0 || nil.CompareTo(String("1")) == 0)
                {
                    if (!declaration.IsNillable())
                    {
                        Report(&element, path + String(": element is not nillable."));
                    }
                    return;
                }

                const String& typeName = declaration.ElementTypeName();
                if (typeName.IsEmpty())
                {
                    // 无类型声明：只校验子结构（anyType 语义）
                    ValidateChildren(element, XmlSchemaComplexType(), path, depth);
                    return;
                }

                const XmlSchemaComplexType* complexType = set.FindComplexType(typeName);
                if (complexType != nullptr)
                {
                    ValidateAttributes(element, *complexType, path);
                    ValidateChildren(element, *complexType, path, depth);
                    return;
                }

                const XmlSchemaSimpleType* simpleType = set.FindSimpleType(typeName);
                const XmlTypeCode builtin = TypeCodeFromName(typeName);
                if (simpleType != nullptr || builtin != XmlTypeCode::None)
                {
                    if (element.HasChildNodes())
                    {
                        // 只允许纯文本
                        for (XmlNode* node : element.ChildNodes())
                        {
                            if (node != nullptr && node->NodeType() == XmlNodeType::Element)
                            {
                                Report(&element, path + String(": simple content cannot contain elements."));
                                return;
                            }
                        }
                    }
                    const String text = element.InnerText();
                    if (!declaration.FixedValue().IsEmpty() &&
                        text.CompareTo(declaration.FixedValue()) != 0)
                    {
                        Report(&element, path + String(": value must equal fixed value '") +
                                              declaration.FixedValue() + String("'."));
                    }
                    (void)ValidateSimpleValue(typeName, text, path, 0);
                    return;
                }

                Report(&element, path + String(": unknown type '") + typeName + String("'."));
            }

            void ValidateChildren(const XmlElement& element, const XmlSchemaComplexType& type,
                                  const String& path, SizeType depth)
            {
                Collections::List<const XmlElement*> children;
                for (XmlNode* node : element.ChildNodes())
                {
                    if (node != nullptr && node->NodeType() == XmlNodeType::Element)
                    {
                        children.PushBack(static_cast<const XmlElement*>(node));
                    }
                    else if (node != nullptr && node->NodeType() == XmlNodeType::Text &&
                             !type.IsMixed() && !type.Elements().IsEmpty())
                    {
                        if (!node->Value().Trim().IsEmpty())
                        {
                            Report(&element, path + String(": text content is not allowed here."));
                        }
                    }
                }

                const Collections::List<XmlSchemaElement>& declarations = type.Elements();
                if (declarations.IsEmpty())
                {
                    if (!children.IsEmpty())
                    {
                        Report(&element, path + String(": element has no child element declaration."));
                    }
                    return;
                }

                if (type.ParticleKind() == XmlSchemaParticleKind::Choice)
                {
                    ValidateChoice(element, declarations, children, path, depth);
                    return;
                }

                if (type.ParticleKind() == XmlSchemaParticleKind::All)
                {
                    ValidateAll(element, declarations, children, path, depth);
                    return;
                }

                ValidateSequence(element, declarations, children, path, depth);
            }

            void ValidateSequence(const XmlElement& element,
                                  const Collections::List<XmlSchemaElement>& declarations,
                                  const Collections::List<const XmlElement*>& children,
                                  const String& path, SizeType depth)
            {
                SizeType cursor = 0;
                for (SizeType i = 0; i < declarations.Count(); ++i)
                {
                    const XmlSchemaElement& declaration = declarations[i];
                    SizeType matched = 0;
                    while (cursor < children.Count() &&
                           children[cursor]->LocalName().CompareTo(declaration.ElementName()) == 0)
                    {
                        if (declaration.MaxOccurs() != XmlSchemaParticle::Unbounded &&
                            matched >= declaration.MaxOccurs())
                        {
                            break;
                        }
                        const XmlElement& child = *children[cursor];
                        ValidateChildElement(element, child, declaration, path, depth);
                        ++matched;
                        ++cursor;
                    }
                    if (matched < declaration.MinOccurs())
                    {
                        Report(&element, path + String(": element '") + declaration.ElementName() +
                                              String("' occurs ") +
                                              Runtime::Convert::ToString(static_cast<Int64>(matched)) +
                                              String(" time(s), minimum is ") +
                                              Runtime::Convert::ToString(
                                                  static_cast<Int64>(declaration.MinOccurs())) +
                                              String("."));
                    }
                }
                if (cursor < children.Count())
                {
                    Report(&element, path + String(": unexpected element '") +
                                          children[cursor]->LocalName() + String("'."));
                }
            }

            void ValidateChoice(const XmlElement& element,
                                const Collections::List<XmlSchemaElement>& declarations,
                                const Collections::List<const XmlElement*>& children,
                                const String& path, SizeType depth)
            {
                Collections::List<SizeType> counts;
                counts.Assign(declarations.Count(), 0);

                for (SizeType c = 0; c < children.Count(); ++c)
                {
                    const XmlElement& child = *children[c];
                    SizeType matchedIndex = InvalidIndex;
                    for (SizeType i = 0; i < declarations.Count(); ++i)
                    {
                        if (declarations[i].ElementName().CompareTo(child.LocalName()) == 0)
                        {
                            matchedIndex = i;
                            break;
                        }
                    }
                    if (matchedIndex == InvalidIndex)
                    {
                        Report(&element, path + String(": element '") + child.LocalName() +
                                              String("' is not one of the choice alternatives."));
                        continue;
                    }
                    if (declarations[matchedIndex].MaxOccurs() != XmlSchemaParticle::Unbounded &&
                        counts[matchedIndex] >= declarations[matchedIndex].MaxOccurs())
                    {
                        Report(&element, path + String(": element '") + child.LocalName() +
                                              String("' occurs too many times."));
                        continue;
                    }
                    ++counts[matchedIndex];
                    ValidateChildElement(element, child, declarations[matchedIndex], path, depth);
                }

                for (SizeType i = 0; i < declarations.Count(); ++i)
                {
                    if (counts[i] < declarations[i].MinOccurs())
                    {
                        Report(&element, path + String(": choice requires element '") +
                                              declarations[i].ElementName() + String("'."));
                    }
                }
            }

            void ValidateAll(const XmlElement& element,
                             const Collections::List<XmlSchemaElement>& declarations,
                             const Collections::List<const XmlElement*>& children,
                             const String& path, SizeType depth)
            {
                Collections::List<SizeType> counts;
                counts.Assign(declarations.Count(), 0);

                for (SizeType c = 0; c < children.Count(); ++c)
                {
                    const XmlElement& child = *children[c];
                    SizeType matchedIndex = InvalidIndex;
                    for (SizeType i = 0; i < declarations.Count(); ++i)
                    {
                        if (declarations[i].ElementName().CompareTo(child.LocalName()) == 0)
                        {
                            matchedIndex = i;
                            break;
                        }
                    }
                    if (matchedIndex == InvalidIndex)
                    {
                        Report(&element, path + String(": element '") + child.LocalName() +
                                              String("' is not declared in xs:all."));
                        continue;
                    }
                    ++counts[matchedIndex];
                    ValidateChildElement(element, child, declarations[matchedIndex], path, depth);
                }

                for (SizeType i = 0; i < declarations.Count(); ++i)
                {
                    if (counts[i] < declarations[i].MinOccurs())
                    {
                        Report(&element, path + String(": element '") +
                                              declarations[i].ElementName() + String("' is missing."));
                    }
                }
            }

            void ValidateChildElement(const XmlElement& parent, const XmlElement& child,
                                      const XmlSchemaElement& declaration, const String& path,
                                      SizeType depth)
            {
                (void)parent;
                (void)path;
                ValidateElement(child, declaration, depth + 1);
            }

            /// <summary>校验所用的 schema 集合引用。</summary>
            const XmlSchemaSet& set;
            /// <summary>校验事件回调；为空表示不上报错误详情。</summary>
            XmlSchemaValidationEventHandler handler;
            /// <summary>是否已出现错误，决定 Validate* 系列最终返回 false。</summary>
            bool failed = false;
        };

        /// <summary>让 XmlSchemaSet::Validate 能访问上面的校验器（无需公开细节）</summary>
        class SchemaValidatorAccess
        {
        public:
            /// <summary>函数 <c>Run</c>：按参数完成对应操作。</summary>
            /// <param name="set">输入参数 <c>set</c>。</param>
            /// <param name="document">输入参数 <c>document</c>。</param>
            /// <param name="handler">输入参数 <c>handler</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static bool Run(const XmlSchemaSet& set, const XmlDocument& document,
                                          XmlSchemaValidationEventHandler handler)
            {
                SchemaValidator validator(set, std::move(handler));
                return validator.ValidateDocument(document);
            }

            /// <summary>函数 <c>RunElement</c>：按参数完成对应操作。</summary>
            /// <param name="set">输入参数 <c>set</c>。</param>
            /// <param name="element">输入参数 <c>element</c>。</param>
            /// <param name="handler">输入参数 <c>handler</c>。</param>
            /// <returns>操作结果。</returns>
            [[nodiscard]] static bool RunElement(const XmlSchemaSet& set, const XmlElement& element,
                                                 XmlSchemaValidationEventHandler handler)
            {
                SchemaValidator validator(set, std::move(handler));
                return validator.ValidateRootElement(element);
            }
        };
    }  // namespace Implementation

    // ========================================================================
    //  实现：XmlSchemaSet
    // ========================================================================
    /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
    /// <param name="targetNamespace">输入参数 <c>targetNamespace</c>。</param>
    /// <param name="xsdText">输入参数 <c>xsdText</c>。</param>
    /// <returns>操作结果。</returns>
    inline XmlSchema* XmlSchemaSet::Add(const String& targetNamespace, const String& xsdText)
    {
        XmlDocument document;
        document.LoadXml(xsdText);

        XmlElement* root = document.DocumentElement();
        if (root == nullptr)
        {
            Runtime::ThrowHelper::Throw<XmlSchemaException>(String("XSD document has no root element."));
        }

        XmlSchema schema;
        schema.SetTargetNamespace(targetNamespace.IsEmpty() ? root->GetAttribute(String("targetNamespace"))
                                                           : targetNamespace);
        Implementation::SchemaParser parser(schema);
        parser.Parse(*root);

        schemas.PushBack(std::move(schema));
        compiled = false;
        return &schemas[schemas.Count() - 1];
    }

    /// <summary>函数 <c>Compile</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void XmlSchemaSet::Compile()
    {
        compileErrors.Clear();
        compiled = false;

        SizeType errorCount = 0;
        for (SizeType s = 0; s < schemas.Count(); ++s)
        {
            const XmlSchema& schema = schemas[s];

            // 检查类型引用
            for (SizeType i = 0; i < schema.Elements().Count(); ++i)
            {
                const XmlSchemaElement& element = schema.Elements()[i];
                const String& typeName = element.ElementTypeName();
                if (typeName.IsEmpty())
                {
                    continue;
                }
                if (TypeCodeFromName(typeName) != XmlTypeCode::None)
                {
                    continue;
                }
                if (FindComplexType(typeName) == nullptr && FindSimpleType(typeName) == nullptr)
                {
                    compileErrors.PushBack(String("Unknown type '") + typeName +
                                           String("' referenced by element '") +
                                           element.ElementName() + String("'."));
                    ++errorCount;
                }
            }

            for (SizeType c = 0; c < schema.ComplexTypes().Count(); ++c)
            {
                const XmlSchemaComplexType& type = schema.ComplexTypes()[c];
                for (SizeType e = 0; e < type.Elements().Count(); ++e)
                {
                    const XmlSchemaElement& element = type.Elements()[e];
                    const String& typeName = element.ElementTypeName();
                    if (typeName.IsEmpty() || TypeCodeFromName(typeName) != XmlTypeCode::None)
                    {
                        continue;
                    }
                    if (FindComplexType(typeName) == nullptr && FindSimpleType(typeName) == nullptr)
                    {
                        compileErrors.PushBack(String("Unknown type '") + typeName +
                                               String("' referenced by element '") +
                                               element.ElementName() + String("'."));
                        ++errorCount;
                    }
                }
                for (SizeType a = 0; a < type.Attributes().Count(); ++a)
                {
                    const String& typeName = type.Attributes()[a].AttributeTypeName();
                    if (typeName.IsEmpty() || TypeCodeFromName(typeName) != XmlTypeCode::None)
                    {
                        continue;
                    }
                    if (FindSimpleType(typeName) == nullptr)
                    {
                        compileErrors.PushBack(String("Unknown simple type '") + typeName +
                                               String("' referenced by attribute '") +
                                               type.Attributes()[a].AttributeName() + String("'."));
                        ++errorCount;
                    }
                }
            }
        }

        compiled = errorCount == 0;
    }

    /// <summary>函数 <c>FindElement</c>：按参数完成对应操作。</summary>
    /// <param name="elementName">输入参数 <c>elementName</c>。</param>
    /// <returns>操作结果。</returns>
    inline const XmlSchemaElement* XmlSchemaSet::FindElement(const String& elementName) const
    {
        for (SizeType i = 0; i < schemas.Count(); ++i)
        {
            const XmlSchemaElement* found = schemas[i].FindElement(elementName);
            if (found != nullptr)
            {
                return found;
            }
        }
        return nullptr;
    }

    /// <summary>函数 <c>FindAttribute</c>：按参数完成对应操作。</summary>
    /// <param name="attributeName">输入参数 <c>attributeName</c>。</param>
    /// <returns>操作结果。</returns>
    inline const XmlSchemaAttribute* XmlSchemaSet::FindAttribute(const String& attributeName) const
    {
        for (SizeType i = 0; i < schemas.Count(); ++i)
        {
            const XmlSchemaAttribute* found = schemas[i].FindAttribute(attributeName);
            if (found != nullptr)
            {
                return found;
            }
        }
        return nullptr;
    }

    /// <summary>函数 <c>FindComplexType</c>：按参数完成对应操作。</summary>
    /// <param name="typeName">输入参数 <c>typeName</c>。</param>
    /// <returns>操作结果。</returns>
    inline const XmlSchemaComplexType* XmlSchemaSet::FindComplexType(const String& typeName) const
    {
        for (SizeType i = 0; i < schemas.Count(); ++i)
        {
            const XmlSchemaComplexType* found = schemas[i].FindComplexType(typeName);
            if (found != nullptr)
            {
                return found;
            }
        }
        return nullptr;
    }

    /// <summary>函数 <c>FindSimpleType</c>：按参数完成对应操作。</summary>
    /// <param name="typeName">输入参数 <c>typeName</c>。</param>
    /// <returns>操作结果。</returns>
    inline const XmlSchemaSimpleType* XmlSchemaSet::FindSimpleType(const String& typeName) const
    {
        for (SizeType i = 0; i < schemas.Count(); ++i)
        {
            const XmlSchemaSimpleType* found = schemas[i].FindSimpleType(typeName);
            if (found != nullptr)
            {
                return found;
            }
        }
        return nullptr;
    }

    /// <summary>函数 <c>Validate</c>：按参数完成对应操作。</summary>
    /// <param name="document">输入参数 <c>document</c>。</param>
    /// <param name="handler">输入参数 <c>handler</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool XmlSchemaSet::Validate(const XmlDocument& document,
                                       XmlSchemaValidationEventHandler handler) const
    {
        return Implementation::SchemaValidatorAccess::Run(*this, document, std::move(handler));
    }

    /// <summary>函数 <c>TryValidate</c>：按参数完成对应操作。</summary>
    /// <param name="document">输入参数 <c>document</c>。</param>
    /// <param name="errors">输入参数 <c>errors</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool XmlSchemaSet::TryValidate(const XmlDocument& document,
                                          Collections::List<String>& errors) const
    {
        Collections::List<String>* sink = &errors;
        return Validate(document, [sink](const XmlSchemaValidationException& error)
        {
            sink->PushBack(error.Message());
        });
    }

    /// <summary>函数 <c>ValidateElement</c>：按参数完成对应操作。</summary>
    /// <param name="element">输入参数 <c>element</c>。</param>
    /// <param name="handler">输入参数 <c>handler</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool XmlSchemaSet::ValidateElement(const XmlElement& element,
                                              XmlSchemaValidationEventHandler handler) const
    {
        return Implementation::SchemaValidatorAccess::RunElement(*this, element, std::move(handler));
    }

}  // namespace ASL::Xml::Schema
