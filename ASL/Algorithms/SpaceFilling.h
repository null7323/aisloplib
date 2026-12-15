#pragma once

// ============================================================================
//  ASL/Algorithms/SpaceFilling.h
//  空间填充曲线与位编码：GrayCode / ZOrderMorton / MortonCode / HilbertCurve
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  格雷码、Morton/Z-order、Hilbert 曲线解决同一类问题：把多维坐标压成一维键且保持局部性。
//  四者都要做位交错/位重排，且都以「位宽固定、无分配、纯整数运算」为前提，合并后位掩码与交错步骤只有一份实现。
//
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    // ========================================================================
    //  //  ASL/Algorithms/GrayCode.h
    //  //  格雷码：二进制 <-> 反射格雷码，O(1) 双向转换
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  硬件/嵌入式里，格雷码让相邻整数只差一位，用于旋转编码器、异步 FIFO 指针、
    //  //  时钟域 crossing 的计数器同步。位运算实现极短但方向易写反（常见错误是把
    //  //  gray = n ^ (n>>1) 的逆元写成同一个式子），本文件封装双向转换并可对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 编码：gray = n XOR (n >> 1)；
    //  //  * 解码：逐次右移异或累积，恢复原值（等价于前缀 XOR）；
    //  //  * 相邻性：Encode(k) 与 Encode(k+1) 的海明距离恒为 1。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  按 32 位无符号处理；更高位需调用方自行扩展。
    // ========================================================================


    /// <summary>格雷码编解码，无状态工具类。</summary>
    class GrayCode final
    {
    public:
        /// <summary>构造 <c>GrayCode</c>：按参数初始化实例。</summary>
        GrayCode() = delete;

        /// <summary>二进制编码为格雷码。</summary>
        /// <param name="value">二进制值。</param>
        /// <returns>格雷码。</returns>
        [[nodiscard]] static UInt32 Encode(UInt32 value) noexcept
        {
            return value ^ (value >> 1);
        }

        /// <summary>格雷码解码为二进制。</summary>
        /// <param name="gray">格雷码。</param>
        /// <returns>二进制值。</returns>
        [[nodiscard]] static UInt32 Decode(UInt32 gray) noexcept
        {
            UInt32 value = gray;
            UInt32 shift = 1;
            while (shift < 32)
            {
                value ^= (value >> shift);
                shift <<= 1;
            }
            return value;
        }

        /// <summary>统计两值海明距离（用于相邻性断言）。</summary>
        /// <param name="a">值 a。</param>
        /// <param name="b">值 b。</param>
        /// <returns>不同位数。</returns>
        [[nodiscard]] static UInt32 HammingDistance(UInt32 a, UInt32 b) noexcept
        {
            UInt32 x = a ^ b;
            UInt32 count = 0;
            while (x != 0)
            {
                x &= x - 1;
                ++count;
            }
            return count;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/ZOrderMorton.h
    //  //  Morton 码（Z-order 曲线）：二维 32 位坐标 <-> 一维 64 位键，可逆
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/SpatialIndex.h 的 KdTree/Quadtree、Algorithms/Octree.h 直接
    //  //  按树结构做空间划分；但数据库/排序键场景需要把二维坐标压成一个一维整数，
    //  //  使空间相邻的点在一维上大致相邻（提升 B 树/范围扫描的局部性）。Morton 码
    //  //  用位交织做到这一点，编码/解码都是 O(1) 位运算，无需任何树结构。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 编码：x、y 各自按"隔位置零"展开到 64 位，再让 x 占偶数位、y 占奇数位；
    //  //  * 解码：分别抽取偶数位与奇数位，压缩回 32 位；
    //  //  * 全程位掩码操作，无循环、无分支，O(1)。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  输入坐标按 32 位无符号处理；超出 32 位的高位被截断。编码/解码互逆。
    // ========================================================================


    /// <summary>Morton 码（Z-order）编解码，无状态工具类。</summary>
    class ZOrderMorton final
    {
    private:
        /// <summary>把 32 位值的位展开到 64 位的偶数位（其余置零）。</summary>
        /// <param name="value">32 位值。</param>
        /// <returns>展开后的 64 位值。</returns>
        [[nodiscard]] static UInt64 Part1By1(UInt32 value) noexcept
        {
            UInt64 x = static_cast<UInt64>(value);
            x = (x | (x << 16)) & 0x0000FFFF0000FFFFull;
            x = (x | (x << 8)) & 0x00FF00FF00FF00FFull;
            x = (x | (x << 4)) & 0x0F0F0F0F0F0F0F0Full;
            x = (x | (x << 2)) & 0x3333333333333333ull;
            x = (x | (x << 1)) & 0x5555555555555555ull;
            return x;
        }

        /// <summary>把 64 位偶数位压缩回 32 位。</summary>
        /// <param name="value">展开值。</param>
        /// <returns>压缩后的 32 位值。</returns>
        [[nodiscard]] static UInt32 Compact1By1(UInt64 value) noexcept
        {
            UInt64 x = value & 0x5555555555555555ull;
            x = (x | (x >> 1)) & 0x3333333333333333ull;
            x = (x | (x >> 2)) & 0x0F0F0F0F0F0F0F0Full;
            x = (x | (x >> 4)) & 0x00FF00FF00FF00FFull;
            x = (x | (x >> 8)) & 0x0000FFFF0000FFFFull;
            x = (x | (x >> 16)) & 0x00000000FFFFFFFFull;
            return static_cast<UInt32>(x);
        }

    public:
        /// <summary>构造 <c>ZOrderMorton</c>：按参数初始化实例。</summary>
        ZOrderMorton() = delete;

        /// <summary>把二维坐标编码成 Morton 码。</summary>
        /// <param name="x">横坐标。</param>
        /// <param name="y">纵坐标。</param>
        /// <returns>64 位 Morton 码。</returns>
        [[nodiscard]] static UInt64 Encode(UInt32 x, UInt32 y) noexcept
        {
            return Part1By1(x) | (Part1By1(y) << 1);
        }

        /// <summary>把 Morton 码解码成二维坐标。</summary>
        /// <param name="code">Morton 码。</param>
        /// <param name="x">输出横坐标。</param>
        /// <param name="y">输出纵坐标。</param>
        static void Decode(UInt64 code, UInt32& x, UInt32& y) noexcept
        {
            x = Compact1By1(code);
            y = Compact1By1(code >> 1);
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/MortonCode.h
    //  //  Morton（Z 序）编码：2D/3D 坐标交织与解码，16 位坐标 → 32/48 位码
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  空间填充曲线把多维点映射成一维键，用于空间索引、缓存友好的八叉树遍历、
    //  //  GPU 坐标重排。位交织手写极易在掩码/移位上出错，本文件把 2D/3D 编解码
    //  //  封装成无状态工具，可用 Python 逐值对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * Spread16 把 16 位值按每 2/3 位插入 0，得到 32/48 位分布；
    //  //  * Encode2 = Spread16(x) | (Spread16(y)<<1)；
    //  //    Encode3 = Spread16(x) | (Spread16(y)<<1) | (Spread16(z)<<2)；
    //  //  * Compact 是 Spread 的逆运算，从分发位提取原值。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  坐标按低 16 位处理；高位被忽略。
    // ========================================================================


    /// <summary>Morton（Z 序）编解码器。</summary>
    class MortonCode final
    {
    private:
        /// <summary>把 16 位值交织进每 stride 位。</summary>
        /// <param name="value">源值。</param>
        /// <param name="stride">每个原 bit 占的位数（2 或 3）。</param>
        /// <returns>分发后的值。</returns>
        [[nodiscard]] static UInt64 Spread16(UInt32 value, UInt32 stride) noexcept
        {
            UInt64 result = 0;
            const UInt32 bits = 16;
            const UInt32 shift = stride == 2 ? 1 : 2;
            UInt64 mask = 1;
            for (UInt32 bit = 0; bit < bits; ++bit)
            {
                if ((static_cast<UInt64>(value) & mask) != 0)
                {
                    result |= (1ull << (bit * stride));
                }
                mask <<= 1;
            }
            (void)shift;
            return result;
        }

        /// <summary>Spread16 的逆运算。</summary>
        /// <param name="value">分发后的值。</param>
        /// <param name="stride">步长（2 或 3）。</param>
        /// <returns>原值。</returns>
        [[nodiscard]] static UInt32 Compact16(UInt64 value, UInt32 stride) noexcept
        {
            UInt32 result = 0;
            for (UInt32 bit = 0; bit < 16; ++bit)
            {
                if ((value & (1ull << (bit * stride))) != 0)
                {
                    result |= (1u << bit);
                }
            }
            return result;
        }

    public:
        /// <summary>构造 <c>MortonCode</c>：按参数初始化实例。</summary>
        MortonCode() = delete;

        /// <summary>2D 编码。</summary>
        /// <param name="x">x 坐标（低 16 位）。</param>
        /// <param name="y">y 坐标（低 16 位）。</param>
        /// <returns>32 位 Morton 码。</returns>
        [[nodiscard]] static UInt64 Encode2(UInt32 x, UInt32 y) noexcept
        {
            return Spread16(x & 0xffffu, 2) | (Spread16(y & 0xffffu, 2) << 1);
        }

        /// <summary>解出 2D 的 x。</summary>
        /// <param name="code">Morton 码。</param>
        /// <returns>x 坐标。</returns>
        [[nodiscard]] static UInt32 Decode2X(UInt64 code) noexcept
        {
            return Compact16(code, 2);
        }

        /// <summary>解出 2D 的 y。</summary>
        /// <param name="code">Morton 码。</param>
        /// <returns>y 坐标。</returns>
        [[nodiscard]] static UInt32 Decode2Y(UInt64 code) noexcept
        {
            return Compact16(code >> 1, 2);
        }

        /// <summary>3D 编码。</summary>
        /// <param name="x">x 坐标。</param>
        /// <param name="y">y 坐标。</param>
        /// <param name="z">z 坐标。</param>
        /// <returns>48 位 Morton 码。</returns>
        [[nodiscard]] static UInt64 Encode3(UInt32 x, UInt32 y, UInt32 z) noexcept
        {
            return Spread16(x & 0xffffu, 3)
                | (Spread16(y & 0xffffu, 3) << 1)
                | (Spread16(z & 0xffffu, 3) << 2);
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/HilbertCurve.h
    //  //  希尔伯特曲线：2^order 网格上的坐标 <-> 曲线距离，双向往返
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/ZOrderMorton.h 的 Morton 码编码极快，但相邻格之间会出现"跳跃"，
    //  //  局部性不如希尔伯特曲线。希尔伯特曲线保证一维距离相邻的格在二维上也相邻，
    //  //  常用于空间数据库分片、图像扫描顺序、缓存友好的网格遍历。本文件给出标准
    //  //  xy2d / d2xy 迭代实现，编码与解码互逆。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 网格边长 n = 2^order，坐标取值 [0, n-1]；
    //  //  * 编码 xy2d：自顶向下逐层取 x、y 的高位 rx/ry，累加象限贡献，并按象限旋转；
    //  //  * 解码 d2xy：自底向上逐层从低位取 rx/ry，按当前层大小旋转并累加坐标；
    //  //  * 两层旋转使用标准 rot 变换，编码与解码严格互逆。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  order 取值 [0, 31]（n 最大 2^31，d 最大 n² 落在 UInt64 内）；坐标越界按
    //  //  掩码截断到 n-1。order=0 时网格退化为 1×1，编码恒为 0。
    // ========================================================================


    /// <summary>希尔伯特曲线编解码，无状态工具类。</summary>
    class HilbertCurve final
    {
    private:
        /// <summary>标准 rot 变换：按象限 (rx,ry) 旋转并交换坐标。</summary>
        /// <param name="n">当前层边长。</param>
        /// <param name="x">横坐标（原地修改）。</param>
        /// <param name="y">纵坐标（原地修改）。</param>
        /// <param name="rx">横象限位。</param>
        /// <param name="ry">纵象限位。</param>
        static void Rotate(UInt64 n, UInt64& x, UInt64& y, UInt64 rx, UInt64 ry) noexcept
        {
            if (ry == 0)
            {
                if (rx == 1)
                {
                    x = n - 1 - x;
                    y = n - 1 - y;
                }
                const UInt64 temporary = x;
                x = y;
                y = temporary;
            }
        }

    public:
        /// <summary>构造 <c>HilbertCurve</c>：按参数初始化实例。</summary>
        HilbertCurve() = delete;

        /// <summary>把坐标编码成希尔伯特曲线距离。</summary>
        /// <param name="x">横坐标（0..2^order-1）。</param>
        /// <param name="y">纵坐标（0..2^order-1）。</param>
        /// <param name="order">阶数（0..31）。</param>
        /// <returns>曲线距离 d。</returns>
        [[nodiscard]] static UInt64 Encode(UInt32 x, UInt32 y, UInt32 order) noexcept
        {
            const UInt64 n = (order >= 32) ? (1ull << 31) : (1ull << order);
            if (n <= 1)
            {
                return 0;
            }
            UInt64 px = static_cast<UInt64>(x) & (n - 1);
            UInt64 py = static_cast<UInt64>(y) & (n - 1);
            UInt64 d = 0;
            for (UInt64 s = n / 2; s > 0; s /= 2)
            {
                const UInt64 rx = ((px & s) > 0) ? 1ull : 0ull;
                const UInt64 ry = ((py & s) > 0) ? 1ull : 0ull;
                d += s * s * ((3 * rx) ^ ry);
                Rotate(n, px, py, rx, ry);
            }
            return d;
        }

        /// <summary>把曲线距离解码成坐标。</summary>
        /// <param name="d">曲线距离。</param>
        /// <param name="order">阶数（0..31）。</param>
        /// <param name="x">输出横坐标。</param>
        /// <param name="y">输出纵坐标。</param>
        static void Decode(UInt64 d, UInt32 order, UInt32& x, UInt32& y) noexcept
        {
            const UInt64 n = (order >= 32) ? (1ull << 31) : (1ull << order);
            UInt64 px = 0;
            UInt64 py = 0;
            UInt64 t = d;
            for (UInt64 s = 1; s < n; s *= 2)
            {
                const UInt64 rx = 1ull & (t / 2);
                const UInt64 ry = 1ull & (t ^ rx);
                Rotate(s, px, py, rx, ry);
                px += s * rx;
                py += s * ry;
                t /= 4;
            }
            x = static_cast<UInt32>(px);
            y = static_cast<UInt32>(py);
        }
    };

}  // namespace ASL::Algorithms
