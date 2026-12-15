#pragma once

// ============================================================================
//  ASL/Linq/EnumerableMore.h
//  LINQ 补充操作符（与 Enumerable.h / EnumerableExtensions.h 同风格）
//
//  沿用现有约定：
//    * 容器只需提供 Begin() / End()；
//    * 元素类型由 ASL::Linq::Implementation::ElementType<TContainer> 萃取
//      （定义在 EnumerableExtensions.h，本头直接复用，不重复定义）；
//    * 结果统一物化为 Collections::List，选择器为可调用对象（函数 / lambda / Delegate）；
//    * 全部为静态模板方法，header-only；本头不抛异常，边界情况一律以空结果返回；
//    * Grouping 复用 EnumerableExtensions.h 的同名类型：该头不包含本头，故无循环依赖；
//    * Pairwise 复用 ASL::Pair（First / Second）。
// ============================================================================

#include "EnumerableExtensions.h"

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"

#include <type_traits>
#include <utility>

namespace ASL::Linq
{
    namespace Implementation
    {
        /// <summary>判断类型是否为 Collections::List；用于 FlattenDeep 的递归展开分支选择。</summary>
        template <typename T>
        struct IsList : std::false_type
        {};

        template <typename T>
        /// <summary>类型 <c>IsList</c>：职责与用法见下列公开成员。</summary>
        struct IsList<Collections::List<T>> : std::true_type
        {};

        /// <summary>递归求嵌套列表的最内层叶子类型；非列表类型原样返回。</summary>
        template <typename T>
        struct FlattenLeaf
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = T;
        };

        template <typename T>
        /// <summary>类型 <c>FlattenLeaf</c>：职责与用法见下列公开成员。</summary>
        struct FlattenLeaf<Collections::List<T>>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = typename FlattenLeaf<T>::Type;
        };
    }  // namespace Implementation

    /// <summary>类型 <c>EnumerableMore</c>：职责与用法见下列公开成员。</summary>
    class EnumerableMore
    {
    public:

        // ========================================================================
        //  切分与去重
        // ========================================================================
        /// <summary>
        /// 按源顺序把元素切成连续的定长块，最后一块允许不足 size。
        /// 空输入返回空列表；size 为 0 时返回空列表（不同于 EnumerableExtensions::Chunk 的抛异常策略）。
        /// </summary>
        /// <param name="source">提供元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="size">每块元素数；为 0 时结果为空。</param>
        /// <returns>块的有序列表；size 非 0 时块中元素总数等于源元素数。</returns>
        template <typename TContainer>
        [[nodiscard]] static Collections::List<Collections::List<Implementation::ElementType<TContainer>>>
        Chunk(const TContainer& source, SizeType size)
        {
            using Element = Implementation::ElementType<TContainer>;
            Collections::List<Collections::List<Element>> chunks;
            if (size == 0)
            {
                return chunks;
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

        /// <summary>
        /// 按 keySelector 得到的键去重，同一键只保留首次出现的元素，输出保持源顺序。
        /// 空输入返回空列表；键类型须能作为 Dictionary 的键（可哈希且支持 ==）。
        /// </summary>
        /// <param name="source">提供元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="keySelector">对每个元素计算键的可调用对象。</param>
        /// <returns>去重后的元素列表，顺序与首次出现顺序一致。</returns>
        template <typename TContainer, typename TKeySelector>
        [[nodiscard]] static Collections::List<Implementation::ElementType<TContainer>>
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

        /// <summary>
        /// 仅把相邻且键相等的元素合并为一组：组按首次出现顺序输出，组内元素保持源顺序。
        /// 相同键若不相邻会产生多个组（与 GroupBy 不同）；空输入返回空列表；键类型须支持 ==。
        /// 结果组的类型复用 EnumerableExtensions.h 中的 Grouping。
        /// </summary>
        /// <param name="source">提供元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="keySelector">对每个元素计算键的可调用对象。</param>
        /// <returns>相邻分组的有序列表。</returns>
        template <typename TContainer, typename TKeySelector>
        [[nodiscard]] static Collections::List<Grouping<
            std::decay_t<decltype(std::declval<TKeySelector&>()(*std::declval<const TContainer&>().Begin()))>,
            Implementation::ElementType<TContainer>>>
        GroupAdjacent(const TContainer& source, TKeySelector keySelector)
        {
            using Element = Implementation::ElementType<TContainer>;
            using Key = std::decay_t<decltype(keySelector(*source.Begin()))>;
            Collections::List<Grouping<Key, Element>> groups;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                Key key = keySelector(*iterator);
                if (groups.IsEmpty() || !(groups[groups.Count() - 1].Key == key))
                {
                    Grouping<Key, Element> group;
                    group.Key = key;
                    group.Elements.PushBack(*iterator);
                    groups.PushBack(std::move(group));
                }
                else
                {
                    groups[groups.Count() - 1].Elements.PushBack(*iterator);
                }
            }
            return groups;
        }

        // ========================================================================
        //  前缀折叠与条件取/跳
        // ========================================================================
        /// <summary>
        /// 前缀折叠（scan）：第 i 项结果等于 accumulator(前一项结果, 第 i 个元素)。
        /// 输出 n 项，包含第一步的结果但不包含 seed；空输入返回空列表。
        /// 结合顺序固定为自左向右的源顺序，故 accumulator 即便可交换也按此顺序求值；
        /// 当 accumulator 不满足交换律时，结果由源顺序决定，调用者需自行保证其结合语义。
        /// </summary>
        /// <param name="source">提供元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="seed">累加器初值，仅参与第一步计算，不作为输出项。</param>
        /// <param name="accumulator">接收当前累加值与元素并返回新累加值的可调用对象。</param>
        /// <returns>每一步中间结果构成的有序列表。</returns>
        template <typename TContainer, typename TAccumulate, typename TAccumulator>
        [[nodiscard]] static Collections::List<TAccumulate>
        Scan(const TContainer& source, TAccumulate seed, TAccumulator accumulator)
        {
            Collections::List<TAccumulate> result;
            TAccumulate current = seed;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                current = accumulator(current, *iterator);
                result.PushBack(current);
            }
            return result;
        }

        /// <summary>
        /// 从开头连续取满足 predicate 的元素，遇到第一个不满足的元素即停止，该元素及其后继均不输出。
        /// 空输入返回空列表且不调用 predicate；全部满足时返回全部元素。
        /// </summary>
        /// <param name="source">提供元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="predicate">接收元素并返回布尔值的可调用对象。</param>
        /// <returns>起始连续满足条件的元素列表。</returns>
        template <typename TContainer, typename TPredicate>
        [[nodiscard]] static Collections::List<Implementation::ElementType<TContainer>>
        TakeWhile(const TContainer& source, TPredicate predicate)
        {
            Collections::List<Implementation::ElementType<TContainer>> result;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                if (!predicate(*iterator))
                {
                    break;
                }
                result.PushBack(*iterator);
            }
            return result;
        }

        /// <summary>
        /// 跳过开头连续满足 predicate 的元素，从第一个不满足的元素起输出其后的全部元素，此后不再调用 predicate。
        /// 空输入或全部元素均满足时返回空列表。
        /// </summary>
        /// <param name="source">提供元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="predicate">接收元素并返回布尔值的可调用对象。</param>
        /// <returns>跳过起始连续满足条件后的剩余元素列表。</returns>
        template <typename TContainer, typename TPredicate>
        [[nodiscard]] static Collections::List<Implementation::ElementType<TContainer>>
        SkipWhile(const TContainer& source, TPredicate predicate)
        {
            Collections::List<Implementation::ElementType<TContainer>> result;
            auto iterator = source.Begin();
            while (iterator != source.End() && predicate(*iterator))
            {
                ++iterator;
            }
            for (; iterator != source.End(); ++iterator)
            {
                result.PushBack(*iterator);
            }
            return result;
        }

        /// <summary>
        /// 取第一个满足 predicate 的元素之前的所有元素：触发元素本身不包含在结果中，遇到后立即停止。
        /// 没有元素满足条件时输出全部元素；空输入返回空列表且不调用 predicate。
        /// </summary>
        /// <param name="source">提供元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="predicate">接收元素并返回布尔值的可调用对象；用于判定触发元素。</param>
        /// <returns>触发元素之前的元素列表。</returns>
        template <typename TContainer, typename TPredicate>
        [[nodiscard]] static Collections::List<Implementation::ElementType<TContainer>>
        TakeUntil(const TContainer& source, TPredicate predicate)
        {
            Collections::List<Implementation::ElementType<TContainer>> result;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                if (predicate(*iterator))
                {
                    break;
                }
                result.PushBack(*iterator);
            }
            return result;
        }

        /// <summary>
        /// 跳过开头元素直至并包含第一个满足 predicate 的触发元素，只输出触发元素之后的元素。
        /// 没有元素满足条件时返回空列表；空输入返回空列表且不调用 predicate。
        /// </summary>
        /// <param name="source">提供元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="predicate">接收元素并返回布尔值的可调用对象；用于判定触发元素。</param>
        /// <returns>触发元素之后的元素列表。</returns>
        template <typename TContainer, typename TPredicate>
        [[nodiscard]] static Collections::List<Implementation::ElementType<TContainer>>
        SkipUntil(const TContainer& source, TPredicate predicate)
        {
            Collections::List<Implementation::ElementType<TContainer>> result;
            auto iterator = source.Begin();
            while (iterator != source.End() && !predicate(*iterator))
            {
                ++iterator;
            }
            if (iterator != source.End())
            {
                ++iterator;
            }
            for (; iterator != source.End(); ++iterator)
            {
                result.PushBack(*iterator);
            }
            return result;
        }

        // ========================================================================
        //  压缩与展开
        // ========================================================================
        /// <summary>
        /// 逐对取 first 与 second 的元素调用 selector，任一方耗尽即停止，结果按源顺序排列。
        /// 任一输入为空返回空列表；结果项数等于两输入长度的较小值。
        /// </summary>
        /// <param name="first">提供左侧元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="second">提供右侧元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="selector">接收左侧元素与右侧元素并返回结果的可调用对象。</param>
        /// <returns>逐对计算出的结果列表。</returns>
        template <typename TFirst, typename TSecond, typename TResultSelector>
        [[nodiscard]] static auto
        ZipShortest(const TFirst& first, const TSecond& second, TResultSelector selector)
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

        /// <summary>
        /// 逐对取 first 与 second 的元素调用 selector，直到两方都耗尽；较短一方用默认值补位。
        /// 两输入均为空时返回空列表；结果项数等于两输入长度的较大值，补位项与真实项按源顺序交替排列。
        /// defaultA / defaultB 须可隐式转换为 selector 对应的形参类型（通常与元素类型相同）。
        /// </summary>
        /// <param name="first">提供左侧元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="second">提供右侧元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="selector">接收左侧值与右侧值并返回结果的可调用对象。</param>
        /// <param name="defaultA">左侧耗尽时使用的补位值。</param>
        /// <param name="defaultB">右侧耗尽时使用的补位值。</param>
        /// <returns>逐对计算出的结果列表，包含补位项。</returns>
        template <typename TFirst, typename TSecond, typename TResultSelector, typename TDefaultA, typename TDefaultB>
        [[nodiscard]] static auto
        ZipLongest(const TFirst& first, const TSecond& second, TResultSelector selector,
                   TDefaultA defaultA, TDefaultB defaultB)
        {
            using Result = std::decay_t<decltype(selector(*first.Begin(), *second.Begin()))>;
            Collections::List<Result> results;
            auto left = first.Begin();
            auto right = second.Begin();
            while (left != first.End() || right != second.End())
            {
                if (left != first.End() && right != second.End())
                {
                    results.PushBack(selector(*left, *right));
                }
                else if (left != first.End())
                {
                    results.PushBack(selector(*left, defaultB));
                }
                else
                {
                    results.PushBack(selector(defaultA, *right));
                }
                if (left != first.End())
                {
                    ++left;
                }
                if (right != second.End())
                {
                    ++right;
                }
            }
            return results;
        }

        /// <summary>
        /// 展开一层：外层容器的每个元素都必须是 Collections::List，按外层顺序、内层顺序依次输出其元素。
        /// 外层为空或所有内层列表均为空时返回空列表；空的内层列表不产生任何输出项。
        /// </summary>
        /// <param name="nested">元素类型为 Collections::List 的外层容器，须支持 Begin() 与 End()。</param>
        /// <returns>内层元素按顺序拼接而成的列表。</returns>
        template <typename TContainer>
        [[nodiscard]] static auto Flatten(const TContainer& nested)
        {
            using Nested = Implementation::ElementType<TContainer>;
            using Element = Implementation::ElementType<Nested>;
            Collections::List<Element> result;
            for (auto outer = nested.Begin(); outer != nested.End(); ++outer)
            {
                const Nested& current = *outer;
                for (auto inner = current.Begin(); inner != current.End(); ++inner)
                {
                    result.PushBack(*inner);
                }
            }
            return result;
        }

        /// <summary>
        /// 递归展开任意层嵌套的 Collections::List，按深度优先的源顺序输出叶子元素。
        /// 空容器或内层列表全为空时返回空列表；叶子类型由模板递归推导，
        /// 例如 List&lt;List&lt;List&lt;Int32&gt;&gt;&gt; 展开为 List&lt;Int32&gt;。
        /// 展开深度由 IsList 特化与 if constexpr 在编译期判定，重载用于区分叶子与列表分支。
        /// </summary>
        /// <param name="nested">可能多层嵌套的容器，须支持 Begin() 与 End()。</param>
        /// <returns>全部叶子元素按源顺序排列的列表。</returns>
        template <typename TContainer>
        [[nodiscard]] static auto FlattenDeep(const TContainer& nested)
        {
            using Leaf = typename Implementation::FlattenLeaf<Implementation::ElementType<TContainer>>::Type;
            Collections::List<Leaf> result;
            for (auto iterator = nested.Begin(); iterator != nested.End(); ++iterator)
            {
                AppendValue(result, *iterator);
            }
            return result;
        }

        // ========================================================================
        //  窗口、相邻对、索引与交错
        // ========================================================================
        /// <summary>
        /// 以 width 为窗口宽度、step 为起点步长，按起点升序输出所有完整窗口。
        /// 尾部不足 width 的窗口被丢弃；空输入或 width 大于元素数时返回空列表；
        /// width 为 0 时返回空列表，step 为 0 时按 width 处理（窗口互不重叠）。
        /// </summary>
        /// <param name="source">提供元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="width">每个窗口的元素数；为 0 时返回空列表。</param>
        /// <param name="step">相邻窗口起点的间隔；为 0 时等价于 width。</param>
        /// <returns>完整窗口的有序列表。</returns>
        template <typename TContainer>
        [[nodiscard]] static Collections::List<Collections::List<Implementation::ElementType<TContainer>>>
        Window(const TContainer& source, SizeType width, SizeType step)
        {
            using Element = Implementation::ElementType<TContainer>;
            Collections::List<Collections::List<Element>> windows;
            if (width == 0)
            {
                return windows;
            }
            const SizeType effectiveStep = step == 0 ? width : step;
            Collections::List<Element> all;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                all.PushBack(*iterator);
            }
            if (width > all.Count())
            {
                return windows;
            }
            const SizeType lastStart = all.Count() - width;
            for (SizeType start = 0; start <= lastStart;)
            {
                Collections::List<Element> window;
                for (SizeType offset = 0; offset < width; ++offset)
                {
                    window.PushBack(all[start + offset]);
                }
                windows.PushBack(std::move(window));
                if (effectiveStep > lastStart - start)
                {
                    break;
                }
                start += effectiveStep;
            }
            return windows;
        }

        /// <summary>
        /// 输出相邻元素构成的对：(e0,e1)、(e1,e2) ……，共 n-1 对，顺序与源一致。
        /// 元素对复用 ASL::Pair 的 First / Second；空输入或仅一个元素时返回空列表。
        /// </summary>
        /// <param name="source">提供元素的容器，须支持 Begin() 与 End()。</param>
        /// <returns>相邻元素对的有序列表。</returns>
        template <typename TContainer>
        [[nodiscard]] static Collections::List<ASL::Pair<
            Implementation::ElementType<TContainer>, Implementation::ElementType<TContainer>>>
        Pairwise(const TContainer& source)
        {
            using Element = Implementation::ElementType<TContainer>;
            Collections::List<ASL::Pair<Element, Element>> result;
            auto iterator = source.Begin();
            if (iterator == source.End())
            {
                return result;
            }
            Element previous = *iterator;
            ++iterator;
            for (; iterator != source.End(); ++iterator)
            {
                result.PushBack(ASL::Pair<Element, Element>(previous, *iterator));
                previous = *iterator;
            }
            return result;
        }

        /// <summary>
        /// 建立键到元素下标的 Dictionary，下标从 0 开始计数；同一键重复出现时覆盖为最后一次出现的下标。
        /// 空输入返回空字典；键类型须能作为 Dictionary 的键（可哈希且支持 ==）。
        /// </summary>
        /// <param name="source">提供元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="keySelector">对每个元素计算键的可调用对象。</param>
        /// <returns>键到最后出现下标的映射。</returns>
        template <typename TContainer, typename TKeySelector>
        [[nodiscard]] static Collections::Dictionary<
            std::decay_t<decltype(std::declval<TKeySelector&>()(*std::declval<const TContainer&>().Begin()))>,
            SizeType>
        IndexBy(const TContainer& source, TKeySelector keySelector)
        {
            using Key = std::decay_t<decltype(keySelector(*source.Begin()))>;
            Collections::Dictionary<Key, SizeType> result;
            SizeType index = 0;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator, ++index)
            {
                result.InsertOrAssign(keySelector(*iterator), index);
            }
            return result;
        }

        /// <summary>
        /// 交替取 first 与 second 的元素：f0、s0、f1、s1 ……，直到两方都耗尽。
        /// 一方提前耗尽时只继续输出另一方剩余元素；两输入均为空返回空列表。
        /// 两容器元素类型须一致，由编译期 static_assert 检查。
        /// </summary>
        /// <param name="first">提供左侧元素的容器，须支持 Begin() 与 End()。</param>
        /// <param name="second">提供右侧元素的容器，须支持 Begin() 与 End()。</param>
        /// <returns>交替排列后的元素列表。</returns>
        template <typename TFirst, typename TSecond>
        [[nodiscard]] static Collections::List<Implementation::ElementType<TFirst>>
        Interleave(const TFirst& first, const TSecond& second)
        {
            using FirstElement = Implementation::ElementType<TFirst>;
            using SecondElement = Implementation::ElementType<TSecond>;
            static_assert(std::is_same_v<FirstElement, SecondElement>,
                          "Interleave requires identical element types in both containers");
            Collections::List<FirstElement> result;
            auto left = first.Begin();
            auto right = second.Begin();
            while (left != first.End() || right != second.End())
            {
                if (left != first.End())
                {
                    result.PushBack(*left);
                    ++left;
                }
                if (right != second.End())
                {
                    result.PushBack(*right);
                    ++right;
                }
            }
            return result;
        }

    private:

        // FlattenDeep 的编译期分发：叶子分支直接追加，列表分支递归展开。
        template <typename TLeaf>
        static void AppendLeaf(Collections::List<TLeaf>& output, const TLeaf& value)
        {
            output.PushBack(value);
        }

        template <typename TLeaf, typename TInner>
        static void AppendNested(Collections::List<TLeaf>& output, const Collections::List<TInner>& value)
        {
            for (auto iterator = value.Begin(); iterator != value.End(); ++iterator)
            {
                AppendValue(output, *iterator);
            }
        }

        template <typename TLeaf, typename TValue>
        static void AppendValue(Collections::List<TLeaf>& output, const TValue& value)
        {
            if constexpr (Implementation::IsList<TValue>::value)
            {
                AppendNested(output, value);
            }
            else
            {
                AppendLeaf(output, value);
            }
        }
    };

}  // namespace ASL::Linq
