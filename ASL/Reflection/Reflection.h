#pragma once

// ============================================================================
//  ASL/Reflection/Reflection.h
//  反射模块汇总头
//
//    * TypeInfo.h      —— 字段 / 方法 / 类型描述符与构建器
//    * TypeRegistry.h  —— 全局注册表、ASL_REFLECT_* 登记宏、便捷函数
//    * Metadata/       —— PE 映像与 ECMA-335 元数据读取（Metadata.h）
// ============================================================================

#include "TypeInfo.h"
#include "TypeRegistry.h"
#include "Metadata/Metadata.h"
#include "MetadataPerfKernels.h"
