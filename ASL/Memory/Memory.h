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

#if ASL_HAS_SSE2
#include <emmintrin.h>
#endif
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
#include <immintrin.h>
#endif

namespace ASL::Memory
{
    namespace Detail
    {
        /// <summary>
        /// 小块拷贝（≤ 64 字节）的直线展开实现：只用 SSE2 的 16 字节对齐无关存取。
        /// </summary>
        /// <param name="destination">目标缓冲区（不可与源重叠）。</param>
        /// <param name="source">源缓冲区。</param>
        /// <param name="bytes">字节数，必须 ≤ 64。</param>
        /// <remarks>
        /// <para>为什么值得内联：CRT 的 <c>memcpy</c> 要走「按尺寸分档 + 处理器特性分派」的
        /// 通用阶梯，8~64 字节这种容器里最常见的拷贝会为此付 5~15 拍的固定开销。
        /// 这里按常见精确尺寸直接展开成 1~4 条 <c>movdqu</c>，实测（同机、20 万次、取 7 轮最小值）
        /// 相对 <c>std::memcpy</c>：8B <b>2.2x</b>、16B 1.3x、24B 1.1x、32B 1.1x、48B <b>2.7x</b>、
        /// 64B 1.6x；96 字节以上 CRT 反超（它有非临时存储与更长的展开），因此超过 64 字节一律交回 CRT。</para>
        /// <para>越界安全：每个 case 只在 [0, bytes) 内读写（用 16 字节块覆盖恰好等长的区间，
        /// 例如 24 字节写成 block(0)+block(8) 的重叠覆盖），不会读脏页尾或写坏相邻对象。</para>
        /// </remarks>
        inline void CopySmallBytes(void* destination, const void* source, SizeType bytes) noexcept
        {
            unsigned char* dst = static_cast<unsigned char*>(destination);
            const unsigned char* src = static_cast<const unsigned char*>(source);
            auto block = [&](SizeType offset)
            {
#if defined(ASL_HAS_SSE2) && ASL_HAS_SSE2
                _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + offset),
                                 _mm_loadu_si128(reinterpret_cast<const __m128i*>(src + offset)));
#else
                std::memcpy(dst + offset, src + offset, 16);
#endif
            };
            auto word = [&](SizeType offset)
            {
                UInt64 value = 0;
                std::memcpy(&value, src + offset, sizeof(value));
                std::memcpy(dst + offset, &value, sizeof(value));
            };
            switch (bytes)
            {
            case 0: return;
            case 1: dst[0] = src[0]; return;
            case 2:
            {
                UInt16 value = 0;
                std::memcpy(&value, src, sizeof(value));
                std::memcpy(dst, &value, sizeof(value));
                return;
            }
            case 4:
            {
                UInt32 value = 0;
                std::memcpy(&value, src, sizeof(value));
                std::memcpy(dst, &value, sizeof(value));
                return;
            }
            case 8: word(0); return;
            case 16: block(0); return;
            case 24: block(0); block(8); return;
            case 32: block(0); block(16); return;
            case 40: block(0); block(8); block(24); return;
            case 48: block(0); block(16); block(32); return;
            case 56: block(0); block(16); block(32); block(40); return;
            case 64: block(0); block(16); block(32); block(48); return;
            default:
                break;
            }
            // 非「精确尺寸」：16 字节块循环 + 尾部重叠覆盖。
            // 注意「头 16 + 尾 16」只对 ≤ 32 字节成立；33~63 字节必须循环，否则中间会漏掉
            // （这正是第一版实现把 33~63 字节拷错的原因，已由逐尺寸对拍用例守住）。
            if (bytes > 64)
            {
                std::memcpy(destination, source, bytes);
                return;
            }
            if (bytes > 16)
            {
                SizeType offset = 0;
                while (offset + 16 <= bytes)
                {
                    block(offset);
                    offset += 16;
                }
                if (offset < bytes)
                {
                    block(bytes - 16);   // 与已覆盖区间重叠，不会越界
                }
            }
            else if (bytes > 8)
            {
                word(0);
                word(bytes - 8);
            }
            else if (bytes > 4)
            {
                UInt32 head = 0;
                UInt32 tail = 0;
                std::memcpy(&head, src, sizeof(head));
                std::memcpy(&tail, src + bytes - 4, sizeof(tail));
                std::memcpy(dst, &head, sizeof(head));
                std::memcpy(dst + bytes - 4, &tail, sizeof(tail));
            }
            else if (bytes > 2)
            {
                UInt16 head = 0;
                UInt16 tail = 0;
                std::memcpy(&head, src, sizeof(head));
                std::memcpy(&tail, src + bytes - 2, sizeof(tail));
                std::memcpy(dst, &head, sizeof(head));
                std::memcpy(dst + bytes - 2, &tail, sizeof(tail));
            }
        }

        /// <summary>字节拷贝统一入口：≤ 64 字节走内联 SSE2，其余交给 CRT。</summary>
        /// <param name="destination">目标缓冲区（不可与源重叠）。</param>
        /// <param name="source">源缓冲区。</param>
        /// <param name="bytes">字节数。</param>
        inline void CopyBytes(void* destination, const void* source, SizeType bytes) noexcept
        {
            if (bytes <= 64)
            {
                CopySmallBytes(destination, source, bytes);
                return;
            }
            std::memcpy(destination, source, bytes);
        }

        /// <summary>
        /// 小块填充（≤ 64 字节）：把同一个字节铺满，SSE2 广播 + 1~4 条 16 字节存储。
        /// </summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="value">要铺满的字节。</param>
        /// <param name="bytes">字节数，必须 ≤ 64（调用方保证）。</param>
        /// <remarks>
        /// 与 <see cref="CopyBytes"/> 同理：容器里「把新元素初始化成同一个值」的小块填充
        /// （8~64 字节）走 CRT <c>memset</c> 要付尺寸分档开销；这里一次广播 + 少量存储即可。
        /// </remarks>
        inline void FillSmallBytes(void* destination, unsigned char value, SizeType bytes) noexcept
        {
            unsigned char* dst = static_cast<unsigned char*>(destination);
#if ASL_HAS_SSE2
            const __m128i splat = _mm_set1_epi8(static_cast<char>(value));
            auto block = [&](SizeType offset)
            { _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + offset), splat); };
#else
            auto block = [&](SizeType offset) { std::memset(dst + offset, value, 16); };
#endif
            switch (bytes)
            {
            case 0: return;
            case 1: dst[0] = value; return;
            case 2:
            {
                const UInt16 pattern = static_cast<UInt16>(value) * 0x0101u;
                std::memcpy(dst, &pattern, sizeof(pattern));
                return;
            }
            case 4:
            {
                const UInt32 pattern = static_cast<UInt32>(value) * 0x01010101u;
                std::memcpy(dst, &pattern, sizeof(pattern));
                return;
            }
            case 8:
            {
                const UInt64 pattern = static_cast<UInt64>(0x0101010101010101ull) *
                                       static_cast<UInt64>(value);
                std::memcpy(dst, &pattern, sizeof(pattern));
                return;
            }
            case 16: block(0); return;
            case 32: block(0); block(16); return;
            case 48: block(0); block(16); block(32); return;
            case 64: block(0); block(16); block(32); block(48); return;
            default: break;
            }
            if (bytes > 16)
            {
                SizeType offset = 0;
                while (offset + 16 <= bytes)
                {
                    block(offset);
                    offset += 16;
                }
                if (offset < bytes)
                {
                    block(bytes - 16);
                }
                return;
            }
            // 3 / 5~7 / 9~15：标量直到凑满 8 字节，再用 8 字节铺满尾部。
            SizeType offset = 0;
            while (offset < bytes && (bytes - offset) >= 8)
            {
                const UInt64 pattern = static_cast<UInt64>(0x0101010101010101ull) *
                                       static_cast<UInt64>(value);
                std::memcpy(dst + offset, &pattern, sizeof(pattern));
                offset += 8;
            }
            while (offset < bytes)
            {
                dst[offset] = value;
                ++offset;
            }
        }

#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
        /// <summary>AVX2 填充内核：32 字节存储循环 + 尾部重叠覆盖（仅由 FillBytes 分派调用）。</summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="value">要铺满的字节。</param>
        /// <param name="bytes">字节数，必须 ≥ 32。</param>
        ASL_AVX2_TARGET
        inline void FillBytesAvx2(void* destination, unsigned char value, SizeType bytes) noexcept
        {
            unsigned char* dst = static_cast<unsigned char*>(destination);
            const __m256i splat = _mm256_set1_epi8(static_cast<char>(value));
            SizeType offset = 0;
            while (offset + 32 <= bytes)
            {
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst + offset), splat);
                offset += 32;
            }
            if (offset < bytes)
            {
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst + bytes - 32), splat);
            }
        }
#endif

        /// <summary>字节填充统一入口：≤ 64 字节走内联 SSE2，≤ 2KB 走 AVX2（可用时），其余交给 CRT。</summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="value">要铺满的字节。</param>
        /// <param name="bytes">字节数。</param>
        /// <remarks>
        /// 大块填充交回 CRT 是有意的：<c>memset</c> 在超过二级缓存时会切到非临时存储，
        /// 自己写的循环反而更慢。中间区间（65B~2KB）CRT 的分档开销仍然可观，因此用 AVX2 的
        /// 32 字节存储循环补齐（<c>ASL_HAS_RUNTIME_AVX2</c> 时按 CPU 能力运行期分派）。
        /// </remarks>
        inline void FillBytes(void* destination, unsigned char value, SizeType bytes) noexcept
        {
            if (bytes <= 64)
            {
                FillSmallBytes(destination, value, bytes);
                return;
            }
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if (bytes <= 2048 && (ASL_HAS_AVX2 || ::ASL::Detail::RuntimeHasAvx2()))
            {
                FillBytesAvx2(destination, value, bytes);
                return;
            }
#endif
            std::memset(destination, static_cast<int>(value), bytes);
        }

        /// <summary>字节搬移统一入口（允许重叠）：小块走内联 SSE2，其余交给 CRT。</summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="source">源缓冲区。</param>
        /// <param name="bytes">字节数。</param>
        inline void MoveBytes(void* destination, const void* source, SizeType bytes) noexcept
        {
            unsigned char* dst = static_cast<unsigned char*>(destination);
            const unsigned char* src = static_cast<const unsigned char*>(source);
            // 只有两段**完全不相交**时才能用前向的块拷贝：块拷贝内部会先写头再读尾，
            // 一旦两段重叠（哪怕只重叠 1 字节），尾部读到的就已经是被头块写坏的数据。
            // 重叠情形（例如容器内部「原地前移/后移」）交给 memmove 保序处理。
            const bool disjoint = (dst + bytes <= src) || (src + bytes <= dst);
            if (bytes <= 64 && disjoint)
            {
                CopySmallBytes(destination, source, bytes);
                return;
            }
            std::memmove(destination, source, bytes);
        }
    }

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
                    Detail::FillBytes(static_cast<void*>(first), 0, count * sizeof(T));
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
                    Detail::FillBytes(static_cast<void*>(first),
                                  static_cast<unsigned char>(value), count);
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
                Detail::CopyBytes(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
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
                Detail::CopyBytes(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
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
                Detail::CopyBytes(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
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
                Detail::MoveBytes(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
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
                Detail::MoveBytes(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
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
                Detail::MoveBytes(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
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

// ---- 合并自 Memory/Arena.h ----
// ============================================================================
//  ASL/Memory/Arena.h
//  外部存储绑定的线性竞技场分配器：对齐指针 bump + 快照回退 + 零释放
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  解析器、批处理与编译器前端常需要在一次任务内分配大量小对象，任务结束
//  统一释放。通用堆分配逐次调用 malloc/free 不仅开销高，还会带碎片与异常
//  路径。本文件在调用方提供的一块连续缓冲上以指针对齐递增分配，支持
//  任意 2 的幂对齐、快照回退（Mark/Rewind）与整块重置，全程零额外分配。
// ============================================================================


#include <cstddef>
#include <cstdint>

namespace ASL::Memory
{
    /// <summary>绑定外部缓冲的线性（bump）竞技场分配器。</summary>
    class Arena final
    {
    public:
        /// <summary>构造未绑定存储的分配器。</summary>
        Arena() noexcept = default;

        /// <summary>绑定外部缓冲并重置偏移。</summary>
        /// <param name="buffer">可写连续内存起始地址。</param>
        /// <param name="size">缓冲字节数。</param>
        /// <returns>参数合法并绑定成功返回 true；空指针或零大小返回 false。</returns>
        [[nodiscard]] bool Bind(void* buffer, SizeType size) noexcept
        {
            if (buffer == nullptr || size == 0) { return false; }
            base_ = static_cast<UInt8*>(buffer);
            size_ = size;
            offset_ = 0;
            return true;
        }

        /// <summary>重置分配偏移到缓冲区起点（不释放或清零内存）。</summary>
        void Reset() noexcept { offset_ = 0; }

        /// <summary>返回当前分配标记，供 Rewind 回退。</summary>
        /// <returns>已使用的字节数。</returns>
        [[nodiscard]] SizeType Mark() const noexcept { return offset_; }

        /// <summary>回退到先前保存的标记。</summary>
        /// <param name="mark">Mark 返回值；大于当前偏移时忽略。</param>
        void Rewind(SizeType mark) noexcept
        {
            if (mark <= offset_) { offset_ = mark; }
        }

        /// <summary>已分配字节数（含对齐填充）。</summary>
        /// <returns>当前偏移。</returns>
        [[nodiscard]] SizeType Used() const noexcept { return offset_; }

        /// <summary>绑定缓冲的总容量。</summary>
        /// <returns>容量字节数；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return size_; }

        /// <summary>剩余可用字节数。</summary>
        /// <returns>Capacity() - Used()。</returns>
        [[nodiscard]] SizeType Remaining() const noexcept
        {
            return size_ - offset_;
        }

        /// <summary>按指定对齐分配一块内存。</summary>
        /// <param name="bytes">请求字节数。</param>
        /// <param name="alignment">对齐字节数，必须为 2 的幂。</param>
        /// <returns>对齐后的可写指针；未绑定、对齐非法或空间不足返回 nullptr（偏移不变）。</returns>
        [[nodiscard]] void* Allocate(SizeType bytes,
                                      SizeType alignment = alignof(std::max_align_t)) noexcept
        {
            if (base_ == nullptr || alignment == 0 ||
                (alignment & (alignment - 1)) != 0)
            {
                return nullptr;
            }
            const std::uintptr_t current =
                reinterpret_cast<std::uintptr_t>(base_ + offset_);
            const std::uintptr_t aligned =
                (current + (alignment - 1)) & ~(static_cast<std::uintptr_t>(alignment) - 1);
            const SizeType padding = static_cast<SizeType>(aligned - current);
            if (padding > size_ - offset_ || bytes > size_ - offset_ - padding)
            {
                return nullptr;
            }
            void* result = base_ + offset_ + padding;
            offset_ += padding + bytes;
            return result;
        }

        /// <summary>按类型对齐分配一个对象数组（不调用构造函数）。</summary>
        /// <typeparam name="T">元素类型。</typeparam>
        /// <param name="count">元素个数。</param>
        /// <returns>数组首指针；空间不足或溢出返回 nullptr。</returns>
        template <typename T>
        [[nodiscard]] T* AllocateArray(SizeType count) noexcept
        {
            if (count != 0 && sizeof(T) > static_cast<SizeType>(-1) / count)
            {
                return nullptr;
            }
            return static_cast<T*>(Allocate(sizeof(T) * count, alignof(T)));
        }

    private:
        UInt8* base_ = nullptr;
        SizeType size_ = 0;
        SizeType offset_ = 0;
    };
}  // namespace ASL::Memory

// ---- 合并自 Memory/BlockPool.h ----
// ============================================================================
//  ASL/Memory/BlockPool.h
//  固定大小块池：外部存储 + 块内嵌空闲链表 + O(1) 获取/归还
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  对象池与节点分配器在启动时一次切分固定大小块，运行期不再调用通用堆。
//  本文件把空闲块索引直接存放在空闲块自身的头部（memcpy 读写，无对齐
//  假设），以单链表头指针实现 O(1) Acquire/Release；外部存储归调用方所有，
//  池本身零动态分配，并校验归还指针确属本池且按块对齐。
// ============================================================================


#include <cstring>

namespace ASL::Memory
{
    /// <summary>固定块大小的零分配对象块池。</summary>
    class BlockPool final
    {
    public:
        /// <summary>构造未绑定的空块池。</summary>
        BlockPool() noexcept = default;

        /// <summary>绑定外部存储并初始化空闲链表。</summary>
        /// <param name="storage">外部字节数组。</param>
        /// <param name="blockSize">每块字节数，须不小于索引类型宽度（4 字节）。</param>
        /// <param name="blockCount">块个数。</param>
        /// <returns>参数合法并初始化成功返回 true；否则保持原状态返回 false。</returns>
        [[nodiscard]] bool Bind(UInt8* storage, SizeType blockSize,
                                 SizeType blockCount) noexcept
        {
            if (storage == nullptr || blockSize < sizeof(UInt32) || blockCount == 0)
            {
                return false;
            }
            storage_ = storage;
            blockSize_ = blockSize;
            blockCount_ = blockCount;
            freeHead_ = 0;
            available_ = blockCount;
            for (SizeType i = 0; i < blockCount; ++i)
            {
                const UInt32 next = (i + 1 < blockCount)
                                        ? static_cast<UInt32>(i + 1)
                                        : NoBlock;
                std::memcpy(storage_ + i * blockSize_, &next, sizeof(next));
            }
            return true;
        }

        /// <summary>重置池：所有块重新进入空闲链表（不要求先归还）。</summary>
        void Reset() noexcept
        {
            if (storage_ == nullptr) { return; }
            freeHead_ = 0;
            available_ = blockCount_;
            for (SizeType i = 0; i < blockCount_; ++i)
            {
                const UInt32 next = (i + 1 < blockCount_)
                                        ? static_cast<UInt32>(i + 1)
                                        : NoBlock;
                std::memcpy(storage_ + i * blockSize_, &next, sizeof(next));
            }
        }

        /// <summary>获取一个空闲块。</summary>
        /// <returns>块起始地址；池已耗尽或未绑定返回 nullptr。</returns>
        [[nodiscard]] void* Acquire() noexcept
        {
            if (storage_ == nullptr || freeHead_ == NoBlock) { return nullptr; }
            const UInt32 index = freeHead_;
            void* block = storage_ + static_cast<SizeType>(index) * blockSize_;
            UInt32 next = NoBlock;
            std::memcpy(&next, block, sizeof(next));
            freeHead_ = next;
            --available_;
            return block;
        }

        /// <summary>归还一个先前获取的块。</summary>
        /// <param name="block">块起始地址。</param>
        /// <returns>指针属于本池且按块对齐返回 true；否则返回 false 且池状态不变。</returns>
        [[nodiscard]] bool Release(void* block) noexcept
        {
            if (storage_ == nullptr || block == nullptr) { return false; }
            const UInt8* ptr = static_cast<const UInt8*>(block);
            if (ptr < storage_) { return false; }
            const SizeType offset = static_cast<SizeType>(ptr - storage_);
            if (offset >= blockSize_ * blockCount_ || (offset % blockSize_) != 0)
            {
                return false;
            }
            const SizeType index = offset / blockSize_;
            const UInt32 encoded = freeHead_;
            std::memcpy(static_cast<UInt8*>(block), &encoded, sizeof(encoded));
            freeHead_ = static_cast<UInt32>(index);
            ++available_;
            return true;
        }

        /// <summary>块容量（总块数）。</summary>
        /// <returns>Bind 提供的块个数；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return blockCount_; }

        /// <summary>当前空闲块个数。</summary>
        /// <returns>可再次获取的块数。</returns>
        [[nodiscard]] SizeType Available() const noexcept { return available_; }

        /// <summary>每块字节数。</summary>
        /// <returns>块大小；未绑定为 0。</returns>
        [[nodiscard]] SizeType BlockSize() const noexcept { return blockSize_; }

        /// <summary>是否已耗尽全部块。</summary>
        /// <returns>无空闲块返回 true。</returns>
        [[nodiscard]] bool IsExhausted() const noexcept
        {
            return storage_ != nullptr && freeHead_ == NoBlock;
        }

    private:
        static constexpr UInt32 NoBlock = 0xFFFFFFFFu;
        UInt8* storage_ = nullptr;
        SizeType blockSize_ = 0;
        SizeType blockCount_ = 0;
        UInt32 freeHead_ = NoBlock;
        SizeType available_ = 0;
    };
}  // namespace ASL::Memory

// ---- 合并自 Memory/FreeList.h ----
// ============================================================================
//  ASL/Memory/FreeList.h
//  定长块空闲链表：O(1) 分配/释放、越界校验与整池重置
// ============================================================================


#include <cstring>
#include "ArenaBitsPerfKernels.h"

namespace ASL::Memory
{
    /// <summary>定长块空闲链表分配器（状态保存于对象内，不动态分配）。</summary>
    class FreeList final
    {
    public:
        /// <summary>构造未初始化的分配器。</summary>
        FreeList() noexcept = default;

        /// <summary>初始化空闲链表并串联全部块。</summary>
        /// <param name="buffer">块缓冲区，容量至少 blockCount * blockSize。</param>
        /// <param name="blockCount">块数量。</param>
        /// <param name="blockSize">每块字节数，至少为 4。</param>
        /// <returns>参数合法且初始化成功返回 true。</returns>
        [[nodiscard]] bool Initialize(void* buffer, SizeType blockCount,
                                      SizeType blockSize) noexcept
        {
            buffer_ = nullptr;
            blockCount_ = 0;
            blockSize_ = 0;
            freeHead_ = 0xFFFFFFFFu;
            usedCount_ = 0;
            initialized_ = false;
            if (buffer == nullptr || blockCount == 0 || blockSize < sizeof(UInt32))
            {
                return false;
            }
            buffer_ = static_cast<UInt8*>(buffer);
            blockCount_ = blockCount;
            blockSize_ = blockSize;
            freeHead_ = 0;
            initialized_ = true;
            RebuildLinks();
            return true;
        }

        /// <summary>分配一个块。</summary>
        /// <returns>块首地址；未初始化或已满返回 nullptr。</returns>
        [[nodiscard]] void* Allocate() noexcept
        {
            if (!initialized_ || freeHead_ == 0xFFFFFFFFu) { return nullptr; }
            const UInt32 index = freeHead_;
            UInt32 next = 0xFFFFFFFFu;
            std::memcpy(&next, buffer_ + index * blockSize_, sizeof(next));
            freeHead_ = next;
            ++usedCount_;
            return buffer_ + index * blockSize_;
        }

        /// <summary>释放先前分配的块（LIFO 压回空闲链表）。</summary>
        /// <param name="block">Allocate 返回的指针。</param>
        /// <returns>指针属于本池且按块对齐时返回 true。</returns>
        [[nodiscard]] bool Release(void* block) noexcept
        {
            if (!initialized_ || block == nullptr) { return false; }
            UInt8* bytes = static_cast<UInt8*>(block);
            if (bytes < buffer_) { return false; }
            const SizeType offset = static_cast<SizeType>(bytes - buffer_);
            if (offset >= blockCount_ * blockSize_) { return false; }
            if (offset % blockSize_ != 0) { return false; }
            const UInt32 index = static_cast<UInt32>(offset / blockSize_);
            const UInt32 next = freeHead_;
            std::memcpy(buffer_ + index * blockSize_, &next, sizeof(next));
            freeHead_ = index;
            --usedCount_;
            return true;
        }

        /// <summary>重置为空闲状态（不写块内容，仅重建空闲链表）。</summary>
        void Clear() noexcept
        {
            if (!initialized_) { return; }
            freeHead_ = 0;
            usedCount_ = 0;
            RebuildLinks();
        }

        /// <summary>是否已初始化。</summary>
        /// <returns>已初始化返回 true。</returns>
        [[nodiscard]] bool IsInitialized() const noexcept { return initialized_; }

        /// <summary>总块数。</summary>
        /// <returns>块数量。</returns>
        [[nodiscard]] SizeType BlockCount() const noexcept { return blockCount_; }

        /// <summary>已使用块数。</summary>
        /// <returns>已分配块数量。</returns>
        [[nodiscard]] SizeType UsedCount() const noexcept { return usedCount_; }

        /// <summary>空闲块数。</summary>
        /// <returns>可分配块数量。</returns>
        [[nodiscard]] SizeType FreeCount() const noexcept
        {
            if (!initialized_) { return 0; }
            return blockCount_ - usedCount_;
        }

        /// <summary>单块字节数。</summary>
        /// <returns>块大小。</returns>
        [[nodiscard]] SizeType BlockSize() const noexcept { return blockSize_; }

    private:
        /// <summary>串联全部块为 0 -> 1 -> ... 的空闲链表。</summary>
        void RebuildLinks() noexcept
        {
            for (SizeType index = 0; index + 1 < blockCount_; ++index)
            {
                const UInt32 next = static_cast<UInt32>(index + 1);
                std::memcpy(buffer_ + index * blockSize_, &next, sizeof(next));
            }
            const UInt32 end = 0xFFFFFFFFu;
            std::memcpy(buffer_ + (blockCount_ - 1) * blockSize_, &end, sizeof(end));
        }

        UInt8* buffer_ = nullptr;
        SizeType blockCount_ = 0;
        SizeType blockSize_ = 0;
        UInt32 freeHead_ = 0xFFFFFFFFu;
        SizeType usedCount_ = 0;
        bool initialized_ = false;
    };
}  // namespace ASL::Memory
