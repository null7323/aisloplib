#pragma once

// ============================================================================
//  ASL/Buffers/Binary/PrimitiveReaderWriter.h
//  带游标的二进制序列化读写器（PrimitiveReader / PrimitiveWriter）
//
//  定位
//  --------------------------------------------------------------------------
//  BinaryPrimitives 是"无游标"的定点读写原语，VariableLength 是"无游标"的
//  varint 编解码，MemoryMarshal 处理"整段 T"的搬运。本模块在这三者之上加一层
//  单调前进的游标，把零散能力串成一条完整的字节流：写端按字段依次 TryWrite*，
//  读端按同样顺序 TryRead*，两端用同一字节序即可逐字节往返。
//
//  设计约定
//  --------------------------------------------------------------------------
//  * 全部 Try* 遵守"全有或全无"：先检查剩余容量，不够立即返回 false，既不
//    越界访问，也不推进游标。失败对游标零副作用，避免后续字段从流中间开始
//    解析——错位比直接失败难排查得多。
//  * 字节序在构造时固定并归一化，Reader / Writer 用同一值即可往返。定长字段
//    走 Endian 门面（与 BinaryPrimitives 共享 Load*/Store*，不会出现两套字节序
//    逻辑各自演化）；varint / ZigZag 按定义与字节序无关，直接委托 VariableLength。
//  * Span 可以为空 / 空指针：所有 Try* 在读字节前都校验指针；零字节读取返回
//    空 Span 且不推进游标。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Collections/Span.h"
#include "../../Buffers/VariableLength.h"
#include "BinaryPrimitives.h"
#include "Endian.h"

#include <cstring>
#include <type_traits>

namespace ASL::Buffers::Binary
{
    namespace Implementation
    {
        /// <summary>把外部传入的字节序归一化为 Little 或 Big。</summary>
        /// <remarks>
        /// ASL::Endian 还有 Unknown 成员。Unknown 表示"尚未确定 / 跟随主机"，
        /// 而 ASL 支持的目标机原生都是小端（HostIsLittleEndian），因此把它
        /// 归一到 Little 与"跟随主机"等价；同时让热路径里只剩两种取值，
        /// Reader / Writer 用同一归一化规则必然给出同一结果。
        /// </remarks>
        /// <param name="endian">外部传入的字节序。</param>
        /// <returns>归一化后的字节序。</returns>
        [[nodiscard]] inline ASL::Endian NormalizeEndian(ASL::Endian endian) noexcept
        {
            return (endian == ASL::Endian::Big) ? ASL::Endian::Big : ASL::Endian::Little;
        }

        /// <summary>按构造时固定的字节序读取一个平凡可拷贝标量。</summary>
        /// <remarks>
        /// 这里不查长度：调用方每个 Try* 已先检查过 Remaining()，故可安全 memcpy。
        /// 端序分支委托 Endian 门面，它复用 BinaryPrimitives 的 LoadLittleEndian /
        /// LoadBigEndian（memcpy + 编译期字节序判断，编译器折叠成 mov / bswap），
        /// 保证本模块与库里其它二进制代码给出逐位一致的结果。
        /// </remarks>
        /// <param name="source">源字节指针，调用方保证至少有 sizeof(T) 字节。</param>
        /// <param name="endian">已归一化的字节序。</param>
        /// <returns>按字节序还原的标量。</returns>
        template <typename T>
        [[nodiscard]] inline T LoadScalar(const Byte* source, ASL::Endian endian) noexcept
        {
            static_assert(std::is_trivially_copyable_v<T>, "LoadScalar requires a trivially copyable type");
            return (endian == ASL::Endian::Big)
                ? Endian::LoadBig<T>(source)
                : Endian::LoadLittle<T>(source);
        }

        /// <summary>按构造时固定的字节序写入一个平凡可拷贝标量。</summary>
        /// <remarks>
        /// 与 LoadScalar 对称，走同一套 Store* 门面；端序在构造时归一，写端与
        /// 读端共享同一判断，避免"小端写、大端读"这类不对称错误。
        /// </remarks>
        /// <param name="destination">目标字节指针，调用方保证至少有 sizeof(T) 字节。</param>
        /// <param name="value">待写入的标量。</param>
        /// <param name="endian">已归一化的字节序。</param>
        template <typename T>
        inline void StoreScalar(Byte* destination, T value, ASL::Endian endian) noexcept
        {
            static_assert(std::is_trivially_copyable_v<T>, "StoreScalar requires a trivially copyable type");
            if (endian == ASL::Endian::Big)
            {
                Endian::StoreBig<T>(destination, value);
            }
            else
            {
                Endian::StoreLittle<T>(destination, value);
            }
        }
    }  // namespace Implementation

    /// <summary>带游标的只读二进制反序列化器。</summary>
    /// <remarks>
    /// 把定长整数 / 浮点、varint / ZigZag、字节块与 Span 串成一条单调前进的
    /// 字节流。每条 Try* 都遵守"全有或全无"：容量不足时返回 false，既不读越界，
    /// 也不推进游标——失败对调用方零副作用。
    /// 字节序参数类型是 ASL::Endian 枚举；注意 ASL::Buffers::Binary::Endian 是
    /// 同名的 load/store 工具类，二者不可混用。
    /// </remarks>
    class PrimitiveReader final
    {
    private:
        Collections::Span<const Byte> sourceView;
        SizeType position;
        ASL::Endian endianOrder;

        /// <summary>判断接下来 count 字节是否可读（零字节总是合法）。</summary>
        /// <remarks>
        /// 空 / 空指针 Span 也要安全：count == 0 时不碰指针直接放行，这样
        /// TryReadBytes(0) 在默认构造的空 Span 上也能返回空视图；count > 0 时
        /// 同时校验指针非空与剩余容量，避免解引用空指针。
        /// </remarks>
        /// <param name="count">需要的字节数。</param>
        /// <returns>可安全读取时返回 true。</returns>
        [[nodiscard]] bool CanRead(SizeType count) const noexcept
        {
            return count == 0 || (sourceView.Data() != nullptr && Remaining() >= count);
        }

    public:
        /// <summary>用一段只读字节视图构造读取器，游标从 0 开始。</summary>
        /// <param name="source">源字节视图，可为空 / 空指针。</param>
        /// <param name="endian">定长字段的字节序，默认小端。</param>
        explicit PrimitiveReader(Collections::Span<const Byte> source,
                                 ASL::Endian endian = ASL::Endian::Little) noexcept
            : sourceView(source)
            , position(0)
            , endianOrder(Implementation::NormalizeEndian(endian))
        {}

        /// <summary>当前游标，即已消费的字节数。</summary>
        /// <returns>游标位置。</returns>
        [[nodiscard]] SizeType Position() const noexcept
        {
            return position;
        }

        /// <summary>剩余可读字节数。</summary>
        /// <returns>剩余字节数。</returns>
        [[nodiscard]] SizeType Remaining() const noexcept
        {
            return sourceView.Count() - position;
        }

        /// <summary>游标是否已到达末尾（所有字节均已消费）。</summary>
        /// <returns>到达末尾返回 true。</returns>
        [[nodiscard]] bool IsComplete() const noexcept
        {
            return position == sourceView.Count();
        }

        /// <summary>把游标复位到 0，字节视图与字节序保持不变。</summary>
        void Reset() noexcept
        {
            position = 0;
        }

        /// <summary>读取 1 字节无符号整数；单字节不受字节序影响。</summary>
        /// <param name="value">读取结果，失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryReadUInt8(UInt8& value) noexcept
        {
            // 先检查后读：容量不足时游标保持不动，失败对调用方零副作用
            if (!CanRead(sizeof(UInt8)))
            {
                return false;
            }
            value = static_cast<UInt8>(sourceView[position]);
            position += sizeof(UInt8);
            return true;
        }

        /// <summary>读取 1 字节有符号整数（补码按位重新解释）。</summary>
        /// <param name="value">读取结果，失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryReadInt8(Int8& value) noexcept
        {
            if (!CanRead(sizeof(Int8)))
            {
                return false;
            }
            value = static_cast<Int8>(sourceView[position]);
            position += sizeof(Int8);
            return true;
        }

        /// <summary>按构造时的字节序读取 16 位无符号整数。</summary>
        /// <param name="value">读取结果，失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryReadUInt16(UInt16& value) noexcept
        {
            if (!CanRead(sizeof(UInt16)))
            {
                return false;
            }
            value = Implementation::LoadScalar<UInt16>(sourceView.Data() + position, endianOrder);
            position += sizeof(UInt16);
            return true;
        }

        /// <summary>按构造时的字节序读取 16 位有符号整数。</summary>
        /// <remarks>先读回无符号位型再 static_cast：C++20 起无符号到有符号转换为模 2^N 映射，不依赖实现。</remarks>
        /// <param name="value">读取结果，失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryReadInt16(Int16& value) noexcept
        {
            if (!CanRead(sizeof(Int16)))
            {
                return false;
            }
            value = static_cast<Int16>(Implementation::LoadScalar<UInt16>(sourceView.Data() + position, endianOrder));
            position += sizeof(Int16);
            return true;
        }

        /// <summary>按构造时的字节序读取 32 位无符号整数。</summary>
        /// <param name="value">读取结果，失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryReadUInt32(UInt32& value) noexcept
        {
            if (!CanRead(sizeof(UInt32)))
            {
                return false;
            }
            value = Implementation::LoadScalar<UInt32>(sourceView.Data() + position, endianOrder);
            position += sizeof(UInt32);
            return true;
        }

        /// <summary>按构造时的字节序读取 32 位有符号整数。</summary>
        /// <param name="value">读取结果，失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryReadInt32(Int32& value) noexcept
        {
            if (!CanRead(sizeof(Int32)))
            {
                return false;
            }
            value = static_cast<Int32>(Implementation::LoadScalar<UInt32>(sourceView.Data() + position, endianOrder));
            position += sizeof(Int32);
            return true;
        }

        /// <summary>按构造时的字节序读取 64 位无符号整数。</summary>
        /// <param name="value">读取结果，失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryReadUInt64(UInt64& value) noexcept
        {
            if (!CanRead(sizeof(UInt64)))
            {
                return false;
            }
            value = Implementation::LoadScalar<UInt64>(sourceView.Data() + position, endianOrder);
            position += sizeof(UInt64);
            return true;
        }

        /// <summary>按构造时的字节序读取 64 位有符号整数。</summary>
        /// <param name="value">读取结果，失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryReadInt64(Int64& value) noexcept
        {
            if (!CanRead(sizeof(Int64)))
            {
                return false;
            }
            value = static_cast<Int64>(Implementation::LoadScalar<UInt64>(sourceView.Data() + position, endianOrder));
            position += sizeof(Int64);
            return true;
        }

        /// <summary>按构造时的字节序读取 32 位浮点数。</summary>
        /// <remarks>浮点按 IEEE-754 位型 memcpy + 字节序反转还原，不引入 BitCast 依赖。</remarks>
        /// <param name="value">读取结果，失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryReadFloat32(Float32& value) noexcept
        {
            if (!CanRead(sizeof(Float32)))
            {
                return false;
            }
            value = Implementation::LoadScalar<Float32>(sourceView.Data() + position, endianOrder);
            position += sizeof(Float32);
            return true;
        }

        /// <summary>按构造时的字节序读取 64 位浮点数。</summary>
        /// <param name="value">读取结果，失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryReadFloat64(Float64& value) noexcept
        {
            if (!CanRead(sizeof(Float64)))
            {
                return false;
            }
            value = Implementation::LoadScalar<Float64>(sourceView.Data() + position, endianOrder);
            position += sizeof(Float64);
            return true;
        }

        /// <summary>读取 LEB128 编码的无符号变长整数。</summary>
        /// <remarks>
        /// varint 按定义与字节序无关，直接委托 VariableLength。其 TryDecodeUnsigned
        /// 保证失败时不修改 value；这里额外保证失败时游标不前进，避免半截 varint
        /// 让后续字段错位。成功时用返回的 consumed 推进游标（consumed 由编解码器
        /// 精确给出，不能想当然地按 sizeof 推进）。
        /// </remarks>
        /// <param name="value">读取结果，失败时保持不变。</param>
        /// <returns>成功返回 true；截断、溢出或空输入返回 false。</returns>
        [[nodiscard]] bool TryReadVarUInt(UInt64& value) noexcept
        {
            if (sourceView.Data() == nullptr || Remaining() == 0)
            {
                return false;
            }
            SizeType consumed = 0;
            if (!VariableLength::TryDecodeUnsigned(sourceView.Data() + position, Remaining(), value, consumed))
            {
                return false;
            }
            position += consumed;
            return true;
        }

        /// <summary>读取 ZigZag + LEB128 编码的有符号变长整数。</summary>
        /// <remarks>与 TryReadVarUInt 同样的"失败零副作用"约定；解码与溢出判定由 VariableLength::TryDecodeSigned 负责。</remarks>
        /// <param name="value">读取结果，失败时保持不变。</param>
        /// <returns>成功返回 true；截断、溢出或空输入返回 false。</returns>
        [[nodiscard]] bool TryReadVarInt(Int64& value) noexcept
        {
            if (sourceView.Data() == nullptr || Remaining() == 0)
            {
                return false;
            }
            SizeType consumed = 0;
            if (!VariableLength::TryDecodeSigned(sourceView.Data() + position, Remaining(), value, consumed))
            {
                return false;
            }
            position += consumed;
            return true;
        }

        /// <summary>从当前游标切出 count 字节的只读子视图。</summary>
        /// <remarks>
        /// 返回的是视图而非拷贝，零分配。count == 0 时视为成功并返回空视图，
        /// 不要求底层 Span 有有效指针；count > 0 时先校验容量，失败不推进游标。
        /// </remarks>
        /// <param name="count">要切出的字节数。</param>
        /// <param name="value">成功时写入子视图。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryReadBytes(SizeType count, Collections::Span<const Byte>& value) noexcept
        {
            if (count == 0)
            {
                value = Collections::Span<const Byte>();
                return true;
            }
            if (!CanRead(count))
            {
                return false;
            }
            value = Collections::Span<const Byte>(sourceView.Data() + position, count);
            position += count;
            return true;
        }

        /// <summary>跳过 count 字节（只推进游标，不读内容）。</summary>
        /// <remarks>同样先检查后推进：跳过越界字节会破坏流的完整性，因此失败时游标不动。</remarks>
        /// <param name="count">要跳过的字节数。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool Skip(SizeType count) noexcept
        {
            if (!CanRead(count))
            {
                return false;
            }
            position += count;
            return true;
        }
    };

    /// <summary>带游标的只写二进制序列化器。</summary>
    /// <remarks>
    /// 与 PrimitiveReader 对称。每条 Try* 都"先检查后写"：容量不足时一个字节
    /// 都不写、游标不动，绝不留下半截字段让后续字节流错位。字节序在构造时固定，
    /// 用与 Reader 相同的字节序即可逐字节往返。
    /// </remarks>
    class PrimitiveWriter final
    {
    private:
        Collections::Span<Byte> destinationView;
        SizeType position;
        ASL::Endian endianOrder;

        /// <summary>判断接下来 count 字节是否可写（零字节总是合法）。</summary>
        /// <remarks>count == 0 时不碰指针；count > 0 时同时校验指针非空与剩余容量。</remarks>
        /// <param name="count">需要的字节数。</param>
        /// <returns>可安全写入时返回 true。</returns>
        [[nodiscard]] bool CanWrite(SizeType count) const noexcept
        {
            return count == 0 || (destinationView.Data() != nullptr && Remaining() >= count);
        }

    public:
        /// <summary>用一段可写字节视图构造写入器，游标从 0 开始。</summary>
        /// <param name="destination">目标字节视图，可为空 / 空指针。</param>
        /// <param name="endian">定长字段的字节序，默认小端。</param>
        explicit PrimitiveWriter(Collections::Span<Byte> destination,
                                 ASL::Endian endian = ASL::Endian::Little) noexcept
            : destinationView(destination)
            , position(0)
            , endianOrder(Implementation::NormalizeEndian(endian))
        {}

        /// <summary>当前游标，即已写入的字节数。</summary>
        /// <returns>游标位置。</returns>
        [[nodiscard]] SizeType Position() const noexcept
        {
            return position;
        }

        /// <summary>剩余可写字节数。</summary>
        /// <returns>剩余字节数。</returns>
        [[nodiscard]] SizeType Remaining() const noexcept
        {
            return destinationView.Count() - position;
        }

        /// <summary>把游标复位到 0，字节视图与字节序保持不变；可复用同一缓冲重新序列化。</summary>
        void Reset() noexcept
        {
            position = 0;
        }

        /// <summary>写入 1 字节无符号整数；单字节不受字节序影响。</summary>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteUInt8(UInt8 value) noexcept
        {
            if (!CanWrite(sizeof(UInt8)))
            {
                return false;
            }
            destinationView[position] = value;
            position += sizeof(UInt8);
            return true;
        }

        /// <summary>写入 1 字节有符号整数（按补码位型）。</summary>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteInt8(Int8 value) noexcept
        {
            if (!CanWrite(sizeof(Int8)))
            {
                return false;
            }
            destinationView[position] = static_cast<Byte>(value);
            position += sizeof(Int8);
            return true;
        }

        /// <summary>按构造时的字节序写入 16 位无符号整数。</summary>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteUInt16(UInt16 value) noexcept
        {
            if (!CanWrite(sizeof(UInt16)))
            {
                return false;
            }
            Implementation::StoreScalar<UInt16>(destinationView.Data() + position, value, endianOrder);
            position += sizeof(UInt16);
            return true;
        }

        /// <summary>按构造时的字节序写入 16 位有符号整数。</summary>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteInt16(Int16 value) noexcept
        {
            if (!CanWrite(sizeof(Int16)))
            {
                return false;
            }
            Implementation::StoreScalar<UInt16>(destinationView.Data() + position,
                                                static_cast<UInt16>(value), endianOrder);
            position += sizeof(Int16);
            return true;
        }

        /// <summary>按构造时的字节序写入 32 位无符号整数。</summary>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteUInt32(UInt32 value) noexcept
        {
            if (!CanWrite(sizeof(UInt32)))
            {
                return false;
            }
            Implementation::StoreScalar<UInt32>(destinationView.Data() + position, value, endianOrder);
            position += sizeof(UInt32);
            return true;
        }

        /// <summary>按构造时的字节序写入 32 位有符号整数。</summary>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteInt32(Int32 value) noexcept
        {
            if (!CanWrite(sizeof(Int32)))
            {
                return false;
            }
            Implementation::StoreScalar<UInt32>(destinationView.Data() + position,
                                                static_cast<UInt32>(value), endianOrder);
            position += sizeof(Int32);
            return true;
        }

        /// <summary>按构造时的字节序写入 64 位无符号整数。</summary>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteUInt64(UInt64 value) noexcept
        {
            if (!CanWrite(sizeof(UInt64)))
            {
                return false;
            }
            Implementation::StoreScalar<UInt64>(destinationView.Data() + position, value, endianOrder);
            position += sizeof(UInt64);
            return true;
        }

        /// <summary>按构造时的字节序写入 64 位有符号整数。</summary>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteInt64(Int64 value) noexcept
        {
            if (!CanWrite(sizeof(Int64)))
            {
                return false;
            }
            Implementation::StoreScalar<UInt64>(destinationView.Data() + position,
                                                static_cast<UInt64>(value), endianOrder);
            position += sizeof(Int64);
            return true;
        }

        /// <summary>按构造时的字节序写入 32 位浮点数。</summary>
        /// <remarks>浮点按 IEEE-754 位型 memcpy + 字节序反转写出，不引入 BitCast 依赖。</remarks>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteFloat32(Float32 value) noexcept
        {
            if (!CanWrite(sizeof(Float32)))
            {
                return false;
            }
            Implementation::StoreScalar<Float32>(destinationView.Data() + position, value, endianOrder);
            position += sizeof(Float32);
            return true;
        }

        /// <summary>按构造时的字节序写入 64 位浮点数。</summary>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteFloat64(Float64 value) noexcept
        {
            if (!CanWrite(sizeof(Float64)))
            {
                return false;
            }
            Implementation::StoreScalar<Float64>(destinationView.Data() + position, value, endianOrder);
            position += sizeof(Float64);
            return true;
        }

        /// <summary>写入 LEB128 编码的无符号变长整数。</summary>
        /// <remarks>
        /// varint 与字节序无关，委托 VariableLength::EncodeUnsigned。它先算出
        /// 总长度再写：容量不足时返回 0 且不写任何字节，所以这里绝不会留下
        /// 半截 varint 让后续字段错位；游标只在 written > 0 时按实际写入数推进。
        /// </remarks>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteVarUInt(UInt64 value) noexcept
        {
            if (destinationView.Data() == nullptr || Remaining() == 0)
            {
                return false;
            }
            const SizeType written = VariableLength::EncodeUnsigned(
                value, destinationView.Data() + position, Remaining());
            if (written == 0)
            {
                return false;
            }
            position += written;
            return true;
        }

        /// <summary>写入 ZigZag + LEB128 编码的有符号变长整数。</summary>
        /// <remarks>委托 VariableLength::EncodeSigned（内部先 ZigZag 再 LEB128），任一失败均不写不推进。</remarks>
        /// <param name="value">待写入的值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteVarInt(Int64 value) noexcept
        {
            if (destinationView.Data() == nullptr || Remaining() == 0)
            {
                return false;
            }
            const SizeType written = VariableLength::EncodeSigned(
                value, destinationView.Data() + position, Remaining());
            if (written == 0)
            {
                return false;
            }
            position += written;
            return true;
        }

        /// <summary>把一段字节原样写入当前游标位置。</summary>
        /// <remarks>
        /// 使用 memcpy 而非逐字节循环，编译器可生成向量化拷贝；count == 0 时
        /// 视为成功且不推进游标；count > 0 时先校验目标容量与源指针，失败零写入。
        /// </remarks>
        /// <param name="value">源字节视图，可为空。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryWriteBytes(Collections::Span<const Byte> value) noexcept
        {
            const SizeType count = value.Count();
            if (count == 0)
            {
                return true;
            }
            if (value.Data() == nullptr || !CanWrite(count))
            {
                return false;
            }
            std::memcpy(destinationView.Data() + position, value.Data(), count);
            position += count;
            return true;
        }
    };
}  // namespace ASL::Buffers::Binary
