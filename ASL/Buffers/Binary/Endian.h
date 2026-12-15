#pragma once

// ============================================================================
//  ASL/Buffers/Binary/Endian.h
//  Endian —— Boost.Endian 风格的 load/store 门面
//
//  与 BinaryPrimitives 的分工
//  --------------------------------------------------------------------------
//  * BinaryPrimitives 是 .NET 口径：ReadInt32BigEndian / TryWrite... 这类按类型
//    命名的静态函数；
//  * Endian 是 Boost.Endian 口径：load_little / store_big 这类按"方向 + 位宽"
//    命名的函数，写解析器/序列化器时更顺手。
//
//  实现复用 BinaryPrimitives 的 Implementation::Load*/Store*（memcpy + 编译期
//  字节序判断），编译器会优化成单条 mov/bswap；这里不重复实现，保证两条门面
//  永远给出一致结果。
// ============================================================================

#include "../../Collections/Span.h"
#include "../../Core/Types.h"
#include "BinaryPrimitives.h"

#include <type_traits>

namespace ASL::Buffers::Binary
{
    /// <summary>字节序读写与转换工具（Boost.Endian 风格）</summary>
    class Endian
    {
    public:
        /// <summary>提供 <c>Endian</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Endian() = delete;

        /// <summary>主机是否为小端。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr bool IsLittleEndian() noexcept
        {
            return Implementation::HostIsLittleEndian;
        }

        /// <summary>主机是否为大端。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr bool IsBigEndian() noexcept
        {
            return !Implementation::HostIsLittleEndian;
        }

        template <typename T>
        /// <summary>反转任意平凡可拷贝标量的字节序（boost::endian_reverse）。</summary>
        /// <param name="value">待反转的值。</param>
        /// <returns>反转后的值。</returns>
        [[nodiscard]] static T ByteSwap(T value) noexcept
        {
            static_assert(std::is_trivially_copyable_v<T>, "Endian::ByteSwap requires a trivial type");
            return Implementation::ReverseBytes(value);
        }

        template <typename T>
        /// <summary>按小端读取一个标量（调用方保证至少有 sizeof(T) 字节）。</summary>
        /// <param name="source">源缓冲区。</param>
        /// <returns>读取到的值。</returns>
        [[nodiscard]] static T LoadLittle(const Byte* source) noexcept
        {
            return Implementation::LoadLittleEndian<T>(source);
        }

        template <typename T>
        /// <summary>按大端读取一个标量（调用方保证至少有 sizeof(T) 字节）。</summary>
        /// <param name="source">源缓冲区。</param>
        /// <returns>读取到的值。</returns>
        [[nodiscard]] static T LoadBig(const Byte* source) noexcept
        {
            return Implementation::LoadBigEndian<T>(source);
        }

        template <typename T>
        /// <summary>按小端写入一个标量（调用方保证至少有 sizeof(T) 字节）。</summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="value">待写入的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void StoreLittle(Byte* destination, T value) noexcept
        {
            Implementation::StoreLittleEndian<T>(destination, value);
        }

        template <typename T>
        /// <summary>按大端写入一个标量（调用方保证至少有 sizeof(T) 字节）。</summary>
        /// <param name="destination">目标缓冲区。</param>
        /// <param name="value">待写入的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void StoreBig(Byte* destination, T value) noexcept
        {
            Implementation::StoreBigEndian<T>(destination, value);
        }

        template <typename T>
        /// <summary>从 Span 的小端字节读取；长度不足时返回 false 且不修改 value。</summary>
        /// <param name="source">源字节视图。</param>
        /// <param name="value">读取结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryLoadLittle(Collections::Span<const Byte> source, T& value) noexcept
        {
            if (source.Count() < sizeof(T) || source.Data() == nullptr)
            {
                return false;
            }
            value = LoadLittle<T>(source.Data());
            return true;
        }

        template <typename T>
        /// <summary>从 Span 的大端字节读取；长度不足时返回 false 且不修改 value。</summary>
        /// <param name="source">源字节视图。</param>
        /// <param name="value">读取结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryLoadBig(Collections::Span<const Byte> source, T& value) noexcept
        {
            if (source.Count() < sizeof(T) || source.Data() == nullptr)
            {
                return false;
            }
            value = LoadBig<T>(source.Data());
            return true;
        }

        template <typename T>
        /// <summary>把标量按小端写入 Span；空间不足时返回 false。</summary>
        /// <param name="destination">目标字节视图。</param>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryStoreLittle(Collections::Span<Byte> destination, T value) noexcept
        {
            if (destination.Count() < sizeof(T) || destination.Data() == nullptr)
            {
                return false;
            }
            StoreLittle<T>(destination.Data(), value);
            return true;
        }

        template <typename T>
        /// <summary>把标量按大端写入 Span；空间不足时返回 false。</summary>
        /// <param name="destination">目标字节视图。</param>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryStoreBig(Collections::Span<Byte> destination, T value) noexcept
        {
            if (destination.Count() < sizeof(T) || destination.Data() == nullptr)
            {
                return false;
            }
            StoreBig<T>(destination.Data(), value);
            return true;
        }

        template <typename T>
        /// <summary>主机序 → 小端表示（boost::endian native_to_little）。</summary>
        /// <param name="value">主机序的值。</param>
        /// <returns>小端表示下的位模式。</returns>
        [[nodiscard]] static T NativeToLittle(T value) noexcept
        {
            return Implementation::HostIsLittleEndian ? value : ByteSwap(value);
        }

        template <typename T>
        /// <summary>小端表示 → 主机序。</summary>
        /// <param name="value">小端位模式。</param>
        /// <returns>主机序的值。</returns>
        [[nodiscard]] static T LittleToNative(T value) noexcept
        {
            return NativeToLittle(value);
        }

        template <typename T>
        /// <summary>主机序 → 大端表示（boost::endian native_to_big）。</summary>
        /// <param name="value">主机序的值。</param>
        /// <returns>大端表示下的位模式。</returns>
        [[nodiscard]] static T NativeToBig(T value) noexcept
        {
            return Implementation::HostIsLittleEndian ? ByteSwap(value) : value;
        }

        template <typename T>
        /// <summary>大端表示 → 主机序。</summary>
        /// <param name="value">大端位模式。</param>
        /// <returns>主机序的值。</returns>
        [[nodiscard]] static T BigToNative(T value) noexcept
        {
            return NativeToBig(value);
        }

        /// <summary>16 位无符号小端读取。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt16 LoadLittle16(const Byte* source) noexcept { return LoadLittle<UInt16>(source); }
        /// <summary>32 位无符号小端读取。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 LoadLittle32(const Byte* source) noexcept { return LoadLittle<UInt32>(source); }
        /// <summary>64 位无符号小端读取。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 LoadLittle64(const Byte* source) noexcept { return LoadLittle<UInt64>(source); }
        /// <summary>16 位无符号大端读取。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt16 LoadBig16(const Byte* source) noexcept { return LoadBig<UInt16>(source); }
        /// <summary>32 位无符号大端读取。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 LoadBig32(const Byte* source) noexcept { return LoadBig<UInt32>(source); }
        /// <summary>64 位无符号大端读取。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 LoadBig64(const Byte* source) noexcept { return LoadBig<UInt64>(source); }

        /// <summary>16 位无符号小端写入。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void StoreLittle16(Byte* destination, UInt16 value) noexcept { StoreLittle<UInt16>(destination, value); }
        /// <summary>32 位无符号小端写入。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void StoreLittle32(Byte* destination, UInt32 value) noexcept { StoreLittle<UInt32>(destination, value); }
        /// <summary>64 位无符号小端写入。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void StoreLittle64(Byte* destination, UInt64 value) noexcept { StoreLittle<UInt64>(destination, value); }
        /// <summary>16 位无符号大端写入。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void StoreBig16(Byte* destination, UInt16 value) noexcept { StoreBig<UInt16>(destination, value); }
        /// <summary>32 位无符号大端写入。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void StoreBig32(Byte* destination, UInt32 value) noexcept { StoreBig<UInt32>(destination, value); }
        /// <summary>64 位无符号大端写入。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void StoreBig64(Byte* destination, UInt64 value) noexcept { StoreBig<UInt64>(destination, value); }
    };
}  // namespace ASL::Buffers::Binary
