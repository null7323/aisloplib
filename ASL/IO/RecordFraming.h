#pragma once

#include "Stream.h"
#include "Hashing/Crc32C.h"

#include <limits>

namespace ASL::IO
{
    /// <summary>类型 <c>FrameWriter</c>：职责与用法见下列公开成员。</summary>
    class FrameWriter
    {
        Stream& stream;
        bool withCrc32C;

        static bool WriteAll(Stream& target, const void* data, SizeType length)
        {
            const Byte* cursor = static_cast<const Byte*>(data);
            while (length != 0)
            {
                const Int64 written = target.Write(cursor, length);
                if (written <= 0 || static_cast<UInt64>(written) > length)
                {
                    return false;
                }
                cursor += static_cast<SizeType>(written);
                length -= static_cast<SizeType>(written);
            }
            return true;
        }

    public:
        /// <summary>构造 <c>FrameWriter</c>：按参数初始化实例。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="includeCrc32C">输入参数 <c>includeCrc32C</c>。</param>
        explicit FrameWriter(Stream& destination, bool includeCrc32C = false) noexcept
            : stream(destination), withCrc32C(includeCrc32C)
        {}

        /// <summary>函数 <c>WriteFrame</c>：按参数完成对应操作。</summary>
        /// <param name="payload">输入参数 <c>payload</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool WriteFrame(Collections::Span<const Byte> payload)
        {
            if (payload.Count() > std::numeric_limits<UInt32>::max())
            {
                Runtime::ThrowHelpers::ThrowOverflow();
            }
            Byte header[4];
            const UInt32 length = static_cast<UInt32>(payload.Count());
            for (SizeType i = 0; i < 4; ++i)
            {
                header[i] = static_cast<Byte>(length >> (24 - i * 8));
            }
            if (!WriteAll(stream, header, sizeof(header)) ||
                !WriteAll(stream, payload.Data(), payload.Count()))
            {
                return false;
            }
            if (withCrc32C)
            {
                Byte checksum[4];
                const UInt32 crc = Hashing::Crc32C::Hash(payload.Data(), payload.Count());
                for (SizeType i = 0; i < 4; ++i)
                {
                    checksum[i] = static_cast<Byte>(crc >> (24 - i * 8));
                }
                return WriteAll(stream, checksum, sizeof(checksum));
            }
            return true;
        }

        /// <summary>函数 <c>WriteFrame</c>：按参数完成对应操作。</summary>
        /// <param name="payload">输入参数 <c>payload</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool WriteFrame(const Collections::List<Byte>& payload)
        {
            return WriteFrame(payload.AsSpan());
        }
    };

    /// <summary>类型 <c>FrameReader</c>：职责与用法见下列公开成员。</summary>
    class FrameReader
    {
        Stream& stream;
        bool withCrc32C;
        UInt32 maxFrameLength;

        static void ReadExactly(Stream& source, void* data, SizeType length)
        {
            Byte* cursor = static_cast<Byte*>(data);
            while (length != 0)
            {
                const Int64 read = source.Read(cursor, length);
                if (read < 0 || static_cast<UInt64>(read) > length)
                {
                    Runtime::ThrowHelpers::ThrowIOException("Frame stream read failed");
                }
                if (read == 0)
                {
                    Runtime::ThrowHelpers::ThrowEndOfStream();
                }
                cursor += static_cast<SizeType>(read);
                length -= static_cast<SizeType>(read);
            }
        }

    public:
        /// <summary>构造 <c>FrameReader</c>：按参数初始化实例。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="expectCrc32C">输入参数 <c>expectCrc32C</c>。</param>
        /// <param name="maximumFrameLength">输入参数 <c>maximumFrameLength</c>。</param>
        explicit FrameReader(Stream& source, bool expectCrc32C = false,
                             UInt32 maximumFrameLength = 64u * 1024u * 1024u) noexcept
            : stream(source), withCrc32C(expectCrc32C), maxFrameLength(maximumFrameLength)
        {}

        /// <summary>函数 <c>ReadFrame</c>：按参数完成对应操作。</summary>
        /// <param name="payload">输入参数 <c>payload</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool ReadFrame(Collections::List<Byte>& payload)
        {
            Byte header[4];
            const Int64 first = stream.Read(header, 1);
            if (first == 0)
            {
                return false;
            }
            if (first < 0)
            {
                Runtime::ThrowHelpers::ThrowIOException("Frame stream read failed");
            }
            if (first != 1)
            {
                Runtime::ThrowHelpers::ThrowIOException("Invalid frame stream read count");
            }
            ReadExactly(stream, header + 1, 3);
            const UInt32 length = (static_cast<UInt32>(header[0]) << 24) |
                                  (static_cast<UInt32>(header[1]) << 16) |
                                  (static_cast<UInt32>(header[2]) << 8) |
                                  static_cast<UInt32>(header[3]);
            if (length > maxFrameLength || length > payload.MaxSize())
            {
                Runtime::ThrowHelpers::ThrowInvalidData("Frame length exceeds the configured limit");
            }

            payload.Resize(length);
            if (length != 0)
            {
                ReadExactly(stream, payload.Data(), length);
            }
            if (withCrc32C)
            {
                Byte checksum[4];
                ReadExactly(stream, checksum, sizeof(checksum));
                const UInt32 expected = (static_cast<UInt32>(checksum[0]) << 24) |
                                        (static_cast<UInt32>(checksum[1]) << 16) |
                                        (static_cast<UInt32>(checksum[2]) << 8) |
                                        static_cast<UInt32>(checksum[3]);
                if (Hashing::Crc32C::Hash(payload.Data(), payload.Count()) != expected)
                {
                    Runtime::ThrowHelpers::ThrowInvalidData("Frame CRC32C mismatch");
                }
            }
            return true;
        }
    };
}
