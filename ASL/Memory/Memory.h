#pragma once

// ============================================================================
//  ASL/Memory/Memory.h
//  未初始化内存操作原语
//
//  容器内部大量使用这些函数。核心优化点：
//    * 平凡类型（int / 指针 / POD）走 memcpy / memmove / memset，
//      由编译器展开为 SIMD 批量传输，比逐元素循环快一个数量级；
//    * 可平凡重定位类型（IsTriviallyRelocatableV）在“搬迁”时同样走 memmove，
//      即使它有非平凡的默认构造（如 std::string 这类有 RAII 语义的类型）。
// ============================================================================

#include "../Core/Traits.h"
#include "../Core/Types.h"
#include "Allocator.h"
#include "RawMemory.h"
#include "BitCast.h"

#include <cstring>
#include <new>
#include <type_traits>
#include <utility>

namespace ASL::Memory
{
    /// <summary>原始内存操作集合：构造 / 析构 / 区间搬移（不会自动扩容）</summary>
    class MemoryOperations
    {
    public:

        // ------------------------------------------------------------------------
        // 单个对象的构造 / 析构
        // ------------------------------------------------------------------------

        template <typename T, typename... Args>
        /// <summary>在 ptr 指向的原始内存上构造 T</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline T* ConstructAt(T* ptr, Args&&... args)
        {
            return ::new (static_cast<void*>(ptr)) T(std::forward<Args>(args)...);
        }

        template <typename T>
        /// <summary>析构 ptr 指向的对象</summary>
        /// <param name="ptr">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline void DestroyAt(T* ptr) noexcept
        {
            if (ptr != nullptr)
            {
                ptr->~T();
            }
        }

        // ------------------------------------------------------------------------
        // 区间操作
        // ------------------------------------------------------------------------

        template <typename T>
        /// <summary>析构 [first, first + count) 区间内的所有对象</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline void DestroyRange(T* first, SizeType count) noexcept
        {
            if constexpr (std::is_trivially_destructible_v<T>)
            {
                (void)first;
                (void)count;
                return;
            }
            else
            {
                for (SizeType i = count; i > 0; --i)
                {
                    first[i - 1].~T();
                }
            }
        }

        template <typename T>
        /// <summary>析构 [first, last)</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline void DestroyRange(T* first, T* last) noexcept
        {
            DestroyRange(first, static_cast<SizeType>(last - first));
        }

        template <typename T>
        /// <summary>值初始化 count 个 T（等价于 T()，对平凡类型走 memset 清零）</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline void ValueInitializeRange(T* first, SizeType count)
        {
            if constexpr (IsZeroInitializableV<T>)
            {
                if (count > 0)
                {
                    std::memset(static_cast<void*>(first), 0, count * sizeof(T));
                }
            }
            else
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    ::new (static_cast<void*>(first + i)) T();
                }
            }
        }

        template <typename T>
        /// <summary>用 value 填充 count 个对象（未初始化内存）</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline void FillRange(T* first, SizeType count, const T& value)
        {
            if constexpr (std::is_trivially_copyable_v<T> && sizeof(T) == 1)
            {
                if (count > 0)
                {
                    std::memset(static_cast<void*>(first), static_cast<int>(value), count);
                }
            }
            else
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    ::new (static_cast<void*>(first + i)) T(value);
                }
            }
        }

        template <typename T>
        /// <summary>拷贝构造：把 [source, source + count) 复制到未初始化内存 destination</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline void ConstructCopyRange(T* destination, const T* source, SizeType count)
        {
            if (count == 0)
            {
                return;
            }
            if constexpr (std::is_trivially_copyable_v<T>)
            {
                std::memcpy(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
            }
            else
            {
                SizeType constructed = 0;
                // 异常安全：中途抛出时回滚已构造的对象
                try
                {
                    for (; constructed < count; ++constructed)
                    {
                        ::new (static_cast<void*>(destination + constructed)) T(source[constructed]);
                    }
                }
                catch (...)
                {
                    DestroyRange(destination, constructed);
                    throw;
                }
            }
        }

        template <typename T>
        /// <summary>
        /// 移动构造：把 [source, source + count) 移动到未初始化内存 destination
        /// 源对象在调用后处于“已搬迁”状态（不再被析构两次）
        /// </summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline void ConstructMoveRange(T* destination, T* source, SizeType count)
        {
            if (count == 0)
            {
                return;
            }
            if constexpr (IsTriviallyRelocatableV<T>)
            {
                std::memcpy(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
            }
            else
            {
                SizeType constructed = 0;
                try
                {
                    for (; constructed < count; ++constructed)
                    {
                        ::new (static_cast<void*>(destination + constructed)) T(std::move(source[constructed]));
                    }
                }
                catch (...)
                {
                    DestroyRange(destination, constructed);
                    throw;
                }
            }
        }

        template <typename T>
        /// <summary>区间内已初始化内存的赋值拷贝（目标已构造）</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline void CopyAssignRange(T* destination, const T* source, SizeType count)
        {
            if (count == 0)
            {
                return;
            }
            if constexpr (std::is_trivially_copyable_v<T>)
            {
                std::memcpy(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
            }
            else
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    destination[i] = source[i];
                }
            }
        }

        template <typename T>
        /// <summary>区间内已初始化内存的移动赋值</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline void MoveAssignRange(T* destination, T* source, SizeType count)
        {
            if (count == 0)
            {
                return;
            }
            if constexpr (std::is_trivially_copyable_v<T>)
            {
                std::memmove(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
            }
            else
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    destination[i] = std::move(source[i]);
                }
            }
        }

        template <typename T>
        /// <summary>已初始化区间内的重叠搬迁（用于 List::Erase 的元素前移）</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline void ShiftRangeLeft(T* destination, T* source, SizeType count)
        {
            if (count == 0 || destination == source)
            {
                return;
            }
            if constexpr (IsTriviallyRelocatableV<T>)
            {
                std::memmove(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
            }
            else
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    destination[i] = std::move(source[i]);
                }
            }
        }

        template <typename T>
        /// <summary>
        /// 已初始化区间内向右搬迁（用于 List::Insert 的元素后移）
        /// 注意：destination 尾部可能有 count 个尚未构造的对象
        /// </summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static inline void ShiftRangeRight(T* destination, T* source, SizeType count)
        {
            if (count == 0 || destination == source)
            {
                return;
            }
            if constexpr (IsTriviallyRelocatableV<T>)
            {
                std::memmove(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
            }
            else
            {
                // 从后往前，避免覆盖尚未搬迁的元素
                for (SizeType i = count; i > 0; --i)
                {
                    if ((destination + i - 1) >= source && (destination + i - 1) < source + count)
                    {
                        destination[i - 1] = std::move(source[i - 1]);
                    }
                    else
                    {
                        ::new (static_cast<void*>(destination + i - 1)) T(std::move(source[i - 1]));
                    }
                }
            }
        }

        // ------------------------------------------------------------------------
        // 迭代器的距离（随机访问 O(1)，其它 O(n)）
        // ------------------------------------------------------------------------
        template <typename Iterator>
        /// <summary>提供 <c>RangeLength</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline SizeType RangeLength(Iterator first, Iterator last)
        {
            if constexpr (std::is_convertible_v<
                typename std::iterator_traits<Iterator>::iterator_category,
                std::random_access_iterator_tag>)
            {
                return static_cast<SizeType>(last - first);
            }
            else
            {
                SizeType length = 0;
                for (Iterator it = first; it != last; ++it)
                {
                    ++length;
                }
                return length;
            }
        }

    };

}  // namespace ASL::Memory
