// ASL/Collections/BoundedStack.h
// 定容整数栈（容量满拒绝入栈）
#ifndef ASL_COLLECTIONS_BOUNDEDSTACK_H
#define ASL_COLLECTIONS_BOUNDEDSTACK_H
#include "../Core/Types.h"
#include "List.h"
namespace ASL::Collections
{
    /// <summary>定容 Int32 栈。</summary>
    class BoundedStack final
    {
    public:
        /// <summary>构造空栈。</summary>
        BoundedStack() = default;
        /// <summary>初始化容量。</summary>
        /// <param name="capacity">最大元素数。</param>
        void Initialize(SizeType capacity)
        {
            capacity_ = capacity;
            items_.Clear();
            items_.Reserve(capacity);
        }
        /// <summary>压栈。</summary>
        /// <param name="value">元素。</param>
        /// <returns>未满返回 true。</returns>
        [[nodiscard]] bool Push(Int32 value)
        {
            if (items_.Count() >= capacity_) { return false; }
            items_.PushBack(value);
            return true;
        }
        /// <summary>弹栈。</summary>
        /// <param name="value">输出栈顶元素。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool Pop(Int32& value)
        {
            if (items_.IsEmpty()) { return false; }
            value = items_[items_.Count() - 1];
            items_.RemoveAt(items_.Count() - 1);
            return true;
        }
        /// <summary>读取栈顶。</summary>
        /// <param name="value">输出栈顶元素。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool Top(Int32& value) const noexcept
        {
            if (items_.IsEmpty()) { return false; }
            value = items_[items_.Count() - 1];
            return true;
        }
        /// <summary>元素数量。</summary>
        /// <returns>当前数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return items_.Count(); }
        /// <summary>容量。</summary>
        /// <returns>最大容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }
        /// <summary>清空元素。</summary>
        void Clear() noexcept { items_.Clear(); }
    private:
        SizeType capacity_ = 0;
        List<Int32> items_;
    };
}
#endif  // ASL_COLLECTIONS_BOUNDEDSTACK_H
