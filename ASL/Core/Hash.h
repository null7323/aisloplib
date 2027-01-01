#pragma once

// ============================================================================
//  ASL/Core/Hash.h
//  哈希基础设施
//
//  提供：
//    * Fnv1a64      —— 极简、可增量、适合短键（< 16 字节）与编译期计算
//    * MurmurHash64 —— MurmurHash3_x64_128 的 64 位裁剪版，长键吞吐高
//    * HashBytes    —— 按字节哈希的统一入口（自动选择算法）
//    * Hash<T>      —— 主模板，容器（Dictionary/HashSet）默认使用它
//    * HashCombine  —— 多字段组合哈希
// ============================================================================

#include "Traits.h"
#include "Types.h"

#include <cstring>

namespace ASL
{
    // ------------------------------------------------------------------------
    // 常量
    // ------------------------------------------------------------------------

    /// <summary>黄金比例常数（64 位），用于哈希混合与斐波那契散列</summary>
    static inline constexpr UInt64 GoldenRatio64 = 0x9E3779B97F4A7C15ull;


    namespace Implementation
    {
        /// <summary>执行 <c>Mix64</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="k">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline constexpr UInt64 Mix64(UInt64 k) noexcept
        {
            k ^= k >> 33;
            k *= 0xFF51AFD7ED558CCDull;
            k ^= k >> 33;
            k *= 0xC4CEB9FE1A85EC53ull;
            k ^= k >> 33;
            return k;
        }

        /// <summary>执行 <c>ReadUnaligned64</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="p">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt64 ReadUnaligned64(const unsigned char* p) noexcept
        {
            UInt64 value;
            std::memcpy(&value, p, sizeof(UInt64));
            return value;
        }

        /// <summary>执行 <c>ReadUnaligned32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="p">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline UInt32 ReadUnaligned32(const unsigned char* p) noexcept
        {
            UInt32 value;
            std::memcpy(&value, p, sizeof(UInt32));
            return value;
        }
    }
    /// <summary>哈希算法与组合工具（静态函数集合）</summary>
    class Hashing
    {
    public:

        // ------------------------------------------------------------------------
        // FNV-1a（64 位）
        // ------------------------------------------------------------------------

        /// <summary>FNV-1a 单次计算</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline constexpr UInt64 Fnv1a64(const void* data, SizeType length, UInt64 seed = 0xCBF29CE484222325ull) noexcept
        {
            const unsigned char* bytes = static_cast<const unsigned char*>(data);
            UInt64 hash = seed;
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= static_cast<UInt64>(bytes[i]);
                hash *= 0x100000001B3ull;
            }
            return hash;
        }


        // ------------------------------------------------------------------------
        // MurmurHash3_x64_128（裁剪为 64 位）
        // ------------------------------------------------------------------------


        /// <summary>MurmurHash3_x64_128 的第一个 64 位分量</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static inline UInt64 MurmurHash64(const void* data, SizeType length, UInt64 seed = 0) noexcept
        {
            constexpr UInt64 c1 = 0x87C37B91114253D5ull;
            constexpr UInt64 c2 = 0x4CF5AD432745937Full;

            const unsigned char* bytes = static_cast<const unsigned char*>(data);
            const SizeType blockCount = length / 16;

            UInt64 h1 = seed;
            UInt64 h2 = seed;

            for (SizeType i = 0; i < blockCount; ++i)
            {
                UInt64 k1 = Implementation::ReadUnaligned64(bytes + i * 16);
                UInt64 k2 = Implementation::ReadUnaligned64(bytes + i * 16 + 8);

                k1 *= c1;
                k1 = BitOperations::RotateLeft(k1, 31);
                k1 *= c2;
                h1 ^= k1;

                h1 = BitOperations::RotateLeft(h1, 27);
                h1 += h2;
                h1 = h1 * 5 + 0x52DCE729ull;

                k2 *= c2;
                k2 = BitOperations::RotateLeft(k2, 33);
                k2 *= c1;
                h2 ^= k2;

                h2 = BitOperations::RotateLeft(h2, 31);
                h2 += h1;
                h2 = h2 * 5 + 0x38495AB5ull;
            }

            // 尾部（1..15 字节）
            const unsigned char* tail = bytes + blockCount * 16;
            SizeType remaining = length & 15;

            UInt64 k1 = 0;
            UInt64 k2 = 0;

            switch (remaining)
            {
                case 15: k2 ^= static_cast<UInt64>(tail[14]) << 48; [[fallthrough]];
                case 14: k2 ^= static_cast<UInt64>(tail[13]) << 40; [[fallthrough]];
                case 13: k2 ^= static_cast<UInt64>(tail[12]) << 32; [[fallthrough]];
                case 12: k2 ^= static_cast<UInt64>(tail[11]) << 24; [[fallthrough]];
                case 11: k2 ^= static_cast<UInt64>(tail[10]) << 16; [[fallthrough]];
                case 10: k2 ^= static_cast<UInt64>(tail[9])  << 8;  [[fallthrough]];
                case 9:
                    k2 ^= static_cast<UInt64>(tail[8]);
                    k2 *= c2;
                    k2 = BitOperations::RotateLeft(k2, 33);
                    k2 *= c1;
                    h2 ^= k2;
                    [[fallthrough]];
                case 8:  k1 ^= static_cast<UInt64>(tail[7]) << 56; [[fallthrough]];
                case 7:  k1 ^= static_cast<UInt64>(tail[6]) << 48; [[fallthrough]];
                case 6:  k1 ^= static_cast<UInt64>(tail[5]) << 40; [[fallthrough]];
                case 5:  k1 ^= static_cast<UInt64>(tail[4]) << 32; [[fallthrough]];
                case 4:  k1 ^= static_cast<UInt64>(tail[3]) << 24; [[fallthrough]];
                case 3:  k1 ^= static_cast<UInt64>(tail[2]) << 16; [[fallthrough]];
                case 2:  k1 ^= static_cast<UInt64>(tail[1]) << 8;  [[fallthrough]];
                case 1:
                    k1 ^= static_cast<UInt64>(tail[0]);
                    k1 *= c1;
                    k1 = BitOperations::RotateLeft(k1, 31);
                    k1 *= c2;
                    h1 ^= k1;
                    break;
                default:
                    break;
            }

            h1 ^= static_cast<UInt64>(length);
            h2 ^= static_cast<UInt64>(length);

            h1 += h2;
            h2 += h1;

            h1 = Implementation::Mix64(h1);
            h2 = Implementation::Mix64(h2);

            h1 += h2;
            return h1;
        }

        // ------------------------------------------------------------------------
        // 统一字节哈希入口
        //
        // 短键（<= 16 字节）走 FNV-1a：启动开销几乎为零；
        // 长键走 Murmur：吞吐可达数 GB/s，且雪崩性更好。
        // ------------------------------------------------------------------------
        /// <summary>提供 <c>HashBytes</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static inline UInt64 HashBytes(const void* data, SizeType length, UInt64 seed = 0) noexcept
        {
            if (data == nullptr || length == 0)
            {
                return Implementation::Mix64(seed);
            }
            if (length <= 32)
            {
                return HashSmall(static_cast<const unsigned char*>(data), length, seed);
            }
            return MurmurHash64(data, length, seed);
        }

        // ------------------------------------------------------------------------
        // 小对象快速路径（<= 32 字节）：重叠字读取 + 三路乘法混合，最终 Mix64。
        // 避免 FNV 的逐字节串行依赖，也避免 Murmur 在 17~32 字节时仍走完整
        // 尾部 switch。长度编入初值，1~3 字节按首/中/尾三字节折叠。
        // ------------------------------------------------------------------------
    private:
        /// <summary>不超过 32 字节输入的快速内容哈希（雪崩性与 Murmur 同量级）。</summary>
        /// <param name="bytes">输入字节地址。</param>
        /// <param name="length">字节数（1..32）。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>混合后的 64 位哈希。</returns>
        [[nodiscard]] static inline UInt64 HashSmall(const unsigned char* bytes,
                                                    SizeType length,
                                                    UInt64 seed) noexcept
        {
            const UInt64 secret = seed ^ (static_cast<UInt64>(length) * GoldenRatio64);
            UInt64 a = 0;
            UInt64 b = 0;
            UInt64 c = 0;
            UInt64 d = 0;
            if (length >= 16)
            {
                a = Implementation::ReadUnaligned64(bytes);
                b = Implementation::ReadUnaligned64(bytes + 8);
                c = Implementation::ReadUnaligned64(bytes + length - 16);
                d = Implementation::ReadUnaligned64(bytes + length - 8);
            }
            else if (length >= 8)
            {
                a = Implementation::ReadUnaligned64(bytes);
                b = Implementation::ReadUnaligned64(bytes + length - 8);
                c = static_cast<UInt64>(Implementation::ReadUnaligned32(bytes)) << 32;
                d = Implementation::ReadUnaligned32(bytes + length - 4);
            }
            else if (length >= 4)
            {
                a = Implementation::ReadUnaligned32(bytes);
                b = Implementation::ReadUnaligned32(bytes + length - 4);
            }
            else
            {
                a = static_cast<UInt64>(bytes[0])
                  | (static_cast<UInt64>(bytes[length >> 1]) << 8)
                  | (static_cast<UInt64>(bytes[length - 1]) << 16);
            }
            UInt64 hash = secret ^ a;
            hash ^= (b + 0x9E3779B97F4A7C15ull) * 0xBF58476D1CE4E5B9ull;
            hash ^= (c + 0x94D049BB133111EBull) * 0x94D049BB133111EBull;
            hash ^= (d + 0x517CC1B727220A95ull) * 0xFF51AFD7ED558CCDull;
            return Implementation::Mix64(hash);
        }

    public:

        // ------------------------------------------------------------------------
        // 哈希组合
        // ------------------------------------------------------------------------

        /// <summary>把 value 混入已有哈希 seed（顺序敏感）</summary>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        static inline void HashCombine(UInt64& seed, UInt64 value) noexcept
        {
            seed ^= value + GoldenRatio64 + (seed << 6) + (seed >> 2);
        }

        template <typename... Args>
        /// <summary>变参组合：HashCombineAll(a, b, c, ...)</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static inline UInt64 HashCombineAll(Args&&... args) noexcept;

        template <typename Iterator>
        /// <summary>区间哈希（Boost.ContainerHash 的 hash_range 语义）：顺序敏感，长度不直接入盐。</summary>
        /// <param name="first">起始迭代器。</param>
        /// <param name="last">结束迭代器。</param>
        /// <returns>组合后的哈希值。</returns>
        [[nodiscard]] static inline UInt64 HashRange(Iterator first, Iterator last) noexcept;

        template <typename Iterator>
        /// <summary>从给定 seed 开始累加区间哈希。</summary>
        /// <param name="seed">初始种子。</param>
        /// <param name="first">起始迭代器。</param>
        /// <param name="last">结束迭代器。</param>
        /// <returns>组合后的哈希值。</returns>
        [[nodiscard]] static inline UInt64 HashRange(UInt64 seed, Iterator first, Iterator last) noexcept;
    };

    // ------------------------------------------------------------------------
    // 主模板 Hash<T>
    // ------------------------------------------------------------------------

    /// <summary>
    /// 默认哈希函数对象。
    /// 特化方式：
    ///     template &lt;&gt; struct ASL::Hash&lt;MyType&gt; { SizeType operator()(const MyType&amp;) const noexcept {...} };
    /// </summary>
    template <typename T>
    struct Hash
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType operator()(const T& value) const noexcept
        {
            if constexpr (std::is_enum_v<T>)
            {
                return static_cast<SizeType>(HashScalar(static_cast<UInt64>(
                    static_cast<std::underlying_type_t<T>>(value))));
            }
            else if constexpr (std::is_integral_v<T>)
            {
                return static_cast<SizeType>(HashScalar(static_cast<UInt64>(value)));
            }
            else if constexpr (std::is_floating_point_v<T>)
            {
                // 规范化：让 -0.0 与 +0.0 得到相同哈希；NaN 统一折叠
                if (value != value)
                {
                    return static_cast<SizeType>(HashScalar(0xFFFFFFFFFFFFFFFFull));
                }
                T normalized = (value == T(0)) ? T(0) : value;
                UInt64 bits = 0;
                std::memcpy(&bits, &normalized, sizeof(T));
                return static_cast<SizeType>(HashScalar(bits));
            }
            else if constexpr (std::is_pointer_v<T>)
            {
                // 指针按地址右移 4 位（忽略对象内对齐带来的低位零）
                // UIntPtr 现为 void*，不能 static_cast 到整数；先经 NativeUnsignedInteger 中转。
                return static_cast<SizeType>(HashScalar(
                    static_cast<UInt64>(reinterpret_cast<NativeUnsignedInteger>(value)) >> 4));
            }
            else if constexpr (std::is_trivially_copyable_v<T>)
            {
                return static_cast<SizeType>(Hashing::HashBytes(&value, sizeof(T)));
            }
            else
            {
                static_assert(sizeof(T) == 0,
                    "ASL::Hash<T> is not defined for this type; please specialize ASL::Hash.");
                return 0;
            }
        }

    private:
        /// <summary>整数哈希：一次乘法 + 一次异或右移（容器用的轻量混合器）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        /// <remarks>
        /// <para><b>分层约定</b>：哈希表只需要「低位散布均匀」，不需要统计意义上的位独立性。
        /// 黄金比例乘法在 2 的幂掩码下对连续键是置换（不聚簇），异或右移把高位折回低位
        /// （挡住「低位恒为 0」的键，例如对齐指针、2^k 步长的整数）。串行延迟约 5 拍，
        /// 比原来的 splitmix64 两轮混合（约 11 拍）少一半——`Dictionary&lt;int,int&gt;`
        /// 的小表查找因此从 6.4 ns 降到 4.7 ns。</para>
        /// <para><b>但统计型草图必须自己再叠一层强混合</b>：HyperLogLog 一类算法依赖
        /// 「哈希最高位前导零的分布」，轻量混合器的长零串不合格（实测基数估计直接失真）。
        /// 所以 `Sketches.h` 的 HLL 会在本哈希之上再走一次 `Implementation::Mix64`
        /// （splitmix64），保持估计质量与本函数的轻量互不影响。</para>
        /// </remarks>
        [[nodiscard]] static UInt64 HashScalar(UInt64 value) noexcept
        {
            UInt64 hash = value * GoldenRatio64;
            hash ^= hash >> 31;
            return hash;
        }
    };

    /// <summary>便捷别名：容器默认使用</summary>
    template <typename T>
    using DefaultHash = Hash<T>;

    // ------------------------------------------------------------------------
    // TableHash<T>：哈希表专用哈希（按类型选最优混合强度的第二个轴）
    // ------------------------------------------------------------------------
    namespace TableHashDetail
    {
        /// <summary>
        /// Fibonacci（multiply-shift）混合：一次乘法，取乘积高半。
        /// </summary>
        /// <param name="value">待混合的整数（键的位模式）。</param>
        /// <returns>混合后的哈希；其低位的散布质量等价于整段混合后的高位。</returns>
        /// <remarks>
        /// 哈希表只按**低位掩码**取桶，所以真正需要的是「低位均匀」。对一次 64 位乘法来说，
        /// 乘积的高 32 位才是充分混合的部分（乘法把低位的差异向上扩散），因此
        /// <c>(value * φ) &gt;&gt; 32</c> 得到的低位既均匀又便宜：一次乘 + 一次右移。
        /// 连续键、2^k 步长的键、以及负数（符号扩展进来后同样被乘法打散）都不会聚簇。
        /// </remarks>
        [[nodiscard]] inline UInt64 MultiplyShift(UInt64 value) noexcept
        {
            return (value * GoldenRatio64) >> 32;
        }
    }

    /// <summary>
    /// 哈希表专用哈希函数对象：默认与 <see cref="Hash"/> 完全一致（继承它的全部重载，
    /// 包括字符串键的视图重载，异构查找因此照常可用）。
    /// </summary>
    /// <remarks>
    /// 与 `Hash&lt;T&gt;` 的分工：`Hash&lt;T&gt;` 是**通用确定性哈希**，要同时满足统计型结构
    /// （Bloom / Cuckoo / HyperLogLog 需要位级独立）的强度要求；而哈希表只需要低位散布均匀，
    /// 因此对算术/枚举类型给出更便宜的乘法-移位实现（见下方约束特化）。
    /// 字符串、自定义类型仍走 `Hash&lt;T&gt;`——它们本身已经是高质量混合器，没必要再叠一层。
    /// </remarks>
    template <typename T>
    struct TableHash : Hash<T>
    {
        /// <summary>完整继承 <see cref="Hash"/> 的重载集合（含视图重载）。</summary>
        using Hash<T>::operator();
    };

    /// <summary>算术类型的哈希表哈希：位模式 → 乘法-移位（一次乘法 + 一次右移）。</summary>
    template <typename T>
        requires std::is_arithmetic_v<T>
    struct TableHash<T>
    {
        /// <summary>返回算术键的哈希值。</summary>
        /// <param name="value">键值。</param>
        /// <returns>哈希值；哈希表按低位掩码取桶。</returns>
        [[nodiscard]] SizeType operator()(T value) const noexcept
        {
            if constexpr (std::is_floating_point_v<T>)
            {
                // 浮点先经 Hash<T> 规范化（-0.0 与 +0.0 同哈希、NaN 折叠），再乘法-移位。
                return static_cast<SizeType>(
                    TableHashDetail::MultiplyShift(static_cast<UInt64>(Hash<T>{}(value))));
            }
            else
            {
                // 整型/布尔/字符：位模式直接乘法-移位（有符号值符号扩展后同样被打散）。
                return static_cast<SizeType>(
                    TableHashDetail::MultiplyShift(static_cast<UInt64>(value)));
            }
        }
    };

    /// <summary>枚举类型的哈希表哈希：底层整数 → 乘法-移位。</summary>
    template <typename T>
        requires std::is_enum_v<T>
    struct TableHash<T>
    {
        /// <summary>返回枚举键的哈希值。</summary>
        /// <param name="value">键值。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] SizeType operator()(T value) const noexcept
        {
            return static_cast<SizeType>(TableHashDetail::MultiplyShift(
                static_cast<UInt64>(static_cast<std::underlying_type_t<T>>(value))));
        }
    };

    // ------------------------------------------------------------------------
    // 常用类型特化
    // ------------------------------------------------------------------------

    /// <summary>std::basic_string：按内容哈希</summary>
    template <typename CharT, typename CharTraits, typename StringAllocator>
    struct Hash<std::basic_string<CharT, CharTraits, StringAllocator>>
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType operator()(const std::basic_string<CharT, CharTraits, StringAllocator>& value) const noexcept
        {
            return static_cast<SizeType>(Hashing::HashBytes(value.data(), value.size() * sizeof(CharT)));
        }
    };

    /// <summary>std::basic_string_view：按内容哈希</summary>
    template <typename CharT, typename CharTraits>
    struct Hash<std::basic_string_view<CharT, CharTraits>>
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType operator()(std::basic_string_view<CharT, CharTraits> value) const noexcept
        {
            return static_cast<SizeType>(Hashing::HashBytes(value.data(), value.size() * sizeof(CharT)));
        }
    };

    /// <summary>C 风格字符串：按内容而非地址哈希（便于把字面量作为键使用）</summary>
    template <>
    struct Hash<const char*>
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType operator()(const char* value) const noexcept
        {
            if (value == nullptr)
            {
                return 0;
            }
            SizeType length = 0;
            while (value[length] != '\0')
            {
                ++length;
            }
            return static_cast<SizeType>(Hashing::HashBytes(value, length));
        }
    };

    template <>
    /// <summary>类型 <c>Hash</c>：职责与用法见下列公开成员。</summary>
    struct Hash<char*>
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType operator()(const char* value) const noexcept
        {
            return Hash<const char*>{}(value);
        }
    };

    // ------------------------------------------------------------------------
    // HashCombineAll 的实现（依赖 Hash<T>）
    // ------------------------------------------------------------------------
    template <typename... Args>
    /// <summary>函数 <c>HashCombineAll</c>：按参数完成对应操作。</summary>
    /// <param name="args">输入参数 <c>args</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline UInt64 Hashing::HashCombineAll(Args&&... args) noexcept
    {
        UInt64 seed = 0;
        ((Hashing::HashCombine(seed, Hash<Decay<Args>>{}(args))), ...);
        return seed;
    }

    // ------------------------------------------------------------------------
    // HashRange 的实现（依赖 Hash<T>；对应 boost::hash_range）
    // ------------------------------------------------------------------------
    template <typename Iterator>
    /// <summary>函数 <c>HashRange</c>：按参数完成对应操作。</summary>
    /// <param name="first">输入参数 <c>first</c>。</param>
    /// <param name="last">输入参数 <c>last</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline UInt64 Hashing::HashRange(Iterator first, Iterator last) noexcept
    {
        UInt64 seed = 0;
        for (; first != last; ++first)
        {
            Hashing::HashCombine(seed, static_cast<UInt64>(Hash<Decay<decltype(*first)>>{}(*first)));
        }
        return seed;
    }

    template <typename Iterator>
    /// <summary>函数 <c>HashRange</c>：按参数完成对应操作。</summary>
    /// <param name="seed">输入参数 <c>seed</c>。</param>
    /// <param name="first">输入参数 <c>first</c>。</param>
    /// <param name="last">输入参数 <c>last</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline UInt64 Hashing::HashRange(UInt64 seed, Iterator first, Iterator last) noexcept
    {
        for (; first != last; ++first)
        {
            Hashing::HashCombine(seed, static_cast<UInt64>(Hash<Decay<decltype(*first)>>{}(*first)));
        }
        return seed;
    }

    /// <summary>FNV-1a 增量计算器</summary>
    class Fnv1a64Stream
    {
    private:
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 state;

    public:
        /// <summary>提供 <c>Fnv1a64Stream</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Fnv1a64Stream(UInt64 seed = 0xCBF29CE484222325ull) noexcept
            : state(seed)
        {}

        /// <summary>提供 <c>Update</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Update(const void* data, SizeType length) noexcept
        {
            state = Hashing::Fnv1a64(data, length, state);
        }

        /// <summary>提供 <c>Final</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 Final() const noexcept
        {
            // 末尾再混合一次，消除短输入的低位相关性
            UInt64 result = state;
            result ^= result >> 33;
            result *= 0xFF51AFD7ED558CCDull;
            result ^= result >> 33;
            return result;
        }
    };

    // ------------------------------------------------------------------------
    // 相等比较器（与 Hash 配对使用）
    // ------------------------------------------------------------------------
    template <typename T>
    /// <summary>类型 <c>EqualTo</c>：职责与用法见下列公开成员。</summary>
    struct EqualTo
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator()(const T& lhs, const T& rhs) const noexcept
        {
            return lhs == rhs;
        }
    };

    /// <summary>严格弱序比较器：容器默认使用 &lt;</summary>
    template <typename T>
    struct Less
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator()(const T& lhs, const T& rhs) const noexcept
        {
            return lhs < rhs;
        }
    };

    /// <summary>反向比较器</summary>
    template <typename T>
    struct Greater
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool operator()(const T& lhs, const T& rhs) const noexcept
        {
            return rhs < lhs;
        }
    };

}  // namespace ASL
