#pragma once

// ============================================================================
//  ASL/Runtime/Math.h（兼容转发头）
//
//  数学门面已经迁到 ASL::Math（ASL/Core/Math.h）：
//  .NET 里 System.Math 属于基础类型层，不属于运行时设施，命名空间也应当是
//  ASL 而不是 ASL::Mathematics / ASL::Runtime。
//
//  保留本文件是为了不打断既有的 #include "Runtime/Math.h"。
// ============================================================================

#include "../Core/Math.h"
