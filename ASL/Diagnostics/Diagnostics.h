#pragma once

// ============================================================================
//  ASL/Diagnostics/Diagnostics.h
//  Diagnostics 门类汇总头
//
//    * Debug.h             —— Debug / Debugger（调试输出、断言、断点）
//    * Trace.h             —— TraceSource / TraceListener / Trace（框架诊断事件）
//    * Activity.h          —— Activity / ActivitySource / ActivityScope（链路追踪）
//    * StackTrace.h        —— StackTrace / StackFrame（调用栈捕获）
//    * Stopwatch.h         —— Stopwatch（单调时钟计时）
//    * Process.h           —— Process / ProcessStartInfo（进程信息与启动）
//    * Logging/Logging.h   —— 应用日志（级别、sink、轮转、异步、工厂）
//    * Tracing/EventSource.h —— 结构化事件源（EventSource / EventListener / EventCounter）
//    * CodeAnalysis.h      —— 可空性 / 流分析标注（MaybeNull / NotNullWhen …）
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Diagnostics.Debug / Debugger        → Debug / Debugger
//    System.Diagnostics.Trace / TraceSource     → Trace / TraceSource
//    System.Diagnostics.StackTrace              → StackTrace
//    System.Diagnostics.Stopwatch               → Stopwatch
//    System.Diagnostics.Process                 → Process
//    System.Diagnostics.Activity                → Activity
//    Microsoft.Extensions.Logging               → Diagnostics::Logging
//    System.Diagnostics.Metrics                 → Diagnostics::Metrics
//    System.Diagnostics.Tracing                 → Diagnostics::Tracing
// ============================================================================

#include "Debug.h"
#include "Stopwatch.h"
#include "StackTrace.h"
#include "Process.h"
#include "Activity.h"
#include "Trace.h"
#include "Logging/Logging.h"
#include "Metrics.h"
#include "PrometheusExporter.h"
#include "HexDump.h"
#include "Tracing/EventSource.h"
#include "CodeAnalysis.h"
#include "HeapSnapshot.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
#include "EventLog.h"
#endif
