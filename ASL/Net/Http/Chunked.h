#pragma once

// ============================================================================
//  ASL/Net/Http/Chunked.h
//  Incremental HTTP/1.1 chunked transfer coding.
// ============================================================================

#include "Headers.h"
#include "../../Collections/List.h"
#include "../../Collections/Span.h"
#include "../../Core/Types.h"
#include "../../String.h"

#include <limits>

namespace ASL::Net::Http
{
    /// <summary>类型 <c>ChunkedParseError</c>：职责与用法见下列公开成员。</summary>
    enum class ChunkedParseError : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>NeedMoreData</c>。</summary>
        NeedMoreData,
        /// <summary>枚举值 <c>InvalidSize</c>。</summary>
        InvalidSize,
        /// <summary>枚举值 <c>InvalidTerminator</c>。</summary>
        InvalidTerminator,
        /// <summary>枚举值 <c>InvalidTrailer</c>。</summary>
        InvalidTrailer,
        /// <summary>枚举值 <c>BodyTooLarge</c>。</summary>
        BodyTooLarge,
        /// <summary>枚举值 <c>UnexpectedEnd</c>。</summary>
        UnexpectedEnd
    };

    /// <summary>类型 <c>ChunkedParseResult</c>：职责与用法见下列公开成员。</summary>
    struct ChunkedParseResult final
    {
        /// <summary>字段 <c>Error</c>：保存所属类型的状态。</summary>
        ChunkedParseError Error = ChunkedParseError::None;
        /// <summary>字段 <c>Consumed</c>：保存所属类型的状态。</summary>
        SizeType Consumed = 0;
        /// <summary>字段 <c>Complete</c>：保存所属类型的状态。</summary>
        bool Complete = false;

        /// <summary>函数 <c>Succeeded</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Succeeded() const noexcept
        {
            return Error == ChunkedParseError::None && Complete;
        }
        /// <summary>函数 <c>NeedMore</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool NeedMore() const noexcept
        {
            return Error == ChunkedParseError::NeedMoreData;
        }
    };

    /// <summary>类型 <c>ChunkedDecoder</c>：职责与用法见下列公开成员。</summary>
    class ChunkedDecoder final
    {
    private:
        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        enum class State : UInt8
        {
            /// <summary>枚举值 <c>Size</c>。</summary>
            Size,
            /// <summary>枚举值 <c>Data</c>。</summary>
            Data,
            /// <summary>枚举值 <c>DataTerminator</c>。</summary>
            DataTerminator,
            /// <summary>枚举值 <c>Trailers</c>。</summary>
            Trailers,
            /// <summary>枚举值 <c>Complete</c>。</summary>
            Complete,
            /// <summary>枚举值 <c>Failed</c>。</summary>
            Failed
        };

        Collections::List<Byte> pending;
        HttpHeaders trailers;
        SizeType cursor = 0;
        SizeType chunkRemaining = 0;
        SizeType bodyBytes = 0;
        SizeType maxBodyBytes;
        State state = State::Size;

        [[nodiscard]] static SizeType FindCrlf(const Collections::List<Byte>& bytes,
                                               SizeType start) noexcept
        {
            for (SizeType i = start; i + 1 < bytes.Count(); ++i)
            {
                if (bytes[i] == static_cast<Byte>('\r') &&
                    bytes[i + 1] == static_cast<Byte>('\n')) { return i; }
            }
            return InvalidIndex;
        }

        [[nodiscard]] static char Lower(char value) noexcept
        {
            return value >= 'A' && value <= 'Z'
                       ? static_cast<char>(value - 'A' + 'a') : value;
        }

        [[nodiscard]] static bool ParseHex(const String& text, SizeType& value) noexcept
        {
            value = 0;
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char c = text[i];
                SizeType digit = 0;
                if (c >= '0' && c <= '9') { digit = static_cast<SizeType>(c - '0'); }
                else if (c >= 'a' && c <= 'f') { digit = static_cast<SizeType>(c - 'a' + 10); }
                else if (c >= 'A' && c <= 'F') { digit = static_cast<SizeType>(c - 'A' + 10); }
                else { return false; }
                if (value > ((std::numeric_limits<SizeType>::max)() - digit) / 16) { return false; }
                value = value * 16 + digit;
            }
            return true;
        }

        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType first = 0;
            SizeType last = text.Length();
            while (first < last && (text[first] == ' ' || text[first] == '\t')) { ++first; }
            while (last > first && (text[last - 1] == ' ' || text[last - 1] == '\t')) { --last; }
            return text.SubString(first, last - first);
        }

        [[nodiscard]] static String Line(const Collections::List<Byte>& bytes,
                                         SizeType start, SizeType length)
        {
            return String(reinterpret_cast<const char*>(bytes.Data() + start), length);
        }

        void Fail(ChunkedParseResult& result, ChunkedParseError error) noexcept
        {
            state = State::Failed;
            result.Error = error;
            result.Complete = false;
        }

        void Compact() noexcept
        {
            if (cursor < 4096 || cursor < pending.Count() / 2) { return; }
            const SizeType remaining = pending.Count() - cursor;
            for (SizeType i = 0; i < remaining; ++i) { pending[i] = pending[cursor + i]; }
            pending.Resize(remaining);
            cursor = 0;
        }

    public:
        /// <summary>构造 <c>ChunkedDecoder</c>：按参数初始化实例。</summary>
        /// <param name="maxBytes">输入参数 <c>maxBytes</c>。</param>
        explicit ChunkedDecoder(SizeType maxBytes = 8 * 1024 * 1024) noexcept
            : maxBodyBytes(maxBytes)
        {}

        /// <summary>函数 <c>MaxBodyBytes</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType MaxBodyBytes() const noexcept { return maxBodyBytes; }
        /// <summary>函数 <c>IsComplete</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsComplete() const noexcept { return state == State::Complete; }
        /// <summary>函数 <c>Trailers</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const HttpHeaders& Trailers() const noexcept { return trailers; }

        /// <summary>函数 <c>Reset</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Reset() noexcept
        {
            pending.Clear();
            trailers = HttpHeaders();
            cursor = 0;
            chunkRemaining = 0;
            bodyBytes = 0;
            state = State::Size;
        }

        /// <summary>函数 <c>TryDecode</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ChunkedParseResult TryDecode(Collections::Span<const Byte> input,
                                                   Collections::List<Byte>& output)
        {
            ChunkedParseResult result;
            result.Consumed = input.Count();
            if (state == State::Failed)
            {
                result.Error = ChunkedParseError::InvalidSize;
                return result;
            }
            if (input.Data() == nullptr && input.Count() != 0)
            {
                Fail(result, ChunkedParseError::UnexpectedEnd);
                return result;
            }
            if (input.Count() != 0) { pending.PushRange(input.Data(), input.Count()); }

            while (true)
            {
                if (state == State::Complete)
                {
                    result.Complete = true;
                    result.Error = ChunkedParseError::None;
                    return result;
                }
                if (state == State::Size)
                {
                    const SizeType end = FindCrlf(pending, cursor);
                    if (end == InvalidIndex)
                    {
                        result.Error = ChunkedParseError::NeedMoreData;
                        Compact();
                        return result;
                    }
                    String line = Trim(Line(pending, cursor, end - cursor));
                    const SizeType extension = line.IndexOf(';');
                    if (extension != InvalidIndex) { line = Trim(line.SubString(0, extension)); }
                    if (!ParseHex(line, chunkRemaining))
                    {
                        Fail(result, ChunkedParseError::InvalidSize);
                        return result;
                    }
                    cursor = end + 2;
                    state = chunkRemaining == 0 ? State::Trailers : State::Data;
                    continue;
                }
                if (state == State::Data)
                {
                    const SizeType available = pending.Count() - cursor;
                    if (available < chunkRemaining)
                    {
                        result.Error = ChunkedParseError::NeedMoreData;
                        Compact();
                        return result;
                    }
                    if (chunkRemaining > maxBodyBytes || bodyBytes > maxBodyBytes - chunkRemaining)
                    {
                        Fail(result, ChunkedParseError::BodyTooLarge);
                        return result;
                    }
                    output.PushRange(pending.Data() + cursor, chunkRemaining);
                    cursor += chunkRemaining;
                    bodyBytes += chunkRemaining;
                    chunkRemaining = 0;
                    state = State::DataTerminator;
                    continue;
                }
                if (state == State::DataTerminator)
                {
                    if (pending.Count() - cursor < 2)
                    {
                        result.Error = ChunkedParseError::NeedMoreData;
                        Compact();
                        return result;
                    }
                    if (pending[cursor] != static_cast<Byte>('\r') ||
                        pending[cursor + 1] != static_cast<Byte>('\n'))
                    {
                        Fail(result, ChunkedParseError::InvalidTerminator);
                        return result;
                    }
                    cursor += 2;
                    state = State::Size;
                    continue;
                }
                if (state == State::Trailers)
                {
                    const SizeType end = FindCrlf(pending, cursor);
                    if (end == InvalidIndex)
                    {
                        result.Error = ChunkedParseError::NeedMoreData;
                        Compact();
                        return result;
                    }
                    if (end == cursor)
                    {
                        cursor += 2;
                        state = State::Complete;
                        result.Complete = true;
                        result.Error = ChunkedParseError::None;
                        return result;
                    }
                    const String line = Line(pending, cursor, end - cursor);
                    const SizeType colon = line.IndexOf(':');
                    if (colon == InvalidIndex || colon == 0)
                    {
                        Fail(result, ChunkedParseError::InvalidTrailer);
                        return result;
                    }
                    const String name = Trim(line.SubString(0, colon));
                    const String value = Trim(line.SubString(colon + 1));
                    if (name.IsEmpty())
                    {
                        Fail(result, ChunkedParseError::InvalidTrailer);
                        return result;
                    }
                    trailers.Add(name, value);
                    cursor = end + 2;
                    continue;
                }
            }
        }
    };

    /// <summary>类型 <c>ChunkedEncoder</c>：职责与用法见下列公开成员。</summary>
    class ChunkedEncoder final
    {
    private:
        static void AppendAscii(Collections::List<Byte>& output, const String& text)
        {
            output.PushRange(reinterpret_cast<const Byte*>(text.Data()), text.Length());
        }

        [[nodiscard]] static String Hex(SizeType value)
        {
            static const char digits[] = "0123456789abcdef";
            char buffer[2 * sizeof(SizeType) + 1]{};
            SizeType position = sizeof(buffer) - 1;
            do
            {
                buffer[--position] = digits[value & 0xFu];
                value >>= 4;
            } while (value != 0);
            return String(buffer + position, sizeof(buffer) - 1 - position);
        }

    public:
        /// <summary>函数 <c>Encode</c>：按参数完成对应操作。</summary>
        /// <param name="input">输入参数 <c>input</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <param name="chunkSize">输入参数 <c>chunkSize</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool Encode(Collections::Span<const Byte> input,
                                         Collections::List<Byte>& output,
                                         SizeType chunkSize = 8192)
        {
            if (chunkSize == 0 || (input.Data() == nullptr && input.Count() != 0)) { return false; }
            SizeType offset = 0;
            while (offset < input.Count())
            {
                const SizeType count = input.Count() - offset < chunkSize
                                           ? input.Count() - offset : chunkSize;
                AppendAscii(output, Hex(count));
                AppendAscii(output, String("\r\n"));
                output.PushRange(input.Data() + offset, count);
                AppendAscii(output, String("\r\n"));
                offset += count;
            }
            AppendFinalChunk(output);
            return true;
        }

        /// <summary>函数 <c>AppendFinalChunk</c>：按参数完成对应操作。</summary>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <param name="trailers">输入参数 <c>trailers</c>。</param>
        /// <returns>操作结果。</returns>
        static void AppendFinalChunk(Collections::List<Byte>& output,
                                     const HttpHeaders* trailers = nullptr)
        {
            AppendAscii(output, String("0\r\n"));
            if (trailers != nullptr)
            {
                for (const auto& entry : trailers->Entries())
                {
                    AppendAscii(output, entry.first);
                    AppendAscii(output, String(": "));
                    AppendAscii(output, entry.second);
                    AppendAscii(output, String("\r\n"));
                }
            }
            AppendAscii(output, String("\r\n"));
        }
    };
}
