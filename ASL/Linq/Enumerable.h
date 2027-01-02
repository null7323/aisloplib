#pragma once

// ============================================================================
//  ASL/Linq/Enumerable.h
//  序列操作（对应 System.Linq.Enumerable）
//
//  C++ 没有扩展方法，所以这里用自由函数模板实现同一套语义：
//
//      auto adults = Where(people, [](const Person& p) { return p.Age >= 18; });
//      auto names  = Select(adults, [](const Person& p) { return p.Name; });
//      int  total  = Sum(scores);
//
//  设计约定
//  --------------------------------------------------------------------------
//    * 入参只要求"可遍历"：有 Begin() / End() 即可（List / LinkedList /
//      Deque / SortedSet / Dictionary 都满足）；
//    * 返回值统一是 Collections::List<元素>，即"物化"结果——不做惰性求值。
//      C++ 里做真正的惰性链需要迭代器适配器或 ranges，那属于另一个复杂度量级；
//      这里的定位是"够用的查询语法"，名字与语义和 .NET 保持一致；
//    * 所有函数都不修改源序列。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <type_traits>
#include <utility>

namespace ASL::Linq
{
    namespace Implementation
    {
        /// <summary>容器元素类型（去掉引用与 cv）</summary>
        template <typename TContainer>
        using ElementOf = std::decay_t<decltype(*std::declval<const TContainer&>().Begin())>;
    }  // namespace Implementation

    /// <summary>类型 <c>Enumerable</c>：职责与用法见下列公开成员。</summary>
    class Enumerable
    {
    public:

        template <typename TContainer, typename Predicate>
        [[nodiscard]] static Collections::List<Implementation::ElementOf<TContainer>>
        /// <summary>过滤</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Where(const TContainer& source, Predicate predicate)
        {
            Collections::List<Implementation::ElementOf<TContainer>> result;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                if (predicate(*iterator))
                {
                    result.PushBack(*iterator);
                }
            }
            return result;
        }

        template <typename TContainer, typename Selector>
        /// <summary>映射</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="selector">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static auto Select(const TContainer& source, Selector selector)
        {
            using ResultType = std::decay_t<decltype(selector(*source.Begin()))>;
            Collections::List<ResultType> result;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                result.PushBack(selector(*iterator));
            }
            return result;
        }

        template <typename TContainer, typename Predicate>
        /// <summary>任意一个满足</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Any(const TContainer& source, Predicate predicate)
        {
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                if (predicate(*iterator))
                {
                    return true;
                }
            }
            return false;
        }

        template <typename TContainer>
        /// <summary>非空</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Any(const TContainer& source)
        {
            return source.Begin() != source.End();
        }

        template <typename TContainer, typename Predicate>
        /// <summary>全部满足（空序列返回 true，与 .NET 一致）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool All(const TContainer& source, Predicate predicate)
        {
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                if (!predicate(*iterator))
                {
                    return false;
                }
            }
            return true;
        }

        template <typename TContainer>
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static SizeType Count(const TContainer& source)
        {
            SizeType total = 0;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                ++total;
            }
            return total;
        }

        template <typename TContainer, typename Predicate>
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static SizeType Count(const TContainer& source, Predicate predicate)
        {
            SizeType total = 0;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                if (predicate(*iterator))
                {
                    ++total;
                }
            }
            return total;
        }

        template <typename TResult = void, typename TContainer>
        /// <summary>求和（TResult 默认取元素类型）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static auto Sum(const TContainer& source)
        {
            using Element = Implementation::ElementOf<TContainer>;
            using ResultType = std::conditional_t<std::is_void_v<TResult>, Element, TResult>;
            ResultType total{};
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                total = static_cast<ResultType>(total + static_cast<ResultType>(*iterator));
            }
            return total;
        }

        template <typename TContainer, typename Selector>
        /// <summary>对每个元素取"键"再求和</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="selector">其类型与用途由方法签名决定。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static auto Sum(const TContainer& source, Selector selector)
        {
            using ResultType = std::decay_t<decltype(selector(*source.Begin()))>;
            ResultType total{};
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                total = static_cast<ResultType>(total + selector(*iterator));
            }
            return total;
        }

        template <typename TContainer>
        /// <summary>提供 <c>Min</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static auto Min(const TContainer& source)
        {
            auto iterator = source.Begin();
            auto best = *iterator;
            for (++iterator; iterator != source.End(); ++iterator)
            {
                if (*iterator < best)
                {
                    best = *iterator;
                }
            }
            return best;
        }

        template <typename TContainer>
        /// <summary>提供 <c>Max</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static auto Max(const TContainer& source)
        {
            auto iterator = source.Begin();
            auto best = *iterator;
            for (++iterator; iterator != source.End(); ++iterator)
            {
                if (best < *iterator)
                {
                    best = *iterator;
                }
            }
            return best;
        }

        template <typename TContainer>
        /// <summary>提供 <c>Average</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static double Average(const TContainer& source)
        {
            double total = 0.0;
            SizeType count = 0;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                total += static_cast<double>(*iterator);
                ++count;
            }
            return count == 0 ? 0.0 : total / static_cast<double>(count);
        }

        template <typename TContainer, typename Predicate>
        /// <summary>提供 <c>First</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static auto First(const TContainer& source, Predicate predicate)
        {
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                if (predicate(*iterator))
                {
                    return *iterator;
                }
            }
            Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(String("Sequence contains no matching element"));
        }

        template <typename TContainer>
        /// <summary>提供 <c>First</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static auto First(const TContainer& source)
        {
            auto iterator = source.Begin();
            if (iterator == source.End())
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(String("Sequence contains no elements"));
            }
            return *iterator;
        }

        /// <summary>找不到时返回 fallback，而不是抛异常</summary>
        template <typename TContainer, typename Predicate>
        [[nodiscard]] static auto FirstOrDefault(const TContainer& source, Predicate predicate,
                                          Implementation::ElementOf<TContainer> fallback = {})
        {
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                if (predicate(*iterator))
                {
                    return *iterator;
                }
            }
            return fallback;
        }

        template <typename TContainer>
        /// <summary>提供 <c>Last</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static auto Last(const TContainer& source)
        {
            auto iterator = source.Begin();
            auto end = source.End();
            if (iterator == end)
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(String("Sequence contains no elements"));
            }
            auto last = *iterator;
            for (; iterator != end; ++iterator)
            {
                last = *iterator;
            }
            return last;
        }

        template <typename TContainer, typename TValue>
        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool Contains(const TContainer& source, const TValue& value)
        {
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                if (*iterator == value)
                {
                    return true;
                }
            }
            return false;
        }

        template <typename TContainer>
        [[nodiscard]] static Collections::List<Implementation::ElementOf<TContainer>>
        /// <summary>去重（保持首次出现的顺序，需要元素可比较）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        Distinct(const TContainer& source)
        {
            Collections::List<Implementation::ElementOf<TContainer>> result;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                if (!Contains(result, *iterator))
                {
                    result.PushBack(*iterator);
                }
            }
            return result;
        }

        template <typename TContainer, typename KeySelector>
        [[nodiscard]] static Collections::List<Implementation::ElementOf<TContainer>>
        /// <summary>排序（稳定插入排序的物化版本，小序列足够，大序列请直接用 Algorithms::Sort）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="keySelector">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        OrderBy(const TContainer& source, KeySelector keySelector)
        {
            Collections::List<Implementation::ElementOf<TContainer>> result;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                result.PushBack(*iterator);
            }

            // 插入排序：对已排序 / 近似有序的输入是线性的，且实现简单不易错
            for (SizeType i = 1; i < result.Count(); ++i)
            {
                auto current = result[i];
                auto currentKey = keySelector(current);
                SizeType j = i;
                while (j > 0 && keySelector(result[j - 1]) > currentKey)
                {
                    result[j] = result[j - 1];
                    --j;
                }
                result[j] = std::move(current);
            }
            return result;
        }

        template <typename TContainer, typename KeySelector>
        [[nodiscard]] static Collections::List<Implementation::ElementOf<TContainer>>
        /// <summary>提供 <c>OrderByDescending</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="keySelector">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        OrderByDescending(const TContainer& source, KeySelector keySelector)
        {
            Collections::List<Implementation::ElementOf<TContainer>> result = OrderBy(source, keySelector);
            for (SizeType i = 0, j = result.Count() == 0 ? 0 : result.Count() - 1; i < j; ++i, --j)
            {
                auto temporary = result[i];
                result[i] = result[j];
                result[j] = temporary;
            }
            return result;
        }

        template <typename TContainer>
        [[nodiscard]] static Collections::List<Implementation::ElementOf<TContainer>>
        /// <summary>前 count 个</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Take(const TContainer& source, SizeType count)
        {
            Collections::List<Implementation::ElementOf<TContainer>> result;
            for (auto iterator = source.Begin(); iterator != source.End() && result.Count() < count; ++iterator)
            {
                result.PushBack(*iterator);
            }
            return result;
        }

        template <typename TContainer>
        [[nodiscard]] static Collections::List<Implementation::ElementOf<TContainer>>
        /// <summary>跳过前 count 个</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Skip(const TContainer& source, SizeType count)
        {
            Collections::List<Implementation::ElementOf<TContainer>> result;
            SizeType index = 0;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                if (index >= count)
                {
                    result.PushBack(*iterator);
                }
                ++index;
            }
            return result;
        }

        template <typename TContainer, typename TOther>
        [[nodiscard]] static Collections::List<Implementation::ElementOf<TContainer>>
        /// <summary>拼接</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="second">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Concat(const TContainer& first, const TOther& second)
        {
            Collections::List<Implementation::ElementOf<TContainer>> result;
            for (auto iterator = first.Begin(); iterator != first.End(); ++iterator)
            {
                result.PushBack(*iterator);
            }
            for (auto iterator = second.Begin(); iterator != second.End(); ++iterator)
            {
                result.PushBack(*iterator);
            }
            return result;
        }

        template <typename TContainer>
        [[nodiscard]] static Collections::List<Implementation::ElementOf<TContainer>>
        /// <summary>反转</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Reverse(const TContainer& source)
        {
            Collections::List<Implementation::ElementOf<TContainer>> result;
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                result.PushBack(*iterator);
            }
            for (SizeType i = 0, j = result.Count() == 0 ? 0 : result.Count() - 1; i < j; ++i, --j)
            {
                auto temporary = result[i];
                result[i] = result[j];
                result[j] = temporary;
            }
            return result;
        }

        template <typename TAccumulator, typename TContainer, typename Function>
        /// <summary>聚合：seed 作为初值，逐元素累积</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <param name="function">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static TAccumulator Aggregate(const TContainer& source, TAccumulator seed, Function function)
        {
            TAccumulator accumulator = std::move(seed);
            for (auto iterator = source.Begin(); iterator != source.End(); ++iterator)
            {
                accumulator = function(std::move(accumulator), *iterator);
            }
            return accumulator;
        }

        template <typename TContainer, typename Predicate>
        /// <summary>只保留满足条件的元素（原地过滤），返回被删除的个数</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SizeType RemoveAll(TContainer& source, Predicate predicate)
        {
            return source.RemoveIf(predicate);
        }
    };

}  // namespace ASL::Linq
