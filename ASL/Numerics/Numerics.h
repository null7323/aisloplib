#pragma once

// ============================================================================
//  ASL/Numerics/Numerics.h
//  Numerics 门类汇总头（对应 System.Numerics）
//
//    * Complex.h       —— 复数
//    * Geometry.h      —— Vector2 / Vector3 / Vector4 / Quaternion /
//                         Matrix3x2 / Matrix4x4 / Plane
//    * BitOperations.h —— PopCount / LeadingZeroCount / Rotate / BigMul ...
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Numerics.Complex      → Numerics::Complex
//    System.Numerics.Vector2/3/4  → Numerics::Vector2/3/4
//    System.Numerics.Quaternion   → Numerics::Quaternion
//    System.Numerics.Matrix3x2    → Numerics::Matrix3x2
//    System.Numerics.Matrix4x4    → Numerics::Matrix4x4（含 .NET 10 的
//                                   CreateBillboardLeftHanded 等左手系版本）
//    System.Numerics.Plane        → Numerics::Plane
//    System.Numerics.BitOperations→ Numerics::BitOperations
//
//  注意：BigInteger 在 Mathematics/BigInt.h（`ASL::Mathematics::BigInt`，
//  并提供了 `BigInteger` 别名），与 .NET 的 System.Numerics.BigInteger 对应。
//
//  本库补充：FixedPoint（Q 格式定点数，Q16.16 / Q32.32 / Q8.24）——
//  加减小数精确、乘除各一次舍入，结果跨平台完全确定。
// ============================================================================

#include "BitOperations.h"
#include "Complex.h"
#include "FixedPoint.h"
#include "Geometry.h"
#include "MatrixPerfKernels.h"
