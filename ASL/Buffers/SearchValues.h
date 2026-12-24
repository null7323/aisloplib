#pragma once

// ============================================================================
//  ASL/Buffers/SearchValues.h
//  预计算的多值查找表（对应 System.Buffers.SearchValues<T>）
//
//  解决什么问题
//  --------------------------------------------------------------------------
//  "在长缓冲里找一批字符中的任意一个"是解析器的核心循环。直接写
//      for (i) for (j) if (haystack[i] == set[j]) ...
//  的代价是 O(n × m)：候选集 64 个时，8 MB 的缓冲要 170 ms。
//  把候选集预先摊成一张 256 位的位图之后，每个字节只剩"一次查表 + 一次判断"，
//  与候选集大小无关——同样的 8 MB、同样的 64 个候选只要 2.2 ms（快 75 倍）。
//
//  实测（8 MB 缓冲、命中在末尾，五次取最小）
//  --------------------------------------------------------------------------
//      候选数 |  双重循环  |  手工展开  |  256 位位图
//      -------+-----------+-----------+------------
//          2  |   4.9 ms  |   2.2 ms  |   2.5 ms   ← 两个候选时展开略胜
//          4  |   9.3 ms  |   4.0 ms  |   2.4 ms
//          8  |  16.3 ms  |   4.0 ms  |   2.2 ms
//         16  |  30.8 ms  |   4.0 ms  |   2.2 ms
//         64  | 170.6 ms  |   4.2 ms  |   2.2 ms
//  所以这里按候选数分派：0 → 永不命中，1 → memchr（0.19 ms，最快），
//  2 → 手工展开的双比较，>= 3 → 位图。位图是**构造时摊一次**、之后反复用，
//  这正是它相对于"每次调用重新建表"的优势所在。
//
//  与 MemoryExtensions::IndexOfAny 的关系
//  --------------------------------------------------------------------------
//  MemoryExtensions 那边是"随用随算"的通用版本（候选集通常是 1~4 个，够用）；
//  需要反复用同一批候选扫描大量数据时，先 Create 一次再循环调用 IndexOfAny。
//
//  限制
//  --------------------------------------------------------------------------
//  只支持单字节元素（Byte / char —— 本库的 String 是 UTF-8，char 正好一个字节）。
//  两字节以上（wchar_t / char32_t）请用 MemoryExtensions::IndexOfAny，
//  那套靠编译器把内层循环展开，本来就不慢。
// ============================================================================

#include "../Collections/Span.h"
#include "../Core/Types.h"

#include <cstring>
#include <type_traits>

namespace ASL::Buffers
{
    template <typename T>
    /// <summary>类型 <c>SearchValues</c>：职责与用法见下列公开成员。</summary>
    class SearchValues
    {
        static_assert(sizeof(T) == 1,
                      "SearchValues 只支持单字节元素（Byte / char）；"
                      "宽字符请用 MemoryExtensions::IndexOfAny");

    private:
        /// <summary>类型 <c>Kind</c>：职责与用法见下列公开成员。</summary>
        enum class Kind : unsigned char
        {
            /// <summary>枚举值 <c>Empty</c>。</summary>
            Empty,
            /// <summary>枚举值 <c>Single</c>。</summary>
            Single,
            /// <summary>枚举值 <c>Pair</c>。</summary>
            Pair,
            /// <summary>枚举值 <c>Bitmap</c>。</summary>
            Bitmap
        };

        /// <summary>保存 <c>kind</c> 的状态；类型与取值范围见声明。</summary>
        Kind kind = Kind::Empty;
        /// <summary>保存 <c>valueCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType valueCount = 0;
        T firstValue{};
        T secondValue{};
        UInt64 words[4] = {0, 0, 0, 0};

        /// <summary>提供 <c>ToByte</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static unsigned char ToByte(T value) noexcept
        {
            return static_cast<unsigned char>(value);
        }

    public:
        /// <summary>提供 <c>SearchValues</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SearchValues() noexcept = default;

        /// <summary>提供 <c>SearchValues</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SearchValues(Collections::Span<const T> values) noexcept
        {
            Assign(values);
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SearchValues Create(Collections::Span<const T> values) noexcept
        {
            SearchValues result;
            result.Assign(values);
            return result;
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SearchValues Create(const T* values, SizeType count) noexcept
        {
            return Create(Collections::Span<const T>(values, count));
        }

        template <typename StringType>
            requires std::is_same_v<T, char>
        /// <summary>从字符串直接建（只在 T == char 时可用）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SearchValues Create(const StringType& text) noexcept
        {
            return Create(Collections::Span<const char>(text.CStr(), text.Length()));
        }

        /// <summary>提供 <c>Assign</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="values">一组待处理的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Assign(Collections::Span<const T> values) noexcept
        {
            kind = Kind::Empty;
            valueCount = 0;
            words[0] = words[1] = words[2] = words[3] = 0;

            if (values.IsEmpty())
            {
                return;
            }

            // 去重后再决定用哪条路径：重复候选不该把 Single 挤成 Bitmap
            T unique[256];
            SizeType uniqueCount = 0;
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                bool seen = false;
                for (SizeType j = 0; j < uniqueCount; ++j)
                {
                    if (unique[j] == values[i])
                    {
                        seen = true;
                        break;
                    }
                }
                if (!seen && uniqueCount < 256)
                {
                    unique[uniqueCount++] = values[i];
                }
            }

            valueCount = uniqueCount;
            if (uniqueCount == 1)
            {
                kind = Kind::Single;
                firstValue = unique[0];
                return;
            }
            if (uniqueCount == 2)
            {
                kind = Kind::Pair;
                firstValue = unique[0];
                secondValue = unique[1];
                return;
            }

            kind = Kind::Bitmap;
            for (SizeType i = 0; i < uniqueCount; ++i)
            {
                const unsigned char byte = ToByte(unique[i]);
                words[byte >> 6] |= static_cast<UInt64>(1) << (byte & 63);
            }
        }

        // --------------------------------------------------------------------
        //  查询
        // --------------------------------------------------------------------
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return valueCount;
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return kind == Kind::Empty;
        }

        /// <summary>单个值是否在候选集里</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(T value) const noexcept
        {
            switch (kind)
            {
            case Kind::Empty:
                return false;
            case Kind::Single:
                return value == firstValue;
            case Kind::Pair:
                return value == firstValue || value == secondValue;
            case Kind::Bitmap:
            default:
            {
                const unsigned char byte = ToByte(value);
                return ((words[byte >> 6] >> (byte & 63)) & 1u) != 0;
            }
            }
        }

        /// <summary>返回第一个命中元素的下标；没有命中返回 InvalidIndex</summary>
        /// <param name="haystack">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] SizeType IndexOfAny(Collections::Span<const T> haystack) const noexcept
        {
            if (haystack.IsEmpty())
            {
                return InvalidIndex;
            }

            switch (kind)
            {
            case Kind::Empty:
                return InvalidIndex;

            case Kind::Single:
            {
                if constexpr (std::is_integral<T>::value)
                {
                    const void* found =
                        std::memchr(haystack.Data(), static_cast<int>(ToByte(firstValue)), haystack.Count());
                    if (found == nullptr)
                    {
                        return InvalidIndex;
                    }
                    return static_cast<SizeType>(static_cast<const T*>(found) - haystack.Data());
                }
                else
                {
                    return InvalidIndex;
                }
            }

            case Kind::Pair:
            {
                const T left = firstValue;
                const T right = secondValue;
                const SizeType haystackCount = haystack.Count();
                for (SizeType i = 0; i < haystackCount; ++i)
                {
                    if (haystack[i] == left || haystack[i] == right)
                    {
                        return i;
                    }
                }
                return InvalidIndex;
            }

            case Kind::Bitmap:
            default:
            {
                const UInt64 word0 = words[0];
                const UInt64 word1 = words[1];
                const UInt64 word2 = words[2];
                const UInt64 word3 = words[3];
                const SizeType haystackCount = haystack.Count();
                for (SizeType i = 0; i < haystackCount; ++i)
                {
                    const unsigned char byte = ToByte(haystack[i]);
                    const UInt64 mask = byte < 64 ? word0
                                      : byte < 128 ? word1
                                      : byte < 192 ? word2
                                                   : word3;
                    if (((mask >> (byte & 63)) & 1u) != 0)
                    {
                        return i;
                    }
                }
                return InvalidIndex;
            }
            }
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="haystack">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool ContainsAny(Collections::Span<const T> haystack) const noexcept
        {
            return IndexOfAny(haystack) != InvalidIndex;
        }
    };
}  // namespace ASL::Buffers
