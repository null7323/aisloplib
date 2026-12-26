#pragma once

// ============================================================================
//  ASL/Core/Core.h
//  Core 门类汇总头 —— 基础类型与通用工具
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
//  Types / Traits / Math / Hash / Delegate / EnumFlags / EnumArray / TypeToken 等。
//  不含容器、字符串以外的 I/O、平台绑定。约 24 个头。
//
//  自包含：本头先引入所需的最小基础头，可单独包含，不依赖 ASL/ASL.h。
// ============================================================================

#include "../String.h"
#include "../Core/Types.h"

#include "CallableTraits.h"
#include "CpuFeatures.h"
#include "Delegate.h"
#include "EnumArray.h"
#include "EnumFlags.h"
#include "Expected.h"
#include "Features.h"
#include "Half.h"
#include "Hash.h"
#include "HashCode.h"
#include "IndexRange.h"
#include "Interfaces.h"
#include "Math.h"
#include "MathF.h"
#include "StringComparison.h"
#include "StringComparisonTypes.h"
#include "StringInterner.h"
#include "SystemTypes.h"
#include "Traits.h"
#include "Tuple.h"
#include "TypeToken.h"
#include "Types.h"
#include "Utility.h"
#include "Version.h"
#include "BitCorePerfKernels.h"
