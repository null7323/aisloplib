#pragma once

// ============================================================================
//  Extension/Utility/Utility.h
//  Utility 门类汇总头 —— 工程常用工具（扩展模块）
//
//  为什么单独提供
//  --------------------------------------------------------------------------
//  ASL/ASL.h 一次包含全部模块（编译期开销较大）。生产代码若只用某个门类，
//  直接包含本头即可，预处理规模与前端解析时间都显著下降。实测（clang -O2）：
//      两个全量汇总头   556078 行 / 约 12.3 秒前端
//      按需 7 个具体头  139717 行 / 约 1.9 秒前端   （约 6.6x）
//  本头只覆盖下列模块，不包含平台绑定、Drawing / Media 等可选模块。
//
//  内容
//  --------------------------------------------------------------------------
//  LRU/LFU 缓存、熔断、重试、限流、状态机、信号量、分页、UnitConverter、
//  Ulid / UuidV7、SemanticVersion / VersionRange 等。约 20 个头。
//
//  自包含：本头先引入所需的最小基础头，可单独包含，不依赖 ASL/ASL.h。
// ============================================================================

#include "../../ASL/String.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Collections/List.h"

#include "CircuitBreaker.h"
#include "ExpressionEvaluator.h"
#include "Humanize.h"
#include "LfuCache.h"
#include "LruCache.h"
#include "Money.h"
#include "NumberWords.h"
#include "Pagination.h"
#include "RetryPolicy.h"
#include "ScopeGuard.h"
#include "SemanticVersion.h"
#include "Signal.h"
#include "StateMachine.h"
#include "TextTable.h"
#include "TokenBucket.h"
#include "Ulid.h"
#include "UnitConverter.h"
#include "UuidV7.h"
#include "Validation.h"
#include "VersionRange.h"
