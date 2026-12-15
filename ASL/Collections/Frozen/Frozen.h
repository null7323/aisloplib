#pragma once

// ============================================================================
//  ASL/Collections/Frozen/Frozen.h
//  冻结集合汇总头（对应 System.Collections.Frozen 命名空间）
//
//    * FrozenDictionary<TKey, TValue>  —— 构建一次、只读查询的字典
//    * FrozenSet<T>                    —— 构建一次、只读查询的集合
//    * ToFrozenDictionary / ToFrozenSet —— 工厂函数
//
//  适用场景：协议关键字表、国家/货币代码表、配置白名单、枚举名映射等
//  "启动时构建、运行期只读"的数据。
// ============================================================================

#include "FrozenDictionary.h"
#include "FrozenSet.h"
