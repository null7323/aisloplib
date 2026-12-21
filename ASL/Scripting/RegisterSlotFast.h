// ============================================================================
//  ASL/Scripting/RegisterSlotFast.h
//  虚拟机寄存器槽与脏位图：按字批量标记、查询首个脏槽与提交清理
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  寄存器虚拟机与 JIT 写回阶段需要知道哪些寄存器槽被修改过。每次分配
//  一个 bool 数组会增加内存占用并逐项扫描；本文件把脏位压缩进 UInt32
//  位图，每次写寄存器只置一位，FirstDirty 按字跳过全零字，CommitAll
//  一次清零，适合数百个虚拟寄存器的高频写回。
// ============================================================================
#ifndef ASL_SCRIPTING_REGISTERSLOTFAST_H
#define ASL_SCRIPTING_REGISTERSLOTFAST_H

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>绑定外部寄存器数组与脏位图的寄存器文件。</summary>
    class RegisterSlotFast final
    {
    public:
        /// <summary>构造未绑定的寄存器文件。</summary>
        RegisterSlotFast() noexcept = default;

        /// <summary>绑定寄存器值数组与脏位图并清零脏位。</summary>
        /// <param name="values">UInt64 寄存器数组。</param>
        /// <param name="dirtyWords">脏位图数组，长度至少为 (slotCount+31)/32。</param>
        /// <param name="slotCount">寄存器个数。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt64* values, UInt32* dirtyWords,
                                  SizeType slotCount) noexcept
        {
            if (values == nullptr || dirtyWords == nullptr || slotCount == 0)
            {
                return false;
            }
            values_ = values;
            dirtyWords_ = dirtyWords;
            slotCount_ = slotCount;
            CommitAll();
            return true;
        }

        /// <summary>写入寄存器并置脏位。</summary>
        /// <param name="slot">寄存器下标。</param>
        /// <param name="value">写入值。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] bool Set(SizeType slot, UInt64 value) noexcept
        {
            if (values_ == nullptr || slot >= slotCount_) { return false; }
            values_[slot] = value;
            dirtyWords_[slot / 32] |= (1u << (slot % 32));
            return true;
        }

        /// <summary>读取寄存器值。</summary>
        /// <param name="slot">寄存器下标。</param>
        /// <param name="value">成功时写入寄存器值。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] bool Get(SizeType slot, UInt64& value) const noexcept
        {
            if (values_ == nullptr || slot >= slotCount_) { return false; }
            value = values_[slot];
            return true;
        }

        /// <summary>判断寄存器是否脏。</summary>
        /// <param name="slot">寄存器下标。</param>
        /// <returns>脏返回 true；越界返回 false。</returns>
        [[nodiscard]] bool IsDirty(SizeType slot) const noexcept
        {
            if (dirtyWords_ == nullptr || slot >= slotCount_) { return false; }
            return (dirtyWords_[slot / 32] & (1u << (slot % 32))) != 0;
        }

        /// <summary>清除单个寄存器的脏位。</summary>
        /// <param name="slot">寄存器下标。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] bool ClearDirty(SizeType slot) noexcept
        {
            if (dirtyWords_ == nullptr || slot >= slotCount_) { return false; }
            dirtyWords_[slot / 32] &= ~(1u << (slot % 32));
            return true;
        }

        /// <summary>查找从 from 起第一个脏寄存器。</summary>
        /// <param name="from">起始下标，超过寄存器个数时按末尾处理。</param>
        /// <param name="slot">成功时写入脏寄存器下标。</param>
        /// <returns>找到返回 true；无脏寄存器返回 false。</returns>
        [[nodiscard]] bool FirstDirty(SizeType from, SizeType& slot) const noexcept
        {
            if (dirtyWords_ == nullptr) { return false; }
            if (from >= slotCount_) { return false; }
            const SizeType wordCount = (slotCount_ + 31) / 32;
            SizeType word = from / 32;
            UInt32 mask = dirtyWords_[word] & (~0u << (from % 32));
            while (word < wordCount)
            {
                if (mask != 0)
                {
                    SizeType bit = 0;
                    while ((mask & 1u) == 0) { mask >>= 1; ++bit; }
                    const SizeType found = word * 32 + bit;
                    if (found < slotCount_) { slot = found; return true; }
                    return false;
                }
                ++word;
                if (word < wordCount) { mask = dirtyWords_[word]; }
            }
            return false;
        }

        /// <summary>统计脏寄存器个数。</summary>
        /// <returns>脏位为 1 的寄存器数量。</returns>
        [[nodiscard]] SizeType CountDirty() const noexcept
        {
            if (dirtyWords_ == nullptr) { return 0; }
            SizeType count = 0;
            const SizeType wordCount = (slotCount_ + 31) / 32;
            for (SizeType w = 0; w < wordCount; ++w)
            {
                UInt32 bits = dirtyWords_[w];
                if (w + 1 == wordCount && (slotCount_ % 32) != 0)
                {
                    bits &= (1u << (slotCount_ % 32)) - 1u;
                }
                while (bits != 0)
                {
                    bits &= bits - 1u;
                    ++count;
                }
            }
            return count;
        }

        /// <summary>清空所有脏位（模拟写回完成）。</summary>
        void CommitAll() noexcept
        {
            if (dirtyWords_ == nullptr) { return; }
            const SizeType wordCount = (slotCount_ + 31) / 32;
            for (SizeType w = 0; w < wordCount; ++w) { dirtyWords_[w] = 0; }
        }

        /// <summary>清零寄存器值与脏位。</summary>
        void Reset() noexcept
        {
            if (values_ == nullptr) { return; }
            for (SizeType i = 0; i < slotCount_; ++i) { values_[i] = 0; }
            CommitAll();
        }

    private:
        UInt64* values_ = nullptr;
        UInt32* dirtyWords_ = nullptr;
        SizeType slotCount_ = 0;
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_REGISTERSLOTFAST_H
