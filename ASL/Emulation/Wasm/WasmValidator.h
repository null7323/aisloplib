#pragma once

// ============================================================================
//  ASL/Emulation/Wasm/WasmValidator.h
//  WASM 操作数栈校验：i32.const / i32.add / i32.sub 的栈深规则
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  WASM 模块加载时必须做栈校验，防止类型混淆与栈下溢。本文件实现最小栈深
//  检查（const +1、二元运算 -2+1），可用 Python 独立栈模拟对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 维护当前栈深与 valid 标志；二元运算需至少 2 个操作数；
//  * 一旦下溢 valid=false，后续操作仍继续跟踪深度但不恢复 valid。
//
//  边界
//  --------------------------------------------------------------------------
//  栈深超过 1024 返回 false。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Emulation::Wasm
{
    /// <summary>一条校验指令。</summary>
    enum class WasmOpKind : Int32
    {
        /// <summary>i32.const：压栈。</summary>
        Const = 0,
        /// <summary>i32.add：弹 2 压 1。</summary>
        Add = 1,
        /// <summary>end：不改栈。</summary>
        End = 2
    };

    /// <summary>WASM 栈校验器。</summary>
    class WasmValidator final
    {
    private:
        /// <summary>当前栈深。</summary>
        Int32 depth_ = 0;
        /// <summary>是否仍有效。</summary>
        bool valid_ = true;

    public:
        /// <summary>构造校验器。</summary>
        WasmValidator() = default;

        /// <summary>处理一条指令。</summary>
        /// <param name="op">操作类型。</param>
        /// <returns>处理后栈深。</returns>
        Int32 Step(WasmOpKind op)
        {
            if (op == WasmOpKind::Const)
            {
                ++depth_;
            }
            else if (op == WasmOpKind::Add)
            {
                if (depth_ < 2)
                {
                    valid_ = false;
                }
                else
                {
                    --depth_;
                }
            }
            if (depth_ > 1024)
            {
                valid_ = false;
            }
            return depth_;
        }

        /// <summary>当前栈深。</summary>
        [[nodiscard]] Int32 Depth() const noexcept { return depth_; }
        /// <summary>是否仍有效。</summary>
        [[nodiscard]] bool Valid() const noexcept { return valid_; }
        /// <summary>重置。</summary>
        void Reset()
        {
            depth_ = 0;
            valid_ = true;
        }
    };
}  // namespace ASL::Emulation::Wasm
