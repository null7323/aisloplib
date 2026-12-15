#pragma once

// ============================================================================
//  ASL/Buffers/Binary/BinaryPrimitives.h
//  字节序读写原语（对应 System.Buffers.Binary.BinaryPrimitives）
//
//  用途
//  --------------------------------------------------------------------------
//  网络协议、文件格式、序列化几乎都要"按指定字节序读写定长整数"。直接写
//  `*(int*)p` 有两个问题：一是有对齐与严格别名（strict aliasing）风险，
//  二是字节序取决于机器。这里统一用 memcpy + 反转实现，编译器会把它优化成
//  一条 mov / bswap，既没有未定义行为，也不比强制转换慢。
//
//  约定
//  --------------------------------------------------------------------------
//  * `Read*` 要求调用方保证缓冲区足够长（与 .NET 一致：越界是调用方责任）；
//  * `TryRead*` / `TryWrite*` 先检查长度，返回 false 而不是读越界；
//  * 全部 noexcept：这些函数不该抛异常，也不该被异常表污染热路径。
// ============================================================================

#include "../../Collections/Span.h"
#include "../../Core/Types.h"

#include <bit>
#include <cstring>
#include <type_traits>

namespace ASL::Buffers::Binary
{
    namespace Implementation
    {
        /// <summary>主机字节序是否为小端（x86 / ARM64 都是）</summary>
        inline constexpr bool HostIsLittleEndian = (std::endian::native == std::endian::little);

        template <typename T>
        /// <summary>按字节反转一个平凡可拷贝的标量</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline T ReverseBytes(T value) noexcept
        {
            static_assert(std::is_trivially_copyable_v<T>, "ReverseBytes requires a trivial type");
            T result{};
            const Byte* source = reinterpret_cast<const Byte*>(&value);
            Byte* destination = reinterpret_cast<Byte*>(&result);
            for (SizeType i = 0; i < sizeof(T); ++i)
            {
                destination[i] = source[sizeof(T) - 1 - i];
            }
            return result;
        }

        template <typename T>
        /// <summary>执行 <c>LoadLittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline T LoadLittleEndian(const Byte* source) noexcept
        {
            T value{};
            std::memcpy(&value, source, sizeof(T));
            if constexpr (!HostIsLittleEndian)
            {
                value = ReverseBytes(value);
            }
            return value;
        }

        template <typename T>
        /// <summary>执行 <c>LoadBigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline T LoadBigEndian(const Byte* source) noexcept
        {
            T value{};
            std::memcpy(&value, source, sizeof(T));
            if constexpr (HostIsLittleEndian)
            {
                value = ReverseBytes(value);
            }
            return value;
        }

        template <typename T>
        /// <summary>执行 <c>StoreLittleEndian</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void StoreLittleEndian(Byte* destination, T value) noexcept
        {
            if constexpr (!HostIsLittleEndian)
            {
                value = ReverseBytes(value);
            }
            std::memcpy(destination, &value, sizeof(T));
        }

        template <typename T>
        /// <summary>执行 <c>StoreBigEndian</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void StoreBigEndian(Byte* destination, T value) noexcept
        {
            if constexpr (HostIsLittleEndian)
            {
                value = ReverseBytes(value);
            }
            std::memcpy(destination, &value, sizeof(T));
        }
    }  // namespace Implementation

    /// <summary>类型 <c>BinaryPrimitives</c>：职责与用法见下列公开成员。</summary>
    class BinaryPrimitives
    {
    private:
        template <typename T>
        /// <summary>Try 系列共用：长度不足直接失败，不做部分读取</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Enough(Collections::Span<const Byte> source) noexcept
        {
            return source.Count() >= sizeof(T);
        }

    public:
        // --------------------------------------------------------------------
        // 字节序反转
        // --------------------------------------------------------------------
        /// <summary>按实现定义的顺序重排当前对象的内容。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt16 ReverseEndianness(UInt16 value) noexcept
        {
            return Implementation::ReverseBytes(value);
        }

        /// <summary>按实现定义的顺序重排当前对象的内容。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 ReverseEndianness(UInt32 value) noexcept
        {
            return Implementation::ReverseBytes(value);
        }

        /// <summary>按实现定义的顺序重排当前对象的内容。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 ReverseEndianness(UInt64 value) noexcept
        {
            return Implementation::ReverseBytes(value);
        }

        // --------------------------------------------------------------------
        // 小端读取
        // --------------------------------------------------------------------
        /// <summary>执行 <c>ReadInt16LittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int16 ReadInt16LittleEndian(const Byte* source) noexcept
        {
            return static_cast<Int16>(Implementation::LoadLittleEndian<UInt16>(source));
        }

        /// <summary>执行 <c>ReadUInt16LittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt16 ReadUInt16LittleEndian(const Byte* source) noexcept
        {
            return Implementation::LoadLittleEndian<UInt16>(source);
        }

        /// <summary>执行 <c>ReadInt32LittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 ReadInt32LittleEndian(const Byte* source) noexcept
        {
            return static_cast<Int32>(Implementation::LoadLittleEndian<UInt32>(source));
        }

        /// <summary>执行 <c>ReadUInt32LittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 ReadUInt32LittleEndian(const Byte* source) noexcept
        {
            return Implementation::LoadLittleEndian<UInt32>(source);
        }

        /// <summary>执行 <c>ReadInt64LittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 ReadInt64LittleEndian(const Byte* source) noexcept
        {
            return static_cast<Int64>(Implementation::LoadLittleEndian<UInt64>(source));
        }

        /// <summary>执行 <c>ReadUInt64LittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 ReadUInt64LittleEndian(const Byte* source) noexcept
        {
            return Implementation::LoadLittleEndian<UInt64>(source);
        }

        /// <summary>执行 <c>ReadDoubleLittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static double ReadDoubleLittleEndian(const Byte* source) noexcept
        {
            return Implementation::LoadLittleEndian<double>(source);
        }

        /// <summary>执行 <c>ReadSingleLittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static float ReadSingleLittleEndian(const Byte* source) noexcept
        {
            return Implementation::LoadLittleEndian<float>(source);
        }

        // --------------------------------------------------------------------
        // 大端（网络字节序）读取
        // --------------------------------------------------------------------
        /// <summary>执行 <c>ReadInt16BigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int16 ReadInt16BigEndian(const Byte* source) noexcept
        {
            return static_cast<Int16>(Implementation::LoadBigEndian<UInt16>(source));
        }

        /// <summary>执行 <c>ReadUInt16BigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt16 ReadUInt16BigEndian(const Byte* source) noexcept
        {
            return Implementation::LoadBigEndian<UInt16>(source);
        }

        /// <summary>执行 <c>ReadInt32BigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 ReadInt32BigEndian(const Byte* source) noexcept
        {
            return static_cast<Int32>(Implementation::LoadBigEndian<UInt32>(source));
        }

        /// <summary>执行 <c>ReadUInt32BigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 ReadUInt32BigEndian(const Byte* source) noexcept
        {
            return Implementation::LoadBigEndian<UInt32>(source);
        }

        /// <summary>执行 <c>ReadInt64BigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 ReadInt64BigEndian(const Byte* source) noexcept
        {
            return static_cast<Int64>(Implementation::LoadBigEndian<UInt64>(source));
        }

        /// <summary>执行 <c>ReadUInt64BigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt64 ReadUInt64BigEndian(const Byte* source) noexcept
        {
            return Implementation::LoadBigEndian<UInt64>(source);
        }

        /// <summary>执行 <c>ReadDoubleBigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static double ReadDoubleBigEndian(const Byte* source) noexcept
        {
            return Implementation::LoadBigEndian<double>(source);
        }

        /// <summary>执行 <c>ReadSingleBigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static float ReadSingleBigEndian(const Byte* source) noexcept
        {
            return Implementation::LoadBigEndian<float>(source);
        }

        // --------------------------------------------------------------------
        // 小端写入
        // --------------------------------------------------------------------
        /// <summary>执行 <c>WriteInt16LittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteInt16LittleEndian(Byte* destination, Int16 value) noexcept
        {
            Implementation::StoreLittleEndian<UInt16>(destination, static_cast<UInt16>(value));
        }

        /// <summary>执行 <c>WriteUInt16LittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteUInt16LittleEndian(Byte* destination, UInt16 value) noexcept
        {
            Implementation::StoreLittleEndian<UInt16>(destination, value);
        }

        /// <summary>执行 <c>WriteInt32LittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteInt32LittleEndian(Byte* destination, Int32 value) noexcept
        {
            Implementation::StoreLittleEndian<UInt32>(destination, static_cast<UInt32>(value));
        }

        /// <summary>执行 <c>WriteUInt32LittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteUInt32LittleEndian(Byte* destination, UInt32 value) noexcept
        {
            Implementation::StoreLittleEndian<UInt32>(destination, value);
        }

        /// <summary>执行 <c>WriteInt64LittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteInt64LittleEndian(Byte* destination, Int64 value) noexcept
        {
            Implementation::StoreLittleEndian<UInt64>(destination, static_cast<UInt64>(value));
        }

        /// <summary>执行 <c>WriteUInt64LittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteUInt64LittleEndian(Byte* destination, UInt64 value) noexcept
        {
            Implementation::StoreLittleEndian<UInt64>(destination, value);
        }

        /// <summary>执行 <c>WriteDoubleLittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteDoubleLittleEndian(Byte* destination, double value) noexcept
        {
            Implementation::StoreLittleEndian<double>(destination, value);
        }

        /// <summary>执行 <c>WriteSingleLittleEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteSingleLittleEndian(Byte* destination, float value) noexcept
        {
            Implementation::StoreLittleEndian<float>(destination, value);
        }

        // --------------------------------------------------------------------
        // 大端写入
        // --------------------------------------------------------------------
        /// <summary>执行 <c>WriteInt16BigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteInt16BigEndian(Byte* destination, Int16 value) noexcept
        {
            Implementation::StoreBigEndian<UInt16>(destination, static_cast<UInt16>(value));
        }

        /// <summary>执行 <c>WriteUInt16BigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteUInt16BigEndian(Byte* destination, UInt16 value) noexcept
        {
            Implementation::StoreBigEndian<UInt16>(destination, value);
        }

        /// <summary>执行 <c>WriteInt32BigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteInt32BigEndian(Byte* destination, Int32 value) noexcept
        {
            Implementation::StoreBigEndian<UInt32>(destination, static_cast<UInt32>(value));
        }

        /// <summary>执行 <c>WriteUInt32BigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteUInt32BigEndian(Byte* destination, UInt32 value) noexcept
        {
            Implementation::StoreBigEndian<UInt32>(destination, value);
        }

        /// <summary>执行 <c>WriteInt64BigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteInt64BigEndian(Byte* destination, Int64 value) noexcept
        {
            Implementation::StoreBigEndian<UInt64>(destination, static_cast<UInt64>(value));
        }

        /// <summary>执行 <c>WriteUInt64BigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteUInt64BigEndian(Byte* destination, UInt64 value) noexcept
        {
            Implementation::StoreBigEndian<UInt64>(destination, value);
        }

        /// <summary>执行 <c>WriteDoubleBigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteDoubleBigEndian(Byte* destination, double value) noexcept
        {
            Implementation::StoreBigEndian<double>(destination, value);
        }

        /// <summary>执行 <c>WriteSingleBigEndian</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteSingleBigEndian(Byte* destination, float value) noexcept
        {
            Implementation::StoreBigEndian<float>(destination, value);
        }

        // --------------------------------------------------------------------
        // 带长度检查的读取
        // --------------------------------------------------------------------
        /// <summary>函数 <c>TryReadInt16LittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryReadInt16LittleEndian(Collections::Span<const Byte> source,
                                                           Int16& value) noexcept
        {
            if (!Enough<UInt16>(source))
            {
                return false;
            }
            value = ReadInt16LittleEndian(source.Data());
            return true;
        }

        /// <summary>函数 <c>TryReadUInt16LittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryReadUInt16LittleEndian(Collections::Span<const Byte> source,
                                                            UInt16& value) noexcept
        {
            if (!Enough<UInt16>(source))
            {
                return false;
            }
            value = ReadUInt16LittleEndian(source.Data());
            return true;
        }

        /// <summary>函数 <c>TryReadInt32LittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryReadInt32LittleEndian(Collections::Span<const Byte> source,
                                                           Int32& value) noexcept
        {
            if (!Enough<UInt32>(source))
            {
                return false;
            }
            value = ReadInt32LittleEndian(source.Data());
            return true;
        }

        /// <summary>函数 <c>TryReadUInt32LittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryReadUInt32LittleEndian(Collections::Span<const Byte> source,
                                                            UInt32& value) noexcept
        {
            if (!Enough<UInt32>(source))
            {
                return false;
            }
            value = ReadUInt32LittleEndian(source.Data());
            return true;
        }

        /// <summary>函数 <c>TryReadInt64LittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryReadInt64LittleEndian(Collections::Span<const Byte> source,
                                                           Int64& value) noexcept
        {
            if (!Enough<UInt64>(source))
            {
                return false;
            }
            value = ReadInt64LittleEndian(source.Data());
            return true;
        }

        /// <summary>函数 <c>TryReadUInt64LittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryReadUInt64LittleEndian(Collections::Span<const Byte> source,
                                                            UInt64& value) noexcept
        {
            if (!Enough<UInt64>(source))
            {
                return false;
            }
            value = ReadUInt64LittleEndian(source.Data());
            return true;
        }

        /// <summary>函数 <c>TryReadDoubleLittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryReadDoubleLittleEndian(Collections::Span<const Byte> source,
                                                            double& value) noexcept
        {
            if (!Enough<double>(source))
            {
                return false;
            }
            value = ReadDoubleLittleEndian(source.Data());
            return true;
        }

        /// <summary>函数 <c>TryReadInt32BigEndian</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryReadInt32BigEndian(Collections::Span<const Byte> source,
                                                        Int32& value) noexcept
        {
            if (!Enough<UInt32>(source))
            {
                return false;
            }
            value = ReadInt32BigEndian(source.Data());
            return true;
        }

        /// <summary>函数 <c>TryReadInt64BigEndian</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryReadInt64BigEndian(Collections::Span<const Byte> source,
                                                        Int64& value) noexcept
        {
            if (!Enough<UInt64>(source))
            {
                return false;
            }
            value = ReadInt64BigEndian(source.Data());
            return true;
        }

        /// <summary>函数 <c>TryReadDoubleBigEndian</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryReadDoubleBigEndian(Collections::Span<const Byte> source,
                                                         double& value) noexcept
        {
            if (!Enough<double>(source))
            {
                return false;
            }
            value = ReadDoubleBigEndian(source.Data());
            return true;
        }

        // --------------------------------------------------------------------
        // 带长度检查的写入
        // --------------------------------------------------------------------
        /// <summary>函数 <c>TryWriteInt16LittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryWriteInt16LittleEndian(Collections::Span<Byte> destination,
                                                            Int16 value) noexcept
        {
            if (destination.Count() < sizeof(Int16))
            {
                return false;
            }
            WriteInt16LittleEndian(destination.Data(), value);
            return true;
        }

        /// <summary>函数 <c>TryWriteUInt16LittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryWriteUInt16LittleEndian(Collections::Span<Byte> destination,
                                                             UInt16 value) noexcept
        {
            if (destination.Count() < sizeof(UInt16))
            {
                return false;
            }
            WriteUInt16LittleEndian(destination.Data(), value);
            return true;
        }

        /// <summary>函数 <c>TryWriteInt32LittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryWriteInt32LittleEndian(Collections::Span<Byte> destination,
                                                            Int32 value) noexcept
        {
            if (destination.Count() < sizeof(Int32))
            {
                return false;
            }
            WriteInt32LittleEndian(destination.Data(), value);
            return true;
        }

        /// <summary>函数 <c>TryWriteUInt32LittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryWriteUInt32LittleEndian(Collections::Span<Byte> destination,
                                                             UInt32 value) noexcept
        {
            if (destination.Count() < sizeof(UInt32))
            {
                return false;
            }
            WriteUInt32LittleEndian(destination.Data(), value);
            return true;
        }

        /// <summary>函数 <c>TryWriteInt64LittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryWriteInt64LittleEndian(Collections::Span<Byte> destination,
                                                            Int64 value) noexcept
        {
            if (destination.Count() < sizeof(Int64))
            {
                return false;
            }
            WriteInt64LittleEndian(destination.Data(), value);
            return true;
        }

        /// <summary>函数 <c>TryWriteUInt64LittleEndian</c>：按参数完成对应操作。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryWriteUInt64LittleEndian(Collections::Span<Byte> destination,
                                                             UInt64 value) noexcept
        {
            if (destination.Count() < sizeof(UInt64))
            {
                return false;
            }
            WriteUInt64LittleEndian(destination.Data(), value);
            return true;
        }

        /// <summary>函数 <c>TryWriteInt32BigEndian</c>：按参数完成对应操作。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryWriteInt32BigEndian(Collections::Span<Byte> destination,
                                                         Int32 value) noexcept
        {
            if (destination.Count() < sizeof(Int32))
            {
                return false;
            }
            WriteInt32BigEndian(destination.Data(), value);
            return true;
        }

        /// <summary>函数 <c>TryWriteInt64BigEndian</c>：按参数完成对应操作。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryWriteInt64BigEndian(Collections::Span<Byte> destination,
                                                         Int64 value) noexcept
        {
            if (destination.Count() < sizeof(Int64))
            {
                return false;
            }
            WriteInt64BigEndian(destination.Data(), value);
            return true;
        }

        /// <summary>函数 <c>TryWriteDoubleBigEndian</c>：按参数完成对应操作。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryWriteDoubleBigEndian(Collections::Span<Byte> destination,
                                                          double value) noexcept
        {
            if (destination.Count() < sizeof(double))
            {
                return false;
            }
            WriteDoubleBigEndian(destination.Data(), value);
            return true;
        }
    };
}  // namespace ASL::Buffers::Binary
