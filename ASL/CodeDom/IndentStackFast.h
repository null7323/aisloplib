// ============================================================================
//  ASL/CodeDom/IndentStackFast.h
//  生成代码缩进作用域栈：外部数组存每层增量，O(1) 层级与总缩进查询
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  多语言代码发射器在类/函数/块嵌套时反复增加与回退缩进。直接用字符串
//  前缀追加会在深层嵌套时复制大量空格；本文件把每层缩进增量压入调用方
//  数组，总缩进宽度按整数求和后在写行前一次性输出，栈深溢出显式失败。
// ============================================================================
#ifndef ASL_CODEDOM_INDENTSTACKFAST_H
#define ASL_CODEDOM_INDENTSTACKFAST_H

#include "../Core/Types.h"

namespace ASL::CodeDom
{
    /// <summary>绑定外部数组的缩进作用域栈。</summary>
    class IndentStackFast final
    {
    public:
        /// <summary>构造未绑定的缩进栈。</summary>
        IndentStackFast() noexcept = default;

        /// <summary>绑定作用域数组并清空栈。</summary>
        /// <param name="steps">每层缩进增量数组。</param>
        /// <param name="capacity">最大嵌套层数。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt32* steps, SizeType capacity) noexcept
        {
            if (steps == nullptr || capacity == 0) { return false; }
            steps_ = steps;
            capacity_ = capacity;
            Clear();
            return true;
        }

        /// <summary>清空所有缩进层。</summary>
        void Clear() noexcept { depth_ = 0; total_ = 0; }

        /// <summary>当前嵌套层数。</summary>
        /// <returns>活动作用域数。</returns>
        [[nodiscard]] SizeType Depth() const noexcept { return depth_; }

        /// <summary>当前总缩进增量。</summary>
        /// <returns>各层增量之和。</returns>
        [[nodiscard]] UInt32 TotalSteps() const noexcept { return total_; }

        /// <summary>按每层字符宽度计算当前缩进空格数。</summary>
        /// <param name="width">每层宽度。</param>
        /// <returns>total_ × width。</returns>
        [[nodiscard]] SizeType IndentColumns(UInt32 width) const noexcept
        {
            return static_cast<SizeType>(total_) * width;
        }

        /// <summary>压入一层缩进增量。</summary>
        /// <param name="step">该层增量，0 表示不增加缩进。</param>
        /// <returns>未绑定或栈满返回 false。</returns>
        [[nodiscard]] bool Push(UInt32 step = 1) noexcept
        {
            if (steps_ == nullptr || depth_ >= capacity_) { return false; }
            steps_[depth_++] = step;
            total_ += step;
            return true;
        }

        /// <summary>弹出栈顶缩进层。</summary>
        /// <param name="step">成功时写入弹出层的增量。</param>
        /// <returns>栈非空返回 true。</returns>
        [[nodiscard]] bool Pop(UInt32& step) noexcept
        {
            if (depth_ == 0) { return false; }
            --depth_;
            step = steps_[depth_];
            total_ -= step;
            return true;
        }

        /// <summary>读取栈顶缩进增量。</summary>
        /// <param name="step">成功时写入增量。</param>
        /// <returns>栈非空返回 true。</returns>
        [[nodiscard]] bool Peek(UInt32& step) const noexcept
        {
            if (depth_ == 0) { return false; }
            step = steps_[depth_ - 1];
            return true;
        }

    private:
        UInt32* steps_ = nullptr;
        SizeType capacity_ = 0;
        SizeType depth_ = 0;
        UInt32 total_ = 0;
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_INDENTSTACKFAST_H
