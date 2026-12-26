#pragma once

// ============================================================================
//  ASL/Timers/Timers.h
//  Timers 命名空间汇总头
//
//    * TimerQueue.h    —— 单调度线程 + 最小堆（所有定时器共享）
//    * Timer.h         —— ITimer / Timer（System.Threading.Timer）/
//                         SystemTimer（System.Timers.Timer，含 Elapsed 事件）
//    * PeriodicTimer.h —— PeriodicTimer（拉取式异步周期计时器）
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Threading.Timer        → Timers::Timer
//    System.Timers.Timer           → Timers::SystemTimer
//    System.Threading.PeriodicTimer→ Timers::PeriodicTimer
//    System.Threading.ITimer       → Timers::ITimer
// ============================================================================

#include "TimerQueue.h"
#include "Timer.h"
#include "PeriodicTimer.h"
#include "TimerWheelPerfKernels.h"
