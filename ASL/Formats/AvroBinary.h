#pragma once

// ============================================================================
//  ASL/Formats/AvroBinary.h
//  Avro 二进制编码原语：zigzag varint、基本类型、数组/映射块
//
//  背景
//  --------------------------------------------------------------------------
//  Avro 的二进制格式与 Protobuf 的 varint 类似但细节不同：
//    * long/int 先 zigzag 再 base-128 小端变长；
//    * float/double 是 IEEE 754 小端；
//    * bytes/string = long 长度 + 原始字节；
//    * array/map 由若干块组成：正 count 或「负 count + 块字节数」，0 结束。
//  本模块只做无 schema 的编码原语（schema 解释交给上层），用于生成/解析
//  数据文件、测试向量与跨语言互操作。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 读取一律做边界检查；varint 超过 10 字节、长度字段为负、块字节数不足
//    都返回 false；
//  * 写入不做异常抛出；除目标 vector 外不分配；
//  * 数组写出单块 + 结束符 0；读取同时支持正/负块计数；
//  * float/double 用 memcpy 做位模式转换（不依赖 union 类型双关）。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <cstring>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Formats
{
    /// <summary>Avro 二进制编码原语。</summary>
    class AvroBinary final
    {
    public:
        /// <summary>构造 <c>AvroBinary</c>：按参数初始化实例。</summary>
        AvroBinary() = delete;

        /// <summary>zigzag 编码。</summary>
        [[nodiscard]] static UInt64 ZigZagEncode(Int64 value) noexcept
        {
            return (static_cast<UInt64>(value) << 1)
                   ^ static_cast<UInt64>(value >> 63);
        }

        /// <summary>zigzag 解码。</summary>
        [[nodiscard]] static Int64 ZigZagDecode(UInt64 value) noexcept
        {
            return static_cast<Int64>((value >> 1)
                                      ^ (0ull - (value & 1ull)));
        }

        /// <summary>写 long（zigzag + varint）。</summary>
        static void WriteLong(Int64 value, std::vector<UInt8>& output)
        {
            UInt64 encoded = ZigZagEncode(value);
            while (encoded >= 0x80)
            {
                output.push_back(static_cast<UInt8>((encoded & 0x7F) | 0x80));
                encoded >>= 7;
            }
            output.push_back(static_cast<UInt8>(encoded));
        }

        /// <summary>写 int（与 long 相同，按 32 位语义由调用方保证）。</summary>
        static void WriteInt(Int32 value, std::vector<UInt8>& output)
        {
            WriteLong(static_cast<Int64>(value), output);
        }

        /// <summary>读 long。</summary>
        [[nodiscard]] static bool ReadLong(const UInt8* data, SizeType size,
                                           Int64& value,
                                           SizeType& consumed) noexcept
        {
            value = 0;
            consumed = 0;
            UInt64 result = 0;
            SizeType shift = 0;
            SizeType index = 0;
            while (index < size && index < 10)
            {
                const UInt8 byte = data[index++];
                if (shift == 63 && (byte & 0xFE) != 0)
                {
                    return false;  // 第 10 字节只有最低位可用
                }
                result |= static_cast<UInt64>(byte & 0x7F) << shift;
                if ((byte & 0x80) == 0)
                {
                    value = ZigZagDecode(result);
                    consumed = index;
                    return true;
                }
                shift += 7;
            }
            return false;
        }

        /// <summary>读 int。</summary>
        [[nodiscard]] static bool ReadInt(const UInt8* data, SizeType size,
                                          Int32& value,
                                          SizeType& consumed) noexcept
        {
            Int64 wide = 0;
            if (!ReadLong(data, size, wide, consumed))
            {
                return false;
            }
            if (wide < std::numeric_limits<Int32>::min()
                || wide > std::numeric_limits<Int32>::max())
            {
                return false;
            }
            value = static_cast<Int32>(wide);
            return true;
        }

        /// <summary>写布尔。</summary>
        static void WriteBoolean(bool value, std::vector<UInt8>& output)
        {
            output.push_back(value ? 1 : 0);
        }

        /// <summary>读布尔（只接受 0/1）。</summary>
        [[nodiscard]] static bool ReadBoolean(const UInt8* data, SizeType size,
                                              bool& value,
                                              SizeType& consumed) noexcept
        {
            consumed = 0;
            if (size < 1 || data[0] > 1)
            {
                return false;
            }
            value = data[0] != 0;
            consumed = 1;
            return true;
        }

        /// <summary>写 float（IEEE 754 小端）。</summary>
        static void WriteFloat(Float32 value, std::vector<UInt8>& output)
        {
            UInt32 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            for (SizeType index = 0; index < 4; ++index)
            {
                output.push_back(static_cast<UInt8>((bits >> (8 * index)) & 0xFF));
            }
        }

        /// <summary>读 float。</summary>
        [[nodiscard]] static bool ReadFloat(const UInt8* data, SizeType size,
                                            Float32& value,
                                            SizeType& consumed) noexcept
        {
            consumed = 0;
            if (size < 4)
            {
                return false;
            }
            UInt32 bits = 0;
            for (SizeType index = 0; index < 4; ++index)
            {
                bits |= static_cast<UInt32>(data[index]) << (8 * index);
            }
            std::memcpy(&value, &bits, sizeof(value));
            consumed = 4;
            return true;
        }

        /// <summary>写 double（IEEE 754 小端）。</summary>
        static void WriteDouble(Float64 value, std::vector<UInt8>& output)
        {
            UInt64 bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            for (SizeType index = 0; index < 8; ++index)
            {
                output.push_back(static_cast<UInt8>((bits >> (8 * index)) & 0xFF));
            }
        }

        /// <summary>读 double。</summary>
        [[nodiscard]] static bool ReadDouble(const UInt8* data, SizeType size,
                                             Float64& value,
                                             SizeType& consumed) noexcept
        {
            consumed = 0;
            if (size < 8)
            {
                return false;
            }
            UInt64 bits = 0;
            for (SizeType index = 0; index < 8; ++index)
            {
                bits |= static_cast<UInt64>(data[index]) << (8 * index);
            }
            std::memcpy(&value, &bits, sizeof(value));
            consumed = 8;
            return true;
        }

        /// <summary>写 bytes（长度 + 原始字节）。</summary>
        static void WriteBytes(const UInt8* data, SizeType size,
                               std::vector<UInt8>& output)
        {
            WriteLong(static_cast<Int64>(size), output);
            if (size != 0)
            {
                output.insert(output.end(), data, data + size);
            }
        }

        /// <summary>写 bytes（vector）。</summary>
        static void WriteBytes(const std::vector<UInt8>& value,
                               std::vector<UInt8>& output)
        {
            WriteBytes(value.data(), value.size(), output);
        }

        /// <summary>读 bytes；负长度或越界失败。</summary>
        [[nodiscard]] static bool ReadBytes(const UInt8* data, SizeType size,
                                            std::vector<UInt8>& value,
                                            SizeType& consumed) noexcept
        {
            value.clear();
            consumed = 0;
            Int64 length = 0;
            SizeType prefix = 0;
            if (!ReadLong(data, size, length, prefix) || length < 0)
            {
                return false;
            }
            if (static_cast<UInt64>(length) > size - prefix)
            {
                return false;
            }
            value.assign(data + prefix,
                         data + prefix + static_cast<SizeType>(length));
            consumed = prefix + static_cast<SizeType>(length);
            return true;
        }

        /// <summary>写 string（UTF-8 字节序列）。</summary>
        static void WriteString(const std::string& value,
                                std::vector<UInt8>& output)
        {
            WriteBytes(reinterpret_cast<const UInt8*>(value.data()),
                       value.size(), output);
        }

        /// <summary>读 string。</summary>
        [[nodiscard]] static bool ReadString(const UInt8* data, SizeType size,
                                             std::string& value,
                                             SizeType& consumed) noexcept
        {
            std::vector<UInt8> bytes;
            if (!ReadBytes(data, size, bytes, consumed))
            {
                value.clear();
                return false;
            }
            value.assign(reinterpret_cast<const char*>(bytes.data()),
                         bytes.size());
            return true;
        }

        /// <summary>
        /// 读数组/映射块头：count=0 表示结束；count&lt;0 时 blockSize 为块字节数。
        /// </summary>
        [[nodiscard]] static bool ReadBlockHeader(const UInt8* data, SizeType size,
                                                  Int64& count, Int64& blockSize,
                                                  SizeType& consumed) noexcept
        {
            count = 0;
            blockSize = -1;
            if (!ReadLong(data, size, count, consumed))
            {
                return false;
            }
            if (count < 0)
            {
                if (count == std::numeric_limits<Int64>::min())
                {
                    return false;
                }
                count = -count;
                SizeType extra = 0;
                if (!ReadLong(data + consumed, size - consumed, blockSize, extra))
                {
                    return false;
                }
                if (blockSize < 0)
                {
                    return false;
                }
                consumed += extra;
            }
            return true;
        }

        /// <summary>写数组开头（空数组直接写结束符）。</summary>
        static void WriteArrayStart(SizeType count, std::vector<UInt8>& output)
        {
            WriteLong(static_cast<Int64>(count), output);
        }

        /// <summary>写数组结束符。</summary>
        static void WriteArrayEnd(std::vector<UInt8>& output)
        {
            output.push_back(0);
        }

        /// <summary>写 long 数组（单块）。</summary>
        static void WriteLongArray(const std::vector<Int64>& values,
                                   std::vector<UInt8>& output)
        {
            if (values.empty())
            {
                WriteArrayEnd(output);
                return;
            }
            WriteArrayStart(values.size(), output);
            for (const Int64 value : values)
            {
                WriteLong(value, output);
            }
            WriteArrayEnd(output);
        }

        /// <summary>读 long 数组。</summary>
        [[nodiscard]] static bool ReadLongArray(const UInt8* data, SizeType size,
                                                std::vector<Int64>& values,
                                                SizeType& consumed)
        {
            values.clear();
            consumed = 0;
            for (;;)
            {
                Int64 count = 0;
                Int64 blockSize = -1;
                SizeType header = 0;
                if (!ReadBlockHeader(data + consumed, size - consumed, count,
                                     blockSize, header))
                {
                    values.clear();
                    return false;
                }
                consumed += header;
                if (count == 0)
                {
                    return true;
                }
                const SizeType blockStart = consumed;
                for (Int64 index = 0; index < count; ++index)
                {
                    Int64 value = 0;
                    SizeType part = 0;
                    if (!ReadLong(data + consumed, size - consumed, value, part))
                    {
                        values.clear();
                        return false;
                    }
                    consumed += part;
                    values.push_back(value);
                }
                if (blockSize >= 0
                    && static_cast<UInt64>(consumed - blockStart)
                           != static_cast<UInt64>(blockSize))
                {
                    values.clear();
                    return false;
                }
            }
        }

        /// <summary>写 string 数组（单块）。</summary>
        static void WriteStringArray(const std::vector<std::string>& values,
                                     std::vector<UInt8>& output)
        {
            if (values.empty())
            {
                WriteArrayEnd(output);
                return;
            }
            WriteArrayStart(values.size(), output);
            for (const std::string& value : values)
            {
                WriteString(value, output);
            }
            WriteArrayEnd(output);
        }

        /// <summary>读 string 数组。</summary>
        [[nodiscard]] static bool ReadStringArray(const UInt8* data, SizeType size,
                                                  std::vector<std::string>& values,
                                                  SizeType& consumed)
        {
            values.clear();
            consumed = 0;
            for (;;)
            {
                Int64 count = 0;
                Int64 blockSize = -1;
                SizeType header = 0;
                if (!ReadBlockHeader(data + consumed, size - consumed, count,
                                     blockSize, header))
                {
                    values.clear();
                    return false;
                }
                consumed += header;
                if (count == 0)
                {
                    return true;
                }
                const SizeType blockStart = consumed;
                for (Int64 index = 0; index < count; ++index)
                {
                    std::string value;
                    SizeType part = 0;
                    if (!ReadString(data + consumed, size - consumed, value, part))
                    {
                        values.clear();
                        return false;
                    }
                    consumed += part;
                    values.push_back(std::move(value));
                }
                if (blockSize >= 0
                    && static_cast<UInt64>(consumed - blockStart)
                           != static_cast<UInt64>(blockSize))
                {
                    values.clear();
                    return false;
                }
            }
        }

        /// <summary>写 string→long 映射（单块）。</summary>
        static void WriteStringLongMap(
            const std::vector<std::pair<std::string, Int64>>& entries,
            std::vector<UInt8>& output)
        {
            if (entries.empty())
            {
                WriteArrayEnd(output);
                return;
            }
            WriteArrayStart(entries.size(), output);
            for (const auto& entry : entries)
            {
                WriteString(entry.first, output);
                WriteLong(entry.second, output);
            }
            WriteArrayEnd(output);
        }

        /// <summary>读 string→long 映射。</summary>
        [[nodiscard]] static bool ReadStringLongMap(
            const UInt8* data, SizeType size,
            std::vector<std::pair<std::string, Int64>>& entries,
            SizeType& consumed)
        {
            entries.clear();
            consumed = 0;
            for (;;)
            {
                Int64 count = 0;
                Int64 blockSize = -1;
                SizeType header = 0;
                if (!ReadBlockHeader(data + consumed, size - consumed, count,
                                     blockSize, header))
                {
                    entries.clear();
                    return false;
                }
                consumed += header;
                if (count == 0)
                {
                    return true;
                }
                const SizeType blockStart = consumed;
                for (Int64 index = 0; index < count; ++index)
                {
                    std::string key;
                    Int64 value = 0;
                    SizeType part = 0;
                    if (!ReadString(data + consumed, size - consumed, key, part))
                    {
                        entries.clear();
                        return false;
                    }
                    consumed += part;
                    if (!ReadLong(data + consumed, size - consumed, value, part))
                    {
                        entries.clear();
                        return false;
                    }
                    consumed += part;
                    entries.emplace_back(std::move(key), value);
                }
                if (blockSize >= 0
                    && static_cast<UInt64>(consumed - blockStart)
                           != static_cast<UInt64>(blockSize))
                {
                    entries.clear();
                    return false;
                }
            }
        }
    };
}  // namespace ASL::Formats
