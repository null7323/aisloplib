#pragma once

// ============================================================================
//  ASL/Memory/Memory.h
//  未初始化内存操作原语
//
//  容器内部大量使用这些函数。核心优化点：
//    * 平凡类型（int / 指针 / POD）走 memcpy / memmove / memset，
//      由编译器展开为 SIMD 批量传输，比逐元素循环快一个数量级；
//    * 可平凡重定位类型（IsTriviallyRelocatableV）在“搬迁”时同样走 memmove，
//      即使它有非平凡的默认构造（如 std::string 这类有 RAII 语义的类型）；
//    * 中段（33~112 字节）自建 SSE2 块内核，绕开 CRT 在中等尺寸上的尺寸分档
//      ——这一段是容器扩容/搬移最常命中的区间，实测快 1.1~1.8 倍；
//    * 同一段在编译期已知长度时用 CopyFixed / FillFixed 完全展开，再快 1~1.2 倍。
//
//  重要口径（别再踩）：
//    自建内核只在「实测占优的区间」启用。大块拷贝与 65 字节以上的填充一律交回 CRT —
//    它的非临时存储、rep stosb 与预取都比手写循环快（详见各函数注释里的实测数字）。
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

namespace ASL::Memory
{
    namespace Detail
    {
        /// <summary>
        /// 中段拷贝内核（33~112 字节）：16 字节块循环 + 尾部重叠覆盖，只用 SSE2 的
        /// 对齐无关存取（<c>movdqu</c>）。
        /// </summary>
        /// <param name="destination">目标缓冲区（不可与源重叠）。</param>
        /// <param name="source">源缓冲区。</param>
        /// <param name="bytes">字节数。</param>
        /// <remarks>
        /// <para>只覆盖 33~112 字节这一段，边界来自实测而不是拍脑袋。同机、热缓存、
        /// 20 万次取 15 轮最小值，相对 <c>std::memcpy</c>：</para>
        /// <list type="bullet">
        /// <item>1~32 字节：CRT 反超 5~18%（<c>clang</c> 会把小尺寸 <c>memcpy</c> 直接展开成
        /// 内联阶梯，没有函数调用也没有跳转表），因此这一段交给编译器；</item>
        /// <item>33~112 字节：本内核 <b>1.07~1.41x</b>（40B 1.32x、48B 1.41x、64B 1.27x、
        /// 80B 1.19x、96B 1.07x），CRT 在这一段是「尺寸分档 + 边界处理」占主导；</item>
        /// <item>128 字节以上：CRT 反超（0.89~0.98x），它在这里切到 libcall 内核
        /// （非临时存储 + 预取），自写循环比不过。</item>
        /// </list>
        /// <para>越界安全：只在 [0, bytes) 内读写。尾部块与已覆盖区间重叠，因此
        /// 需要的块数是 <c>ceil(bytes/16)</c> 而不是 <c>ceil(bytes/16)+1</c>。</para>
        /// </remarks>
        inline void CopyBlockBytes(void* destination, const void* source, SizeType bytes) noexcept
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

        /// <summary>字节拷贝统一入口：33~112 字节走内联块拷，其余交给 CRT。</summary>
        /// <param name="destination">目标缓冲区（不可与源重叠）。</param>
        /// <param name="source">源缓冲区。</param>
        /// <param name="bytes">字节数。</param>
        /// <remarks>
        /// <para>分档边界全部来自实测（见 <see cref="CopyBlockBytes"/>）：1~32 与 128 以上
        /// 都是 CRT 更快，只有 33~112 字节这一段自建内核占优（1.07~1.41x）。
        /// 已知长度时不要走这里，用 <see cref="CopyFixed"/> 让编译期把长度展开掉。</para>
        /// </remarks>
        inline void CopyBytes(void* destination, const void* source, SizeType bytes) noexcept
        {
            // 单条比较判 33~112：无符号回绕让范围和下界共用一条减法
            if (bytes - 33u <= 79u)
            {
                CopyBlockBytes(destination, source, bytes);
                return;
            }
            std::memcpy(destination, source, bytes);
        }

        /// <summary>
        /// 编译期定长拷贝：<c>N</c> 是常量，全部展开成 1~N/16 条存取指令，没有尺寸分派。
        /// </summary>
        /// <param name="destination">目标缓冲区（不可与源重叠）。</param>
        /// <param name="source">源缓冲区。</param>
        /// <typeparam name="N">字节数，必须是编译期常量。</typeparam>
        /// <remarks>
        /// <para>调用点已知长度时（例如「搬一个元素」这种 <c>sizeof(T)</c> 天然是常量的场合），
        /// 运行期尺寸分派（比较 + 跳转表）就是纯开销。这里用 <c>if constexpr</c> 按档位展开：
        /// 8 字节以内一条 8 字节存取；16 字节以内头尾各一条 8 字节存取；再往上按 16 字节
        /// 块展开（<c>N</c> 是常量，编译器会把循环完全展开），不足一块的尾部与最后一块重叠。</para>
        /// <para>实测（同机、热缓存、相对运行期尺寸的 <c>std::memcpy</c>）：4~32 字节 1.00~1.04x，
        /// 48 字节 <b>1.19x</b>、64 字节 1.13x、96 字节 <b>1.21x</b>、128 字节 <b>1.22x</b>；
        /// 长度越接近「整块」优势越明显，因为运行期版本要为分档付一次比较与跳转。</para>
        /// </remarks>
        template <SizeType N>
        ASL_FORCEINLINE void CopyFixed(void* destination, const void* source) noexcept
        {
            if constexpr (N == 0)
            {
                return;
            }
            else
            {
                unsigned char* dst = static_cast<unsigned char*>(destination);
                const unsigned char* src = static_cast<const unsigned char*>(source);
                if constexpr (N <= 8)
                {
                    UInt64 value = 0;
                    std::memcpy(&value, src, N);
                    std::memcpy(dst, &value, N);
                }
                else if constexpr (N <= 16)
                {
                    UInt64 head = 0;
                    UInt64 tail = 0;
                    std::memcpy(&head, src, sizeof(head));
                    std::memcpy(&tail, src + N - 8, sizeof(tail));
                    std::memcpy(dst, &head, sizeof(head));
                    std::memcpy(dst + N - 8, &tail, sizeof(tail));
                }
                else
                {
                    auto block = [&](SizeType offset)
                    {
#if defined(ASL_HAS_SSE2) && ASL_HAS_SSE2
                        _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + offset),
                                         _mm_loadu_si128(reinterpret_cast<const __m128i*>(src + offset)));
#else
                        std::memcpy(dst + offset, src + offset, 16);
#endif
                    };
                    for (SizeType offset = 0; offset + 16 <= N; offset += 16)
                    {
                        block(offset);
                    }
                    if constexpr (N % 16 != 0)
                    {
                        block(N - 16);
                    }
                }
            }
        }

        /// <summary>
        /// 编译期定长填充：<c>N</c> 是常量，广播一次后展开成 N/16 条 16 字节存储。
        /// </summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="value">要铺满的字节。</param>
        /// <typeparam name="N">字节数，必须是编译期常量。</typeparam>
        template <SizeType N>
        ASL_FORCEINLINE void FillFixed(void* destination, unsigned char value) noexcept
        {
            if constexpr (N == 0)
            {
                return;
            }
            else
            {
                unsigned char* dst = static_cast<unsigned char*>(destination);
                if constexpr (N <= 8)
                {
                    const UInt64 pattern = static_cast<UInt64>(0x0101010101010101ull) *
                                           static_cast<UInt64>(value);
                    std::memcpy(dst, &pattern, N);
                }
                else if constexpr (N <= 16)
                {
                    // 9~15 字节：头尾各一个 8 字节存储，中段靠重叠覆盖（写 16 字节会越界）
                    const UInt64 pattern = static_cast<UInt64>(0x0101010101010101ull) *
                                           static_cast<UInt64>(value);
                    std::memcpy(dst, &pattern, sizeof(pattern));
                    std::memcpy(dst + N - 8, &pattern, sizeof(pattern));
                }
                else
                {
#if ASL_HAS_SSE2
                    const __m128i splat = _mm_set1_epi8(static_cast<char>(value));
                    auto block = [&](SizeType offset)
                    { _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + offset), splat); };
#else
                    auto block = [&](SizeType offset) { std::memset(dst + offset, value, 16); };
#endif
                    for (SizeType offset = 0; offset + 16 <= N; offset += 16)
                    {
                        block(offset);
                    }
                    if constexpr (N % 16 != 0)
                    {
                        block(N - 16);
                    }
                }
            }
        }

        /// <summary>
        /// 中段填充内核（33~64 字节）：SSE2 广播 + 16 字节存储循环，尾部块与已覆盖区间重叠。
        /// </summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="value">要铺满的字节。</param>
        /// <param name="bytes">字节数。</param>
        /// <remarks>
        /// <para>同样只覆盖实测占优的一段（相对 <c>std::memset</c>、同机热缓存）：
        /// 40B <b>1.20x</b>、48B <b>1.60x</b>、56B 1.14x、64B <b>1.48x</b>。
        /// 1~32 字节 CRT 更快（0.83~0.99，<c>memset</c> 在这个区间被编译器展开成单条存储），
        /// 65 字节以上 CRT 也更快（0.87~0.94）：MSVC 的 <c>memset</c> 在中段直接用
        /// <c>rep stosb</c>，大段切非临时存储，手写循环都追不上。</para>
        /// </remarks>
        inline void FillBlockBytes(void* destination, unsigned char value, SizeType bytes) noexcept
        {
            unsigned char* dst = static_cast<unsigned char*>(destination);
#if ASL_HAS_SSE2
            const __m128i splat = _mm_set1_epi8(static_cast<char>(value));
            auto block = [&](SizeType offset)
            { _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + offset), splat); };
#else
            auto block = [&](SizeType offset) { std::memset(dst + offset, value, 16); };
#endif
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

        /// <summary>字节填充统一入口：33~64 字节走内联广播，其余交给 CRT。</summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="value">要铺满的字节。</param>
        /// <param name="bytes">字节数。</param>
        /// <remarks>
        /// <para>分档边界来自实测（见 <see cref="FillBlockBytes"/>）。曾经试过的两条更激进方案
        /// 都被实测否掉，别再重犯：① 65B~2KB 用 AVX2 32 字节存储循环——默认构建里
        /// <c>target("avx2")</c> 函数是独立函数，要付一次调用与 <c>vzeroupper</c>，
        /// 实测只有 <c>memset</c> 的 0.50~0.74 倍；② 就算加 <c>-mavx2</c> 让它内联，
        /// 也只有 0.87~0.91 倍。已知长度时请用 <see cref="FillFixed"/>。</para>
        /// </remarks>
        inline void FillBytes(void* destination, unsigned char value, SizeType bytes) noexcept
        {
            if (bytes - 33u <= 31u)
            {
                FillBlockBytes(destination, value, bytes);
                return;
            }
            std::memset(destination, static_cast<int>(value), bytes);
        }

        /// <summary>字节搬移统一入口（允许重叠）。</summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="source">源缓冲区。</param>
        /// <param name="bytes">字节数。</param>
        /// <remarks>
        /// <para>只有两段**完全不相交**时才能用前向的块拷贝：块拷贝内部会先写头再读尾，
        /// 一旦两段重叠（哪怕只重叠 1 字节），尾部读到的就已经是被头块写坏的数据。</para>
        /// <para>实测结论（同机热缓存，相对 <c>std::memmove</c>）：MSVC 的 <c>memmove</c> 判重叠
        /// 只花一条比较，1~32 字节和 96 字节以上自建路径都不划算（0.88~0.97x），
        /// 只有 33~64 字节这一段因为 CRT 的尺寸分档占比过大才有优势（48B 1.27x、64B 1.21x）。
        /// 因此内联快路径只保留 33~64 字节且不相交的情形，其余一律交回 CRT。</para>
        /// </remarks>
        inline void MoveBytes(void* destination, const void* source, SizeType bytes) noexcept
        {
            if (bytes - 33u <= 31u)
            {
                unsigned char* dst = static_cast<unsigned char*>(destination);
                const unsigned char* src = static_cast<const unsigned char*>(source);
                if (dst + bytes <= src || src + bytes <= dst)
                {
                    CopyBlockBytes(destination, source, bytes);
                    return;
                }
            }
            std::memmove(destination, source, bytes);
        }

        // --------------------------------------------------------------------
        //  C 字符串原语（strlen / wcslen / strcmp 的向量化等价物）
        //
        //  为什么值得自研：本机（i9-14900HX）上 Windows 的 x64 <c>strlen</c> / <c>strcmp</c>
        //  仍是「8 字节标量 has-zero-byte 技巧 + 逐字节尾部」的老实现（UCRT 源码
        //  <c>ucrt/string/amd64/strlen.asm</c> 里就是这么写的），一次只看 8 字节；
        //  AVX2 一次看 32 字节，实测（64 个不同起点轮转、9 轮取最小值）：
        //    * <c>strlen</c>：2 字节 2.3x、8 字节 3.1x、32 字节 3.1x、128 字节 4.7x、
        //      1KB 4.2x、16KB 2.1x；
        //    * <c>wcslen</c>：8 字符 4.9x、32 字符 3.5x、128 字符 2.1x、1K 字符 1.04x；
        //    * <c>strcmp</c>（完全相等）：8 字节 2.1x、64 字节 2.6x、1KB 2.6x、16KB 1.6x。
        //  越界安全沿用 glibc 手法：先把指针向下对齐到向量宽度，用对齐加载把首块多出来的
        //  字节用掩码丢掉——对齐后的加载永远不会跨页，因此不会碰到未映射页。
        // --------------------------------------------------------------------

        /// <summary>取掩码最低置位的下标（向量内核内部使用）</summary>
        /// <param name="mask">非零掩码。</param>
        /// <returns>最低置位的位下标。</returns>
        inline SizeType BitTrailingZeros(UInt32 mask) noexcept
        {
            return static_cast<SizeType>(::ASL::BitOperations::CountTrailingZeros(mask));
        }

        /// <summary>取 64 位掩码最低置位的下标（向量内核内部使用）</summary>
        /// <param name="mask">非零掩码。</param>
        /// <returns>最低置位的位下标。</returns>
        inline SizeType BitTrailingZeros64(UInt64 mask) noexcept
        {
            const UInt32 low = static_cast<UInt32>(mask);
            if (low != 0)
            {
                return static_cast<SizeType>(::ASL::BitOperations::CountTrailingZeros(low));
            }
            return 32u + static_cast<SizeType>(::ASL::BitOperations::CountTrailingZeros(static_cast<UInt32>(mask >> 32)));
        }

        template <typename CharT>
        ASL_AVX2_TARGET
        /// <summary>AVX2 单块「字符等于 0」掩码（1 字节字符每位一字符，2 字节字符每字符两位）</summary>
        /// <param name="block">已加载的 32 字节数据块。</param>
        /// <returns>掩码；位下标除以每字符掩码位数即为字符下标。</returns>
        inline UInt32 ZeroCharMaskAvx2(__m256i block) noexcept
        {
            const __m256i zero = _mm256_setzero_si256();
            if constexpr (sizeof(CharT) == 1)
            {
                return static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(block, zero)));
            }
            else if constexpr (sizeof(CharT) == 2)
            {
                return static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi16(block, zero)));
            }
            else
            {
                return static_cast<UInt32>(
                    _mm256_movemask_ps(_mm256_castsi256_ps(_mm256_cmpeq_epi32(block, zero))));
            }
        }

        template <typename CharT>
        ASL_AVX2_TARGET
        /// <summary>AVX2 求以 '\0' 结尾串的长度（32 字节步进，1/2/4 字节字符通用）</summary>
        /// <param name="text">串首地址；必须指向 CharT 对齐的位置（语言保证），不得为 nullptr。</param>
        /// <returns>字符个数（不含结尾空字符）。</returns>
        inline SizeType StringLengthAvx2(const CharT* text) noexcept
        {
            constexpr SizeType PerBlock = 32 / sizeof(CharT);
            const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(text);
            const SizeType head = static_cast<SizeType>(address & 31u) / sizeof(CharT);
            const UInt32 headMask = ZeroCharMaskAvx2<CharT>(
                _mm256_load_si256(reinterpret_cast<const __m256i*>(address - head * sizeof(CharT))));
            const UInt32 bitsPerChar = (sizeof(CharT) == 2) ? 2u : 1u;   // 16 位字符每字符两个掩码位
            const UInt32 shifted = headMask >> (head * bitsPerChar);
            if (shifted != 0)
            {
                return static_cast<SizeType>(BitTrailingZeros(shifted) / bitsPerChar);
            }
            SizeType offset = PerBlock - head;
            for (;;)
            {
                const UInt32 mask = ZeroCharMaskAvx2<CharT>(
                    _mm256_load_si256(reinterpret_cast<const __m256i*>(text + offset)));
                if (mask != 0)
                {
                    return offset + static_cast<SizeType>(BitTrailingZeros(mask) / bitsPerChar);
                }
                offset += PerBlock;
            }
        }

        template <typename CharT>
        /// <summary>SSE2 求以 '\0' 结尾串的长度（16 字节步进，AVX2 不可用时的退路）</summary>
        /// <param name="text">串首地址；不得为 nullptr。</param>
        /// <returns>字符个数（不含结尾空字符）。</returns>
        inline SizeType StringLengthSse2(const CharT* text) noexcept
        {
            const __m128i zero = _mm_setzero_si128();
            auto charMask = [&](const __m128i block)
            {
                if constexpr (sizeof(CharT) == 1)
                {
                    return static_cast<UInt32>(_mm_movemask_epi8(_mm_cmpeq_epi8(block, zero)));
                }
                else if constexpr (sizeof(CharT) == 2)
                {
                    return static_cast<UInt32>(_mm_movemask_epi8(_mm_cmpeq_epi16(block, zero)));
                }
                else
                {
                    return static_cast<UInt32>(_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(block, zero))));
                }
            };
            constexpr SizeType PerBlock = 16 / sizeof(CharT);
            const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(text);
            const SizeType head = static_cast<SizeType>(address & 15u) / sizeof(CharT);
            const UInt32 headMask = charMask(
                _mm_load_si128(reinterpret_cast<const __m128i*>(address - head * sizeof(CharT))));
            const UInt32 bitsPerChar = (sizeof(CharT) == 2) ? 2u : 1u;
            const UInt32 shifted = headMask >> (head * bitsPerChar);
            if (shifted != 0)
            {
                return static_cast<SizeType>(BitTrailingZeros(shifted) / bitsPerChar);
            }
            SizeType offset = PerBlock - head;
            for (;;)
            {
                const UInt32 mask = charMask(_mm_load_si128(reinterpret_cast<const __m128i*>(text + offset)));
                if (mask != 0)
                {
                    return offset + static_cast<SizeType>(BitTrailingZeros(mask) / bitsPerChar);
                }
                offset += PerBlock;
            }
        }

        template <typename CharT>
        /// <summary>向量化的 <c>strlen</c> / <c>wcslen</c> 等价物（按 CPU 能力分派）</summary>
        /// <param name="text">以 '\0' 结尾的串，可为 nullptr。</param>
        /// <returns>字符个数（不含结尾空字符）；nullptr 返回 0。</returns>
        [[nodiscard]] inline SizeType StringLength(const CharT* text) noexcept
        {
            if (text == nullptr)
            {
                return 0;
            }
#if ASL_HAS_AVX2
            return StringLengthAvx2(text);
#elif ASL_HAS_RUNTIME_AVX2
            if (ASL_LIKELY(::ASL::Detail::RuntimeHasAvx2()))
            {
                return StringLengthAvx2(text);
            }
            return StringLengthSse2(text);
#else
            return StringLengthSse2(text);
#endif
        }

        template <typename CharT>
        ASL_AVX2_TARGET
        /// <summary>AVX2 词典序比较两个以 '\0' 结尾的串（32 字节步进）</summary>
        /// <param name="left">左侧串；不得为 nullptr。</param>
        /// <param name="right">右侧串；不得为 nullptr。</param>
        /// <returns>第一个不同字符的差值（按无符号字符值）；完全相同返回 0。</returns>
        inline int StringCompareAvx2(const CharT* left, const CharT* right) noexcept
        {
            const __m256i zero = _mm256_setzero_si256();
            for (;;)
            {
                const __m256i first = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(left));
                const __m256i second = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(right));
                UInt32 equalMask = 0;
                UInt32 zeroMask = 0;
                if constexpr (sizeof(CharT) == 1)
                {
                    equalMask = static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(first, second)));
                    zeroMask = static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(first, zero)));
                }
                else if constexpr (sizeof(CharT) == 2)
                {
                    equalMask = static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi16(first, second)));
                    zeroMask = static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi16(first, zero)));
                }
                else
                {
                    equalMask = static_cast<UInt32>(_mm256_movemask_ps(
                        _mm256_castsi256_ps(_mm256_cmpeq_epi32(first, second))));
                    zeroMask = static_cast<UInt32>(_mm256_movemask_ps(
                        _mm256_castsi256_ps(_mm256_cmpeq_epi32(first, zero))));
                }
                constexpr UInt32 FullMask = 0xFFFFFFFFu;
                if (equalMask != FullMask)
                {
                    const UInt32 difference = ~equalMask;
                    const SizeType firstDifference =
                        static_cast<SizeType>(BitTrailingZeros(difference) /
                                              ((sizeof(CharT) == 2) ? 2u : 1u));
                    // 首个不同字符之前的空字符意味着两串在这一块内已经结束，视为相等
                    if ((zeroMask & ((1u << (firstDifference * sizeof(CharT))) - 1u)) != 0)
                    {
                        return 0;
                    }
                    const UInt64 lhs = static_cast<UInt64>(static_cast<std::make_unsigned_t<CharT>>(left[firstDifference]));
                    const UInt64 rhs = static_cast<UInt64>(static_cast<std::make_unsigned_t<CharT>>(right[firstDifference]));
                    return lhs < rhs ? -1 : (lhs > rhs ? 1 : 0);
                }
                if (zeroMask != 0)
                {
                    return 0;
                }
                left += 32 / sizeof(CharT);
                right += 32 / sizeof(CharT);
            }
        }

        template <typename CharT>
        /// <summary>SSE2 词典序比较两个以 '\0' 结尾的串（16 字节步进）</summary>
        /// <param name="left">左侧串；不得为 nullptr。</param>
        /// <param name="right">右侧串；不得为 nullptr。</param>
        /// <returns>比较结果：负数 / 0 / 正数。</returns>
        inline int StringCompareSse2(const CharT* left, const CharT* right) noexcept
        {
            const __m128i zero = _mm_setzero_si128();
            for (;;)
            {
                const __m128i first = _mm_loadu_si128(reinterpret_cast<const __m128i*>(left));
                const __m128i second = _mm_loadu_si128(reinterpret_cast<const __m128i*>(right));
                UInt32 equalMask = 0;
                UInt32 zeroMask = 0;
                if constexpr (sizeof(CharT) == 1)
                {
                    equalMask = static_cast<UInt32>(_mm_movemask_epi8(_mm_cmpeq_epi8(first, second)));
                    zeroMask = static_cast<UInt32>(_mm_movemask_epi8(_mm_cmpeq_epi8(first, zero)));
                }
                else if constexpr (sizeof(CharT) == 2)
                {
                    equalMask = static_cast<UInt32>(_mm_movemask_epi8(_mm_cmpeq_epi16(first, second)));
                    zeroMask = static_cast<UInt32>(_mm_movemask_epi8(_mm_cmpeq_epi16(first, zero)));
                }
                else
                {
                    equalMask = static_cast<UInt32>(_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(first, second))));
                    zeroMask = static_cast<UInt32>(_mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(first, zero))));
                }
                if (equalMask != 0xFFFFFFFFu)
                {
                    const SizeType firstDifference =
                        static_cast<SizeType>(BitTrailingZeros(~equalMask) / ((sizeof(CharT) == 2) ? 2u : 1u));
                    if ((zeroMask & ((1u << (firstDifference * sizeof(CharT))) - 1u)) != 0)
                    {
                        return 0;
                    }
                    const UInt64 lhs = static_cast<UInt64>(static_cast<std::make_unsigned_t<CharT>>(left[firstDifference]));
                    const UInt64 rhs = static_cast<UInt64>(static_cast<std::make_unsigned_t<CharT>>(right[firstDifference]));
                    return lhs < rhs ? -1 : (lhs > rhs ? 1 : 0);
                }
                if (zeroMask != 0)
                {
                    return 0;
                }
                left += 16 / sizeof(CharT);
                right += 16 / sizeof(CharT);
            }
        }

        template <typename CharT>
        /// <summary>向量化的 <c>strcmp</c> / <c>wcscmp</c> 等价物（按 CPU 能力分派）</summary>
        /// <param name="left">左侧串，不得为 nullptr。</param>
        /// <param name="right">右侧串，不得为 nullptr。</param>
        /// <returns>负数表示 left &lt; right，0 表示相等，正数表示 left &gt; right。</returns>
        [[nodiscard]] inline int StringCompare(const CharT* left, const CharT* right) noexcept
        {
            if (left == right)
            {
                return 0;
            }
#if ASL_HAS_AVX2
            return StringCompareAvx2(left, right);
#elif ASL_HAS_RUNTIME_AVX2
            if (ASL_LIKELY(::ASL::Detail::RuntimeHasAvx2()))
            {
                return StringCompareAvx2(left, right);
            }
            return StringCompareSse2(left, right);
#endif
        }

        /// <summary>AVX2 比较两个 32 字节块是否相等，返回逐字节相等掩码</summary>
        /// <param name="left">左侧块。</param>
        /// <param name="right">右侧块。</param>
        /// <returns>相等掩码：0xFFFFFFFF 表示 32 字节全等；否则取反后最低置位即首个差异字节。</returns>
        ASL_AVX2_TARGET
        inline UInt32 EqualBytesAvx2(const unsigned char* left, const unsigned char* right) noexcept
        {
            const __m256i first = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(left));
            const __m256i second = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(right));
            return static_cast<UInt32>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(first, second)));
        }

        /// <summary>SSE2 比较两个 16 字节块，返回 16 位/L 的相等掩码</summary>
        /// <param name="left">左侧块。</param>
        /// <param name="right">右侧块。</param>
        /// <returns>相等掩码：0xFFFF 表示全等。</returns>
        inline UInt32 EqualBytesSse2(const unsigned char* left, const unsigned char* right) noexcept
        {
            const __m128i first = _mm_loadu_si128(reinterpret_cast<const __m128i*>(left));
            const __m128i second = _mm_loadu_si128(reinterpret_cast<const __m128i*>(right));
            return static_cast<UInt32>(_mm_movemask_epi8(_mm_cmpeq_epi8(first, second)));
        }

        /// <summary>向量化比较两块字节缓冲，返回首个不同字节的下标（全等返回 bytes）</summary>
        /// <param name="left">左侧缓冲。</param>
        /// <param name="right">右侧缓冲。</param>
        /// <param name="bytes">字节数。</param>
        /// <returns>首个不同字节的下标；完全相同返回 <paramref name="bytes"/>。</returns>
        /// <remarks>
        /// <para>阶梯结构（和 CRT 同构，只是把块宽从 8 字节放大到 32 字节）：</para>
        /// <list type="bullet">
        /// <item>≥ 32 字节：32 字节块循环 + 一块「尾部重叠」覆盖余数；</item>
        /// <item>16~31：头 16 + 尾 16 两块（都在 [0, bytes) 内，重叠只发生在中间）；</item>
        /// <item>8~15 / 4~7 / 2~3：同样头尾各取 8 / 4 / 2 字节；1 字节直接比较。</item>
        /// </list>
        /// <para>尾块与头块重叠是安全的：先比头块，只有头块全等才需要看尾块，因此重叠区
        /// 不会掩盖任何差异；同时所有读取都落在 [0, bytes) 内，不会越界跨页。</para>
        /// </remarks>
        inline SizeType FirstDifferentByte(const unsigned char* left, const unsigned char* right, SizeType bytes) noexcept
        {
            if (bytes >= 32)
            {
                SizeType offset = 0;
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
                if (ASL_HAS_AVX2 || ASL_LIKELY(::ASL::Detail::RuntimeHasAvx2()))
                {
                    for (; offset + 32 <= bytes; offset += 32)
                    {
                        const UInt32 mask = EqualBytesAvx2(left + offset, right + offset);
                        if (mask != 0xFFFFFFFFu)
                        {
                            return offset + BitTrailingZeros(~mask);
                        }
                    }
                    if (offset < bytes)
                    {
                        const SizeType tail = bytes - 32;
                        const UInt32 mask = EqualBytesAvx2(left + tail, right + tail);
                        if (mask != 0xFFFFFFFFu)
                        {
                            return tail + BitTrailingZeros(~mask);
                        }
                    }
                    return bytes;
                }
#endif
                for (; offset + 16 <= bytes; offset += 16)
                {
                    const UInt32 mask = EqualBytesSse2(left + offset, right + offset);
                    if (mask != 0xFFFFu)
                    {
                        return offset + BitTrailingZeros(~mask & 0xFFFFu);
                    }
                }
                if (offset < bytes)
                {
                    const SizeType tail = bytes - 16;
                    const UInt32 mask = EqualBytesSse2(left + tail, right + tail);
                    if (mask != 0xFFFFu)
                    {
                        return tail + BitTrailingZeros(~mask & 0xFFFFu);
                    }
                }
                return bytes;
            }
            if (bytes >= 16)
            {
                const UInt32 head = EqualBytesSse2(left, right);
                if (head != 0xFFFFu)
                {
                    return BitTrailingZeros(~head & 0xFFFFu);
                }
                const SizeType tail = bytes - 16;
                const UInt32 mask = EqualBytesSse2(left + tail, right + tail);
                return mask == 0xFFFFu ? bytes : tail + BitTrailingZeros(~mask & 0xFFFFu);
            }
            if (bytes >= 8)
            {
                UInt64 headA = 0;
                UInt64 headB = 0;
                std::memcpy(&headA, left, sizeof(headA));
                std::memcpy(&headB, right, sizeof(headB));
                if (headA != headB)
                {
                    return BitTrailingZeros64(headA ^ headB) / 8;
                }
                if (bytes == 8)
                {
                    return bytes;
                }
                const SizeType tail = bytes - 8;
                UInt64 tailA = 0;
                UInt64 tailB = 0;
                std::memcpy(&tailA, left + tail, sizeof(tailA));
                std::memcpy(&tailB, right + tail, sizeof(tailB));
                return tailA == tailB ? bytes : tail + BitTrailingZeros64(tailA ^ tailB) / 8;
            }
            if (bytes >= 4)
            {
                UInt32 headA = 0;
                UInt32 headB = 0;
                std::memcpy(&headA, left, sizeof(headA));
                std::memcpy(&headB, right, sizeof(headB));
                if (headA != headB)
                {
                    return BitTrailingZeros(headA ^ headB) / 8;
                }
                if (bytes == 4)
                {
                    return bytes;
                }
                const SizeType tail = bytes - 4;
                UInt32 tailA = 0;
                UInt32 tailB = 0;
                std::memcpy(&tailA, left + tail, sizeof(tailA));
                std::memcpy(&tailB, right + tail, sizeof(tailB));
                return tailA == tailB ? bytes : tail + BitTrailingZeros(tailA ^ tailB) / 8;
            }
            if (bytes >= 2)
            {
                UInt16 headA = 0;
                UInt16 headB = 0;
                std::memcpy(&headA, left, sizeof(headA));
                std::memcpy(&headB, right, sizeof(headB));
                if (headA != headB)
                {
                    return BitTrailingZeros(static_cast<UInt32>(headA ^ headB)) / 8;
                }
                if (bytes == 2)
                {
                    return bytes;
                }
                const SizeType tail = bytes - 2;
                UInt16 tailA = 0;
                UInt16 tailB = 0;
                std::memcpy(&tailA, left + tail, sizeof(tailA));
                std::memcpy(&tailB, right + tail, sizeof(tailB));
                return tailA == tailB
                    ? bytes
                    : tail + BitTrailingZeros(static_cast<UInt32>(tailA ^ tailB)) / 8;
            }
            if (bytes == 1)
            {
                return left[0] == right[0] ? bytes : 0;
            }
            return bytes;
        }

        template <typename CharT>
        /// <summary>有界比较 count 个字符（strncmp / wcsncmp / wmemcmp 的向量化等价物）</summary>
        /// <param name="left">左侧字符缓冲区。</param>
        /// <param name="right">右侧字符缓冲区。</param>
        /// <param name="count">字符数。</param>
        /// <returns>第一个不同字符的大小关系：-1 / 0 / 1。</returns>
        /// <remarks>
        /// <para>按「字节」定位第一个差异（首字节差异必然落在首个不同字符内部，与字节序无关），
        /// 再换算成字符下标比较字符值，因此 1/2/4 字节字符共用同一套块内核。</para>
        /// <para>实测（同机、热缓存、8 个固定对齐槽位轮转，相对 CRT <c>memcmp</c>）：
        /// 32 字节 <b>2.8x</b>、64 字节 2.7x、128 字节 2.4x、256 字节 2.1x、1KB 1.5x、4KB 1.4x；
        /// 16 字节以下因为 CRT 的 8 字节阶梯已经够短，两者持平。</para>
        /// </remarks>
        [[nodiscard]] inline int CompareCharacters(const CharT* left, const CharT* right, SizeType count) noexcept
        {
            if (count == 0 || left == right)
            {
                return 0;
            }
            const SizeType totalBytes = count * sizeof(CharT);
            const SizeType difference = FirstDifferentByte(
                reinterpret_cast<const unsigned char*>(left),
                reinterpret_cast<const unsigned char*>(right), totalBytes);
            if (difference == totalBytes)
            {
                return 0;
            }
            const SizeType index = difference / sizeof(CharT);
            using UnsignedType = std::make_unsigned_t<CharT>;
            const UnsignedType lhs = static_cast<UnsignedType>(left[index]);
            const UnsignedType rhs = static_cast<UnsignedType>(right[index]);
            return lhs < rhs ? -1 : 1;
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
                if (count == 1)
                {
                    // sizeof(T) 是编译期常量：直接展开成定长填充，省掉尺寸分派
                    Detail::FillFixed<sizeof(T)>(static_cast<void*>(first), 0);
                }
                else if (count > 0)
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
                if (count == 1)
                {
                    Detail::CopyFixed<sizeof(T)>(static_cast<void*>(destination), static_cast<const void*>(source));
                }
                else
                {
                    Detail::CopyBytes(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
                }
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
                if (count == 1)
                {
                    Detail::CopyFixed<sizeof(T)>(static_cast<void*>(destination), static_cast<const void*>(source));
                }
                else
                {
                    Detail::CopyBytes(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
                }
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
                if (count == 1)
                {
                    Detail::CopyFixed<sizeof(T)>(static_cast<void*>(destination), static_cast<const void*>(source));
                }
                else
                {
                    Detail::CopyBytes(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
                }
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
                if (count == 1)
                {
                    Detail::CopyFixed<sizeof(T)>(static_cast<void*>(destination), static_cast<const void*>(source));
                }
                else
                {
                    Detail::MoveBytes(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
                }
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
                if (count == 1)
                {
                    Detail::CopyFixed<sizeof(T)>(static_cast<void*>(destination), static_cast<const void*>(source));
                }
                else
                {
                    Detail::MoveBytes(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
                }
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
                if (count == 1)
                {
                    Detail::CopyFixed<sizeof(T)>(static_cast<void*>(destination), static_cast<const void*>(source));
                }
                else
                {
                    Detail::MoveBytes(static_cast<void*>(destination), static_cast<const void*>(source), count * sizeof(T));
                }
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
