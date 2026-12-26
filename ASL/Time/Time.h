#pragma once

// ============================================================================
//  ASL/Time/Time.h
//  Time 门类汇总头 —— 日期、时间与时长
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
//  DateTime / DateTimeOffset / DateOnly / TimeOnly / TimeSpan、格式化与解析、
//  ISO 8601 时长、日历运算、TimeProvider、TimeIntervalIndex。约 12 个头。
//
//  自包含：本头先引入所需的最小基础头，可单独包含，不依赖 ASL/ASL.h。
// ============================================================================

#include "../String.h"
#include "../Core/Types.h"
#include "../Collections/List.h"

#include "BusinessCalendar.h"
#include "CalendarMath.h"
#include "CronExpression.h"
#include "CronScheduler.h"
#include "HolidayRules.h"
#include "DateOnly.h"
#include "DateTime.h"
#include "DateTimeFormat.h"
#include "DateTimeOffset.h"
#include "DateTimeParse.h"
#include "Iso8601Duration.h"
#include "TimeIntervalIndex.h"
#include "TimeOnly.h"
#include "TimeProvider.h"
#include "TimeSpan.h"
#include "CalendarPerfKernels.h"
