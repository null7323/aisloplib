// ============================================================================
//  ASL/Scripting/StackFrameFast.h
//  固定容量调用栈帧：返回地址与寄存器基址分离存储、批量回退
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  栈式虚拟机每次函数调用需要保存返回 pc 与局部变量基址。把帧对象作为
//  单个大结构压栈会复制无用负载；本文件在调用方提供的两个定长数组中
//  并行存放返回地址与基址，Push/Pop 只写两项，UnwindTo 一次回退多层，
//  零动态分配且容量上限显式检查。
// ============================================================================
#ifndef ASL_SCRIPTING_STACKFRAMEFAST_H
#define ASL_SCRIPTING_STACKFRAMEFAST_H

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>绑定外部数组的定长调用栈帧集合。</summary>
    class StackFrameFast final
    {
    public:
        /// <summary>构造未绑定的空栈。</summary>
        StackFrameFast() noexcept = default;

        /// <summary>绑定调用方提供的返回地址与基址数组。</summary>
        /// <param name="returnPcs">返回程序计数器数组。</param>
        /// <param name="baseSlots">局部变量基址数组。</param>
        /// <param name="capacity">帧容量，两个数组均须至少容纳该长度。</param>
        /// <returns>参数合法并清空栈返回 true。</returns>
        [[nodiscard]] bool Bind(UInt32* returnPcs, UInt32* baseSlots,
                                  SizeType capacity) noexcept
        {
            if (returnPcs == nullptr || baseSlots == nullptr || capacity == 0)
            {
                return false;
            }
            returnPcs_ = returnPcs;
            baseSlots_ = baseSlots;
            capacity_ = capacity;
            depth_ = 0;
            return true;
        }

        /// <summary>清空栈帧计数（不改动数组内容）。</summary>
        void Clear() noexcept { depth_ = 0; }

        /// <summary>当前栈深。</summary>
        /// <returns>活动帧数。</returns>
        [[nodiscard]] SizeType Depth() const noexcept { return depth_; }

        /// <summary>栈容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>栈是否为空。</summary>
        /// <returns>深度为 0 返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return depth_ == 0; }

        /// <summary>压入一帧。</summary>
        /// <param name="returnPc">返回程序计数器。</param>
        /// <param name="baseSlot">局部变量基址。</param>
        /// <returns>未绑定或已满返回 false；成功返回 true。</returns>
        [[nodiscard]] bool Push(UInt32 returnPc, UInt32 baseSlot) noexcept
        {
            if (returnPcs_ == nullptr || depth_ >= capacity_) { return false; }
            returnPcs_[depth_] = returnPc;
            baseSlots_[depth_] = baseSlot;
            ++depth_;
            return true;
        }

        /// <summary>弹出栈顶帧。</summary>
        /// <param name="returnPc">成功时写入返回程序计数器。</param>
        /// <param name="baseSlot">成功时写入局部变量基址。</param>
        /// <returns>栈非空返回 true；空栈返回 false 且输出不变。</returns>
        [[nodiscard]] bool Pop(UInt32& returnPc, UInt32& baseSlot) noexcept
        {
            if (depth_ == 0) { return false; }
            --depth_;
            returnPc = returnPcs_[depth_];
            baseSlot = baseSlots_[depth_];
            return true;
        }

        /// <summary>读取栈顶帧而不弹出。</summary>
        /// <param name="returnPc">成功时写入返回程序计数器。</param>
        /// <param name="baseSlot">成功时写入局部变量基址。</param>
        /// <returns>栈非空返回 true。</returns>
        [[nodiscard]] bool Peek(UInt32& returnPc, UInt32& baseSlot) const noexcept
        {
            if (depth_ == 0) { return false; }
            returnPc = returnPcs_[depth_ - 1];
            baseSlot = baseSlots_[depth_ - 1];
            return true;
        }

        /// <summary>将栈回退到指定深度。</summary>
        /// <param name="targetDepth">目标深度，大于当前深度时不改动。</param>
        /// <returns>目标深度不超过当前深度返回 true。</returns>
        [[nodiscard]] bool UnwindTo(SizeType targetDepth) noexcept
        {
            if (targetDepth > depth_) { return false; }
            depth_ = targetDepth;
            return true;
        }

    private:
        UInt32* returnPcs_ = nullptr;
        UInt32* baseSlots_ = nullptr;
        SizeType capacity_ = 0;
        SizeType depth_ = 0;
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_STACKFRAMEFAST_H
