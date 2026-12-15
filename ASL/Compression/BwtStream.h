#pragma once

// ============================================================================
//  ASL/Compression/BwtStream.h
//  BWT 分块压缩器的流式封装：有界内存处理任意长度输入
//
//  为什么需要封装
//  --------------------------------------------------------------------------
//  BwtCodec 一次压缩一个块：排序需要整块驻留内存，因此它的入口是"缓冲到缓冲"。
//  本文件把输入切成固定大小的块，每块独立压缩并加上 8 字节帧头（块原始长度 +
//  压缩字节数），输出可以直接按帧顺序拼接；解压端逐帧缓冲、逐帧还原。
//  峰值内存约为"一个原始块 + 一个压缩块"，与总数据量无关。
//
//  为什么用显式帧长而不是让 BwtCodec 自己拼
//  --------------------------------------------------------------------------
//  BWT 产物里没有"块到哪儿结束"的标记（Huffman 位流读到符号数就停），所以把多块
//  直接接在一起时，解压端无法知道第二块从哪里开始。显式 32 位长度把边界写进格式，
//  同时让损坏输入能在分配内存前被拒绝。
//  与 DeflateStream 不同，这里不共享位流状态：BWT 的块本来就是独立的 Huffman 表，
//  不需要保留不足一字节的位。
//
//  格式
//  --------------------------------------------------------------------------
//    "XBWS" + 版本(1) + 块大小提示(4, LE)
//    重复：原始长度 u32(LE) | 压缩长度 u32(LE) | BwtCodec 产物
//    终结：原始长度 = 0 且压缩长度 = 0
//  空块不写载荷；原始长度用 0 作为唯一终止标记，因此非空块至少 1 字节。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Bwt.h"

#include <cstring>

namespace ASL::Compression
{
    // ========================================================================
    //  BwtStreamEncoder
    // ========================================================================
    /// <summary>流式 BWT 压缩器。</summary>
    /// <remarks>
    /// 每攒满一个块就压缩并吐出，最后一块（可能为空）由 <c>Finish</c> 写出终止帧。
    /// 块越大压缩率越好，但排序缓冲按 16 字节/输入字节增长；默认 256 KiB 与
    /// <c>BwtCodec::DefaultBlockSize</c> 一致。
    /// </remarks>
    class BwtStreamEncoder final
    {
    public:
        /// <summary>默认块大小。</summary>
        static constexpr SizeType DefaultBlockSize = BwtCodec::DefaultBlockSize;
        /// <summary>最小块大小（再小码长表开销占比过高）。</summary>
        static constexpr SizeType MinBlockSize = 4096u;

        /// <summary>构造编码器。</summary>
        /// <param name="blockSize">目标块大小，小于最小值时按最小值处理。</param>
        explicit BwtStreamEncoder(SizeType blockSize = DefaultBlockSize) noexcept
            : blockSize_(blockSize < MinBlockSize ? MinBlockSize : blockSize)
            , totalInput_(0)
            , finished_(false)
            , headerWritten_(false)
        {}

        /// <summary>写入一段原始数据，必要时压缩并吐出整块。</summary>
        /// <param name="data">输入数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        bool Write(const UInt8* data, SizeType size, Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (finished_)
            {
                error = String("BwtStreamEncoder::Write: encoder is already finished");
                return false;
            }
            if (data == nullptr && size != 0)
            {
                error = String("BwtStreamEncoder::Write: data is null but size is not zero");
                return false;
            }
            EnsureHeader(out);

            if (size != 0)
            {
                pending_.PushRange(data, size);
                totalInput_ += static_cast<UInt64>(size);
            }
            while (pending_.Count() >= blockSize_)
            {
                if (!EmitBlock(out, error))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>把当前缓冲压成一块但不终结流。</summary>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        bool Flush(Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (finished_)
            {
                error = String("BwtStreamEncoder::Flush: encoder is already finished");
                return false;
            }
            EnsureHeader(out);
            if (pending_.Count() == 0)
            {
                return true;
            }
            return EmitBlock(out, error);
        }

        /// <summary>写出最后一块与终止帧。</summary>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 幂等；即使没有写入任何数据，也会产出完整的文件头和一个终止帧，
        /// 这样的流解压出空结果而不是"格式错误"。
        /// </remarks>
        bool Finish(Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (finished_)
            {
                return true;
            }
            EnsureHeader(out);
            if (pending_.Count() != 0 && !EmitBlock(out, error))
            {
                return false;
            }
            out.PushBack(0u);
            out.PushBack(0u);
            out.PushBack(0u);
            out.PushBack(0u);
            out.PushBack(0u);
            out.PushBack(0u);
            out.PushBack(0u);
            out.PushBack(0u);
            finished_ = true;
            return true;
        }

        /// <summary>累计输入字节数。</summary>
        [[nodiscard]] UInt64 TotalInput() const noexcept
        {
            return totalInput_;
        }

        /// <summary>是否已写出终止帧。</summary>
        [[nodiscard]] bool IsFinished() const noexcept
        {
            return finished_;
        }

    private:
        /// <summary>首次输出前写文件头。</summary>
        /// <param name="out">输出容器。</param>
        void EnsureHeader(Collections::List<UInt8>& out)
        {
            if (headerWritten_)
            {
                return;
            }
            headerWritten_ = true;
            out.PushBack('X');
            out.PushBack('B');
            out.PushBack('W');
            out.PushBack('S');
            out.PushBack(1u);
            const UInt32 hint = static_cast<UInt32>(blockSize_ > 0xFFFFFFFFull
                ? 0xFFFFFFFFu
                : blockSize_);
            for (Int32 shift = 0; shift < 32; shift += 8)
            {
                out.PushBack(static_cast<UInt8>((hint >> shift) & 0xFFu));
            }
        }

        /// <summary>把当前缓冲压成一块并写帧头。</summary>
        /// <param name="out">输出容器。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        bool EmitBlock(Collections::List<UInt8>& out, String& error)
        {
            if (pending_.Count() == 0)
            {
                return true;
            }
            Collections::List<UInt8> payload;
            if (!BwtCodec::Compress(pending_.Data(), pending_.Count(), payload, error))
            {
                return false;
            }
            if (pending_.Count() > 0xFFFFFFFFull || payload.Count() > 0xFFFFFFFFull)
            {
                error = String("BwtStreamEncoder::EmitBlock: block exceeds the 32-bit frame header");
                return false;
            }
            const UInt32 rawLength = static_cast<UInt32>(pending_.Count());
            const UInt32 packedLength = static_cast<UInt32>(payload.Count());
            for (Int32 shift = 0; shift < 32; shift += 8)
            {
                out.PushBack(static_cast<UInt8>((rawLength >> shift) & 0xFFu));
            }
            for (Int32 shift = 0; shift < 32; shift += 8)
            {
                out.PushBack(static_cast<UInt8>((packedLength >> shift) & 0xFFu));
            }
            if (packedLength != 0)
            {
                out.PushRange(payload.Data(), payload.Count());
            }
            pending_.Clear();
            return true;
        }

        /// <summary>目标块大小。</summary>
        SizeType blockSize_;
        /// <summary>尚未压缩的输入。</summary>
        Collections::List<UInt8> pending_;
        /// <summary>累计输入字节数。</summary>
        UInt64 totalInput_;
        /// <summary>是否已终结。</summary>
        bool finished_;
        /// <summary>文件头是否已写出。</summary>
        bool headerWritten_;
    };

    // ========================================================================
    //  BwtStreamDecoder
    // ========================================================================
    /// <summary>流式 BWT 解压器。</summary>
    /// <remarks>
    /// 输入按任意分片喂入。解析器先收 9 字节文件头，再按帧头声明的长度收齐一帧
    /// （这一步必须整帧缓冲：BWT 的 Huffman 符号流需要随机访问），解完立即交付并
    /// 释放该帧缓冲。峰值内存约为"一帧压缩数据 + 一帧原始输出"。
    /// </remarks>
    class BwtStreamDecoder final
    {
    public:
        /// <summary>构造解码器。</summary>
        /// <param name="maxOutputBytes">累计输出上限，0 表示不限。</param>
        explicit BwtStreamDecoder(SizeType maxOutputBytes = 0) noexcept
            : maxOutputBytes_(maxOutputBytes)
            , totalOutput_(0)
            , state_(State::Header)
            , need_(HeaderBytes)
            , finished_(false)
            , failed_(false)
        {}

        /// <summary>喂入压缩数据，并交付所有已完成的帧。</summary>
        /// <param name="data">输入分片。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>没有确定错误时返回 true。</returns>
        /// <remarks>
        /// 与 Deflate 一样，"数据还没到齐"不视为错误；调用方必须在没有更多数据时
        /// 调用 <c>Finish</c>，由它把未完成状态升级为截断错误。
        /// </remarks>
        bool Write(const UInt8* data, SizeType size, Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (failed_)
            {
                error = String("BwtStreamDecoder: decoder is in a failed state");
                return false;
            }
            if (data == nullptr && size != 0)
            {
                error = String("BwtStreamDecoder::Write: data is null but size is not zero");
                return false;
            }
            if (finished_)
            {
                return true;   // 终止帧之后的字节属于容器层，不在这里缓冲
            }
            if (size != 0)
            {
                staged_.PushRange(data, size);
            }
            return Drain(out, false, error);
        }

        /// <summary>声明输入结束。</summary>
        /// <param name="out">输出容器，剩余已完整帧被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>见到终止帧时返回 true。</returns>
        bool Finish(Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (failed_)
            {
                error = String("BwtStreamDecoder: decoder is in a failed state");
                return false;
            }
            if (finished_)
            {
                return true;
            }
            if (!Drain(out, true, error))
            {
                return false;
            }
            if (!finished_)
            {
                error = String("BwtStreamDecoder::Finish: stream ended before the terminator");
                return false;
            }
            return true;
        }

        /// <summary>是否见到终止帧。</summary>
        [[nodiscard]] bool IsComplete() const noexcept
        {
            return finished_;
        }

        /// <summary>累计交付字节数。</summary>
        [[nodiscard]] UInt64 TotalOutput() const noexcept
        {
            return totalOutput_;
        }

    private:
        /// <summary>解析器状态。</summary>
        enum class State : UInt8
        {
            /// <summary>等待 9 字节文件头。</summary>
            Header = 0,
            /// <summary>等待 8 字节帧头。</summary>
            FrameHeader = 1,
            /// <summary>等待帧载荷。</summary>
            Payload = 2
        };

        /// <summary>文件头长度：魔数 4 + 版本 1 + 块大小提示 4。</summary>
        static constexpr SizeType HeaderBytes = 9u;
        /// <summary>帧头长度：原始长度 4 + 压缩长度 4。</summary>
        static constexpr SizeType FrameHeaderBytes = 8u;

        /// <summary>从小端字节读 32 位整数。</summary>
        /// <param name="data">至少 4 字节。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data) noexcept
        {
            return static_cast<UInt32>(data[0]) |
                   (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) |
                   (static_cast<UInt32>(data[3]) << 24);
        }

        /// <summary>推进解析器直到数据不足或流结束。</summary>
        /// <param name="out">输出容器。</param>
        /// <param name="endOfInput">是否声明输入结束。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>没有确定错误时返回 true。</returns>
        bool Drain(Collections::List<UInt8>& out, bool endOfInput, String& error)
        {
            while (!finished_)
            {
                if (staged_.Count() < need_)
                {
                    if (endOfInput)
                    {
                        error = String("BwtStreamDecoder: truncated header or frame");
                        return false;
                    }
                    return true;
                }

                if (state_ == State::Header)
                {
                    if (staged_[0] != 'X' || staged_[1] != 'B' ||
                        staged_[2] != 'W' || staged_[3] != 'S' || staged_[4] != 1u)
                    {
                        error = String("BwtStreamDecoder: bad magic or unsupported version");
                        return false;
                    }
                    Discard(HeaderBytes);
                    state_ = State::FrameHeader;
                    need_ = FrameHeaderBytes;
                    continue;
                }

                if (state_ == State::FrameHeader)
                {
                    frameRaw_ = ReadUInt32(staged_.Data());
                    framePacked_ = ReadUInt32(staged_.Data() + 4);
                    Discard(FrameHeaderBytes);
                    if (frameRaw_ == 0 && framePacked_ == 0)
                    {
                        finished_ = true;
                        return true;
                    }
                    if (framePacked_ == 0)
                    {
                        error = String("BwtStreamDecoder: non-empty frame has no payload");
                        return false;
                    }
                    if (maxOutputBytes_ != 0 &&
                        (totalOutput_ >= static_cast<UInt64>(maxOutputBytes_) ||
                         frameRaw_ > maxOutputBytes_ - static_cast<SizeType>(totalOutput_)))
                    {
                        error = String("BwtStreamDecoder: output exceeds maxOutputBytes");
                        return false;
                    }
                    state_ = State::Payload;
                    need_ = framePacked_;
                    continue;
                }

                // Payload：帧已收齐，用 BwtCodec 整帧还原
                if (staged_.Count() < framePacked_)
                {
                    if (endOfInput)
                    {
                        error = String("BwtStreamDecoder: truncated frame payload");
                        return false;
                    }
                    need_ = framePacked_;
                    return true;
                }
                Collections::List<UInt8> frame(framePacked_);
                std::memcpy(frame.Data(), staged_.Data(), framePacked_);
                Discard(framePacked_);

                Collections::List<UInt8> plain;
                if (!BwtCodec::Decompress(frame.Data(), frame.Count(), plain,
                                          frameRaw_, error))
                {
                    failed_ = true;
                    return false;
                }
                if (plain.Count() != frameRaw_)
                {
                    error = String("BwtStreamDecoder: frame length mismatch");
                    failed_ = true;
                    return false;
                }
                if (plain.Count() != 0)
                {
                    out.PushRange(plain.Data(), plain.Count());
                    totalOutput_ += static_cast<UInt64>(plain.Count());
                }
                state_ = State::FrameHeader;
                need_ = FrameHeaderBytes;
            }
            return true;
        }

        /// <summary>丢弃 <c>staged_</c> 头部若干字节。</summary>
        /// <param name="count">字节数。</param>
        void Discard(SizeType count)
        {
            if (count == 0 || count > staged_.Count())
            {
                return;
            }
            staged_.RemoveRange(0, static_cast<Int32>(count));
        }

        /// <summary>尚未消费的输入。</summary>
        Collections::List<UInt8> staged_;
        /// <summary>输出上限。</summary>
        SizeType maxOutputBytes_;
        /// <summary>累计输出。</summary>
        UInt64 totalOutput_;
        /// <summary>解析状态。</summary>
        State state_;
        /// <summary>当前状态需要的字节数。</summary>
        SizeType need_;
        /// <summary>当前帧原始长度。</summary>
        UInt32 frameRaw_ = 0;
        /// <summary>当前帧压缩长度。</summary>
        UInt32 framePacked_ = 0;
        /// <summary>是否见到终止帧。</summary>
        bool finished_;
        /// <summary>是否遇到不可恢复错误。</summary>
        bool failed_;
    };
}  // namespace ASL::Compression
