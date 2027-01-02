#pragma once

// ============================================================================
//  ASL/Collections/ObjectModel/ReadOnlyCollection.h
//  只读集合视图（对应 System.Collections.ObjectModel.ReadOnlyCollection<T>）
//
//  实现说明
//  --------------------------------------------------------------------------
//  * .NET 的 ReadOnlyCollection 包装原列表（零拷贝），C++ 里包装裸引用很容易
//    在列表被销毁后悬空；这里选择"拷贝一份"，语义更安全，代价是一次复制；
//  * 需要零拷贝只读访问时直接用 `const List<T>&` 或 Span<T> 即可；
//  * 所有修改接口都不提供——这正是它存在的意义：函数签名写明"只读"。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../List.h"

namespace ASL::Collections::ObjectModel
{
    template <typename T>
    /// <summary>类型 <c>ReadOnlyCollection</c>：职责与用法见下列公开成员。</summary>
    class ReadOnlyCollection
    {
    private:
        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        List<T> items;

    public:
        /// <summary>执行 <c>ReadOnlyCollection</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ReadOnlyCollection() = default;

        /// <summary>执行 <c>ReadOnlyCollection</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ReadOnlyCollection(const List<T>& source)
            : items(source)
        {}

        /// <summary>执行 <c>ReadOnlyCollection</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ReadOnlyCollection(List<T>&& source)
            : items(std::move(source))
        {}

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return items.Count();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return items.IsEmpty();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const
        {
            return items[index];
        }

        /// <summary>提供 <c>At</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T& At(SizeType index) const
        {
            if (index >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowIndexOutOfRange();
            }
            return items[index];
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const T& value) const
        {
            for (const T& item : items)
            {
                if (item == value)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>提供 <c>IndexOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType IndexOf(const T& value) const
        {
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                if (items[i] == value)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* Begin() const noexcept
        {
            return items.Begin();
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T* End() const noexcept
        {
            return items.End();
        }

        /// <summary>提供 <c>Items</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const List<T>& Items() const noexcept
        {
            return items;
        }

        /// <summary>需要可变副本时显式取一份（与 .NET 的 ToList 对应）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] List<T> ToList() const
        {
            return items;
        }
    };
}  // namespace ASL::Collections::ObjectModel

namespace ASL::Collections
{
    template <typename T, typename Allocator>
    /// <summary>
    /// 对应 List&lt;T&gt;.AsReadOnly：把列表包装成只读集合快照。
    /// 由于 .NET 的成员方法在 C++ 里会让 List.h 反向依赖 ObjectModel 头，
    /// 这里改成同名的自由函数门面（调用 <c>Collections::AsReadOnly(list)</c>）。
    /// </summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="Allocator">列表分配器类型。</typeparam>
    /// <param name="source">源列表。</param>
    /// <returns>只读集合副本（拷贝语义，源列表后续修改不影响结果）。</returns>
    [[nodiscard]] ObjectModel::ReadOnlyCollection<T> AsReadOnly(
        const List<T, Allocator>& source)
    {
        List<T> copy;
        copy.Assign(source.Begin(), source.Count());
        return ObjectModel::ReadOnlyCollection<T>(std::move(copy));
    }
}  // namespace ASL::Collections
