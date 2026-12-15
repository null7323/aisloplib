#pragma once

// ============================================================================
//  ASL/IO/Compression/Lz4Frame.h
//  LZ4 frame container: independent blocks, optional checksums and size limits.
// ============================================================================

#include "Lz4.h"
#include "../../Collections/Span.h"
#include "../Hashing/Hashing.h"

#include <limits>

namespace ASL::IO::Compression
{
    /// <summary>类型 <c>Lz4FrameBlockMode</c>：职责与用法见下列公开成员。</summary>
    enum class Lz4FrameBlockMode : UInt8
    {
        /// <summary>枚举值 <c>Independent</c>。</summary>
        Independent = 0,
        /// <summary>枚举值 <c>Linked</c>。</summary>
        Linked = 1
    };

    /// <summary>类型 <c>Lz4FrameOptions</c>：职责与用法见下列公开成员。</summary>
    struct Lz4FrameOptions final
    {
        /// <summary>字段 <c>BlockMode</c>：保存所属类型的状态。</summary>
        Lz4FrameBlockMode BlockMode = Lz4FrameBlockMode::Independent;
        /// <summary>字段 <c>BlockChecksum</c>：保存所属类型的状态。</summary>
        bool BlockChecksum = false;
        /// <summary>字段 <c>ContentChecksum</c>：保存所属类型的状态。</summary>
        bool ContentChecksum = false;
        /// <summary>字段 <c>IncludeContentSize</c>：保存所属类型的状态。</summary>
        bool IncludeContentSize = true;
        /// <summary>字段 <c>BlockSize</c>：保存所属类型的状态。</summary>
        SizeType BlockSize = 64 * 1024;
    };

    /// <summary>类型 <c>Lz4Frame</c>：职责与用法见下列公开成员。</summary>
    class Lz4Frame final
    {
    private:
        static constexpr UInt32 Magic = 0x184D2204u;
        static constexpr SizeType MinimumBlockSize = 64 * 1024;
        static constexpr SizeType MaximumBlockSize = 4 * 1024 * 1024;

        [[nodiscard]] static UInt32 Read32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) |
                   (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[3]) << 24);
        }

        [[nodiscard]] static UInt64 Read64(const Byte* data) noexcept
        {
            UInt64 value = 0;
            for (SizeType i = 0; i < 8; ++i)
            {
                value |= static_cast<UInt64>(data[i]) << (i * 8);
            }
            return value;
        }

        static void Write32(Collections::List<Byte>& output, UInt32 value)
        {
            output.PushBack(static_cast<Byte>(value & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 16) & 0xFFu));
            output.PushBack(static_cast<Byte>((value >> 24) & 0xFFu));
        }

        static void Write64(Collections::List<Byte>& output, UInt64 value)
        {
            for (SizeType i = 0; i < 8; ++i)
            {
                output.PushBack(static_cast<Byte>((value >> (i * 8)) & 0xFFu));
            }
        }

        [[nodiscard]] static Byte HeaderChecksum(const Collections::List<Byte>& descriptor,
                                                 SizeType start) noexcept
        {
            const UInt32 hash = IO::Hashing::XxHash32::Hash(
                descriptor.Data() + start, descriptor.Count() - start);
            return static_cast<Byte>((hash >> 8) & 0xFFu);
        }

        [[nodiscard]] static int BlockCode(SizeType blockSize) noexcept
        {
            switch (blockSize)
            {
            case 64 * 1024: return 4;
            case 256 * 1024: return 5;
            case 1024 * 1024: return 6;
            case 4 * 1024 * 1024: return 7;
            default: return 0;
            }
        }

        [[nodiscard]] static SizeType DecodeBlockSize(Byte code) noexcept
        {
            switch (code)
            {
            case 4: return 64 * 1024;
            case 5: return 256 * 1024;
            case 6: return 1024 * 1024;
            case 7: return 4 * 1024 * 1024;
            default: return 0;
            }
        }

        [[nodiscard]] static bool IsValidBlockSize(SizeType size) noexcept
        {
            return BlockCode(size) != 0;
        }

    public:
        /// <summary>函数 <c>Compress</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Collections::List<Byte> Compress(
            Collections::Span<const Byte> input,
            const Lz4FrameOptions& options = Lz4FrameOptions())
        {
            Collections::List<Byte> output;
            if (options.BlockMode != Lz4FrameBlockMode::Independent ||
                !IsValidBlockSize(options.BlockSize))
            {
                return output;
            }
            const Byte* data = input.Data();
            const SizeType length = input.Count();
            if (data == nullptr && length != 0) { return output; }
            if (options.IncludeContentSize &&
                static_cast<UInt64>(length) > (std::numeric_limits<UInt64>::max)())
            {
                return output;
            }

            output.Reserve(length + 64);
            Write32(output, Magic);
            const SizeType descriptorStart = output.Count();
            Byte flags = 0x40u | 0x20u;
            if (options.BlockChecksum) { flags = static_cast<Byte>(flags | 0x10u); }
            if (options.IncludeContentSize) { flags = static_cast<Byte>(flags | 0x08u); }
            if (options.ContentChecksum) { flags = static_cast<Byte>(flags | 0x04u); }
            output.PushBack(flags);
            output.PushBack(static_cast<Byte>(BlockCode(options.BlockSize) << 4));
            if (options.IncludeContentSize) { Write64(output, static_cast<UInt64>(length)); }
            output.PushBack(HeaderChecksum(output, descriptorStart));

            SizeType offset = 0;
            while (offset < length)
            {
                const SizeType count = (length - offset < options.BlockSize)
                                           ? length - offset : options.BlockSize;
                Collections::List<Byte> packed = Lz4::Compress(data + offset, count);
                const bool raw = packed.IsEmpty() || packed.Count() >= count;
                const UInt32 storedSize = static_cast<UInt32>(raw ? count : packed.Count());
                Write32(output, raw ? (storedSize | 0x80000000u) : storedSize);
                if (raw)
                {
                    output.PushRange(data + offset, count);
                    if (options.BlockChecksum)
                    {
                        Write32(output, IO::Hashing::XxHash32::Hash(data + offset, count));
                    }
                }
                else
                {
                    output.PushRange(packed.Data(), packed.Count());
                    if (options.BlockChecksum)
                    {
                        Write32(output, IO::Hashing::XxHash32::Hash(packed.Data(), packed.Count()));
                    }
                }
                offset += count;
            }
            Write32(output, 0);
            if (options.ContentChecksum)
            {
                Write32(output, IO::Hashing::XxHash32::Hash(data, length));
            }
            return output;
        }

        /// <summary>函数 <c>TryDecompress</c>：按参数完成对应操作。</summary>
        /// <param name="frame">输入参数 <c>frame</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <param name="maxOutputSize">输入参数 <c>maxOutputSize</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryDecompress(
            Collections::Span<const Byte> frame,
            Collections::List<Byte>& output,
            SizeType maxOutputSize = 0)
        {
            const Byte* data = frame.Data();
            const SizeType length = frame.Count();
            if (data == nullptr || length < 7) { return false; }
            if (Read32(data) != Magic) { return false; }
            SizeType index = 4;
            const Byte flags = data[index++];
            const Byte descriptor = data[index++];
            if ((flags & 0xC0u) != 0x40u || (flags & 0x02u) != 0 ||
                (flags & 0x01u) != 0 || (descriptor & 0x8Fu) != 0)
            {
                return false;
            }
            const bool independent = (flags & 0x20u) != 0;
            const bool blockChecksum = (flags & 0x10u) != 0;
            const bool hasContentSize = (flags & 0x08u) != 0;
            const bool contentChecksum = (flags & 0x04u) != 0;
            if (!independent) { return false; }
            const SizeType blockSize = DecodeBlockSize(static_cast<Byte>(descriptor >> 4));
            if (blockSize == 0) { return false; }

            UInt64 expectedSize = 0;
            if (hasContentSize)
            {
                if (length - index < 8) { return false; }
                expectedSize = Read64(data + index);
                index += 8;
            }
            if (index >= length) { return false; }
            const Byte expectedHeaderChecksum = data[index++];
            const SizeType descriptorLength = hasContentSize ? 10 : 2;
            if (index < descriptorLength + 5 ||
                ((IO::Hashing::XxHash32::Hash(data + 4, descriptorLength) >> 8) & 0xFFu) !=
                    static_cast<UInt32>(expectedHeaderChecksum))
            {
                return false;
            }
            if (maxOutputSize != 0 && hasContentSize && expectedSize > maxOutputSize)
            {
                return false;
            }

            Collections::List<Byte> restored;
            if (hasContentSize && expectedSize <= (std::numeric_limits<SizeType>::max)())
            {
                restored.Reserve(static_cast<SizeType>(expectedSize));
            }
            while (true)
            {
                if (length - index < 4) { return false; }
                const UInt32 blockHeader = Read32(data + index);
                index += 4;
                if (blockHeader == 0) { break; }
                const bool raw = (blockHeader & 0x80000000u) != 0;
                const UInt32 blockLength = blockHeader & 0x7FFFFFFFu;
                if (blockLength == 0 || blockLength > blockSize ||
                    static_cast<SizeType>(blockLength) > length - index)
                {
                    return false;
                }
                const Byte* block = data + index;
                if (raw)
                {
                    if (maxOutputSize != 0 &&
                        (blockLength > maxOutputSize || restored.Count() > maxOutputSize - blockLength))
                    {
                        return false;
                    }
                    restored.PushRange(block, blockLength);
                }
                else
                {
                    Collections::List<Byte> decoded;
                    const SizeType remainingLimit = maxOutputSize == 0
                                                        ? 0 : maxOutputSize - restored.Count();
                    if (!Lz4::TryDecompress(block, blockLength, decoded, remainingLimit))
                    {
                        return false;
                    }
                    if (decoded.Count() > blockSize ||
                        (maxOutputSize != 0 && decoded.Count() > maxOutputSize - restored.Count()))
                    {
                        return false;
                    }
                    restored.AddRange(decoded);
                }
                index += blockLength;
                if (blockChecksum)
                {
                    if (length - index < 4 ||
                        Read32(data + index) != IO::Hashing::XxHash32::Hash(block, blockLength))
                    {
                        return false;
                    }
                    index += 4;
                }
            }
            if (hasContentSize && restored.Count() != expectedSize)
            {
                return false;
            }
            if (contentChecksum)
            {
                if (length - index < 4 ||
                    Read32(data + index) != IO::Hashing::XxHash32::Hash(restored.Data(), restored.Count()))
                {
                    return false;
                }
                index += 4;
            }
            if (index != length) { return false; }
            output = std::move(restored);
            return true;
        }
    };
}
