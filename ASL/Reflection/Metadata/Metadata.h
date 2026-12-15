#pragma once

// ============================================================================
//  ASL/Reflection/Metadata/Metadata.h
//  Reflection.Metadata 的聚合头
//
//  分层
//  --------------------------------------------------------------------------
//  1. PeImage.h         PE / COFF 映像解析（DOS / NT 头、节表、RVA → 偏移、CLI 头）
//  2. MetadataReader.h  ECMA-335 元数据（BSJB 根、5 个堆、45 张表的行数/行宽/偏移、
//                       #Strings / #Blob / #GUID 读取、编码索引解码）
//  3. MetadataAssembly.h 元数据之上的程序集视图（类型全名/基类/接口/属性/事件/
//                       嵌套类型/P-Invoke 目标），对外只需要"给我类型和它的成员"
//
//  与 System.Reflection.Metadata 的差异
//  --------------------------------------------------------------------------
//  * 没有 MetadataReader 之上的对象模型（TypeDefinition / MethodDefinition 那层
//    句柄包装），只提供"按表 + 行列取值"的底层访问；
//  * 不解析签名 blob（MethodDefinition.DecodeSignature 那一层），
//    <c>GetBlob</c> 返回原始字节，交给调用方按 ECMA-335 II.23.2 解；
//  * 只读，不支持 MetadataBuilder / MetadataWriter。
//
//  为什么值得做
//  --------------------------------------------------------------------------
//  真实的 .NET 程序集里，类型名、方法名、可见性、基类、接口、P/Invoke 目标
//  全都在这 45 张表里；把这层读出来之后，"扫描程序集"这类需求（依赖检查、
//  插件清点、混淆后还原类型名）就只差一个遍历。
// ============================================================================

#include "PeImage.h"
#include "MetadataReader.h"
#include "MetadataAssembly.h"
