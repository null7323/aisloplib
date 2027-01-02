#pragma once

// ============================================================================
//  ASL/IO/Compression/Deflate.h
//  DEFLATE 的 IO 外观层（抛出异常 + Stream 适配）
//
//  为什么这里只剩一层薄壳
//  --------------------------------------------------------------------------
//  本文件原先自带一整套 DEFLATE 实现（位读写器、规范 Huffman 表、LZ77 匹配器、
//  三种块类型的解码器），与 ASL/Compression/Deflate.h 是**功能重复的两份实现**：
//  同一份 RFC 1951 被写了两遍，行为却有真实差异——IO 版只产出 stored/固定块
//  （体积比 zlib -9 大约 5%）、解压不校验输出上限、解压失败只返回 false 不给
//  原因；Compression 版有动态 Huffman、解压炸弹上限、可读的错误信息。
//
//  两份实现最危险的地方不是冗余本身，而是修复不同步：一个位序 bug 只在其中一份
//  里被修掉，另一份继续静默地产出"自家能解、zlib 不能解"的数据。因此这里不再
//  保留第二份编解码器，改为把 IO 语义（异常、Stream 适配、CompressionLevel 枚举）
//  映射到唯一的实现上。
//
//  保留的 IO 语义
//  --------------------------------------------------------------------------
//  * <c>Deflate::Compress</c> 不返回错误码，失败直接抛 InvalidDataException；
//  * <c>Deflate::TryDecompress</c> 返回 bool 且不抛异常，保留 256 MiB 默认上限；
//  * <c>DeflateStream</c> 仍是"整段缓冲"语义（写模式在 Flush/析构时一次性压缩，
//    读模式首次 Read 时一次性解压），不做真正的流式状态机。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Compression/Deflate.h"
#include "../../Compression/DeflateStream.h"
#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../Stream.h"

#include <cstring>

namespace ASL::IO::Compression
{
    // ========================================================================
    //  枚举
    // ========================================================================
    /// <summary>System.IO.Compression.CompressionLevel 的对应枚举。</summary>
    /// <remarks>
    /// 数值沿用本文件历史定义（Optimal = 0、Fastest = 1、NoCompression = 2、
    /// SmallestSize = 3），与 .NET 的枚举顺序不同。保留旧数值是为了不破坏已有的
    /// 强制转换与持久化数据；新代码请按名字使用，不要依赖具体数值。
    /// 与 <c>ASL::Compression::DeflateLevel</c> 的映射见 <c>Deflate::TranslateLevel</c>。
    /// </remarks>
    enum class CompressionLevel : UInt8
    {
        /// <summary>平衡：中等搜索深度 + 动态码表择优（默认）。</summary>
        Optimal = 0,
        /// <summary>最快：浅搜索 + 固定码表。</summary>
        Fastest = 1,
        /// <summary>不压缩，只做 stored 分块。</summary>
        NoCompression = 2,
        /// <summary>最小体积：深搜索 + 惰性匹配。</summary>
        SmallestSize = 3
    };

    /// <summary>流的方向：压缩还是解压。</summary>
    enum class CompressionMode : UInt8
    {
        /// <summary>从内层流读到的数据会被解压后交给调用方。</summary>
        Decompress = 0,
        /// <summary>写入的数据会被压缩后转交给内层流。</summary>
        Compress = 1
    };

    // ========================================================================
    //  Deflate
    // ========================================================================
    /// <summary>DEFLATE 编解码的 IO 门面：异常语义 + .NET 风格枚举。</summary>
    /// <remarks>
    /// 真正的工作全部委托给 <c>ASL::Compression::Deflate</c>。本类只做三件事：
    /// 枚举翻译、把 bool+error 转成异常、补齐空输入这类 IO 侧约定。
    /// 定长缓冲解压（<c>DecompressTo</c>）没有在此暴露：IO 场景下调用方拿到的是
    /// 长度未知的流，先解到 List 再拷贝更符合 Stream 的语义。
    /// </remarks>
    class Deflate final
    {
    public:
        /// <summary>解压 DEFLATE 位流，失败返回 false（不抛异常）。</summary>
        /// <param name="input">位流起点；为 nullptr 或长度为 0 时直接返回 false。</param>
        /// <param name="inputSize">位流字节数。</param>
        /// <param name="output">输出容器；失败时被清空。</param>
        /// <param name="maxOutputSize">允许的最大输出字节数，默认 256 MiB。</param>
        /// <returns>解压成功返回 true。</returns>
        /// <remarks>
        /// 空输入返回 false 而不是"解出空结果"：一个零字节的流不是合法的 DEFLATE
        /// 流（至少要有一个块头 + 块结束符），把它当成功会让"文件被截断成 0 字节"
        /// 这类故障静默通过。
        /// 上限是防解压炸弹的闸门，默认值与 .NET 的 DeflateStream 常用上限对齐。
        /// </remarks>
        static bool TryDecompress(const Byte* input, SizeType inputSize,
                                  Collections::List<Byte>& output,
                                  SizeType maxOutputSize = static_cast<SizeType>(256) * 1024 * 1024)
        {
            output.Clear();
            if (input == nullptr || inputSize == 0)
            {
                return false;
            }
            String error;
            return ::ASL::Compression::Deflate::Decompress(input, inputSize, output, maxOutputSize, error);
        }

        /// <summary>解压 DEFLATE 位流，失败抛 InvalidDataException。</summary>
        /// <param name="input">位流起点。</param>
        /// <param name="inputSize">位流字节数。</param>
        /// <param name="output">输出容器；失败时被清空。</param>
        /// <param name="maxOutputSize">允许的最大输出字节数。</param>
        /// <returns>解压出的字节数。</returns>
        /// <remarks>
        /// 异常类型选 InvalidDataException 而不是 IoException：数据格式错误与
        /// 底层读写失败是两类问题，调用方通常只对后者做重试。
        /// </remarks>
        static SizeType Decompress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output,
                                   SizeType maxOutputSize = static_cast<SizeType>(256) * 1024 * 1024)
        {
            if (!TryDecompress(input, inputSize, output, maxOutputSize))
            {
                Runtime::ThrowHelpers::ThrowInvalidData("Invalid DEFLATE stream");
            }
            return output.Count();
        }

        /// <summary>压缩为 DEFLATE 位流，失败抛 InvalidDataException。</summary>
        /// <param name="input">输入数据；<paramref name="inputSize"/> 为 0 时可为 nullptr。</param>
        /// <param name="inputSize">字节数。</param>
        /// <param name="output">输出容器；成功时被覆写。</param>
        /// <param name="level">压缩等级。</param>
        /// <remarks>
        /// 空输入会产出一个合法的空块（2 字节），而不是空容器：gzip/zlib 容器
        /// 对"空负载"有自己的头部与校验，内层必须是完整流。
        /// 这里保留 void 返回是历史接口约定；真正的失败只有分配失败与参数非法，
        /// 无法通过返回值补救，抛异常是更诚实的表达。
        /// </remarks>
        static void Compress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output,
                             CompressionLevel level = CompressionLevel::Optimal)
        {
            output.Clear();
            String error;
            if (!::ASL::Compression::Deflate::Compress(input, inputSize, output,
                                                       TranslateLevel(level), error))
            {
                Runtime::ThrowHelpers::ThrowInvalidData("Failed to compress DEFLATE stream");
            }
        }

        /// <summary>把 IO 层等级翻译成本库的压缩等级。</summary>
        /// <param name="level">IO 层等级。</param>
        /// <returns>对应的 <c>DeflateLevel</c>。</returns>
        [[nodiscard]] static ::ASL::Compression::DeflateLevel TranslateLevel(CompressionLevel level) noexcept
        {
            switch (level)
            {
            case CompressionLevel::NoCompression: return ::ASL::Compression::DeflateLevel::Store;
            case CompressionLevel::Fastest: return ::ASL::Compression::DeflateLevel::Fast;
            case CompressionLevel::SmallestSize: return ::ASL::Compression::DeflateLevel::Best;
            default: return ::ASL::Compression::DeflateLevel::Default;
            }
        }
    };

    // ========================================================================
    //  DeflateStream
    // ========================================================================
    /// <summary>把 DEFLATE 编解码包装成 <c>Stream</c>，边读边解、边写边压。</summary>
    /// <remarks>
    /// 底层是 <c>ASL::Compression::DeflateEncoder</c> / <c>DeflateDecoder</c>，因此
    /// 内存占用与总量无关：写模式攒够一块（64 KiB）就压一块并立刻转交内层流；
    /// 读模式每次只从内层取 4 KiB，解出多少交付多少。
    /// 历史实现是"整段缓冲"（Flush 时一次性压缩、首次 Read 时一次性解压），
    /// 处理大文件时峰值内存等于数据量，这里换成了真正的增量实现。
    /// 不接管内层流的生命周期。
    /// </remarks>
    class DeflateStream : public Stream
    {
    private:
        /// <summary>内层流，不拥有。</summary>
        Stream* inner;
        /// <summary>本流的方向。</summary>
        CompressionMode mode;
        /// <summary>增量压缩器。</summary>
        ::ASL::Compression::DeflateEncoder encoder;
        /// <summary>增量解压器。</summary>
        ::ASL::Compression::DeflateDecoder decoder;
        /// <summary>已压缩但尚未写给内层流的字节。</summary>
        Collections::List<Byte> pendingOutput;
        /// <summary><c>pendingOutput</c> 中尚未写出的起始偏移。</summary>
        SizeType pendingOffset;
        /// <summary>已解出、尚未交付给调用方的字节。</summary>
        Collections::List<Byte> decoded;
        /// <summary><c>decoded</c> 中下一次 Read 的起点。</summary>
        SizeType readOffset;
        /// <summary>累计已交付给调用方的字节数（用于 Position）。</summary>
        UInt64 delivered;
        /// <summary>压/解是否已经收尾（保证只做一次）。</summary>
        bool finalized;
        /// <summary>最近一次压缩/解压的错误原因。</summary>
        String lastError;

        /// <summary>把已压缩的字节尽量写给内层流。</summary>
        /// <returns>全部写出返回 true；内层流写失败返回 false。</returns>
        /// <remarks>
        /// 允许部分写：基类 <c>Stream::Write</c> 的契约是"返回实际写入量"，网络流
        /// 很可能只吃下一部分。没有这个循环，慢速连接上的压缩数据会丢。
        /// </remarks>
        bool DrainPending()
        {
            while (pendingOffset < pendingOutput.Count())
            {
                const Int64 written = inner->Write(pendingOutput.Data() + pendingOffset,
                                                   pendingOutput.Count() - pendingOffset);
                if (written <= 0)
                {
                    return false;
                }
                pendingOffset += static_cast<SizeType>(written);
            }
            pendingOutput.Clear();
            pendingOffset = 0;
            return true;
        }

        /// <summary>压缩收尾：写出最终块并刷新内层流。</summary>
        void FinalizeWrite()
        {
            if (finalized)
            {
                return;
            }
            finalized = true;
            if (!encoder.Finish(pendingOutput, lastError))
            {
                Runtime::ThrowHelpers::ThrowInvalidData("Failed to finish DEFLATE stream");
            }
            (void)DrainPending();
            (void)inner->Flush();
        }

    public:
        /// <summary>绑定内层流并指定方向。</summary>
        /// <param name="innerStream">内层流，必须活得比本对象长。</param>
        /// <param name="compressionMode">压缩或解压。</param>
        /// <param name="compressionLevel">压缩等级，解压模式下忽略。</param>
        DeflateStream(Stream& innerStream, CompressionMode compressionMode,
                      CompressionLevel compressionLevel = CompressionLevel::Optimal)
            : inner(&innerStream)
            , mode(compressionMode)
            , encoder(Deflate::TranslateLevel(compressionLevel),
                      ::ASL::Compression::DeflateEncoder::DefaultBlockSize)
            , decoder(0)
            , pendingOffset(0)
            , readOffset(0)
            , delivered(0)
            , finalized(false)
        {}

        /// <summary>写模式下自动收尾；析构期间不传播异常。</summary>
        ~DeflateStream() override
        {
            if (mode == CompressionMode::Compress)
            {
                try
                {
                    FinalizeWrite();
                }
                catch (...)
                {
                    // 析构函数不能抛异常：写入失败时只能放弃，调用方应显式调用 Flush。
                }
            }
        }

        /// <summary>构造 <c>DeflateStream</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const DeflateStream&amp;</c>。</param>
        DeflateStream(const DeflateStream&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const DeflateStream&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        DeflateStream& operator=(const DeflateStream&) = delete;

        /// <summary>解压模式可读。</summary>
        /// <returns>构造时传入 Decompress 则为 true。</returns>
        [[nodiscard]] bool CanRead() const noexcept override
        {
            return mode == CompressionMode::Decompress;
        }

        /// <summary>压缩模式可写。</summary>
        /// <returns>构造时传入 Compress 则为 true。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override
        {
            return mode == CompressionMode::Compress;
        }

        /// <summary>不支持随机定位。</summary>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override
        {
            return false;
        }

        /// <summary>当前解压进度。</summary>
        /// <returns>解压模式下已交付的字节数；压缩模式返回 -1（无意义）。</returns>
        [[nodiscard]] Int64 Position() const override
        {
            return mode == CompressionMode::Decompress ? static_cast<Int64>(delivered) : -1;
        }

        /// <summary>不支持随机定位。</summary>
        /// <param name="position">忽略。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] bool SetPosition(Int64 /*position*/) override
        {
            return false;
        }

        /// <summary>总长度未知。</summary>
        /// <returns>恒为 -1。</returns>
        /// <remarks>
        /// 解压前无法知道原始长度（DEFLATE 流里没有长度字段），压缩模式下的长度
        /// 也要等收尾之后才能确定，因此统一返回 -1 而不是"猜一个"。
        /// </remarks>
        [[nodiscard]] Int64 Length() const override
        {
            return -1;
        }

        /// <summary>从解压结果里读一段数据。</summary>
        /// <param name="buffer">目标缓冲区。</param>
        /// <param name="capacity">最多读取的字节数。</param>
        /// <returns>实际读到的字节数；流结束返回 <c>StreamEnd</c>；
        /// 压缩模式下调用返回 <c>StreamError</c>。</returns>
        /// <remarks>
        /// 只在已解出的数据耗尽时才向内层流要下一批（4 KiB 压缩数据），因此峰值
        /// 内存是"4 KiB 压缩数据展开后的量"，而不是整个文件的原始大小。
        /// 内层读到结尾仍未见到 BFINAL 块时抛 InvalidDataException：截断的压缩流
        /// 不能当正常结束处理。
        /// </remarks>
        [[nodiscard]] Int64 Read(void* buffer, SizeType capacity) override
        {
            if (mode != CompressionMode::Decompress)
            {
                return StreamError;
            }
            if (buffer == nullptr && capacity != 0)
            {
                return StreamError;
            }

            while (readOffset >= decoded.Count() && !finalized)
            {
                Byte chunk[4096];
                const Int64 got = inner->Read(chunk, sizeof(chunk));
                if (got < 0)
                {
                    Runtime::ThrowHelpers::ThrowIo("Failed to read compressed stream");
                }
                const bool endOfInput = (got == 0);
                decoded.Clear();
                readOffset = 0;
                if (!decoder.Write(chunk, static_cast<SizeType>(got), decoded, lastError))
                {
                    Runtime::ThrowHelpers::ThrowInvalidData("Invalid DEFLATE stream");
                }
                if (endOfInput)
                {
                    if (!decoder.Finish(decoded, lastError) || !decoder.IsComplete())
                    {
                        Runtime::ThrowHelpers::ThrowInvalidData("Truncated DEFLATE stream");
                    }
                    finalized = true;
                }
                if (decoded.IsEmpty() && finalized)
                {
                    break;
                }
            }

            if (readOffset >= decoded.Count())
            {
                return StreamEnd;
            }
            SizeType available = decoded.Count() - readOffset;
            SizeType count = capacity < available ? capacity : available;
            std::memcpy(buffer, decoded.Data() + readOffset, count);
            readOffset += count;
            delivered += static_cast<UInt64>(count);
            return static_cast<Int64>(count);
        }

        /// <summary>追加待压缩数据，凑满一块就立即压给内层流。</summary>
        /// <param name="buffer">源数据。</param>
        /// <param name="length">字节数。</param>
        /// <returns>已接受的字节数；解压模式或已收尾时返回 <c>StreamError</c>。</returns>
        /// <remarks>
        /// 不再像旧实现那样把全部输入攒到 Flush：块边界由编码器按 64 KiB 自动决定，
        /// 数据一到就压缩，内存与总量无关。写入失败（内层流拒绝）时返回 StreamError，
        /// 但已经进入编码器的字节无法撤回，与 .NET 的 DeflateStream 行为一致。
        /// </remarks>
        [[nodiscard]] Int64 Write(const void* buffer, SizeType length) override
        {
            if (mode != CompressionMode::Compress || finalized)
            {
                return StreamError;
            }
            const auto* bytes = static_cast<const Byte*>(buffer);
            if (!encoder.Write(bytes, length, pendingOutput, lastError))
            {
                return StreamError;
            }
            if (!DrainPending())
            {
                return StreamError;
            }
            return static_cast<Int64>(length);
        }

        /// <summary>把缓冲中的数据压成一个非最终块并写出，再刷新内层流。</summary>
        /// <returns>恒为 true；内层流写失败时抛 IoException。</returns>
        bool Flush() override
        {
            if (mode == CompressionMode::Compress && !finalized)
            {
                if (!encoder.Flush(pendingOutput, lastError))
                {
                    Runtime::ThrowHelpers::ThrowInvalidData("Failed to flush DEFLATE stream");
                }
                if (!DrainPending())
                {
                    Runtime::ThrowHelpers::ThrowIo("Failed to write compressed data");
                }
            }
            return true;
        }

        /// <summary>不支持随机定位。</summary>
        /// <param name="offset">忽略。</param>
        /// <param name="origin">忽略。</param>
        /// <returns>恒为 <c>StreamError</c>。</returns>
        [[nodiscard]] Int64 Seek(Int64 /*offset*/, int /*origin*/) override
        {
            return StreamError;
        }
    };
}  // namespace ASL::IO::Compression
