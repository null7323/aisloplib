#pragma once

// ============================================================================
//  ASL/Buffers/Text/Base64.h
//  UTF-8 字节流上的 Base64（对应 System.Buffers.Text.Base64）
//
//  与 Convert::ToBase64String 的区别
//  --------------------------------------------------------------------------
//  * 这里的输入输出都是**字节**，不经过 UTF-16 字符串，适合直接处理二进制；
//  * 用 OperationStatus 表达"目标太小 / 数据还不完整 / 数据非法"，
//    可以在流式场景里分块调用（isFinalBlock = false 时保留末尾不完整的
//    3 字节量子，等下一块数据到了再一起编码）。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Collections/Span.h"
#include "../../Core/Types.h"
#include "../OperationStatus.h"

namespace ASL::Buffers::Text
{
    /// <summary>类型 <c>Base64</c>：职责与用法见下列公开成员。</summary>
    class Base64 final
    {
    private:
        static constexpr char EncodeTable[] =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

        /// <summary>解码表：-1 非法，-2 表示空白（跳过），-3 表示填充 '='</summary>
        struct DecodeTableHolder
        {
            /// <summary>字段 <c>Values</c>：保存所属类型的状态。</summary>
            Int8 Values[256];

            /// <summary>提供 <c>DecodeTableHolder</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            constexpr DecodeTableHolder() noexcept
                : Values()
            {
                for (Int32 i = 0; i < 256; ++i)
                {
                    Values[i] = -1;
                }
                const char* alphabet = EncodeTable;
                for (Int32 i = 0; i < 64; ++i)
                {
                    Values[static_cast<UInt8>(alphabet[i])] = static_cast<Int8>(i);
                }
                Values[static_cast<UInt8>('=')] = -3;
                Values[static_cast<UInt8>(' ')] = -2;
                Values[static_cast<UInt8>('\t')] = -2;
                Values[static_cast<UInt8>('\r')] = -2;
                Values[static_cast<UInt8>('\n')] = -2;
            }
        };

        /// <summary>提供 <c>DecodeTable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const DecodeTableHolder& DecodeTable() noexcept
        {
            static const DecodeTableHolder table;
            return table;
        }

    public:
        /// <summary>获取 <c>GetMaxEncodedToUtf8Length</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="sourceLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static Int32 GetMaxEncodedToUtf8Length(SizeType sourceLength) noexcept
        {
            // 每 3 字节 → 4 字符，向上取整
            return static_cast<Int32>((sourceLength + 2) / 3 * 4);
        }

        /// <summary>获取 <c>GetMaxDecodedFromUtf8Length</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="sourceLength">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static Int32 GetMaxDecodedFromUtf8Length(SizeType sourceLength) noexcept
        {
            return static_cast<Int32>((sourceLength + 3) / 4 * 3);
        }

        /// <summary>编码；成功时 bytesConsumed == source.Count()、Done</summary>
        [[nodiscard]] static OperationStatus EncodeToUtf8(Collections::Span<const Byte> source,
                                                          Collections::Span<Byte> destination,
                                                          SizeType& bytesConsumed, SizeType& bytesWritten,
                                                          bool isFinalBlock = true) noexcept
        {
            bytesConsumed = 0;
            bytesWritten = 0;

            SizeType fullQuanta = source.Count() / 3;
            SizeType tail = source.Count() - fullQuanta * 3;
            SizeType quanta = fullQuanta + ((isFinalBlock && tail > 0) ? 1 : 0);

            if (destination.Count() < quanta * 4)
            {
                return OperationStatus::DestinationTooSmall;
            }

            SizeType readIndex = 0;
            SizeType writeIndex = 0;
            for (SizeType i = 0; i < quanta; ++i)
            {
                UInt32 chunk = 0;
                SizeType available = source.Count() - readIndex;
                SizeType take = available < 3 ? available : 3;
                for (SizeType b = 0; b < 3; ++b)
                {
                    chunk <<= 8;
                    if (b < take)
                    {
                        chunk |= source[readIndex + b];
                    }
                }

                Byte quad[4];
                quad[0] = static_cast<Byte>(EncodeTable[(chunk >> 18) & 0x3F]);
                quad[1] = static_cast<Byte>(EncodeTable[(chunk >> 12) & 0x3F]);
                quad[2] = take > 1 ? static_cast<Byte>(EncodeTable[(chunk >> 6) & 0x3F]) : static_cast<Byte>('=');
                quad[3] = take > 2 ? static_cast<Byte>(EncodeTable[chunk & 0x3F]) : static_cast<Byte>('=');

                for (SizeType q = 0; q < 4; ++q)
                {
                    destination[writeIndex + q] = quad[q];
                }
                readIndex += take;
                writeIndex += 4;
            }

            bytesConsumed = readIndex;
            bytesWritten = writeIndex;
            return OperationStatus::Done;
        }

        /// <summary>解码；末尾不完整的量子在 isFinalBlock = false 时留给下一块</summary>
        [[nodiscard]] static OperationStatus DecodeFromUtf8(Collections::Span<const Byte> source,
                                                            Collections::Span<Byte> destination,
                                                            SizeType& bytesConsumed, SizeType& bytesWritten,
                                                            bool isFinalBlock = true) noexcept
        {
            bytesConsumed = 0;
            bytesWritten = 0;
            const DecodeTableHolder& table = DecodeTable();

            UInt32 accumulator = 0;
            Int32 bitCount = 0;
            SizeType readIndex = 0;
            SizeType writeIndex = 0;
            bool sawPadding = false;

            while (readIndex < source.Count())
            {
                Int8 decoded = table.Values[source[readIndex]];

                if (decoded == -2)
                {
                    ++readIndex;   // 空白：跳过（.NET 同样忽略换行）
                    continue;
                }
                if (decoded == -1)
                {
                    return OperationStatus::InvalidData;
                }
                if (decoded == -3)
                {
                    sawPadding = true;
                    ++readIndex;
                    continue;
                }
                if (sawPadding)
                {
                    // 填充之后不允许再出现有效字符
                    return OperationStatus::InvalidData;
                }

                accumulator = (accumulator << 6) | static_cast<UInt32>(decoded);
                bitCount += 6;
                ++readIndex;

                if (bitCount >= 8)
                {
                    bitCount -= 8;
                    Byte value = static_cast<Byte>((accumulator >> bitCount) & 0xFF);
                    if (writeIndex >= destination.Count())
                    {
                        return OperationStatus::DestinationTooSmall;
                    }
                    destination[writeIndex++] = value;
                }
            }

            bytesConsumed = readIndex;
            bytesWritten = writeIndex;
            if (bitCount >= 6)
            {
                // 还剩 6 位以上：说明最后一个 4 字符量子不完整
                return (isFinalBlock && sawPadding) ? OperationStatus::Done
                                                    : OperationStatus::NeedMoreData;
            }
            return OperationStatus::Done;
        }

        // --------------------------------------------------------------------
        // 便捷封装：整块编码 / 解码
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Encode(Collections::Span<const Byte> source, Collections::List<Byte>& destination)
        {
            destination.Resize(static_cast<SizeType>(GetMaxEncodedToUtf8Length(source.Count())));
            SizeType consumed = 0;
            SizeType written = 0;
            OperationStatus status = EncodeToUtf8(source, Collections::Span<Byte>(destination.Data(),
                                                                                 destination.Count()),
                                                  consumed, written, true);
            if (status != OperationStatus::Done)
            {
                destination.Clear();
                return;
            }
            destination.Resize(written);
        }

        /// <summary>函数 <c>TryDecode</c>：按参数完成对应操作。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryDecode(Collections::Span<const Byte> source,
                                             Collections::List<Byte>& destination)
        {
            destination.Resize(static_cast<SizeType>(GetMaxDecodedFromUtf8Length(source.Count())));
            SizeType consumed = 0;
            SizeType written = 0;
            OperationStatus status = DecodeFromUtf8(source,
                                                    Collections::Span<Byte>(destination.Data(),
                                                                            destination.Count()),
                                                    consumed, written, true);
            if (status != OperationStatus::Done)
            {
                destination.Clear();
                return false;
            }
            destination.Resize(written);
            return true;
        }
    };
}  // namespace ASL::Buffers::Text
