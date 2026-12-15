#pragma once

// ============================================================================
//  ASL/Core/BitField.h
//  BitField<Storage, Offset, Width> / BitFieldView
//  —— 编译期位域布局与运行时位流视图
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  C++ 原生 bit-field（`unsigned flag : 3;`）的布局是「实现定义」的：位的
//  编号方向、是否能跨存储单元、符号性、以及放入结构体后因对齐产生的实际
//  字节排列，都会随编译器 / ABI / 目标平台而改变。因此它无法安全地用于：
//    * 网络协议与硬件寄存器：布局必须与规范逐位一致；
//    * 文件格式：字节序必须稳定、可跨版本复现；
//    * 跨语言 / 跨编译器数据交换：原生 bit-field 没有可移植二进制布局。
//
//  本模块把「位域起点与宽度」提升为模板参数，所有操作都只是整数移位与
//  掩码运算，于是获得原生 bit-field 没有的三项保证：
//    1. 可移植布局：Offset / Width / Mask 全部在编译期确定，与 ABI 无关；
//    2. 可序列化：提取结果就是普通无符号整数，可直接写进缓冲区、文件或
//       网络包，无需 `reinterpret_cast` 结构体内存；
//    3. 零开销且可 constexpr：编译器能把 Extract / Insert 折叠成一条移位
//       加掩码指令，并且可在 static_assert 中参与编译期校验。
//
//  BitFieldView 把同样的语义推广到「任意字节缓冲 + 任意位偏移」，支持
//  LSB0（bit 0 = 第一字节最低位，x86 常见）与 MSB0（bit 0 = 第一字节最高
//  位，网络字节序）两种位序；跨字节位域自动拼接，宽度上限 64 位。
// ============================================================================

#include "Types.h"
#include "../Collections/Span.h"

#include <cstdint>
#include <type_traits>

namespace ASL
{
    namespace Implementation
    {
        /// <summary>
        /// 生成低 Width 位全为 1 的掩码。
        /// Width 等于存储位宽时改用 ~Storage(0)：直接写 (1 &lt;&lt; N) 会触发
        /// 未定义行为，且用 if constexpr 让被丢弃的分支根本不参与求值。
        /// </summary>
        template <typename Storage, UInt32 Width>
        [[nodiscard]] constexpr Storage MakeBitFieldMask() noexcept
        {
            constexpr UInt32 BitCount = static_cast<UInt32>(sizeof(Storage) * 8);
            if constexpr (Width >= BitCount)
            {
                return static_cast<Storage>(~Storage(0));
            }
            else
            {
                return static_cast<Storage>((Storage(1) << Width) - Storage(1));
            }
        }

        /// <summary>
        /// 校验 [bitOffset, bitOffset + bitWidth) 完全落在 totalBits 之内。
        /// 先判断 bitOffset &lt;= totalBits 再相减，避免无符号下溢；
        /// 宽度既不能为 0 也不能超过 64（UInt64 一次能表达的上限）。
        /// </summary>
        [[nodiscard]] inline bool IsBitRangeValid(
            UInt64 bitOffset, UInt32 bitWidth, UInt64 totalBits) noexcept
        {
            if (bitWidth == 0 || bitWidth > 64)
            {
                return false;
            }
            return bitOffset <= totalBits &&
                   static_cast<UInt64>(bitWidth) <= (totalBits - bitOffset);
        }

        /// <summary>LSB0 读取：源第 (bitOffset + i) 位成为结果的第 i 位。</summary>
        [[nodiscard]] inline bool ReadBitsLsb0(
            const Byte* data, UInt64 bitOffset, UInt32 bitWidth, UInt64& value) noexcept
        {
            UInt64 result = 0;
            for (UInt32 i = 0; i < bitWidth; ++i)
            {
                const UInt64 position = bitOffset + static_cast<UInt64>(i);
                const SizeType byteIndex = static_cast<SizeType>(position >> 3);
                const UInt32 bitIndex = static_cast<UInt32>(position & 7);
                const UInt64 bit = static_cast<UInt64>((data[byteIndex] >> bitIndex) & 1);
                result |= (bit << i);
            }
            value = result;
            return true;
        }

        /// <summary>LSB0 写入：值的第 i 位写到源第 (bitOffset + i) 位，域外位不变。</summary>
        inline void WriteBitsLsb0(
            Byte* data, UInt64 bitOffset, UInt32 bitWidth, UInt64 value) noexcept
        {
            for (UInt32 i = 0; i < bitWidth; ++i)
            {
                const UInt64 position = bitOffset + static_cast<UInt64>(i);
                const SizeType byteIndex = static_cast<SizeType>(position >> 3);
                const UInt32 bitIndex = static_cast<UInt32>(position & 7);
                const Byte mask = static_cast<Byte>(Byte(1) << bitIndex);
                if (((value >> i) & UInt64(1)) != 0)
                {
                    data[byteIndex] = static_cast<Byte>(data[byteIndex] | mask);
                }
                else
                {
                    data[byteIndex] = static_cast<Byte>(
                        data[byteIndex] & static_cast<Byte>(~mask));
                }
            }
        }

        /// <summary>
        /// MSB0 读取：沿位流从左到右取值，第一个源位成为结果的最高位
        /// （网络字节序的位序约定）。因此 result = (result &lt;&lt; 1) | bit。
        /// </summary>
        [[nodiscard]] inline bool ReadBitsMsb0(
            const Byte* data, UInt64 bitOffset, UInt32 bitWidth, UInt64& value) noexcept
        {
            UInt64 result = 0;
            for (UInt32 i = 0; i < bitWidth; ++i)
            {
                const UInt64 position = bitOffset + static_cast<UInt64>(i);
                const SizeType byteIndex = static_cast<SizeType>(position >> 3);
                const UInt32 bitFromLsb = 7u - static_cast<UInt32>(position & 7);
                const UInt64 bit = static_cast<UInt64>((data[byteIndex] >> bitFromLsb) & 1);
                result = (result << 1) | bit;
            }
            value = result;
            return true;
        }

        /// <summary>MSB0 写入：value 的最高位写到位流最左端，逐位右移取值。</summary>
        inline void WriteBitsMsb0(
            Byte* data, UInt64 bitOffset, UInt32 bitWidth, UInt64 value) noexcept
        {
            for (UInt32 i = 0; i < bitWidth; ++i)
            {
                const UInt64 position = bitOffset + static_cast<UInt64>(i);
                const SizeType byteIndex = static_cast<SizeType>(position >> 3);
                const UInt32 bitFromLsb = 7u - static_cast<UInt32>(position & 7);
                const Byte mask = static_cast<Byte>(Byte(1) << bitFromLsb);
                const UInt32 shift = bitWidth - 1u - i;
                if (((value >> shift) & UInt64(1)) != 0)
                {
                    data[byteIndex] = static_cast<Byte>(data[byteIndex] | mask);
                }
                else
                {
                    data[byteIndex] = static_cast<Byte>(
                        data[byteIndex] & static_cast<Byte>(~mask));
                }
            }
        }
    }  // namespace Implementation

    /// <summary>
    /// 编译期位域：把一个无符号整数 Storage 中 [Offset, Offset + Width) 这段
    /// 比特视为独立字段。Offset 从最低位（bit 0）开始计数。
    /// 相比原生 bit-field，位置与宽度是类型的一部分，布局可移植、结果可直接
    /// 序列化，且所有操作都可在编译期完成。
    /// </summary>
    /// <typeparam name="Storage">承载位域的无符号整数类型（如 UInt8/32/64）。</typeparam>
    /// <typeparam name="Offset">起始位，0 表示最低位。</typeparam>
    /// <typeparam name="Width">位宽，范围 1 .. (Storage 位宽 - Offset)。</typeparam>
    template <typename Storage, UInt32 Offset, UInt32 Width>
    class BitField final
    {
        static_assert(std::is_integral_v<Storage> && std::is_unsigned_v<Storage>,
                      "BitField<Storage, ...> requires an unsigned integer Storage");
        static_assert(Width >= 1, "BitField Width must be at least 1");
        static_assert(static_cast<UInt64>(Offset) + static_cast<UInt64>(Width) <=
                          static_cast<UInt64>(sizeof(Storage) * 8),
                      "BitField must fit inside Storage (Offset + Width <= bit count)");

    public:
        /// <summary>承载类型，同时也是读写值的类型。</summary>
        using ValueType = Storage;

        /// <summary>起始位（从最低位算起）。</summary>
        static constexpr UInt32 BitOffset = Offset;

        /// <summary>位域宽度。</summary>
        static constexpr UInt32 BitWidth = Width;

        /// <summary>
        /// 目标位域在其「未移位」位置的掩码，即低 Width 位全 1。
        /// Width 等于存储位宽时为 ~Storage(0)，避免 1 &lt;&lt; 64 的 UB。
        /// </summary>
        static constexpr Storage Mask = Implementation::MakeBitFieldMask<Storage, Width>();

        /// <summary>
        /// 从容器中取出该位域：右移 Offset 后与 Mask 相与，结果落在 [0, 2^Width)。
        /// </summary>
        [[nodiscard]] constexpr static Storage Extract(Storage container) noexcept
        {
            return static_cast<Storage>((container >> Offset) & Mask);
        }

        /// <summary>
        /// 把 value 写入容器的目标位域，域外比特原样保留。
        /// 先清除目标位，再或入 (value &amp; Mask) &lt;&lt; Offset，因此不会污染相邻字段。
        /// </summary>
        [[nodiscard]] constexpr static Storage Insert(Storage container, Storage value) noexcept
        {
            const Storage fieldMask = static_cast<Storage>(Mask << Offset);
            const Storage kept = static_cast<Storage>(
                container & static_cast<Storage>(~fieldMask));
            const Storage bits = static_cast<Storage>((value & Mask) << Offset);
            return static_cast<Storage>(kept | bits);
        }

        /// <summary>就地设置容器中的该位域，等价于 container = Insert(container, value)。</summary>
        constexpr static void Set(Storage& container, Storage value) noexcept
        {
            container = Insert(container, value);
        }

        /// <summary>
        /// 单比特位域是否为 1。仅当 Width == 1 时有意义，否则触发 static_assert。
        /// </summary>
        [[nodiscard]] constexpr static bool IsSet(Storage container) noexcept
        {
            static_assert(Width == 1,
                          "BitField::IsSet is only valid for a single-bit field (Width == 1)");
            return Extract(container) != Storage(0);
        }
    };

    /// <summary>
    /// 运行时位域视图：把一段字节缓冲区视作位流，按「位偏移 + 位宽」读写。
    /// 默认 LSB0（bit 0 = 第一字节最低位，x86 常见）；另提供 MSB0 接口用于
    /// 网络协议。越界请求返回 false 且保证不写入任何字节。
    /// </summary>
    class BitFieldView final
    {
    private:
        /// <summary>字段 <c>dataPointer</c>：底层字节缓冲，非拥有。</summary>
        Byte* dataPointer = nullptr;
        /// <summary>字段 <c>byteCount</c>：缓冲区字节数。</summary>
        SizeType byteCount = 0;

        /// <summary>总位数（字节数 * 8）。</summary>
        [[nodiscard]] UInt64 TotalBitCount() const noexcept
        {
            return static_cast<UInt64>(byteCount) * 8u;
        }

    public:
        /// <summary>构造空视图（不可读写）。</summary>
        constexpr BitFieldView() noexcept = default;

        /// <summary>从裸指针与字节长度构造视图。</summary>
        /// <param name="data">字节缓冲首地址。</param>
        /// <param name="byteLength">缓冲字节数。</param>
        explicit BitFieldView(Byte* data, SizeType byteLength) noexcept
            : dataPointer(data)
            , byteCount(byteLength)
        {}

        /// <summary>从连续字节 Span 构造视图。</summary>
        /// <param name="bytes">字节 Span。</param>
        explicit BitFieldView(Collections::Span<Byte> bytes) noexcept
            : dataPointer(bytes.Data())
            , byteCount(bytes.Count())
        {}

        /// <summary>
        /// LSB0 读取：源第 bitOffset 位成为结果最低位，连续 bitWidth 位按低位在前拼装。
        /// 越界或宽度非法时返回 false，且不修改 value。
        /// </summary>
        [[nodiscard]] bool TryRead(
            UInt64 bitOffset, UInt32 bitWidth, UInt64& value) const noexcept
        {
            if (dataPointer == nullptr ||
                !Implementation::IsBitRangeValid(bitOffset, bitWidth, TotalBitCount()))
            {
                return false;
            }
            return Implementation::ReadBitsLsb0(dataPointer, bitOffset, bitWidth, value);
        }

        /// <summary>
        /// LSB0 写入：值的最低位写到 bitOffset，逐位向高位推进，域外位保持不变。
        /// 越界或宽度非法时返回 false，且保证不写入任何字节。
        /// </summary>
        [[nodiscard]] bool TryWrite(
            UInt64 bitOffset, UInt32 bitWidth, UInt64 value) noexcept
        {
            if (dataPointer == nullptr ||
                !Implementation::IsBitRangeValid(bitOffset, bitWidth, TotalBitCount()))
            {
                return false;
            }
            Implementation::WriteBitsLsb0(dataPointer, bitOffset, bitWidth, value);
            return true;
        }

        /// <summary>视图可寻址的总位数。</summary>
        [[nodiscard]] SizeType BitLength() const noexcept
        {
            return byteCount * 8u;
        }

        /// <summary>视图是否不含任何字节。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return byteCount == 0;
        }

        /// <summary>
        /// MSB0 读取（网络字节序位序）：bit 0 = 第一字节最高位，沿位流从左到右
        /// 取值，第一个源位成为结果最高位。越界返回 false 且不修改 value。
        /// </summary>
        [[nodiscard]] bool TryReadMsb0(
            UInt64 bitOffset, UInt32 bitWidth, UInt64& value) const noexcept
        {
            if (dataPointer == nullptr ||
                !Implementation::IsBitRangeValid(bitOffset, bitWidth, TotalBitCount()))
            {
                return false;
            }
            return Implementation::ReadBitsMsb0(dataPointer, bitOffset, bitWidth, value);
        }

        /// <summary>
        /// MSB0 写入：value 的最高位写到 bitOffset 所指位，逐位向右推进；
        /// 域外位保持不变。越界返回 false 且保证不写入任何字节。
        /// </summary>
        [[nodiscard]] bool TryWriteMsb0(
            UInt64 bitOffset, UInt32 bitWidth, UInt64 value) noexcept
        {
            if (dataPointer == nullptr ||
                !Implementation::IsBitRangeValid(bitOffset, bitWidth, TotalBitCount()))
            {
                return false;
            }
            Implementation::WriteBitsMsb0(dataPointer, bitOffset, bitWidth, value);
            return true;
        }
    };
}  // namespace ASL
