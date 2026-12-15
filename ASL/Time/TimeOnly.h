#pragma once

// ============================================================================
//  ASL/Time/TimeOnly.h
//  TimeOnly 的独立入口头（对应 System.TimeOnly）
//
//  说明
//  --------------------------------------------------------------------------
//  TimeOnly 与 DateOnly 共用 DateTimeParseDetail / DateTimeFormatDetail，且
//  两者都不带时区，因此实现同处 DateOnly.h；本头只做转发，方便按 .NET 的
//  类型名单个包含 `#include "Time/TimeOnly.h"`。
// ============================================================================

#include "DateOnly.h"
#include "DateTimeFormat.h"
