#pragma once

// ============================================================================
//  ASL/IO/Readers.h
//  二进制与文本读写器（对应 System.IO.BinaryReader / BinaryWriter /
//  StringReader / StringWriter / BufferedStream）
//
//  字节序约定
//  --------------------------------------------------------------------------
//  与 .NET 完全一致：**小端**。这也是 Windows / x86 / ARM64 的原生顺序，
//  因此实现上直接 memcpy，没有额外开销。
//
//  字符串格式
//  --------------------------------------------------------------------------
//  BinaryWriter.Write(string) 先写 7 位编码的长度（LEB128），再写 UTF-8 字节；
//  ReadString 按同样的规则还原。7 位编码的好处是：短字符串只占 1 字节长度，
//  且不受 32 位长度上限限制。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "Stream.h"
#include "TextReader.h"

#include <cstring>

namespace ASL::IO
{
    namespace Implementation
    {
        /// <summary>7 位编码长度（LEB128）：每字节低 7 位有效，最高位表示"还有后续"</summary>
        /// <param name="stream">目标流。必须已打开且可写；写入字节数不足时抛 IOException。</param>
        /// <param name="value">待写入的非负整数（长度或计数），允许为 0（占 1 字节）；最大 2^64-1，占 1~10 字节。</param>
        /// <remarks>
        /// 供 <see cref="BinaryWriter::Write(const String&amp;)"/> 写长度前缀使用，
        /// 与 .NET 的 7BitEncodedInt 线格式兼容（只是位宽扩到 64）。
        /// 不做缓冲，逐字节调用 <c>Stream::Write</c>，因此不适合极高频的小写入。
        /// </remarks>
        inline void Write7BitEncodedInt(Stream& stream, UInt64 value)
        {
            Byte buffer[10];
            SizeType count = 0;
            while (value >= 0x80)
            {
                buffer[count++] = static_cast<Byte>((value & 0x7F) | 0x80);
                value >>= 7;
            }
            buffer[count++] = static_cast<Byte>(value);
            if (stream.Write(buffer, count) != static_cast<Int64>(count))
            {
                Runtime::ThrowHelpers::ThrowIOException("Failed to write length prefix");
            }
        }

        /// <summary>读取 7 位编码长度（LEB128），与 <see cref="Write7BitEncodedInt"/> 对称。</summary>
        /// <param name="stream">来源流。必须已打开且可读。</param>
        /// <returns>解码出的无符号整数；单字节 <c>0x00</c> 解码为 0。</returns>
        /// <remarks>
        /// 失败条件：流提前结束抛 <c>EndOfStreamException</c>；连续续延字节超过 9 个
        /// （位移过 63 位，属于损坏数据）抛 <c>InvalidData</c> 类异常。
        /// 不校验最短编码形式，因此非规范但可解析的编码也会被接受。
        /// </remarks>
        inline UInt64 Read7BitEncodedInt(Stream& stream)
        {
            UInt64 value = 0;
            Int32 shift = 0;
            while (true)
            {
                Byte byte = 0;
                if (stream.ReadExactly(&byte, 1) != 1)
                {
                    Runtime::ThrowHelpers::ThrowEndOfStream();
                }
                value |= static_cast<UInt64>(byte & 0x7F) << shift;
                if ((byte & 0x80) == 0)
                {
                    return value;
                }
                shift += 7;
                if (shift > 63)
                {
                    Runtime::ThrowHelpers::ThrowInvalidData("Malformed 7-bit encoded integer");
                }
            }
        }

        /// <summary>读满 count 字节，不足则抛 EndOfStream</summary>
        /// <param name="stream">来源流，必须可读。</param>
        /// <param name="destination">接收缓冲区，至少可写 <paramref name="count"/> 字节；不可为空（count 为 0 时不做检查）。</param>
        /// <param name="count">期望读取的字节数；为 0 时直接返回，不触碰流也不校验缓冲区。</param>
        /// <remarks>用于"定长记录必须完整"的场景；若允许截断请直接用 <c>Stream::ReadExactly</c> 取返回值。</remarks>
        inline void ReadExactOrThrow(Stream& stream, void* destination, SizeType count)
        {
            if (count == 0)
            {
                return;
            }
            if (stream.ReadExactly(destination, count) != static_cast<Int64>(count))
            {
                Runtime::ThrowHelpers::ThrowEndOfStream();
            }
        }

        template <typename T>
        /// <summary>按原始字节读取一个标量（小端，不做字节序转换）。</summary>
        /// <param name="stream">来源流，必须可读。</param>
        /// <returns>读到的 <typeparamref name="T"/> 值；先零初始化再按 <c>sizeof(T)</c> 字节填充。</returns>
        /// <remarks>
        /// 要求 <typeparamref name="T"/> 可平凡复制且无填充敏感语义；跨平台通信时
        /// 依赖双方同为小端。剩余字节不足 <c>sizeof(T)</c> 时抛 <c>EndOfStreamException</c>。
        /// </remarks>
        inline T ReadScalar(Stream& stream)
        {
            T value{};
            ReadExactOrThrow(stream, &value, sizeof(T));
            return value;
        }

        template <typename T>
        /// <summary>按原始内存布局写出一个标量（小端，不做字节序转换）。</summary>
        /// <param name="stream">目标流，必须可写。</param>
        /// <param name="value">待写出的值，按值传递；<c>sizeof(T)</c> 字节被原样复制。</param>
        /// <remarks>底层写入少于 <c>sizeof(T)</c> 字节时抛 <c>IOException</c>，不会静默截断。</remarks>
        inline void WriteScalar(Stream& stream, T value)
        {
            if (stream.Write(&value, sizeof(T)) != static_cast<Int64>(sizeof(T)))
            {
                Runtime::ThrowHelpers::ThrowIOException("Failed to write scalar");
            }
        }
    }  // namespace Implementation

    // ========================================================================
    //  BinaryReader
    // ========================================================================
    /// <summary>类型 <c>BinaryReader</c>：职责与用法见下列公开成员。</summary>
    class BinaryReader
    {
    private:
        /// <summary>底层流指针；构造时绑定，不承担生命周期，析构不会关闭它。</summary>
        Stream* stream;
        /// <summary>是否保留底层流打开；只影响"是否需要替调用方关闭"的语义，本类析构不做关闭动作。</summary>
        bool leaveOpen;

    public:
        /// <summary>在已有流上构造读取器（对应 .NET 的 BinaryReader(Stream)）。</summary>
        /// <param name="input">底层输入流，必须以引用方式在读取器生命周期内保持有效。</param>
        /// <param name="keepOpen">为 true（默认）表示调用方保留流的所有权；仅为语义标注，本类不会关闭流。</param>
        /// <remarks>非拥有型包装：不解缓冲、不校验 <c>CanRead</c>，读到不可读的流由底层流自行报错。</remarks>
        explicit BinaryReader(Stream& input, bool keepOpen = true)
            : stream(&input)
            , leaveOpen(keepOpen)
        {}

        /// <summary>构造 <c>BinaryReader</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const BinaryReader&amp;</c>。</param>
        BinaryReader(const BinaryReader&) = delete;
        /// <summary>拷贝赋值已删除：读取器持有流位置，复制会产生两个互相干扰的读游标。</summary>
        BinaryReader& operator=(const BinaryReader&) = delete;

        /// <summary>取回构造时传入的底层流，便于混用 <c>Stream</c> 接口或读取位置信息。</summary>
        /// <returns>底层流的引用，始终有效（与读取器同生命周期）。</returns>
        [[nodiscard]] Stream& BaseStream() noexcept
        {
            return *stream;
        }

        /// <summary>查询构造参数 <c>keepOpen</c> 的取值。</summary>
        /// <returns>为 true 表示调用方保留底层流；本类自身从不关闭流，故该值只作语义提示。</returns>
        [[nodiscard]] bool LeaveOpen() const noexcept
        {
            return leaveOpen;
        }

        /// <summary>是否已到末尾（会尝试读 1 字节并回退；不可定位的流返回 false）</summary>
        /// <returns>已无字节可读时为 true；不可定位的流恒为 false；回退失败被忽略。</returns>
        /// <remarks>
        /// 探测需要 <c>CanSeek</c> 且一次额外的读 + 定位，代价高于普通读取；
        /// 循环里逐条判断会影响性能，且对"恰好读完"的流会多一次空读。
        /// </remarks>
        [[nodiscard]] bool EndOfStream()
        {
            if (!stream->CanSeek())
            {
                return false;
            }
            Int64 position = stream->Position();
            Byte probe = 0;
            Int64 read = stream->Read(&probe, 1);
            (void)stream->SetPosition(position);
            return read <= 0;
        }

        // --------------------------------------------------------------------
        // 标量
        // --------------------------------------------------------------------
        /// <summary>读取 1 字节布尔值（.NET 线格式：<c>0</c> 为 false，非 0 为 true）。</summary>
        /// <returns>字节非 0 时为 true。</returns>
        [[nodiscard]] bool ReadBoolean()
        {
            return Implementation::ReadScalar<Byte>(*stream) != 0;
        }

        /// <summary>读取 1 个无符号字节。</summary>
        /// <returns>0~255 的字节值。</returns>
        [[nodiscard]] Byte ReadByte()
        {
            return Implementation::ReadScalar<Byte>(*stream);
        }

        /// <summary>读取 1 个有符号字节（按位重解释，不做数值范围校验）。</summary>
        /// <returns>-128~127 的字节值。</returns>
        [[nodiscard]] Int8 ReadSByte()
        {
            return Implementation::ReadScalar<Int8>(*stream);
        }

        /// <summary>读取 2 字节小端有符号整数。</summary>
        /// <returns>-32768~32767 的值；不足 2 字节时抛 EndOfStream。</returns>
        [[nodiscard]] Int16 ReadInt16()
        {
            return Implementation::ReadScalar<Int16>(*stream);
        }

        /// <summary>读取 2 字节小端无符号整数。</summary>
        /// <returns>0~65535 的值；不足 2 字节时抛 EndOfStream。</returns>
        [[nodiscard]] UInt16 ReadUInt16()
        {
            return Implementation::ReadScalar<UInt16>(*stream);
        }

        /// <summary>读取 4 字节小端有符号整数。</summary>
        /// <returns>读到的 32 位值；不足 4 字节时抛 EndOfStream。</returns>
        [[nodiscard]] Int32 ReadInt32()
        {
            return Implementation::ReadScalar<Int32>(*stream);
        }

        /// <summary>读取 4 字节小端无符号整数。</summary>
        /// <returns>读到的 32 位值；不足 4 字节时抛 EndOfStream。</returns>
        [[nodiscard]] UInt32 ReadUInt32()
        {
            return Implementation::ReadScalar<UInt32>(*stream);
        }

        /// <summary>读取 8 字节小端有符号整数。</summary>
        /// <returns>读到的 64 位值；不足 8 字节时抛 EndOfStream。</returns>
        [[nodiscard]] Int64 ReadInt64()
        {
            return Implementation::ReadScalar<Int64>(*stream);
        }

        /// <summary>读取 8 字节小端无符号整数（常与 <see cref="ReadString"/> 的长度前缀配套使用）。</summary>
        /// <returns>读到的 64 位值；不足 8 字节时抛 EndOfStream。</returns>
        [[nodiscard]] UInt64 ReadUInt64()
        {
            return Implementation::ReadScalar<UInt64>(*stream);
        }

        /// <summary>读取 4 字节 IEEE-754 单精度浮点（小端）。</summary>
        /// <returns>读到的 float；不做 NaN/Inf 检查。</returns>
        [[nodiscard]] float ReadSingle()
        {
            return Implementation::ReadScalar<float>(*stream);
        }

        /// <summary>读取 8 字节 IEEE-754 双精度浮点（小端）。</summary>
        /// <returns>读到的 double；不做 NaN/Inf 检查。</returns>
        [[nodiscard]] double ReadDouble()
        {
            return Implementation::ReadScalar<double>(*stream);
        }

        // --------------------------------------------------------------------
        // 字节块
        // --------------------------------------------------------------------
        /// <summary>读取至多 <paramref name="count"/> 字节，返回新分配的列表。</summary>
        /// <param name="count">期望读取的字节数；为 0 时返回空列表。</param>
        /// <returns>长度等于实际读到的字节数；流提前结束时会短于 <paramref name="count"/>，但不抛异常。</returns>
        /// <remarks>
        /// 先按 <paramref name="count"/> 一次扩容再收缩，因此大 <paramref name="count"/> 会
        /// 短暂占用相应内存，随后按真实长度截断（类似 .NET 的 ReadBytes 语义）。
        /// </remarks>
        [[nodiscard]] Collections::List<Byte> ReadBytes(SizeType count)
        {
            Collections::List<Byte> bytes;
            bytes.ResizeUninitialized(count);
            if (count == 0)
            {
                return bytes;
            }
            SizeType read = static_cast<SizeType>(stream->ReadExactly(bytes.Data(), count));
            bytes.Resize(read);
            return bytes;
        }

        /// <summary>读到调用方提供的缓冲区；返回实际读取的字节数</summary>
        /// <param name="buffer">目标缓冲区，至少可写 <paramref name="count"/> 字节；为 nullptr 时直接返回 0。</param>
        /// <param name="count">最多读取的字节数；为 0 时返回 0，不触碰流。</param>
        /// <returns>实际读到的字节数（0 ~ <paramref name="count"/>）；流提前结束时小于 <paramref name="count"/>，不抛异常。</returns>
        SizeType ReadBytes(Byte* buffer, SizeType count)
        {
            if (buffer == nullptr || count == 0)
            {
                return 0;
            }
            return static_cast<SizeType>(stream->ReadExactly(buffer, count));
        }

        /// <summary>向后跳过指定字节数（用于越过定长头部或保留字段）。</summary>
        /// <param name="count">要跳过的字节数；为 0 时立即返回。</param>
        /// <remarks>
        /// 不使用 Seek，而是按 256 字节一块实际读出丢弃，因此对不可定位的流（网络、压缩）
        /// 同样有效；代价是 O(n) 的真实读取。数据提前结束时抛 <c>EndOfStreamException</c>。
        /// </remarks>
        void Skip(SizeType count)
        {
            Byte scratch[256];
            SizeType remaining = count;
            while (remaining > 0)
            {
                SizeType step = remaining < sizeof(scratch) ? remaining : sizeof(scratch);
                Int64 read = stream->Read(scratch, step);
                if (read <= 0)
                {
                    Runtime::ThrowHelpers::ThrowEndOfStream();
                }
                remaining -= static_cast<SizeType>(read);
            }
        }

        // --------------------------------------------------------------------
        // 字符串（7 位长度前缀 + UTF-8）
        // --------------------------------------------------------------------
        /// <summary>读取带 7 位长度前缀的 UTF-8 字符串（对应 .NET 的 ReadString）。</summary>
        /// <returns>解码后的字符串；长度前缀为 0 时返回空串。</returns>
        /// <remarks>
        /// 长度前缀计的是**字节数**而非字符数。不校验 UTF-8 合法性，也不拒绝内嵌 '\0'，
        /// 因此可原样还原任意字节序列；前缀与实际字节不匹配时抛 <c>EndOfStreamException</c>。
        /// 前缀过大（损坏数据）会先按前缀分配内存，请勿把不可信流直接交给本方法。
        /// </remarks>
        [[nodiscard]] String ReadString()
        {
            UInt64 length = Implementation::Read7BitEncodedInt(*stream);
            if (length == 0)
            {
                return String();
            }
            Collections::List<char> buffer;
            buffer.ResizeUninitialized(static_cast<SizeType>(length));
            Implementation::ReadExactOrThrow(*stream, buffer.Data(), buffer.Count());
            return String(buffer.Data(), buffer.Count());
        }

        /// <summary>读固定长度字符串（没有长度前缀）</summary>
        /// <param name="length">要读取的字符数（此处 1 字符 = 1 字节）；为 0 时返回空串。</param>
        /// <returns>长度恰为 <paramref name="length"/> 的字符串；字节不足时抛 <c>EndOfStreamException</c>。</returns>
        /// <remarks>用于已知宽度的定长字段（如 SQL 结果集、固定头记录）；不校验 UTF-8，尾部 '\0' 会原样保留。</remarks>
        [[nodiscard]] String ReadString(SizeType length)
        {
            if (length == 0)
            {
                return String();
            }
            Collections::List<char> buffer;
            buffer.ResizeUninitialized(length);
            Implementation::ReadExactOrThrow(*stream, buffer.Data(), length);
            return String(buffer.Data(), length);
        }

        /// <summary>读取单个字节并当作字符返回（单字节编码语义，不处理多字节 UTF-8 序列）。</summary>
        /// <returns>该字节对应的 char；高位字节会按符号重解释。</returns>
        [[nodiscard]] char ReadChar()
        {
            return static_cast<char>(ReadByte());
        }

        /// <summary>读取 <paramref name="count"/> 个字符（定长、无长度前缀）。</summary>
        /// <param name="count">字符（字节）个数。</param>
        /// <returns>等价于 <see cref="ReadString(SizeType)"/> 的结果。</returns>
        [[nodiscard]] String ReadChars(SizeType count)
        {
            return ReadString(count);
        }

        /// <summary>下一个字节（不前进）；到末尾返回 -1</summary>
        /// <returns>下一字节的 0~255 值；流不可定位或已到末尾时返回 -1。</returns>
        /// <remarks>需要 <c>CanSeek</c>；实现为"读 1 字节再回退"，对不可定位流一律返回 -1 而不是报错。</remarks>
        [[nodiscard]] Int32 PeekChar()
        {
            if (!stream->CanSeek())
            {
                return -1;
            }
            Int64 position = stream->Position();
            Byte probe = 0;
            Int64 read = stream->Read(&probe, 1);
            (void)stream->SetPosition(position);
            return read == 1 ? static_cast<Int32>(probe) : -1;
        }
    };

    // ========================================================================
    //  BinaryWriter
    // ========================================================================
    /// <summary>类型 <c>BinaryWriter</c>：职责与用法见下列公开成员。</summary>
    class BinaryWriter
    {
    private:
        /// <summary>底层流指针；构造时绑定，不承担生命周期，析构不会关闭它。</summary>
        Stream* stream;
        /// <summary>为 false 时析构会冲刷底层流；为 true 时完全交由调用方处理。</summary>
        bool leaveOpen;

    public:
        /// <summary>在已有流上构造写入器（对应 .NET 的 BinaryWriter(Stream)）。</summary>
        /// <param name="output">底层输出流，必须可写，且须在写入器生命周期内保持有效。</param>
        /// <param name="keepOpen">为 true（默认）表示不接管流的刷新；为 false 时析构会自动 <c>Flush</c>。</param>
        /// <remarks>非拥有型包装：任何 <c>Write</c> 都直接落到流上，本类不额外缓冲。</remarks>
        explicit BinaryWriter(Stream& output, bool keepOpen = true)
            : stream(&output)
            , leaveOpen(keepOpen)
        {}

        /// <summary>leaveOpen = false 时，析构会冲刷底层流（与 .NET 的 Dispose 语义一致）</summary>
        /// <remarks>冲刷失败被忽略（析构中无法抛出）；需要感知错误请在析构前显式调用 <see cref="Flush"/>。</remarks>
        ~BinaryWriter()
        {
            if (!leaveOpen && stream != nullptr)
            {
                (void)stream->Flush();
            }
        }

        /// <summary>构造 <c>BinaryWriter</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const BinaryWriter&amp;</c>。</param>
        BinaryWriter(const BinaryWriter&) = delete;
        /// <summary>拷贝赋值已删除：多个写入器共享同一流位置会让输出交错。</summary>
        BinaryWriter& operator=(const BinaryWriter&) = delete;

        /// <summary>取回构造时传入的底层流，便于混用 <c>Stream</c> 接口或查询写入位置。</summary>
        /// <returns>底层流的引用，始终有效（与写入器同生命周期）。</returns>
        [[nodiscard]] Stream& BaseStream() noexcept
        {
            return *stream;
        }

        /// <summary>写入 1 字节布尔值（true 写 <c>0x01</c>，false 写 <c>0x00</c>）。</summary>
        /// <param name="value">要写入的布尔值。</param>
        void Write(bool value)
        {
            Implementation::WriteScalar<Byte>(*stream, value ? Byte(1) : Byte(0));
        }

        /// <summary>写入 1 个无符号字节，不添加长度或类型前缀。</summary>
        /// <param name="value">要写入的字节。</param>
        void Write(Byte value)
        {
            Implementation::WriteScalar<Byte>(*stream, value);
        }

        /// <summary>写入 1 个有符号字节（按位写出，与 <see cref="Write(Byte)"/> 的线格式相同）。</summary>
        /// <param name="value">要写入的字节值。</param>
        void Write(Int8 value)
        {
            Implementation::WriteScalar<Int8>(*stream, value);
        }

        /// <summary>写入 2 字节小端有符号整数（对应 .NET 的 BinaryWriter.Write(short)）。</summary>
        /// <param name="value">任意 16 位整数，被截断为低 2 字节写出。</param>
        void Write(Int16 value)
        {
            Implementation::WriteScalar<Int16>(*stream, value);
        }

        /// <summary>写入 2 字节小端无符号整数。</summary>
        /// <param name="value">任意 16 位无符号整数。</param>
        void Write(UInt16 value)
        {
            Implementation::WriteScalar<UInt16>(*stream, value);
        }

        /// <summary>写入 4 字节小端有符号整数。</summary>
        /// <param name="value">任意 32 位整数。</param>
        void Write(Int32 value)
        {
            Implementation::WriteScalar<Int32>(*stream, value);
        }

        /// <summary>写入 4 字节小端无符号整数。</summary>
        /// <param name="value">任意 32 位无符号整数。</param>
        void Write(UInt32 value)
        {
            Implementation::WriteScalar<UInt32>(*stream, value);
        }

        /// <summary>写入 8 字节小端有符号整数。</summary>
        /// <param name="value">任意 64 位整数。</param>
        void Write(Int64 value)
        {
            Implementation::WriteScalar<Int64>(*stream, value);
        }

        /// <summary>写入 8 字节小端无符号整数。</summary>
        /// <param name="value">任意 64 位无符号整数。</param>
        void Write(UInt64 value)
        {
            Implementation::WriteScalar<UInt64>(*stream, value);
        }

        /// <summary>写入 4 字节 IEEE-754 单精度浮点（小端）。</summary>
        /// <param name="value">要写入的 float；NaN/Inf 按位原样写出。</param>
        void Write(float value)
        {
            Implementation::WriteScalar<float>(*stream, value);
        }

        /// <summary>写入 8 字节 IEEE-754 双精度浮点（小端）。</summary>
        /// <param name="value">要写入的 double；NaN/Inf 按位原样写出。</param>
        void Write(double value)
        {
            Implementation::WriteScalar<double>(*stream, value);
        }

        /// <summary>写入一段原始字节（无长度前缀，调用方需自行约定长度）。</summary>
        /// <param name="buffer">源缓冲区；为 nullptr 时直接返回。</param>
        /// <param name="count">要写入的字节数；为 0 时直接返回。</param>
        /// <remarks>底层写入不足 <paramref name="count"/> 字节时抛 <c>IOException</c>。</remarks>
        void Write(const void* buffer, SizeType count)
        {
            if (buffer == nullptr || count == 0)
            {
                return;
            }
            if (stream->Write(buffer, count) != static_cast<Int64>(count))
            {
                Runtime::ThrowHelpers::ThrowIOException("Failed to write bytes");
            }
        }

        /// <summary>写入一个只读字节区间的全部内容（<c>Span</c> 语法糖，便于直接写切片）。</summary>
        /// <param name="buffer">源区间；空区间为无操作。</param>
        void Write(Collections::Span<const Byte> buffer)
        {
            Write(buffer.Data(), buffer.Count());
        }

        /// <summary>7 位长度前缀 + UTF-8 内容</summary>
        /// <param name="value">要写入的字符串；空串写出单字节 <c>0x00</c> 的长度前缀。</param>
        /// <remarks>
        /// 前缀记录的是 UTF-8 **字节数**（<c>Length()</c>），与本类 <see cref="BinaryReader::ReadString()"/>
        /// 严格对称；若 <c>String</c> 内部含 '\0' 或非 UTF-8 字节，也会被原样写出并原样读回。
        /// </remarks>
        void Write(const String& value)
        {
            Implementation::Write7BitEncodedInt(*stream, value.Length());
            Write(value.Data(), value.Length());
        }

        /// <summary>写入单个字符（按 1 字节写出，与 <see cref="Write(Byte)"/> 相同）。</summary>
        /// <param name="value">要写入的字符；超出 1 字节的码位会被截断。</param>
        void Write(char value)
        {
            Write(static_cast<Byte>(value));
        }

        /// <summary>冲刷底层流，把缓冲中的字节推给设备或网络。</summary>
        /// <remarks>本类自身无缓冲，等价于直接调用 <c>Stream::Flush</c>；失败由底层流决定是否抛出。</remarks>
        void Flush()
        {
            stream->Flush();
        }
    };

    // ========================================================================
    //  StringReader —— 字符串类型是模板参数（默认 ASL::String）
    //
    //      StringReader<>              reader(String("a\nb"));
    //      StringReader<std::string>   reader(std::string("a\nb"));
    //      StringReader<std::wstring>  reader(std::wstring(L"a\nb"));
    // ========================================================================
    template <typename TString = String>
    /// <summary>类型 <c>StringReader</c>：职责与用法见下列公开成员。</summary>
    class StringReader final : public TextReaderBase<TString, StringReader<TString>>
    {
    public:
        /// <summary>别名 <c>CharType</c>：等价于声明中的目标类型。</summary>
        using CharType = Implementation::StringCharacter<TString>;
        /// <summary>别名 <c>ReaderBase</c>：等价于声明中的目标类型。</summary>
        using ReaderBase = TextReaderBase<TString, StringReader<TString>>;
        /// <summary>别名 <c>ReaderBase::Read</c>：等价于声明中的目标类型。</summary>
        using ReaderBase::Read;   // 批量读

    private:
        /// <summary>源文本的私有副本；持有所有权以确保 <c>view</c> 不会悬空。</summary>
        TString text;
        /// <summary>指向 <c>text</c> 的只读视图，所有读取都基于它做下标运算。</summary>
        std::basic_string_view<CharType> view;
        /// <summary>当前读取位置（以字符单元计），取值 0 ~ <c>view.size()</c>。</summary>
        SizeType position = 0;

    public:
        /// <summary>以一个字符串的快照构造读取器（对应 .NET 的 StringReader）。</summary>
        /// <param name="source">源文本；按值拷贝进内部，调用方之后修改原串不影响读取。</param>
        /// <remarks>
        /// 拷贝换来了零悬空风险与可重入的多次读取；对于大文本可以用
        /// <c>std::string_view</c> 版模板参数避免复制，但需自行保证源数据存活。
        /// </remarks>
        explicit StringReader(const TString& source)
            : text(source)
            , view(Implementation::ViewOf(text))
        {}

        /// <summary>读一个字符单元；末尾返回 -1</summary>
        /// <returns>当前字符的码元值；已到末尾时为 -1（因此无法与"码元值恰好为 -1"区分，需配合 <see cref="EndOfText"/>）。</returns>
        /// <remarks><c>CharType</c> 为 <c>char</c> 时返回 0~255；为 <c>wchar_t</c> 时按无符号扩展返回码元值。</remarks>
        [[nodiscard]] Int32 Read()
        {
            if (position >= view.size())
            {
                return -1;
            }
            return static_cast<Int32>(static_cast<UInt32>(view[position++]));
        }

        /// <summary>查看下一个字符单元，不移动读取位置。</summary>
        /// <returns>下一字符的码元值；已到末尾时为 -1。</returns>
        [[nodiscard]] Int32 Peek()
        {
            if (position >= view.size())
            {
                return -1;
            }
            return static_cast<Int32>(static_cast<UInt32>(view[position]));
        }

        /// <summary>读固定数量的字符单元</summary>
        /// <param name="count">期望读取的字符数；超过剩余长度时按剩余长度返回。</param>
        /// <returns>长度为 <c>min(count, 剩余)</c> 的字符串；剩余为 0 时返回空串，不返回 null、不抛异常。</returns>
        [[nodiscard]] TString ReadBlock(SizeType count)
        {
            const SizeType available = view.size() - position;
            const SizeType take = count < available ? count : available;
            if (take == 0)
            {
                return TString();
            }
            std::basic_string<CharType> block(view.data() + position, take);
            position += take;
            return Implementation::MakeString<TString>(block);
        }

        /// <summary>是否已读到文本末尾。</summary>
        /// <returns>读取位置到达长度时为 true；刚读完最后一个字符后即为 true。</returns>
        [[nodiscard]] bool EndOfText() const noexcept
        {
            return position >= view.size();
        }

        /// <summary>关闭读取器：把位置直接移到末尾，后续读取一律返回 -1 / 空串。</summary>
        /// <remarks>对应 .NET 的 Close；不释放源文本（所有权在对象内部，随析构回收），可再次读写 <c>EndOfText</c>。</remarks>
        void Close()
        {
            position = view.size();
        }
    };

    // ========================================================================
    //  StringWriter —— 字符串类型是模板参数（默认 ASL::String）
    // ========================================================================
    template <typename TString = String>
    /// <summary>类型 <c>StringWriter</c>：职责与用法见下列公开成员。</summary>
    class StringWriter final : public TextWriterBase<TString, StringWriter<TString>>
    {
    public:
        /// <summary>别名 <c>CharType</c>：等价于声明中的目标类型。</summary>
        using CharType = Implementation::StringCharacter<TString>;
        /// <summary>别名 <c>WriterBase</c>：等价于声明中的目标类型。</summary>
        using WriterBase = TextWriterBase<TString, StringWriter<TString>>;
        /// <summary>别名 <c>WriterBase::Write</c>：等价于声明中的目标类型。</summary>
        using WriterBase::Write;        // Write(TString) 与 Write(CharType) 并存
        using WriterBase::WriteLine;    // WriteLine() 与 WriteLine(TString)

    private:
        /// <summary>累积缓冲区，始终使用 <c>CharType</c> 的原生编码；<see cref="ToString"/> 时才转成 <c>TString</c>。</summary>
        std::basic_string<CharType> buffer;

    public:
        /// <summary>追加一个字符（对应 .NET 的 StringWriter.Write(char)）。</summary>
        /// <param name="value">要追加的字符单元，不做换行或编码转换。</param>
        void Write(CharType value)
        {
            buffer.push_back(value);
        }

        /// <summary>取当前累积内容的快照。</summary>
        /// <returns>按 <c>TString</c> 类型构造的字符串；尚未写入任何内容时为空串。</returns>
        /// <remarks>返回副本，调用方持有后不受后续 <c>Write</c> 影响；不清空缓冲区。</remarks>
        [[nodiscard]] TString ToString() const
        {
            return Implementation::MakeString<TString>(buffer);
        }

        /// <summary>清空累积内容，保留已分配容量以便复用同一写入器。</summary>
        void Clear()
        {
            buffer.clear();
        }

        /// <summary>空实现：内存缓冲没有下游设备，无需冲刷（保留以匹配 TextWriter 接口）。</summary>
        void Flush()
        {
            // 内存缓冲，无需刷新
        }

        /// <summary>空实现：不释放缓冲区，之后仍可继续写入或取值。</summary>
        void Close()
        {
            // 内存缓冲，无需关闭
        }
    };

    // ========================================================================
    //  BufferedStream —— 为小粒度读写加一层缓冲
    // ========================================================================
    /// <summary>类型 <c>BufferedStream</c>：职责与用法见下列公开成员。</summary>
    class BufferedStream final : public Stream
    {
    private:
        /// <summary>被包装的流指针；不承担生命周期，析构不关闭它。</summary>
        Stream* inner;
        /// <summary>为 false 时析构会先 <c>Flush</c> 再放手；为 true 时完全交给调用方。</summary>
        bool leaveOpen;
        /// <summary>读缓冲，长度等于最近一次实际读到的字节数（可能小于 <c>bufferSize</c>）。</summary>
        Collections::List<Byte> readBuffer;
        /// <summary>读缓冲中已消费到的下标；与 <c>readBuffer.Count()</c> 之差即未读字节数。</summary>
        SizeType readPosition;
        /// <summary>写缓冲，未满 <c>bufferSize</c> 时写入的字节先攒在这里。</summary>
        Collections::List<Byte> writeBuffer;
        /// <summary>缓冲块大小（字节）；构造时把 0 归一为 4096，之后只读。</summary>
        SizeType bufferSize;

        /// <summary>把写缓冲的内容一次性推给底层流并清空。</summary>
        /// <returns>缓冲为空或底层写入未返回负数时为 true；底层返回负值时为 false（缓冲已清空，数据可能丢失）。</returns>
        bool FlushWriteBuffer()
        {
            if (writeBuffer.IsEmpty())
            {
                return true;
            }
            Int64 written = inner->Write(writeBuffer.Data(), writeBuffer.Count());
            writeBuffer.Clear();
            return written >= 0;
        }

        /// <summary>把底层流的一块数据读入读缓冲，并重置读位置。</summary>
        /// <returns>读到 0 字节（流结束）也为 true；底层返回负值（错误）时为 false 并清空缓冲。</returns>
        bool FillReadBuffer()
        {
            readBuffer.ResizeUninitialized(bufferSize);
            Int64 read = inner->Read(readBuffer.Data(), bufferSize);
            if (read < 0)
            {
                readBuffer.Clear();
                readPosition = 0;
                return false;
            }
            readBuffer.Resize(static_cast<SizeType>(read));
            readPosition = 0;
            return true;
        }

    public:
        /// <summary>别名 <c>Stream::Seek</c>：等价于声明中的目标类型。</summary>
        using Stream::Seek;

        /// <summary>在已有流外包一层读写缓冲（对应 .NET 的 BufferedStream）。</summary>
        /// <param name="underlying">被包装的流，必须以引用方式在缓冲流生命周期内保持有效。</param>
        /// <param name="bufferSizeInBytes">单块缓冲大小（字节），默认 4096；传 0 会被归一为 4096 而不是禁用缓冲。</param>
        /// <param name="keepOpen">为 true（默认）表示调用方保留底层流所有权；为 false 时析构会先冲刷写缓冲。</param>
        /// <remarks>
        /// 适合"很多次小读写"的场景：单次小于块大小的读写被合并，大块读写则直接透传底层流。
        /// 本类不是线程安全的；缓冲会延迟写入，需要立即可见时必须显式 <c>Flush</c>。
        /// </remarks>
        explicit BufferedStream(Stream& underlying, SizeType bufferSizeInBytes = 4096,
                                bool keepOpen = true)
            : inner(&underlying)
            , leaveOpen(keepOpen)
            , readPosition(0)
            , bufferSize(bufferSizeInBytes == 0 ? 4096 : bufferSizeInBytes)
        {}

        /// <summary>析构：<c>keepOpen</c> 为 false 时冲刷写缓冲，避免尾部数据丢失。</summary>
        /// <remarks>冲刷失败被忽略；<c>keepOpen</c> 为 true 时未冲刷的字节仍留在缓冲里并随之丢弃。</remarks>
        ~BufferedStream() override
        {
            if (!leaveOpen)
            {
                (void)Flush();
            }
        }

        /// <summary>是否可读：完全取决于底层流的 <c>CanRead</c>，本类不做额外限制。</summary>
        /// <returns>底层流可读时为 true。</returns>
        [[nodiscard]] bool CanRead() const noexcept override
        {
            return inner->CanRead();
        }

        /// <summary>是否可写：完全取决于底层流的 <c>CanWrite</c>。</summary>
        /// <returns>底层流可写时为 true。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override
        {
            return inner->CanWrite();
        }

        /// <summary>是否可定位：与底层流一致；缓冲层不会让不可定位的流变得可定位。</summary>
        /// <returns>底层流可定位时为 true。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override
        {
            return inner->CanSeek();
        }

        /// <summary>当前逻辑位置，已扣掉读缓冲中尚未消费的字节。</summary>
        /// <returns>下一次读写将发生的逻辑位置；底层流不可定位时行为由底层决定（通常抛异常）。</returns>
        /// <remarks>写缓冲中的字节尚未落到下层，因此该值不含未冲刷的写入偏移。</remarks>
        [[nodiscard]] Int64 Position() const override
        {
            return inner->Position() - static_cast<Int64>(readBuffer.Count() - readPosition);
        }

        /// <summary>把逻辑位置移到指定值，先冲刷写缓冲并丢弃读缓冲。</summary>
        /// <param name="position">目标绝对位置（字节），语义由底层流解释。</param>
        /// <returns>底层定位成功时为 true；冲刷失败或底层拒绝时为 false。</returns>
        [[nodiscard]] bool SetPosition(Int64 position) override
        {
            if (!Flush())
            {
                return false;
            }
            readBuffer.Clear();
            readPosition = 0;
            return inner->SetPosition(position);
        }

        /// <summary>总长度，直接透传底层流。</summary>
        /// <returns>底层流报告的长度（字节）；不可定位的流由底层决定行为。</returns>
        [[nodiscard]] Int64 Length() const override
        {
            return inner->Length();
        }

        /// <summary>读取数据，优先消费读缓冲，不足时才向底层流补块。</summary>
        /// <param name="destination">目标缓冲区，至少可写 <paramref name="capacity"/> 字节。</param>
        /// <param name="capacity">最多读取的字节数；为 0 时返回 0。</param>
        /// <returns>实际读到的字节数；流结束返回 0；底层出错返回 -1。</returns>
        /// <remarks>
        /// 当请求量不小于块大小时绕过缓冲直接读底层流（避免大块数据多一次拷贝），
        /// 否则最多返回一个缓冲块的内容——即可能少于 <paramref name="capacity"/>，
        /// 上层需按"短读合法"处理（与 .NET Stream.Read 一致）。
        /// </remarks>
        [[nodiscard]] Int64 Read(void* destination, SizeType capacity) override
        {
            if (capacity == 0)
            {
                return 0;
            }
            SizeType available = readBuffer.Count() - readPosition;
            if (available == 0 && capacity >= bufferSize)
            {
                return inner->Read(destination, capacity);   // 大块读直接透传
            }
            if (available == 0)
            {
                if (!FillReadBuffer())
                {
                    return -1;
                }
                available = readBuffer.Count();
                if (available == 0)
                {
                    return 0;
                }
            }
            SizeType take = available < capacity ? available : capacity;
            std::memcpy(destination, readBuffer.Data() + readPosition, take);
            readPosition += take;
            return static_cast<Int64>(take);
        }

        /// <summary>写入数据，小于块大小的写入先攒进写缓冲，大块写入直接透传。</summary>
        /// <param name="buffer">源缓冲区，至少含 <paramref name="length"/> 字节。</param>
        /// <param name="length">要写入的字节数；为 0 时返回 0。</param>
        /// <returns>受理的字节数（缓冲模式即 <paramref name="length"/>）；冲刷失败或底层出错返回 -1。</returns>
        /// <remarks>
        /// 返回值只表示"已受理"，不等于"已落盘"：要确认数据到达底层必须调用 <c>Flush</c>。
        /// 缓冲装不下时会先整体冲刷再追加，因此写入顺序有保证。
        /// </remarks>
        [[nodiscard]] Int64 Write(const void* buffer, SizeType length) override
        {
            if (length == 0)
            {
                return 0;
            }
            if (length >= bufferSize)
            {
                if (!FlushWriteBuffer())
                {
                    return -1;
                }
                return inner->Write(buffer, length);
            }
            if (writeBuffer.Count() + length > bufferSize)
            {
                if (!FlushWriteBuffer())
                {
                    return -1;
                }
            }
            writeBuffer.PushRange(static_cast<const Byte*>(buffer), length);
            return static_cast<Int64>(length);
        }

        /// <summary>先冲刷写缓冲，再冲刷底层流。</summary>
        /// <returns>两步都成功时为 true；任一步失败为 false。</returns>
        bool Flush() override
        {
            if (!FlushWriteBuffer())
            {
                return false;
            }
            return inner->Flush();
        }

        /// <summary>以"冲刷 + 丢弃缓冲"的方式定位，保证后续读写看到正确位置。</summary>
        /// <param name="offset">相对 <paramref name="origin"/> 的偏移（字节，可为负）。</param>
        /// <param name="origin">定位基准，取值同 <c>Stream::Seek</c>（0 起始 / 1 当前 / 2 末尾）。</param>
        /// <returns>定位后的新绝对位置；冲刷失败或底层拒绝时为 -1。</returns>
        /// <remarks>与 <see cref="SetPosition"/> 的差别只在委托给底层的接口不同；两者都会清空读缓冲。</remarks>
        [[nodiscard]] Int64 Seek(Int64 offset, int origin) override
        {
            if (!Flush())
            {
                return -1;
            }
            readBuffer.Clear();
            readPosition = 0;
            return inner->Seek(offset, origin);
        }
    };
}  // namespace ASL::IO
