#pragma once

// ============================================================================
//  ASL/Linq/EnumerableExtensions.h
//  LINQ 进阶操作符（补充 Enumerable.h）
//
//  本文件补齐 .NET 里最常用、但 Enumerable.h 还没覆盖的一批操作：
//    * 分组与连接：GroupBy / Join / SelectMany / ToDictionary / ToLookup(GroupBy)
//    * 组合与切分：Zip / Chunk / SkipLast / TakeLast / DefaultIfEmpty
//    * 聚合：CountBy / AggregateBy（.NET 9 新增）、Sum/Average 之外的键聚合
//    * 定位：Single / SingleOrDefault / ElementAt / ElementAtOrDefault / Index
//    * 判定：SequenceEqual
//    * 生成器：Range / Repeat
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 结果统一物化为 Collections::List（与 Enumerable.h 一致，不做惰性求值）；
//  * GroupBy 返回 List<Grouping<TKey,TElement>>，Grouping 等价于 IGrouping；
//  * Index()（.NET 9）返回 List<Indexed<T>>，Indexed 等价于 (int Index, T Item)。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Hash.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <limits>
#include <type_traits>
#include <utility>

namespace ASL::Linq
{
    // ========================================================================
    //  结果类型
    // ========================================================================
    template <typename TKey, typename TElement>
    /// <summary>类型 <c>Grouping</c>：职责与用法见下列公开成员。</summary>
    struct Grouping
    {
        /// <summary>保存 <c>Key</c> 的状态；类型与取值范围见声明。</summary>
        TKey Key;
        /// <summary>保存 <c>Elements</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<TElement> Elements;

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return Elements.Count();
        }
    };

    template <typename TElement>
    /// <summary>类型 <c>Indexed</c>：职责与用法见下列公开成员。</summary>
    struct Indexed
    {
        /// <summary>保存 <c>Index</c> 的状态；类型与取值范围见声明。</summary>
        SizeType Index;
        /// <summary>保存 <c>Item</c> 的状态；类型与取值范围见声明。</summary>
        TElement Item;
    };

    template <typename TKey>
    /// <summary>类型 <c>KeyCount</c>：职责与用法见下列公开成员。</summary>
    struct KeyCount
    {
        /// <summary>保存 <c>Key</c> 的状态；类型与取值范围见声明。</summary>
        TKey Key;
        /// <summary>保存 <c>Count</c> 的状态；类型与取值范围见声明。</summary>
        Int64 Count;
    };

    namespace Implementation
    {
        template <typename TContainer>
        /// <summary>别名 <c>ElementType</c>：等价于声明中的目标类型。</summary>
        using ElementType = std::decay_t<decltype(*std::declval<const TContainer&>().Begin())>;
    }  // namespace Implementation

    /// <summary>类型 <c>EnumerableExtensions</c>：职责与用法见下列公开成员。</summary>
    class EnumerableExtensions
    {
    public:

        // ========================================================================
        //  GroupBy
        // ========================================================================
        template <typename TContainer, typename TKeySelector>
        /// <summary>提供 <c>GroupBy</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="keySelector">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static auto GroupBy(const TContainer& source, TKeySelector keySelector)
        {
            using Element = Implementation::ElementType<TContainer>;
            using Key = std::decay_t<decltype(keySelector(*source.Begin()))>;

            Collections::List<Grouping<Key, Element>> groups;
            Collections::Dictionary<Key, SizeType> positions;

            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                Key key = keySelector(*iterator);
                const SizeType* existing = positions.TryGetValue(key);
                if (existing == nullptr)
                {
                    Grouping<Key, Element> group;
                    group.Key = key;
                    groups.PushBack(std::move(group));
                    positions.Insert(key, groups.Count() - 1);
                    groups[groups.Count() - 1].Elements.PushBack(*iterator);
                }
                else
                {
                    groups[*existing].Elements.PushBack(*iterator);
                }
            }
            return groups;
        }

        template <typename TContainer, typename TKeySelector, typename TElementSelector>
        /// <summary>函数 <c>GroupBy</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="keySelector">输入参数 <c>keySelector</c>。</param>
        /// <param name="elementSelector">输入参数 <c>elementSelector</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static auto GroupBy(const TContainer& source, TKeySelector keySelector,
                                   TElementSelector elementSelector)
        {
            using Element = std::decay_t<decltype(elementSelector(*source.Begin()))>;
            using Key = std::decay_t<decltype(keySelector(*source.Begin()))>;

            Collections::List<Grouping<Key, Element>> groups;
            Collections::Dictionary<Key, SizeType> positions;

            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                Key key = keySelector(*iterator);
                const SizeType* existing = positions.TryGetValue(key);
                if (existing == nullptr)
                {
                    Grouping<Key, Element> group;
                    group.Key = key;
                    groups.PushBack(std::move(group));
                    positions.Insert(key, groups.Count() - 1);
                    groups[groups.Count() - 1].Elements.PushBack(elementSelector(*iterator));
                }
                else
                {
                    groups[*existing].Elements.PushBack(elementSelector(*iterator));
                }
            }
            return groups;
        }

        // ========================================================================
        //  ToDictionary
        // ========================================================================
        template <typename TContainer, typename TKeySelector>
        /// <summary>提供 <c>ToDictionary</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="keySelector">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static auto ToDictionary(const TContainer& source, TKeySelector keySelector)
        {
            using Element = Implementation::ElementType<TContainer>;
            using Key = std::decay_t<decltype(keySelector(*source.Begin()))>;
            Collections::Dictionary<Key, Element> result;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                result.InsertOrAssign(keySelector(*iterator), *iterator);
            }
            return result;
        }

        template <typename TContainer, typename TKeySelector, typename TValueSelector>
        /// <summary>函数 <c>ToDictionary</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="keySelector">输入参数 <c>keySelector</c>。</param>
        /// <param name="valueSelector">输入参数 <c>valueSelector</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static auto ToDictionary(const TContainer& source, TKeySelector keySelector,
                                        TValueSelector valueSelector)
        {
            using Key = std::decay_t<decltype(keySelector(*source.Begin()))>;
            using Value = std::decay_t<decltype(valueSelector(*source.Begin()))>;
            Collections::Dictionary<Key, Value> result;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                result.InsertOrAssign(keySelector(*iterator), valueSelector(*iterator));
            }
            return result;
        }

        // ========================================================================
        //  SelectMany / Join / Zip
        // ========================================================================
        template <typename TContainer, typename Selector>
        /// <summary>提供 <c>SelectMany</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="selector">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static auto SelectMany(const TContainer& source, Selector selector)
        {
            using Inner = std::decay_t<decltype(selector(*source.Begin()))>;
            using Element = std::decay_t<decltype(*std::declval<const Inner&>().Begin())>;
            Collections::List<Element> result;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                Inner inner = selector(*iterator);
                for (auto nested = inner.Begin(); nested != inner.End(); ++nested)
                {
                    result.PushBack(*nested);
                }
            }
            return result;
        }

        /// <summary>内连接：键相等的组合按外层顺序输出</summary>
        template <typename TOuter, typename TInner, typename TOuterKey, typename TInnerKey,
                  typename TResultSelector>
        [[nodiscard]] static auto Join(const TOuter& outer, const TInner& inner, TOuterKey outerKey,
                                TInnerKey innerKey, TResultSelector resultSelector)
        {
            using OuterKeyType = std::decay_t<decltype(outerKey(*outer.Begin()))>;
            using InnerElement = std::decay_t<decltype(*inner.Begin())>;
            using Result = std::decay_t<decltype(resultSelector(*outer.Begin(), *inner.Begin()))>;

            // 内层按 key 建索引，避免 O(n*m)
            Collections::Dictionary<OuterKeyType, Collections::List<InnerElement>> lookup;
            for (auto iterator = inner.Begin(); iterator != inner.End(); ++iterator)
            {
                lookup[innerKey(*iterator)].PushBack(*iterator);
            }

            Collections::List<Result> results;
            for (auto iterator = outer.Begin(); iterator != outer.End(); ++iterator)
            {
                const Collections::List<InnerElement>* matches = lookup.TryGetValue(outerKey(*iterator));
                if (matches == nullptr)
                {
                    continue;
                }
                for (const InnerElement& matched : *matches)
                {
                    results.PushBack(resultSelector(*iterator, matched));
                }
            }
            return results;
        }

        template <typename TFirst, typename TSecond, typename TResultSelector>
        /// <summary>Zip：按最短序列截断，逐对产出</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="second">其类型与用途由方法签名决定。</param>
        /// <param name="selector">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static auto Zip(const TFirst& first, const TSecond& second, TResultSelector selector)
        {
            using Result = std::decay_t<decltype(selector(*first.Begin(), *second.Begin()))>;
            Collections::List<Result> results;
            auto left = first.Begin();
            auto right = second.Begin();
            while (left != first.End() && right != second.End())
            {
                results.PushBack(selector(*left, *right));
                ++left;
                ++right;
            }
            return results;
        }

        // ========================================================================
        //  切分
        // ========================================================================
        template <typename TContainer>
        [[nodiscard]] static Collections::List<Collections::List<Implementation::ElementType<TContainer>>>
        /// <summary>提供 <c>Chunk</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="size">大小（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Chunk(const TContainer& source, SizeType size)
        {
            using Element = Implementation::ElementType<TContainer>;
            Collections::List<Collections::List<Element>> chunks;
            if (size == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("size");
            }
            Collections::List<Element> current;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                current.PushBack(*iterator);
                if (current.Count() == size)
                {
                    chunks.PushBack(std::move(current));
                    current = Collections::List<Element>();
                }
            }
            if (!current.IsEmpty())
            {
                chunks.PushBack(std::move(current));
            }
            return chunks;
        }

        template <typename TContainer>
        [[nodiscard]] static Collections::List<Implementation::ElementType<TContainer>>
        /// <summary>提供 <c>TakeLast</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TakeLast(const TContainer& source, SizeType count)
        {
            using Element = Implementation::ElementType<TContainer>;
            Collections::List<Element> all;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                all.PushBack(*iterator);
            }
            Collections::List<Element> result;
            SizeType start = all.Count() > count ? all.Count() - count : 0;
            for (SizeType i = start; i < all.Count(); ++i)
            {
                result.PushBack(all[i]);
            }
            return result;
        }

        template <typename TContainer>
        [[nodiscard]] static Collections::List<Implementation::ElementType<TContainer>>
        /// <summary>提供 <c>SkipLast</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SkipLast(const TContainer& source, SizeType count)
        {
            using Element = Implementation::ElementType<TContainer>;
            Collections::List<Element> all;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                all.PushBack(*iterator);
            }
            Collections::List<Element> result;
            SizeType limit = all.Count() > count ? all.Count() - count : 0;
            for (SizeType i = 0; i < limit; ++i)
            {
                result.PushBack(all[i]);
            }
            return result;
        }

        template <typename TContainer>
        [[nodiscard]] static Collections::List<Implementation::ElementType<TContainer>>
        /// <summary>提供 <c>DefaultIfEmpty</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DefaultIfEmpty(const TContainer& source)
        {
            Collections::List<Implementation::ElementType<TContainer>> result;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                result.PushBack(*iterator);
            }
            if (result.IsEmpty())
            {
                result.PushBack(Implementation::ElementType<TContainer>{});
            }
            return result;
        }

        // ========================================================================
        //  定位与判定
        // ========================================================================
        template <typename TContainer>
        /// <summary>提供 <c>Single</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Implementation::ElementType<TContainer> Single(const TContainer& source)
        {
            auto iterator = source.Begin();
            if (iterator == source.End())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Sequence contains no elements");
            }
            auto value = *iterator;
            ++iterator;
            if (iterator != source.End())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Sequence contains more than one element");
            }
            return value;
        }

        template <typename TContainer>
        /// <summary>提供 <c>SingleOrDefault</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Implementation::ElementType<TContainer> SingleOrDefault(const TContainer& source)
        {
            auto iterator = source.Begin();
            if (iterator == source.End())
            {
                return Implementation::ElementType<TContainer>{};
            }
            auto value = *iterator;
            ++iterator;
            if (iterator != source.End())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Sequence contains more than one element");
            }
            return value;
        }

        template <typename TContainer>
        /// <summary>提供 <c>ElementAt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Implementation::ElementType<TContainer> ElementAt(const TContainer& source, SizeType index)
        {
            SizeType current = 0;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator, ++current)
            {
                if (current == index)
                {
                    return *iterator;
                }
            }
            Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
        }

        template <typename TContainer>
        /// <summary>函数 <c>ElementAtOrDefault</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Implementation::ElementType<TContainer> ElementAtOrDefault(const TContainer& source,
                                                                                SizeType index)
        {
            SizeType current = 0;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator, ++current)
            {
                if (current == index)
                {
                    return *iterator;
                }
            }
            return Implementation::ElementType<TContainer>{};
        }

        template <typename TContainer>
        [[nodiscard]] static Collections::List<Indexed<Implementation::ElementType<TContainer>>>
        /// <summary>.NET 9 的 Index()：把元素和它的下标配对</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Index(const TContainer& source)
        {
            using Element = Implementation::ElementType<TContainer>;
            Collections::List<Indexed<Element>> result;
            SizeType index = 0;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator, ++index)
            {
                result.PushBack(Indexed<Element>{ index, *iterator });
            }
            return result;
        }

        template <typename TFirst, typename TSecond>
        /// <summary>提供 <c>SequenceEqual</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="second">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool SequenceEqual(const TFirst& first, const TSecond& second)
        {
            auto left = first.Begin();
            auto right = second.Begin();
            while (left != first.End() && right != second.End())
            {
                if (!(*left == *right))
                {
                    return false;
                }
                ++left;
                ++right;
            }
            return left == first.End() && right == second.End();
        }

        template <typename TContainer, typename TKeySelector>
        [[nodiscard]] static Collections::List<Implementation::ElementType<TContainer>>
        /// <summary>提供 <c>DistinctBy</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="keySelector">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DistinctBy(const TContainer& source, TKeySelector keySelector)
        {
            using Element = Implementation::ElementType<TContainer>;
            using Key = std::decay_t<decltype(keySelector(*source.Begin()))>;
            Collections::Dictionary<Key, bool> seen;
            Collections::List<Element> result;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                Key key = keySelector(*iterator);
                if (seen.Contains(key))
                {
                    continue;
                }
                seen.Insert(key, true);
                result.PushBack(*iterator);
            }
            return result;
        }

        // ========================================================================
        //  键聚合（.NET 9 新增）
        // ========================================================================
        template <typename TContainer, typename TKeySelector>
        /// <summary>返回 <c>CountBy</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="keySelector">其类型与用途由方法签名决定。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static auto CountBy(const TContainer& source, TKeySelector keySelector)
        {
            using Key = std::decay_t<decltype(keySelector(*source.Begin()))>;
            Collections::List<KeyCount<Key>> counts;
            Collections::Dictionary<Key, SizeType> positions;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                Key key = keySelector(*iterator);
                const SizeType* existing = positions.TryGetValue(key);
                if (existing == nullptr)
                {
                    counts.PushBack(KeyCount<Key>{ key, 1 });
                    positions.Insert(key, counts.Count() - 1);
                }
                else
                {
                    ++counts[*existing].Count;
                }
            }
            return counts;
        }

        template <typename TContainer, typename TKeySelector, typename TAccumulate, typename TAccumulator>
        /// <summary>函数 <c>AggregateBy</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="keySelector">输入参数 <c>keySelector</c>。</param>
        /// <param name="seed">输入参数 <c>seed</c>。</param>
        /// <param name="accumulator">输入参数 <c>accumulator</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static auto AggregateBy(const TContainer& source, TKeySelector keySelector,
                                       TAccumulate seed, TAccumulator accumulator)
        {
            using Key = std::decay_t<decltype(keySelector(*source.Begin()))>;
            Collections::List<std::pair<Key, TAccumulate>> results;
            Collections::Dictionary<Key, SizeType> positions;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                Key key = keySelector(*iterator);
                const SizeType* existing = positions.TryGetValue(key);
                if (existing == nullptr)
                {
                    results.PushBack(std::make_pair(key, accumulator(key, seed, *iterator)));
                    positions.Insert(key, results.Count() - 1);
                }
                else
                {
                    results[*existing].second = accumulator(key, results[*existing].second, *iterator);
                }
            }
            return results;
        }

        // ========================================================================
        //  生成器
        // ========================================================================
        /// <summary>提供 <c>Range</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="start">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline Collections::List<Int32> Range(Int32 start, Int32 count)
        {
            if (count < 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("count");
            }
            if (count > 0 && static_cast<Int64>(start) + static_cast<Int64>(count) - 1 >
                                 static_cast<Int64>((std::numeric_limits<Int32>::max)()))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("start/count");
            }
            Collections::List<Int32> result;
            result.Reserve(static_cast<SizeType>(count));
            for (Int32 i = 0; i < count; ++i)
            {
                result.PushBack(static_cast<Int32>(static_cast<Int64>(start) + i));
            }
            return result;
        }

        template <typename T>
        /// <summary>提供 <c>Repeat</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<T> Repeat(const T& value, SizeType count)
        {
            Collections::List<T> result;
            for (SizeType i = 0; i < count; ++i)
            {
                result.PushBack(value);
            }
            return result;
        }
    };

}  // namespace ASL::Linq
