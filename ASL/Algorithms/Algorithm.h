#pragma once

// ============================================================================
//  ASL/Algorithms/Algorithm.h
//  通用算法（非修改型 + 修改型）
//
//  与 std 版本的差异：
//    * 命名 PascalCase
//    * 优先使用 ASL::Less<T> 作为默认比较器，而不是 operator< 的隐式要求
//    * 对随机访问迭代器提供距离计算的 O(1) 路径
//    * 三向比较（CompareThreeWay）用于避免 "两次 <" 的冗余开销
// ============================================================================

#include "../Core/Hash.h"
#include "../Core/Traits.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"

#include <cstring>
#include <iterator>
#include <numeric>
#include <utility>

namespace ASL::Algorithms
{
    /// <summary>类型 <c>Sequence</c>：职责与用法见下列公开成员。</summary>
    class Sequence
    {
    public:

        // ========================================================================
        //  最小 / 最大 / 限幅
        // ========================================================================
        template <typename T, typename Compare = ASL::Less<T>>
        /// <summary>提供 <c>MinElement</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline const T& MinElement(const T& a, const T& b, Compare compare = Compare())
        {
            return compare(b, a) ? b : a;
        }

        template <typename T, typename Compare = ASL::Less<T>>
        /// <summary>提供 <c>MaxElement</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline const T& MaxElement(const T& a, const T& b, Compare compare = Compare())
        {
            return compare(a, b) ? b : a;
        }

        template <typename T, typename Compare = ASL::Less<T>>
        /// <summary>三向比较：一次调用同时得出 &lt; / == / &gt;</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline int CompareThreeWay(const T& a, const T& b, Compare compare = Compare())
        {
            if (compare(a, b))
            {
                return -1;
            }
            if (compare(b, a))
            {
                return 1;
            }
            return 0;
        }

        // ========================================================================
        //  非修改型
        // ========================================================================
        template <typename Iterator, typename UnaryPredicate>
        /// <summary>提供 <c>AllOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline bool AllOf(Iterator first, Iterator last, UnaryPredicate predicate)
        {
            for (; first != last; ++first)
            {
                if (!predicate(*first))
                {
                    return false;
                }
            }
            return true;
        }

        template <typename Iterator, typename UnaryPredicate>
        /// <summary>提供 <c>AnyOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline bool AnyOf(Iterator first, Iterator last, UnaryPredicate predicate)
        {
            for (; first != last; ++first)
            {
                if (predicate(*first))
                {
                    return true;
                }
            }
            return false;
        }

        template <typename Iterator, typename UnaryPredicate>
        /// <summary>提供 <c>NoneOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline bool NoneOf(Iterator first, Iterator last, UnaryPredicate predicate)
        {
            return !AnyOf(first, last, predicate);
        }

        template <typename Iterator, typename UnaryFunction>
        /// <summary>提供 <c>ForEach</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="function">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static UnaryFunction ForEach(Iterator first, Iterator last, UnaryFunction function)
        {
            for (; first != last; ++first)
            {
                function(*first);
            }
            return function;
        }

        template <typename Iterator, typename T>
        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static inline Iterator Find(Iterator first, Iterator last, const T& value)
        {
            for (; first != last; ++first)
            {
                if (*first == value)
                {
                    return first;
                }
            }
            return last;
        }

        template <typename Iterator, typename UnaryPredicate>
        /// <summary>提供 <c>FindIf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static inline Iterator FindIf(Iterator first, Iterator last, UnaryPredicate predicate)
        {
            for (; first != last; ++first)
            {
                if (predicate(*first))
                {
                    return first;
                }
            }
            return last;
        }

        template <typename Iterator, typename T>
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static inline SizeType Count(Iterator first, Iterator last, const T& value)
        {
            SizeType result = 0;
            for (; first != last; ++first)
            {
                if (*first == value)
                {
                    ++result;
                }
            }
            return result;
        }

        template <typename Iterator, typename UnaryPredicate>
        /// <summary>返回 <c>CountIf</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static inline SizeType CountIf(Iterator first, Iterator last, UnaryPredicate predicate)
        {
            SizeType result = 0;
            for (; first != last; ++first)
            {
                if (predicate(*first))
                {
                    ++result;
                }
            }
            return result;
        }

        template <typename Iterator, typename T>
        /// <summary>提供 <c>Accumulate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="initial">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline T Accumulate(Iterator first, Iterator last, T initial)
        {
            for (; first != last; ++first)
            {
                initial = initial + *first;
            }
            return initial;
        }

        template <typename Iterator, typename T, typename BinaryOperation>
        /// <summary>提供 <c>Accumulate</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="initial">其类型与用途由方法签名决定。</param>
        /// <param name="operation">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline T Accumulate(Iterator first, Iterator last, T initial, BinaryOperation operation)
        {
            for (; first != last; ++first)
            {
                initial = operation(initial, *first);
            }
            return initial;
        }

        template <typename InputIterator, typename OutputIterator>
        /// <summary>提供 <c>Copy</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static OutputIterator Copy(InputIterator first, InputIterator last, OutputIterator destination)
        {
            for (; first != last; ++first, ++destination)
            {
                *destination = *first;
            }
            return destination;
        }

        template <typename InputIterator, typename OutputIterator, typename UnaryOperation>
        /// <summary>函数 <c>Transform</c>：按参数完成对应操作。</summary>
        /// <param name="first">输入参数 <c>first</c>。</param>
        /// <param name="last">输入参数 <c>last</c>。</param>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="operation">输入参数 <c>operation</c>。</param>
        /// <returns>操作结果。</returns>
        static OutputIterator Transform(InputIterator first, InputIterator last,
                                        OutputIterator destination, UnaryOperation operation)
        {
            for (; first != last; ++first, ++destination)
            {
                *destination = operation(*first);
            }
            return destination;
        }

        template <typename Iterator, typename T>
        /// <summary>提供 <c>Fill</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Fill(Iterator first, Iterator last, const T& value)
        {
            for (; first != last; ++first)
            {
                *first = value;
            }
        }

        template <typename Iterator, typename Generator>
        /// <summary>构造并返回 <c>Generate</c> 描述的新实例或结果。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="generator">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Generate(Iterator first, Iterator last, Generator generator)
        {
            for (; first != last; ++first)
            {
                *first = generator();
            }
        }

        template <typename Iterator1, typename Iterator2>
        /// <summary>提供 <c>Equal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first1">其类型与用途由方法签名决定。</param>
        /// <param name="last1">其类型与用途由方法签名决定。</param>
        /// <param name="first2">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline bool Equal(Iterator1 first1, Iterator1 last1, Iterator2 first2)
        {
            for (; first1 != last1; ++first1, ++first2)
            {
                if (!(*first1 == *first2))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>在已排序区间内二分查找；找到返回 true 并写入位置</summary>
        template <typename Iterator, typename T, typename Compare = ASL::Less<T>>
        [[nodiscard]] static inline bool BinarySearch(Iterator first, Iterator last, const T& value,
                                               Iterator& found, Compare compare = Compare())
        {
            Iterator low = first;
            SizeType length = static_cast<SizeType>(last - first);

            while (length > 0)
            {
                SizeType half = length >> 1;
                Iterator middle = low + static_cast<Pointer>(half);

                if (compare(*middle, value))
                {
                    low = middle + 1;
                    length = length - half - 1;
                }
                else if (compare(value, *middle))
                {
                    length = half;
                }
                else
                {
                    found = middle;
                    return true;
                }
            }
            found = low;
            return false;
        }

        /// <summary>第一个“不小于 value”的位置</summary>
        template <typename Iterator, typename T, typename Compare = ASL::Less<T>>
        [[nodiscard]] static inline Iterator LowerBound(Iterator first, Iterator last, const T& value,
                                                 Compare compare = Compare())
        {
            Iterator low = first;
            SizeType length = static_cast<SizeType>(last - first);

            while (length > 0)
            {
                SizeType half = length >> 1;
                Iterator middle = low + static_cast<Pointer>(half);
                if (compare(*middle, value))
                {
                    low = middle + 1;
                    length = length - half - 1;
                }
                else
                {
                    length = half;
                }
            }
            return low;
        }

        /// <summary>第一个“大于 value”的位置</summary>
        template <typename Iterator, typename T, typename Compare = ASL::Less<T>>
        [[nodiscard]] static inline Iterator UpperBound(Iterator first, Iterator last, const T& value,
                                                 Compare compare = Compare())
        {
            Iterator low = first;
            SizeType length = static_cast<SizeType>(last - first);

            while (length > 0)
            {
                SizeType half = length >> 1;
                Iterator middle = low + static_cast<Pointer>(half);
                if (compare(value, *middle))
                {
                    length = half;
                }
                else
                {
                    low = middle + 1;
                    length = length - half - 1;
                }
            }
            return low;
        }

        template <typename Iterator, typename Compare = ASL::Less<typename std::iterator_traits<Iterator>::value_type>>
        /// <summary>区间是否已按 compare 排序</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline bool IsSorted(Iterator first, Iterator last, Compare compare = Compare())
        {
            if (first == last)
            {
                return true;
            }
            Iterator previous = first;
            ++first;
            for (; first != last; ++previous, ++first)
            {
                if (compare(*first, *previous))
                {
                    return false;
                }
            }
            return true;
        }

        // ========================================================================
        //  修改型
        // ========================================================================
        template <typename Iterator>
        /// <summary>按实现定义的顺序重排当前对象的内容。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Reverse(Iterator first, Iterator last)
        {
            while ((first != last) && (first != --last))
            {
                using std::swap;
                swap(*first, *last);
                ++first;
            }
        }

        template <typename Iterator1, typename Iterator2>
        /// <summary>提供 <c>SwapRanges</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first1">其类型与用途由方法签名决定。</param>
        /// <param name="last1">其类型与用途由方法签名决定。</param>
        /// <param name="first2">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Iterator2 SwapRanges(Iterator1 first1, Iterator1 last1, Iterator2 first2)
        {
            for (; first1 != last1; ++first1, ++first2)
            {
                using std::swap;
                swap(*first1, *first2);
            }
            return first2;
        }

        template <typename Iterator>
        /// <summary>原地旋转：把 [first, middle) 移到 [middle, last) 之后（Juggling 算法）</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="middle">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Rotate(Iterator first, Iterator middle, Iterator last)
        {
            if (first == middle || middle == last)
            {
                return;
            }

            using DifferenceType = typename std::iterator_traits<Iterator>::difference_type;
            DifferenceType length = last - first;
            DifferenceType shift = middle - first;

            // 用“跳跃交换”把每个元素一次放到最终位置，整体 O(n)、O(1) 额外空间
            DifferenceType cycles = std::gcd(static_cast<SizeType>(length), static_cast<SizeType>(shift));
            for (DifferenceType start = 0; start < cycles; ++start)
            {
                auto saved = std::move(*(first + start));
                DifferenceType index = start;
                while (true)
                {
                    DifferenceType next = index + shift;
                    if (next >= length)
                    {
                        next -= length;
                    }
                    if (next == start)
                    {
                        break;
                    }
                    *(first + index) = std::move(*(first + next));
                    index = next;
                }
                *(first + index) = std::move(saved);
            }
        }

        template <typename Iterator, typename UnaryPredicate>
        /// <summary>按谓词分区，返回第二组的起点</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Iterator Partition(Iterator first, Iterator last, UnaryPredicate predicate)
        {
            // 旧实现先把 last 减到 end-1，再用 `first != last` 作终止条件，
            // 于是返回值最多只能到 end-1：全部满足谓词时少算一个元素，
            // 末尾分段也会把本该属于第一组的元素划给第二组。
            // 改为单趟扫描：boundary 始终是「第二组的起点」。
            while (first != last && predicate(*first))
            {
                ++first;
            }
            if (first == last)
            {
                return last;
            }
            Iterator boundary = first;
            for (Iterator current = first + 1; current != last; ++current)
            {
                if (predicate(*current))
                {
                    using std::swap;
                    swap(*boundary, *current);
                    ++boundary;
                }
            }
            return boundary;
        }

        template <typename Iterator, typename Compare = ASL::Less<typename std::iterator_traits<Iterator>::value_type>>
        /// <summary>删除相邻重复元素（必须先排序），返回新的逻辑结尾</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Iterator Unique(Iterator first, Iterator last, Compare compare = Compare())
        {
            if (first == last)
            {
                return last;
            }
            Iterator result = first;
            ++first;
            while (first != last)
            {
                if (!compare(*result, *first) && !compare(*first, *result))
                {
                    ++first;
                }
                else
                {
                    ++result;
                    if (result != first)
                    {
                        *result = std::move(*first);
                    }
                    ++first;
                }
            }
            return ++result;
        }

        template <typename Iterator, typename UnaryPredicate, typename Allocatorless = void>
        /// <summary>把满足谓词的元素移到末尾，返回新的逻辑结尾（稳定）</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Iterator RemoveIf(Iterator first, Iterator last, UnaryPredicate predicate)
        {
            Iterator result = first;
            for (; first != last; ++first)
            {
                if (!predicate(*first))
                {
                    if (result != first)
                    {
                        *result = std::move(*first);
                    }
                    ++result;
                }
            }
            return result;
        }

        template <typename Iterator, typename RandomGenerator>
        /// <summary>就地洗牌（Fisher-Yates），generator(SizeType) → [0, n)</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="generator">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Shuffle(Iterator first, Iterator last, RandomGenerator generator)
        {
            if (first == last)
            {
                return;
            }
            SizeType length = static_cast<SizeType>(last - first);
            for (SizeType i = length - 1; i > 0; --i)
            {
                SizeType j = generator(i + 1);
                if (j != i)
                {
                    using std::swap;
                    swap(*(first + static_cast<Pointer>(i)), *(first + static_cast<Pointer>(j)));
                }
            }
        }

        // ========================================================================
        //  堆（优先队列的底层）
        // ========================================================================

        template <typename Iterator, typename Compare = ASL::Less<typename std::iterator_traits<Iterator>::value_type>>
        /// <summary>在 [first, last) 上建堆（Floyd 自底向上，O(n)）</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void MakeHeap(Iterator first, Iterator last, Compare compare = Compare())
        {
            SizeType length = static_cast<SizeType>(last - first);
            if (length < 2)
            {
                return;
            }
            for (SizeType start = (length - 2) / 2 + 1; start > 0; --start)
            {
                SizeType hole = start - 1;
                auto value = std::move(*(first + static_cast<Pointer>(hole)));

                SizeType child = hole * 2 + 1;
                while (child < length)
                {
                    if (child + 1 < length && compare(*(first + static_cast<Pointer>(child)),
                                                      *(first + static_cast<Pointer>(child + 1))))
                    {
                        ++child;
                    }
                    if (!compare(value, *(first + static_cast<Pointer>(child))))
                    {
                        break;
                    }
                    *(first + static_cast<Pointer>(hole)) = std::move(*(first + static_cast<Pointer>(child)));
                    hole = child;
                    child = hole * 2 + 1;
                }
                *(first + static_cast<Pointer>(hole)) = std::move(value);
            }
        }

        template <typename Iterator, typename Compare = ASL::Less<typename std::iterator_traits<Iterator>::value_type>>
        /// <summary>弹出堆顶（把最大 / 最小元素换到末尾）</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void PopHeap(Iterator first, Iterator last, Compare compare = Compare())
        {
            SizeType length = static_cast<SizeType>(last - first);
            if (length < 2)
            {
                return;
            }
            --length;
            using std::swap;
            swap(*first, *(first + static_cast<Pointer>(length)));

            SizeType hole = 0;
            auto value = std::move(*(first + static_cast<Pointer>(hole)));
            SizeType child = 1;

            while (child < length)
            {
                if (child + 1 < length && compare(*(first + static_cast<Pointer>(child)),
                                                  *(first + static_cast<Pointer>(child + 1))))
                {
                    ++child;
                }
                if (!compare(value, *(first + static_cast<Pointer>(child))))
                {
                    break;
                }
                *(first + static_cast<Pointer>(hole)) = std::move(*(first + static_cast<Pointer>(child)));
                hole = child;
                child = hole * 2 + 1;
            }
            *(first + static_cast<Pointer>(hole)) = std::move(value);
        }

        template <typename Iterator, typename Compare = ASL::Less<typename std::iterator_traits<Iterator>::value_type>>
        /// <summary>向堆中压入一个元素（[first, last) 的前 last-1 个已构成堆）</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <param name="compare">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void PushHeap(Iterator first, Iterator last, Compare compare = Compare())
        {
            const SizeType length = static_cast<SizeType>(last - first);
            if (length == 0)
            {
                // 空区间无元素可上浮；不做这个保护，hole 会由 0-1 下溢
                // 成 SIZE_MAX，随后解引用越界地址。
                return;
            }
            SizeType hole = length - 1;
            auto value = std::move(*(first + static_cast<Pointer>(hole)));

            while (hole > 0)
            {
                SizeType parent = (hole - 1) / 2;
                if (!compare(*(first + static_cast<Pointer>(parent)), value))
                {
                    break;
                }
                *(first + static_cast<Pointer>(hole)) = std::move(*(first + static_cast<Pointer>(parent)));
                hole = parent;
            }
            *(first + static_cast<Pointer>(hole)) = std::move(value);
        }


    };

}  // namespace ASL::Algorithms
