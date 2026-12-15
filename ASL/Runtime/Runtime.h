#pragma once

// ============================================================================
//  ASL/Runtime/Runtime.h
//  Runtime 模块汇总头
//
//    * Exceptions.h          —— Exception 家族 + ThrowHelper
//    * Object.h              —— Object 基类（ToString / Equals / GetHashCode）
//    * Environment.h         —— 进程 / 操作系统环境
//    * Console.h             —— 标准输出、颜色、读行
//    * Math.h                —— 数学函数门面（含银行家舍入）
//    * Convert.h             —— BitConverter / Convert / Buffer
//    * Guid.h                —— GUID（RFC 4122 v4）
//    * Random.h              —— 非密码学伪随机数（xoshiro256**）
//    * Nullable.h            —— Nullable<T> 别名与可空字符串
//    * GarbageCollector.h    —— 内存信息 + GC 兼容层（明确说明无托管堆）
//    * Simd.h                —— SIMD 能力探测、Vector128/Vector256、批量算法
//    * InteropServices.h     —— NativeMemory / MemoryMarshal / Marshal
//    * CompilerServices.h    —— Unsafe / RuntimeHelpers / StrongBox
//    * Lazy.h                —— 延迟求值（三种线程安全模式）
//    * WeakReference.h       —— 弱引用（观察 SharedPointer 托管对象）
//    * OperatingSystem.h     —— 平台判定（OSPlatform / IsWindows …）
//    * RuntimeInformation.h  —— 框架/系统描述、进程与 OS 架构、RID
//    * TimeZoneInfo.h        —— 时区（UTC / 本地 / 固定偏移）
// ============================================================================

#include "Exceptions.h"
#include "Object.h"
#include "Environment.h"
#include "Console.h"
#include "Math.h"
#include "Convert.h"
#include "Guid.h"
#include "Random.h"
#include "Nullable.h"
#include "GarbageCollector.h"
#include "Simd.h"
#include "InteropServices.h"
#include "CompilerServices.h"
#include "Lazy.h"
#include "WeakReference.h"
#include "OperatingSystem.h"
#include "RuntimeInformation.h"
#include "TimeZoneInfo.h"
#include "SnowflakeId.h"
#include "AtomicSnowflakeId.h"
#include "Serialization/Serialization.h"
