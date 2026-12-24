#pragma once

// ============================================================================
//  ASL/Reflection/Metadata/MetadataReader.h
//  ECMA-335 元数据读取（对应 System.Reflection.Metadata.MetadataReader 的子集）
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  1. 元数据根：BSJB 签名、版本串、5 个堆（#~ / #Strings / #US / #GUID / #Blob）；
//  2. 表流：Valid 位掩码、全部 45 张表的行数、按列类型（定宽 / 堆索引 / 表索引 /
//     编码索引）自动推算的行宽与行偏移；
//  3. 堆读取：#Strings（UTF-8 到 String）、#Blob（压缩长度前缀）、#GUID。
//
//  用法
//  --------------------------------------------------------------------------
//      PeImage pe;
//      String error;
//      if (!PeImage::TryOpen(Collections::Span<const Byte>(data, size), pe, error)) { ... }
//      MetadataReader reader;
//      if (!MetadataReader::TryCreate(pe, reader, error)) { ... }
//      const UInt32 types = reader.RowCount(TableKind::TypeDef);
//      for (UInt32 row = 1; row <= types; ++row)
//      {
//          const String name = reader.GetString(reader.Cell(TableKind::TypeDef, row, 1));
//      }
//
//  约定
//  --------------------------------------------------------------------------
//  * 行号从 1 开始（与 ECMA-335 的 RID 一致），列号从 0 开始；
//  * 所有 <c>Cell</c> 都返回**原始整数**（2 或 4 字节展开成 UInt32），要拿名字
//    再经过 <c>GetString</c>；编码索引用 <c>DecodeCodedIndex</c> 拆成表 + 行；
//  * 越界访问返回 0 / 空串，不抛异常——调用方通常是在遍历外部文件，抛异常
//    会让一个畸形文件直接终止整个读取流程。
// ============================================================================

#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Collections/Span.h"
#include "PeImage.h"

namespace ASL::Reflection::Metadata
{
    /// <summary>ECMA-335 II.22 定义的元数据表（编号即表索引）。</summary>
    enum class TableKind : UInt8
    {
        /// <summary>枚举值 <c>Module</c>。</summary>
        Module = 0,                 ///< 0x00 模块信息
        /// <summary>枚举值 <c>TypeRef</c>。</summary>
        TypeRef = 1,                ///< 0x01 外部类型引用
        /// <summary>枚举值 <c>TypeDef</c>。</summary>
        TypeDef = 2,                ///< 0x02 类型定义
        /// <summary>枚举值 <c>FieldPtr</c>。</summary>
        FieldPtr = 3,               ///< 0x03 字段指针（仅编辑时流）
        /// <summary>枚举值 <c>Field</c>。</summary>
        Field = 4,                  ///< 0x04 字段定义
        /// <summary>枚举值 <c>MethodPtr</c>。</summary>
        MethodPtr = 5,              ///< 0x05 方法指针（仅编辑时流）
        /// <summary>枚举值 <c>MethodDef</c>。</summary>
        MethodDef = 6,              ///< 0x06 方法定义
        /// <summary>枚举值 <c>ParamPtr</c>。</summary>
        ParamPtr = 7,               ///< 0x07 参数指针（仅编辑时流）
        /// <summary>枚举值 <c>Param</c>。</summary>
        Param = 8,                  ///< 0x08 参数
        /// <summary>枚举值 <c>InterfaceImpl</c>。</summary>
        InterfaceImpl = 9,          ///< 0x09 接口实现
        /// <summary>枚举值 <c>MemberRef</c>。</summary>
        MemberRef = 10,             ///< 0x0A 成员引用
        /// <summary>枚举值 <c>Constant</c>。</summary>
        Constant = 11,              ///< 0x0B 常量
        /// <summary>枚举值 <c>CustomAttribute</c>。</summary>
        CustomAttribute = 12,       ///< 0x0C 自定义特性
        /// <summary>枚举值 <c>FieldMarshal</c>。</summary>
        FieldMarshal = 13,          ///< 0x0D 字段封送
        /// <summary>枚举值 <c>DeclSecurity</c>。</summary>
        DeclSecurity = 14,          ///< 0x0E 声明式安全
        /// <summary>枚举值 <c>ClassLayout</c>。</summary>
        ClassLayout = 15,           ///< 0x0F 类型布局
        /// <summary>枚举值 <c>FieldLayout</c>。</summary>
        FieldLayout = 16,           ///< 0x10 字段布局
        /// <summary>枚举值 <c>StandAloneSig</c>。</summary>
        StandAloneSig = 17,         ///< 0x11 独立签名
        /// <summary>枚举值 <c>EventMap</c>。</summary>
        EventMap = 18,              ///< 0x12 事件映射
        /// <summary>枚举值 <c>EventPtr</c>。</summary>
        EventPtr = 19,              ///< 0x13 事件指针
        /// <summary>枚举值 <c>Event</c>。</summary>
        Event = 20,                 ///< 0x14 事件定义
        /// <summary>枚举值 <c>PropertyMap</c>。</summary>
        PropertyMap = 21,           ///< 0x15 属性映射
        /// <summary>枚举值 <c>PropertyPtr</c>。</summary>
        PropertyPtr = 22,           ///< 0x16 属性指针
        /// <summary>枚举值 <c>Property</c>。</summary>
        Property = 23,              ///< 0x17 属性定义
        /// <summary>枚举值 <c>MethodSemantics</c>。</summary>
        MethodSemantics = 24,       ///< 0x18 方法语义
        /// <summary>枚举值 <c>MethodImpl</c>。</summary>
        MethodImpl = 25,            ///< 0x19 方法实现
        /// <summary>枚举值 <c>ModuleRef</c>。</summary>
        ModuleRef = 26,             ///< 0x1A 模块引用
        /// <summary>枚举值 <c>TypeSpec</c>。</summary>
        TypeSpec = 27,              ///< 0x1B 类型规格
        /// <summary>枚举值 <c>ImplMap</c>。</summary>
        ImplMap = 28,               ///< 0x1C P/Invoke 映射
        /// <summary>枚举值 <c>FieldRVA</c>。</summary>
        FieldRVA = 29,              ///< 0x1D 字段 RVA
        /// <summary>枚举值 <c>EncLog</c>。</summary>
        EncLog = 30,                ///< 0x1E 编辑并继续日志
        /// <summary>枚举值 <c>EncMap</c>。</summary>
        EncMap = 31,                ///< 0x1F 编辑并继续映射
        /// <summary>枚举值 <c>Assembly</c>。</summary>
        Assembly = 32,              ///< 0x20 程序集
        /// <summary>枚举值 <c>AssemblyProcessor</c>。</summary>
        AssemblyProcessor = 33,     ///< 0x21 程序集处理器
        /// <summary>枚举值 <c>AssemblyOS</c>。</summary>
        AssemblyOS = 34,            ///< 0x22 程序集 OS
        /// <summary>枚举值 <c>AssemblyRef</c>。</summary>
        AssemblyRef = 35,           ///< 0x23 程序集引用
        /// <summary>枚举值 <c>AssemblyRefProcessor</c>。</summary>
        AssemblyRefProcessor = 36,  ///< 0x24 程序集引用处理器
        /// <summary>枚举值 <c>AssemblyRefOS</c>。</summary>
        AssemblyRefOS = 37,         ///< 0x25 程序集引用 OS
        /// <summary>枚举值 <c>File</c>。</summary>
        File = 38,                  ///< 0x26 文件
        /// <summary>枚举值 <c>ExportedType</c>。</summary>
        ExportedType = 39,          ///< 0x27 导出类型
        /// <summary>枚举值 <c>ManifestResource</c>。</summary>
        ManifestResource = 40,      ///< 0x28 清单资源
        /// <summary>枚举值 <c>NestedClass</c>。</summary>
        NestedClass = 41,           ///< 0x29 嵌套类
        /// <summary>枚举值 <c>GenericParam</c>。</summary>
        GenericParam = 42,          ///< 0x2A 泛型参数
        /// <summary>枚举值 <c>MethodSpec</c>。</summary>
        MethodSpec = 43,            ///< 0x2B 方法实例化
        /// <summary>枚举值 <c>GenericParamConstraint</c>。</summary>
        GenericParamConstraint = 44,///< 0x2C 泛型参数约束
        /// <summary>枚举值 <c>Count</c>。</summary>
        Count = 45                  ///< 表的种数
    };

    /// <summary>列的类型（决定该列在行内占几个字节）。</summary>
    enum class ColumnKind : UInt8
    {
        /// <summary>枚举值 <c>UInt16</c>。</summary>
        UInt16 = 0,  ///< 固定 2 字节
        /// <summary>枚举值 <c>UInt32</c>。</summary>
        UInt32 = 1,  ///< 固定 4 字节
        /// <summary>枚举值 <c>String</c>。</summary>
        String = 2,  ///< #Strings 索引
        /// <summary>枚举值 <c>Guid</c>。</summary>
        Guid = 3,    ///< #GUID 索引
        /// <summary>枚举值 <c>Blob</c>。</summary>
        Blob = 4,    ///< #Blob 索引
        /// <summary>枚举值 <c>Table</c>。</summary>
        Table = 5,   ///< 简单表索引
        /// <summary>枚举值 <c>Coded</c>。</summary>
        Coded = 6    ///< 编码索引（带 tag 位）
    };

    /// <summary>列定义。<c>Index</c> 在 <c>Table</c> / <c>Coded</c> 时才有效。</summary>
    struct ColumnDef
    {
        ColumnKind Kind;  ///< 列类型
        UInt8 Index;      ///< 表索引或编码索引编号
    };

    /// <summary>表定义（列数组 + 列数）。</summary>
    struct TableDef
    {
        const ColumnDef* Columns;  ///< 列数组
        UInt8 Count;               ///< 列数
    };

    /// <summary>编码索引定义（tag 位宽 + 候选表）。</summary>
    struct CodedIndexDef
    {
        UInt8 TagBits;      ///< 低位 tag 的位数
        /// <summary>
        /// 每个 tag 对应的表索引。长度按候选最多的编码索引
        /// （HasCustomAttribute，22 张表）取值，其余用 0xFF 填满。
        /// </summary>
        UInt8 Tables[22];
        UInt8 Count;        ///< 候选表个数
    };

    /// <summary>编码索引的种类（ECMA-335 II.24.2.6）。</summary>
    enum class CodedIndex : UInt8
    {
        /// <summary>枚举值 <c>TypeDefOrRef</c>。</summary>
        TypeDefOrRef = 0,           ///< TypeDef / TypeRef / TypeSpec
        /// <summary>枚举值 <c>HasConstant</c>。</summary>
        HasConstant = 1,            ///< Field / Param / Property
        /// <summary>枚举值 <c>HasCustomAttribute</c>。</summary>
        HasCustomAttribute = 2,     ///< 22 张表
        /// <summary>枚举值 <c>HasFieldMarshal</c>。</summary>
        HasFieldMarshal = 3,        ///< Field / Param
        /// <summary>枚举值 <c>HasDeclSecurity</c>。</summary>
        HasDeclSecurity = 4,        ///< TypeDef / MethodDef / Assembly
        /// <summary>枚举值 <c>MemberRefParent</c>。</summary>
        MemberRefParent = 5,        ///< TypeDef / TypeRef / ModuleRef / MethodDef / TypeSpec
        /// <summary>枚举值 <c>HasSemantics</c>。</summary>
        HasSemantics = 6,           ///< Event / Property
        /// <summary>枚举值 <c>MethodDefOrRef</c>。</summary>
        MethodDefOrRef = 7,         ///< MethodDef / MemberRef
        /// <summary>枚举值 <c>MemberForwarded</c>。</summary>
        MemberForwarded = 8,        ///< Field / MethodDef
        /// <summary>枚举值 <c>Implementation</c>。</summary>
        Implementation = 9,         ///< File / AssemblyRef / ExportedType
        /// <summary>枚举值 <c>CustomAttributeType</c>。</summary>
        CustomAttributeType = 10,   ///< 未用 / 未用 / MethodDef / MemberRef / 未用
        /// <summary>枚举值 <c>ResolutionScope</c>。</summary>
        ResolutionScope = 11,       ///< Module / ModuleRef / AssemblyRef / TypeRef
        /// <summary>枚举值 <c>TypeOrMethodDef</c>。</summary>
        TypeOrMethodDef = 12,       ///< TypeDef / MethodDef
        /// <summary>枚举值 <c>Count</c>。</summary>
        Count = 13                  ///< 编码索引的种数
    };

    // ---- 表结构定义（ECMA-335 II.22，列顺序与规范一致）----------------------
    /// <summary>Module 表列定义。</summary>
    inline constexpr ColumnDef ModuleColumns[] = {
        { ColumnKind::UInt16, 0 }, { ColumnKind::String, 0 }, { ColumnKind::Guid, 0 },
        { ColumnKind::Guid, 0 }, { ColumnKind::Guid, 0 }
    };
    /// <summary>TypeRef 表列定义。</summary>
    inline constexpr ColumnDef TypeRefColumns[] = {
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::ResolutionScope) },
        { ColumnKind::String, 0 }, { ColumnKind::String, 0 }
    };
    /// <summary>TypeDef 表列定义。</summary>
    inline constexpr ColumnDef TypeDefColumns[] = {
        { ColumnKind::UInt32, 0 }, { ColumnKind::String, 0 }, { ColumnKind::String, 0 },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::TypeDefOrRef) },
        { ColumnKind::Table, static_cast<UInt8>(TableKind::Field) },
        { ColumnKind::Table, static_cast<UInt8>(TableKind::MethodDef) }
    };
    /// <summary>FieldPtr 表列定义。</summary>
    inline constexpr ColumnDef FieldPtrColumns[] = {
        { ColumnKind::Table, static_cast<UInt8>(TableKind::Field) }
    };
    /// <summary>Field 表列定义。</summary>
    inline constexpr ColumnDef FieldColumns[] = {
        { ColumnKind::UInt16, 0 }, { ColumnKind::String, 0 }, { ColumnKind::Blob, 0 }
    };
    /// <summary>MethodPtr 表列定义。</summary>
    inline constexpr ColumnDef MethodPtrColumns[] = {
        { ColumnKind::Table, static_cast<UInt8>(TableKind::MethodDef) }
    };
    /// <summary>MethodDef 表列定义。</summary>
    inline constexpr ColumnDef MethodDefColumns[] = {
        { ColumnKind::UInt32, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 },
        { ColumnKind::String, 0 }, { ColumnKind::Blob, 0 },
        { ColumnKind::Table, static_cast<UInt8>(TableKind::Param) }
    };
    /// <summary>ParamPtr 表列定义。</summary>
    inline constexpr ColumnDef ParamPtrColumns[] = {
        { ColumnKind::Table, static_cast<UInt8>(TableKind::Param) }
    };
    /// <summary>Param 表列定义。</summary>
    inline constexpr ColumnDef ParamColumns[] = {
        { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::String, 0 }
    };
    /// <summary>InterfaceImpl 表列定义。</summary>
    inline constexpr ColumnDef InterfaceImplColumns[] = {
        { ColumnKind::Table, static_cast<UInt8>(TableKind::TypeDef) },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::TypeDefOrRef) }
    };
    /// <summary>MemberRef 表列定义。</summary>
    inline constexpr ColumnDef MemberRefColumns[] = {
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::MemberRefParent) },
        { ColumnKind::String, 0 }, { ColumnKind::Blob, 0 }
    };
    /// <summary>Constant 表列定义。</summary>
    inline constexpr ColumnDef ConstantColumns[] = {
        { ColumnKind::UInt16, 0 },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::HasConstant) },
        { ColumnKind::Blob, 0 }
    };
    /// <summary>CustomAttribute 表列定义。</summary>
    inline constexpr ColumnDef CustomAttributeColumns[] = {
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::HasCustomAttribute) },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::CustomAttributeType) },
        { ColumnKind::Blob, 0 }
    };
    /// <summary>FieldMarshal 表列定义。</summary>
    inline constexpr ColumnDef FieldMarshalColumns[] = {
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::HasFieldMarshal) },
        { ColumnKind::Blob, 0 }
    };
    /// <summary>DeclSecurity 表列定义。</summary>
    inline constexpr ColumnDef DeclSecurityColumns[] = {
        { ColumnKind::UInt16, 0 },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::HasDeclSecurity) },
        { ColumnKind::Blob, 0 }
    };
    /// <summary>ClassLayout 表列定义。</summary>
    inline constexpr ColumnDef ClassLayoutColumns[] = {
        { ColumnKind::UInt16, 0 }, { ColumnKind::UInt32, 0 },
        { ColumnKind::Table, static_cast<UInt8>(TableKind::TypeDef) }
    };
    /// <summary>FieldLayout 表列定义。</summary>
    inline constexpr ColumnDef FieldLayoutColumns[] = {
        { ColumnKind::UInt32, 0 }, { ColumnKind::Table, static_cast<UInt8>(TableKind::Field) }
    };
    /// <summary>StandAloneSig 表列定义。</summary>
    inline constexpr ColumnDef StandAloneSigColumns[] = {
        { ColumnKind::Blob, 0 }
    };
    /// <summary>EventMap 表列定义。</summary>
    inline constexpr ColumnDef EventMapColumns[] = {
        { ColumnKind::Table, static_cast<UInt8>(TableKind::TypeDef) },
        { ColumnKind::Table, static_cast<UInt8>(TableKind::Event) }
    };
    /// <summary>EventPtr 表列定义。</summary>
    inline constexpr ColumnDef EventPtrColumns[] = {
        { ColumnKind::Table, static_cast<UInt8>(TableKind::Event) }
    };
    /// <summary>Event 表列定义。</summary>
    inline constexpr ColumnDef EventColumns[] = {
        { ColumnKind::UInt16, 0 }, { ColumnKind::String, 0 },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::TypeDefOrRef) }
    };
    /// <summary>PropertyMap 表列定义。</summary>
    inline constexpr ColumnDef PropertyMapColumns[] = {
        { ColumnKind::Table, static_cast<UInt8>(TableKind::TypeDef) },
        { ColumnKind::Table, static_cast<UInt8>(TableKind::Property) }
    };
    /// <summary>PropertyPtr 表列定义。</summary>
    inline constexpr ColumnDef PropertyPtrColumns[] = {
        { ColumnKind::Table, static_cast<UInt8>(TableKind::Property) }
    };
    /// <summary>Property 表列定义。</summary>
    inline constexpr ColumnDef PropertyColumns[] = {
        { ColumnKind::UInt16, 0 }, { ColumnKind::String, 0 }, { ColumnKind::Blob, 0 }
    };
    /// <summary>MethodSemantics 表列定义。</summary>
    inline constexpr ColumnDef MethodSemanticsColumns[] = {
        { ColumnKind::UInt16, 0 }, { ColumnKind::Table, static_cast<UInt8>(TableKind::MethodDef) },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::HasSemantics) }
    };
    /// <summary>MethodImpl 表列定义。</summary>
    inline constexpr ColumnDef MethodImplColumns[] = {
        { ColumnKind::Table, static_cast<UInt8>(TableKind::TypeDef) },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::MethodDefOrRef) },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::MethodDefOrRef) }
    };
    /// <summary>ModuleRef 表列定义。</summary>
    inline constexpr ColumnDef ModuleRefColumns[] = {
        { ColumnKind::String, 0 }
    };
    /// <summary>TypeSpec 表列定义。</summary>
    inline constexpr ColumnDef TypeSpecColumns[] = {
        { ColumnKind::Blob, 0 }
    };
    /// <summary>ImplMap 表列定义。</summary>
    inline constexpr ColumnDef ImplMapColumns[] = {
        { ColumnKind::UInt16, 0 },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::MemberForwarded) },
        { ColumnKind::String, 0 },
        { ColumnKind::Table, static_cast<UInt8>(TableKind::ModuleRef) }
    };
    /// <summary>FieldRVA 表列定义。</summary>
    inline constexpr ColumnDef FieldRVAColumns[] = {
        { ColumnKind::UInt32, 0 }, { ColumnKind::Table, static_cast<UInt8>(TableKind::Field) }
    };
    /// <summary>EncLog 表列定义。</summary>
    inline constexpr ColumnDef EncLogColumns[] = {
        { ColumnKind::UInt32, 0 }, { ColumnKind::UInt32, 0 }
    };
    /// <summary>EncMap 表列定义。</summary>
    inline constexpr ColumnDef EncMapColumns[] = {
        { ColumnKind::UInt32, 0 }
    };
    /// <summary>Assembly 表列定义。</summary>
    inline constexpr ColumnDef AssemblyColumns[] = {
        { ColumnKind::UInt32, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 },
        { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::UInt32, 0 },
        { ColumnKind::Blob, 0 }, { ColumnKind::String, 0 }, { ColumnKind::String, 0 }
    };
    /// <summary>AssemblyProcessor 表列定义。</summary>
    inline constexpr ColumnDef AssemblyProcessorColumns[] = {
        { ColumnKind::UInt32, 0 }
    };
    /// <summary>AssemblyOS 表列定义。</summary>
    inline constexpr ColumnDef AssemblyOSColumns[] = {
        { ColumnKind::UInt32, 0 }, { ColumnKind::UInt32, 0 }, { ColumnKind::UInt32, 0 }
    };
    /// <summary>AssemblyRef 表列定义。</summary>
    inline constexpr ColumnDef AssemblyRefColumns[] = {
        { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 },
        { ColumnKind::UInt16, 0 }, { ColumnKind::UInt32, 0 }, { ColumnKind::Blob, 0 },
        { ColumnKind::String, 0 }, { ColumnKind::String, 0 }, { ColumnKind::Blob, 0 }
    };
    /// <summary>AssemblyRefProcessor 表列定义。</summary>
    inline constexpr ColumnDef AssemblyRefProcessorColumns[] = {
        { ColumnKind::UInt32, 0 },
        { ColumnKind::Table, static_cast<UInt8>(TableKind::AssemblyRef) }
    };
    /// <summary>AssemblyRefOS 表列定义。</summary>
    inline constexpr ColumnDef AssemblyRefOSColumns[] = {
        { ColumnKind::UInt32, 0 }, { ColumnKind::UInt32, 0 }, { ColumnKind::UInt32, 0 },
        { ColumnKind::Table, static_cast<UInt8>(TableKind::AssemblyRef) }
    };
    /// <summary>File 表列定义。</summary>
    inline constexpr ColumnDef FileColumns[] = {
        { ColumnKind::UInt32, 0 }, { ColumnKind::String, 0 }, { ColumnKind::Blob, 0 }
    };
    /// <summary>ExportedType 表列定义。</summary>
    inline constexpr ColumnDef ExportedTypeColumns[] = {
        { ColumnKind::UInt32, 0 }, { ColumnKind::UInt32, 0 }, { ColumnKind::String, 0 },
        { ColumnKind::String, 0 },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::Implementation) }
    };
    /// <summary>ManifestResource 表列定义。</summary>
    inline constexpr ColumnDef ManifestResourceColumns[] = {
        { ColumnKind::UInt32, 0 }, { ColumnKind::UInt32, 0 }, { ColumnKind::String, 0 },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::Implementation) }
    };
    /// <summary>NestedClass 表列定义。</summary>
    inline constexpr ColumnDef NestedClassColumns[] = {
        { ColumnKind::Table, static_cast<UInt8>(TableKind::TypeDef) },
        { ColumnKind::Table, static_cast<UInt8>(TableKind::TypeDef) }
    };
    /// <summary>GenericParam 表列定义。</summary>
    inline constexpr ColumnDef GenericParamColumns[] = {
        { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::TypeOrMethodDef) },
        { ColumnKind::String, 0 }
    };
    /// <summary>MethodSpec 表列定义。</summary>
    inline constexpr ColumnDef MethodSpecColumns[] = {
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::MethodDefOrRef) },
        { ColumnKind::Blob, 0 }
    };
    /// <summary>GenericParamConstraint 表列定义。</summary>
    inline constexpr ColumnDef GenericParamConstraintColumns[] = {
        { ColumnKind::Table, static_cast<UInt8>(TableKind::GenericParam) },
        { ColumnKind::Coded, static_cast<UInt8>(CodedIndex::TypeDefOrRef) }
    };

    /// <summary>全部表的列定义（下标即表索引）。</summary>
    inline constexpr TableDef TableDefs[static_cast<UInt8>(TableKind::Count)] = {
        { ModuleColumns, 5 },
        { TypeRefColumns, 3 },
        { TypeDefColumns, 6 },
        { FieldPtrColumns, 1 },
        { FieldColumns, 3 },
        { MethodPtrColumns, 1 },
        { MethodDefColumns, 6 },
        { ParamPtrColumns, 1 },
        { ParamColumns, 3 },
        { InterfaceImplColumns, 2 },
        { MemberRefColumns, 3 },
        { ConstantColumns, 3 },
        { CustomAttributeColumns, 3 },
        { FieldMarshalColumns, 2 },
        { DeclSecurityColumns, 3 },
        { ClassLayoutColumns, 3 },
        { FieldLayoutColumns, 2 },
        { StandAloneSigColumns, 1 },
        { EventMapColumns, 2 },
        { EventPtrColumns, 1 },
        { EventColumns, 3 },
        { PropertyMapColumns, 2 },
        { PropertyPtrColumns, 1 },
        { PropertyColumns, 3 },
        { MethodSemanticsColumns, 3 },
        { MethodImplColumns, 3 },
        { ModuleRefColumns, 1 },
        { TypeSpecColumns, 1 },
        { ImplMapColumns, 4 },
        { FieldRVAColumns, 2 },
        { EncLogColumns, 2 },
        { EncMapColumns, 1 },
        { AssemblyColumns, 9 },
        { AssemblyProcessorColumns, 1 },
        { AssemblyOSColumns, 3 },
        { AssemblyRefColumns, 9 },
        { AssemblyRefProcessorColumns, 2 },
        { AssemblyRefOSColumns, 4 },
        { FileColumns, 3 },
        { ExportedTypeColumns, 5 },
        { ManifestResourceColumns, 4 },
        { NestedClassColumns, 2 },
        { GenericParamColumns, 4 },
        { MethodSpecColumns, 2 },
        { GenericParamConstraintColumns, 2 }
    };

    /// <summary>全部编码索引的定义（下标即编码索引编号）。</summary>
    /// <remarks>
    /// <c>CustomAttributeType</c> 的 tag 0 / 1 / 4 在规范里是"未使用"，
    /// 这里填 <c>TableKind::Count</c> 作为哨兵，解码时据此判定为非法。
    /// </remarks>
    /// <remarks>
    /// 每行的 22 个槽位按 tag 升序排列（HasCustomAttribute 用满 22 个，其余补 0xFF）。
    /// 用 0xFF 而不是 0 填充是有意的：0 是 Module 表的合法编号，误读会被当成
    /// 一个真实候选，进而把编码索引宽度算错。
    /// </remarks>
    inline constexpr CodedIndexDef CodedIndexDefs[static_cast<UInt8>(CodedIndex::Count)] = {
        // TypeDefOrRef: TypeDef, TypeRef, TypeSpec
        { 2, { 2, 1, 27, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 3 },
        // HasConstant: Field, Param, Property
        { 2, { 4, 8, 23, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 3 },
        // HasCustomAttribute: 22 张表（ECMA-335 II.24.2.6）
        { 5, { 6, 4, 1, 2, 8, 9, 10, 0, 14, 23, 20,
               17, 26, 27, 32, 35, 38, 39, 40, 42, 44, 43 }, 22 },
        // HasFieldMarshal: Field, Param
        { 1, { 4, 8, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 2 },
        // HasDeclSecurity: TypeDef, MethodDef, Assembly
        { 2, { 2, 6, 32, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 3 },
        // MemberRefParent: TypeDef, TypeRef, ModuleRef, MethodDef, TypeSpec
        { 3, { 2, 1, 26, 6, 27, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 5 },
        // HasSemantics: Event, Property
        { 1, { 20, 23, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 2 },
        // MethodDefOrRef: MethodDef, MemberRef
        { 1, { 6, 10, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 2 },
        // MemberForwarded: Field, MethodDef
        { 1, { 4, 6, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 2 },
        // Implementation: File, AssemblyRef, ExportedType
        { 2, { 38, 35, 39, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 3 },
        // CustomAttributeType: tag 0/1/4 未使用，2 = MethodDef，3 = MemberRef
        { 3, { 0xFF, 0xFF, 6, 10, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 5 },
        // ResolutionScope: Module, ModuleRef, AssemblyRef, TypeRef
        { 2, { 0, 26, 35, 1, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 4 },
        // TypeOrMethodDef: TypeDef, MethodDef
        { 1, { 2, 6, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 2 }
    };

    /// <summary>元数据根的签名 "BSJB"。</summary>
    inline constexpr UInt32 MetadataSignature = 0x424A5342;

    /// <summary>
    /// ECMA-335 元数据的只读视图。
    /// </summary>
    /// <remarks>
    /// 不拥有字节缓冲——<c>PeImage</c> 或调用方传入的元数据块必须在存活期内有效。
    /// </remarks>
    class MetadataReader
    {
    public:
        /// <summary>提供 <c>MetadataReader</c> 相关的功能；具体语义见实现。</summary>
        MetadataReader() = default;

        /// <summary>
        /// 从 PE 映像打开元数据（CLI 头 → 元数据根）。
        /// </summary>
        /// <param name="pe">已解析的 PE 映像。</param>
        /// <param name="out">输出：读取器（失败时不修改）。</param>
        /// <param name="error">输出：失败原因。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryCreate(const PeImage& pe, MetadataReader& out, String& error) noexcept
        {
            if (!pe.HasCliHeader())
            {
                error = String("Metadata: PE image has no CLI header.");
                return false;
            }
            const UInt32 cli = static_cast<UInt32>(pe.CliHeaderOffset());
            const UInt32 metadataRva = pe.ReadUInt32At(cli + 8);
            const UInt32 metadataSize = pe.ReadUInt32At(cli + 12);
            if (metadataRva == 0 || metadataSize == 0)
            {
                error = String("Metadata: CLI header has no metadata directory.");
                return false;
            }
            UInt32 offset = 0;
            if (!pe.TryRvaToOffset(metadataRva, offset) || !pe.CheckRange(offset, metadataSize))
            {
                error = String("Metadata: metadata RVA does not map into the image.");
                return false;
            }
            const Collections::Span<const Byte> root(pe.Image().Data() + offset, metadataSize);
            return TryCreate(root, out, error);
        }

        /// <summary>
        /// 从元数据根（从 BSJB 签名开始）打开。
        /// </summary>
        /// <param name="root">元数据块。</param>
        /// <param name="out">输出：读取器（失败时不修改）。</param>
        /// <param name="error">输出：失败原因。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryCreate(Collections::Span<const Byte> root, MetadataReader& out,
                                            String& error) noexcept
        {
            MetadataReader result;
            result.data = root;
            if (root.Count() < 16)
            {
                error = String("Metadata: root block is too small.");
                return false;
            }
            if (result.ReadUInt32(0) != MetadataSignature)
            {
                error = String("Metadata: missing BSJB signature.");
                return false;
            }

            const UInt32 versionLength = result.ReadUInt32(12);
            if (!result.CheckRange(16, versionLength) || versionLength > 255)
            {
                error = String("Metadata: version string length is invalid.");
                return false;
            }
            for (UInt32 index = 0; index < versionLength; ++index)
            {
                const Byte value = root[16 + index];
                if (value == 0)
                {
                    break;
                }
                result.version.PushBack(static_cast<char>(value));
            }

            UInt32 position = 16 + versionLength;
            if (!result.CheckRange(position, 4))
            {
                error = String("Metadata: stream header is truncated.");
                return false;
            }
            const UInt16 streamCount = result.ReadUInt16(position + 2);
            position += 4;

            result.streams.Reserve(streamCount);
            for (UInt16 index = 0; index < streamCount; ++index)
            {
                if (!result.CheckRange(position, 8))
                {
                    error = String("Metadata: stream entry is truncated.");
                    return false;
                }
                StreamInfo info;
                info.Offset = result.ReadUInt32(position);
                info.Size = result.ReadUInt32(position + 4);
                position += 8;

                // 名字以 '\0' 结尾，并按 4 字节对齐
                SizeType nameLength = 0;
                while (position + nameLength < root.Count() && root[position + nameLength] != 0)
                {
                    info.Name.PushBack(static_cast<char>(root[position + nameLength]));
                    ++nameLength;
                }
                if (position + nameLength >= root.Count())
                {
                    error = String("Metadata: stream name is not terminated.");
                    return false;
                }
                position += static_cast<UInt32>(nameLength) + 1u;
                position = (position + 3) & ~3u;
                result.streams.PushBack(info);
            }

            Int32 tableStream = result.FindStream("#~");
            if (tableStream < 0)
            {
                // 编辑时流用 "#-"，结构一致但允许未排序的堆
                tableStream = result.FindStream("#-");
            }
            if (tableStream < 0)
            {
                error = String("Metadata: no table stream (#~) found.");
                return false;
            }
            if (!result.ParseTableStream(static_cast<UInt32>(tableStream), error))
            {
                return false;
            }

            result.valid = true;
            out = result;
            return true;
        }

        /// <summary>解析是否成功。</summary>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return valid; }

        /// <summary>元数据版本串（例如 "v4.0.30319"）。</summary>
        /// <returns>版本串。</returns>
        [[nodiscard]] const String& Version() const noexcept { return version; }

        /// <summary>流（堆）的个数。</summary>
        /// <returns>流的数量。</returns>
        [[nodiscard]] SizeType StreamCount() const noexcept { return streams.Count(); }

        /// <summary>流名。</summary>
        /// <param name="index">下标。</param>
        /// <returns>流的名字。</returns>
        [[nodiscard]] const String& StreamName(SizeType index) const noexcept { return streams[index].Name; }

        /// <summary>流大小。</summary>
        /// <param name="index">下标。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] UInt32 StreamSize(SizeType index) const noexcept { return streams[index].Size; }

        /// <summary>表流行数。</summary>
        /// <param name="kind">表。</param>
        /// <returns>行数（无效表为 0）。</returns>
        [[nodiscard]] UInt32 RowCount(TableKind kind) const noexcept
        {
            const UInt8 index = static_cast<UInt8>(kind);
            return index < static_cast<UInt8>(TableKind::Count) ? rowCounts[index] : 0;
        }

        /// <summary>表的总行数（全部表求和）。</summary>
        /// <returns>行数合计。</returns>
        [[nodiscard]] UInt64 TotalRowCount() const noexcept
        {
            UInt64 total = 0;
            for (SizeType index = 0; index < static_cast<SizeType>(TableKind::Count); ++index)
            {
                total += rowCounts[index];
            }
            return total;
        }

        /// <summary>
        /// 读一行的某一列（原始整数）。
        /// </summary>
        /// <param name="kind">表。</param>
        /// <param name="row">行号，从 1 开始。</param>
        /// <param name="column">列号，从 0 开始。</param>
        /// <returns>列值；越界时返回 0。</returns>
        [[nodiscard]] UInt32 Cell(TableKind kind, UInt32 row, UInt8 column) const noexcept
        {
            const UInt32 offset = CellOffset(kind, row, column);
            if (offset == InvalidOffset)
            {
                return 0;
            }
            const TableDef& def = TableDefs[static_cast<UInt8>(kind)];
            const ColumnDef& columnDef = def.Columns[column];
            UInt32 width = 0;
            if (!ColumnWidth(columnDef, width))
            {
                return 0;
            }
            if (width == 2)
            {
                return ReadUInt16(offset);
            }
            return ReadUInt32(offset);
        }

        /// <summary>#Strings 堆里的字符串。</summary>
        /// <param name="index">索引（0 表示空串）。</param>
        /// <returns>字符串；越界时返回空串。</returns>
        [[nodiscard]] String GetString(UInt32 index) const
        {
            String value;
            const Int32 stream = FindStream("#Strings");
            if (stream < 0 || index == 0)
            {
                return value;
            }
            UInt32 position = streams[static_cast<SizeType>(stream)].Offset + index;
            const UInt32 end = streams[static_cast<SizeType>(stream)].Offset +
                               streams[static_cast<SizeType>(stream)].Size;
            while (position < end && position < data.Count() && data[position] != 0)
            {
                value.PushBack(static_cast<char>(data[position]));
                ++position;
            }
            return value;
        }

        /// <summary>#Blob 堆里的一段字节（已跳过压缩长度前缀）。</summary>
        /// <param name="index">索引（0 表示空 blob）。</param>
        /// <returns>只读字节视图；越界时为空。</returns>
        [[nodiscard]] Collections::Span<const Byte> GetBlob(UInt32 index) const noexcept
        {
            const Int32 stream = FindStream("#Blob");
            if (stream < 0 || index == 0)
            {
                return Collections::Span<const Byte>();
            }
            const UInt32 base = streams[static_cast<SizeType>(stream)].Offset;
            const UInt32 limit = base + streams[static_cast<SizeType>(stream)].Size;
            UInt32 position = base + index;
            UInt32 length = 0;
            if (!ReadCompressedUInt32(position, limit, length))
            {
                return Collections::Span<const Byte>();
            }
            if (position > limit || length > limit - position || position + length > data.Count())
            {
                return Collections::Span<const Byte>();
            }
            return Collections::Span<const Byte>(data.Data() + position, length);
        }

        /// <summary>#GUID 堆里的一项（16 字节）。</summary>
        /// <param name="index">索引（从 1 开始，0 表示全零）。</param>
        /// <param name="out">输出：16 字节。</param>
        /// <returns>读取成功时为 true。</returns>
        [[nodiscard]] bool TryGetGuid(UInt32 index, Byte out[16]) const noexcept
        {
            for (SizeType byteIndex = 0; byteIndex < 16; ++byteIndex)
            {
                out[byteIndex] = 0;
            }
            if (index == 0)
            {
                return true;
            }
            const Int32 stream = FindStream("#GUID");
            if (stream < 0)
            {
                return false;
            }
            const UInt32 base = streams[static_cast<SizeType>(stream)].Offset;
            const UInt32 offset = base + (index - 1) * 16u;
            if (!CheckRange(offset, 16))
            {
                return false;
            }
            for (SizeType byteIndex = 0; byteIndex < 16; ++byteIndex)
            {
                out[byteIndex] = data[offset + byteIndex];
            }
            return true;
        }

        /// <summary>
        /// 拆开编码索引：低位是 tag，其余是行号。
        /// </summary>
        /// <param name="kind">编码索引种类。</param>
        /// <param name="raw">原始值。</param>
        /// <param name="table">输出：目标表；非法 tag 时为 <c>TableKind::Count</c>。</param>
        /// <returns>行号（从 1 开始；0 表示空引用）。</returns>
        [[nodiscard]] UInt32 DecodeCodedIndex(CodedIndex kind, UInt32 raw,
                                             TableKind& table) const noexcept
        {
            const CodedIndexDef& def = CodedIndexDefs[static_cast<UInt8>(kind)];
            const UInt32 mask = (1u << def.TagBits) - 1u;
            const UInt32 tag = raw & mask;
            const UInt32 row = raw >> def.TagBits;
            if (tag >= def.Count || def.Tables[tag] == 0xFF)
            {
                table = TableKind::Count;
                return 0;
            }
            table = static_cast<TableKind>(def.Tables[tag]);
            return row;
        }

        /// <summary>列在行内的字节宽度。</summary>
        /// <param name="column">列定义。</param>
        /// <param name="width">输出：2 或 4。</param>
        /// <returns>列类型合法时为 true。</returns>
        [[nodiscard]] bool ColumnWidth(const ColumnDef& column, UInt32& width) const noexcept
        {
            switch (column.Kind)
            {
                case ColumnKind::UInt16: width = 2; return true;
                case ColumnKind::UInt32: width = 4; return true;
                case ColumnKind::String: width = stringIndexSize; return true;
                case ColumnKind::Guid: width = guidIndexSize; return true;
                case ColumnKind::Blob: width = blobIndexSize; return true;
                case ColumnKind::Table: width = TableIndexSize(static_cast<TableKind>(column.Index)); return true;
                case ColumnKind::Coded: width = CodedIndexSize(static_cast<CodedIndex>(column.Index)); return true;
                default: width = 0; return false;
            }
        }

        /// <summary>简单表索引的宽度。</summary>
        /// <param name="kind">目标表。</param>
        /// <returns>2 或 4。</returns>
        [[nodiscard]] UInt32 TableIndexSize(TableKind kind) const noexcept
        {
            return RowCount(kind) < 0x10000u ? 2u : 4u;
        }

        /// <summary>编码索引的宽度（按候选表的最大行数决定）。</summary>
        /// <param name="kind">编码索引种类。</param>
        /// <returns>2 或 4。</returns>
        [[nodiscard]] UInt32 CodedIndexSize(CodedIndex kind) const noexcept
        {
            const CodedIndexDef& def = CodedIndexDefs[static_cast<UInt8>(kind)];
            UInt32 maximum = 0;
            for (UInt8 index = 0; index < def.Count; ++index)
            {
                if (def.Tables[index] == 0xFF)
                {
                    continue;
                }
                const UInt32 rows = RowCount(static_cast<TableKind>(def.Tables[index]));
                if (rows > maximum)
                {
                    maximum = rows;
                }
            }
            return maximum < (1u << (16 - def.TagBits)) ? 2u : 4u;
        }

        /// <summary>一行占多少字节。</summary>
        /// <param name="kind">表。</param>
        /// <returns>行宽。</returns>
        [[nodiscard]] UInt32 RowSize(TableKind kind) const noexcept
        {
            const UInt8 index = static_cast<UInt8>(kind);
            return index < static_cast<UInt8>(TableKind::Count) ? rowSizes[index] : 0;
        }

        /// <summary>某表第一行的字节偏移（相对元数据根）。</summary>
        /// <param name="kind">表。</param>
        /// <returns>偏移；该表没有行时为 0。</returns>
        [[nodiscard]] UInt32 TableOffset(TableKind kind) const noexcept
        {
            const UInt8 index = static_cast<UInt8>(kind);
            return index < static_cast<UInt8>(TableKind::Count) ? tableOffsets[index] : 0;
        }

    private:
        /// <summary>用一个不可能出现的偏移表示"越界"。</summary>
        static constexpr UInt32 InvalidOffset = 0xFFFFFFFFu;

        /// <summary>流的元信息。</summary>
        struct StreamInfo
        {
            /// <summary>字段 <c>Offset</c>：保存所属类型的状态。</summary>
            UInt32 Offset = 0;  ///< 相对元数据根
            /// <summary>字段 <c>Size</c>：保存所属类型的状态。</summary>
            UInt32 Size = 0;    ///< 字节数
            String Name;        ///< 流名（"#~" / "#Strings" 等）
        };

        /// <summary>查找流，返回下标；找不到返回 -1。</summary>
        /// <param name="name">流名。</param>
        /// <returns>下标或 -1。</returns>
        [[nodiscard]] Int32 FindStream(const char* name) const noexcept
        {
            const SizeType streamsCount = streams.Count();
            for (SizeType index = 0; index < streamsCount; ++index)
            {
                if (streams[index].Name.Equals(StringView(name)))
                {
                    return static_cast<Int32>(index);
                }
            }
            return -1;
        }

        /// <summary>解析表流头并推算每张表的行宽与偏移。</summary>
        /// <param name="streamIndex">表流下标。</param>
        /// <param name="error">输出：失败原因。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool ParseTableStream(UInt32 streamIndex, String& error) noexcept
        {
            const StreamInfo& info = streams[streamIndex];
            if (!CheckRange(info.Offset, info.Size) || info.Size < 24)
            {
                error = String("Metadata: table stream is truncated.");
                return false;
            }

            const UInt32 start = info.Offset;
            const UInt8 heapSizes = data[start + 6];
            const UInt64 validMask = static_cast<UInt64>(ReadUInt32(start + 8)) |
                                     (static_cast<UInt64>(ReadUInt32(start + 12)) << 32);

            stringIndexSize = ((heapSizes & 0x01) != 0) ? 4u : 2u;
            guidIndexSize = ((heapSizes & 0x02) != 0) ? 4u : 2u;
            blobIndexSize = ((heapSizes & 0x04) != 0) ? 4u : 2u;

            UInt32 position = start + 24;
            for (SizeType index = 0; index < static_cast<SizeType>(TableKind::Count); ++index)
            {
                rowCounts[index] = 0;
                if ((validMask & (static_cast<UInt64>(1) << index)) == 0)
                {
                    continue;
                }
                if (!CheckRange(position, 4))
                {
                    error = String("Metadata: table row counts are truncated.");
                    return false;
                }
                rowCounts[index] = ReadUInt32(position);
                position += 4;
            }

            // 行宽依赖行数（表索引宽度），所以先把所有行宽算完再算偏移
            for (SizeType index = 0; index < static_cast<SizeType>(TableKind::Count); ++index)
            {
                rowSizes[index] = ComputeRowSize(static_cast<TableKind>(index));
            }

            // 表数据按表索引顺序连续排列，只有存在的表才占空间
            UInt32 cursor = position;
            for (SizeType index = 0; index < static_cast<SizeType>(TableKind::Count); ++index)
            {
                if ((validMask & (static_cast<UInt64>(1) << index)) == 0 || rowCounts[index] == 0)
                {
                    tableOffsets[index] = 0;
                    continue;
                }
                const UInt64 bytes = static_cast<UInt64>(rowSizes[index]) * rowCounts[index];
                if (bytes > 0xFFFFFFFFull || !CheckRange(cursor, static_cast<UInt32>(bytes)))
                {
                    error = String("Metadata: table data exceeds the stream.");
                    return false;
                }
                tableOffsets[index] = cursor;
                cursor += static_cast<UInt32>(bytes);
            }
            return true;
        }

        /// <summary>按列定义累加出一行的大小。</summary>
        /// <param name="kind">表。</param>
        /// <returns>行宽。</returns>
        [[nodiscard]] UInt32 ComputeRowSize(TableKind kind) const noexcept
        {
            const TableDef& def = TableDefs[static_cast<UInt8>(kind)];
            UInt32 size = 0;
            for (UInt8 index = 0; index < def.Count; ++index)
            {
                UInt32 width = 0;
                if (ColumnWidth(def.Columns[index], width))
                {
                    size += width;
                }
            }
            return size;
        }

        /// <summary>算某行某列的字节偏移。</summary>
        /// <param name="kind">表。</param>
        /// <param name="row">行号（1 基）。</param>
        /// <param name="column">列号（0 基）。</param>
        /// <returns>偏移；越界时为 <c>InvalidOffset</c>。</returns>
        [[nodiscard]] UInt32 CellOffset(TableKind kind, UInt32 row, UInt8 column) const noexcept
        {
            const UInt8 index = static_cast<UInt8>(kind);
            if (index >= static_cast<UInt8>(TableKind::Count) || row == 0 || row > rowCounts[index])
            {
                return InvalidOffset;
            }
            const TableDef& def = TableDefs[index];
            if (column >= def.Count)
            {
                return InvalidOffset;
            }
            UInt32 offset = tableOffsets[index] + (row - 1) * rowSizes[index];
            for (UInt8 columnIndex = 0; columnIndex < column; ++columnIndex)
            {
                UInt32 width = 0;
                if (!ColumnWidth(def.Columns[columnIndex], width))
                {
                    return InvalidOffset;
                }
                offset += width;
            }
            return offset;
        }

        /// <summary>读压缩无符号整数（ECMA-335 II.23.2）。</summary>
        /// <param name="position">输入输出：读取位置。</param>
        /// <param name="limit">上界。</param>
        /// <param name="value">输出：值。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool ReadCompressedUInt32(UInt32& position, UInt32 limit, UInt32& value) const noexcept
        {
            if (position >= limit || position >= data.Count())
            {
                return false;
            }
            const Byte first = data[position];
            if ((first & 0x80) == 0)
            {
                value = first;
                ++position;
                return true;
            }
            if ((first & 0xC0) == 0x80)
            {
                if (position + 1 >= limit)
                {
                    return false;
                }
                value = (static_cast<UInt32>(first & 0x3F) << 8) | data[position + 1];
                position += 2;
                return true;
            }
            if ((first & 0xE0) == 0xC0)
            {
                if (position + 3 >= limit)
                {
                    return false;
                }
                value = (static_cast<UInt32>(first & 0x1F) << 24) |
                        (static_cast<UInt32>(data[position + 1]) << 16) |
                        (static_cast<UInt32>(data[position + 2]) << 8) |
                        data[position + 3];
                position += 4;
                return true;
            }
            return false;
        }

        /// <summary>检查 [offset, offset+length) 是否落在元数据块内。</summary>
        /// <param name="offset">偏移。</param>
        /// <param name="length">长度。</param>
        /// <returns>完全落在块内时为 true。</returns>
        [[nodiscard]] bool CheckRange(UInt32 offset, UInt32 length) const noexcept
        {
            if (offset > data.Count())
            {
                return false;
            }
            return length <= data.Count() - offset;
        }

        /// <summary>读 UInt16（小端）。</summary>
        /// <param name="offset">偏移。</param>
        /// <returns>值；越界时为 0。</returns>
        [[nodiscard]] UInt16 ReadUInt16(UInt32 offset) const noexcept
        {
            if (!CheckRange(offset, 2)) { return 0; }
            return static_cast<UInt16>(data[offset] | (data[offset + 1] << 8));
        }

        /// <summary>读 UInt32（小端）。</summary>
        /// <param name="offset">偏移。</param>
        /// <returns>值；越界时为 0。</returns>
        [[nodiscard]] UInt32 ReadUInt32(UInt32 offset) const noexcept
        {
            if (!CheckRange(offset, 4)) { return 0; }
            return static_cast<UInt32>(data[offset]) |
                   (static_cast<UInt32>(data[offset + 1]) << 8) |
                   (static_cast<UInt32>(data[offset + 2]) << 16) |
                   (static_cast<UInt32>(data[offset + 3]) << 24);
        }

        Collections::Span<const Byte> data;  ///< 元数据块（不拥有）
        Collections::List<StreamInfo> streams;///< 5 个流
        String version;                      ///< 版本串
        UInt32 rowCounts[static_cast<UInt8>(TableKind::Count)] = {};   ///< 每表行数
        UInt32 rowSizes[static_cast<UInt8>(TableKind::Count)] = {};    ///< 每表行宽
        UInt32 tableOffsets[static_cast<UInt8>(TableKind::Count)] = {};///< 每表起始偏移
        UInt32 stringIndexSize = 2;  ///< #Strings 索引宽度
        UInt32 guidIndexSize = 2;    ///< #GUID 索引宽度
        UInt32 blobIndexSize = 2;    ///< #Blob 索引宽度
        bool valid = false;          ///< 是否解析成功
    };
}  // namespace ASL::Reflection::Metadata
