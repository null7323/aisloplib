#pragma once

// ============================================================================
//  ASL/Compression/DeflateStream.h
//  增量（流式）DEFLATE 编解码器：输入分片到达也能工作，内存与总量无关
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Deflate.h 的两个入口都是"缓冲到缓冲"：调用方必须先把整条数据攒在内存里。
//  处理 HTTP 分块传输、日志管道、几 GB 的归档时这条路走不通——峰值内存等于数据量。
//  本文件提供两个对象：
//  * <c>DeflateEncoder</c>：把输入切片喂进去，攒够一块就压一块并立刻吐字节，
//    内部只保留"未编码的尾巴 + 最近 32 KiB 窗口"；
//  * <c>DeflateDecoder</c>：把收到的字节切片喂进去，能解多少解多少，块边界上
//    记一个检查点，下一片到达后从检查点继续。
//
//  两个实现上的关键取舍
//  --------------------------------------------------------------------------
//  * 编码端每块结束时补零到字节边界。DEFLATE 本身允许块与块首尾相接在任意位，
//    但让每块字节对齐后，调用方可以直接把各次 <c>Write</c> 的输出拼起来，不必
//    维护位级写入状态机；代价是每块浪费 0~7 个填充位（块大小 64 KiB 时
//    占比约 0.01%）。
//  * 解码端**按块重启**而不是写显式状态机：块内失败（多数是"数据还没到齐"）
//    时丢弃本块的半成品输出、位偏移退回块首，等更多数据后重解该块。块内状态
//    （Huffman 表、32 KiB 窗口）因此不需要跨调用保存，也不存在"保存错一个字段
//    就静默错位"的风险。代价是一个块可能被重复解多次，最坏复杂度是
//    O(块长 × 分片数)；对 64 KiB 块与常见网络分片（~1.4 KB）完全可接受。
//
//  失败语义
//  --------------------------------------------------------------------------
//  * 编码端：失败返回 false 并写 error；<c>Write</c>/<c>Finish</c> 之后对象不可重用
//    （需要重新压缩请新建对象）。
//  * 解码端：<c>Write</c> 只会在"确定不可解"（保留块类型、输出超限）时返回 false；
//    数据不足一律返回 true（表示"还需要更多"）。真正的截断在 <c>Finish</c> 暴露，
//    <c>Finish</c> 也负责把块内保留的错误信息升级成最终错误。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Deflate.h"

#include <functional>
#include <utility>

namespace ASL::Compression
{
    // ========================================================================
    //  DeflateEncoder
    // ========================================================================
    /// <summary>增量 DEFLATE 压缩器：分片输入、分块输出、内存有界。</summary>
    /// <remarks>
    /// 内部状态只有三项：未编码的输入尾巴、最近 32 KiB 已编码数据（下一块的字典）、
    /// 以及压缩等级与块大小。总内存约为"块大小 + 32 KiB + 匹配器的 160 KiB"，
    /// 与已经压过多少数据无关。
    /// 块与块之间通过窗口前缀实现跨块匹配：否则 32 KiB 窗口在每块开头都是空的，
    /// 长距离重复会全部失效，压缩率会比一次性压缩明显变差。
    /// </remarks>
    class DeflateEncoder final
    {
    public:
        /// <summary>默认块大小：64 KiB 原始字节。</summary>
        /// <remarks>
        /// 块越大，表头越摊薄、压缩率越好，但"多久吐一次字节"的延迟越高；
        /// 64 KiB 在两者之间，且是常见网络写缓冲的整数倍。
        /// </remarks>
        static constexpr SizeType DefaultBlockSize = 64u * 1024u;

        /// <summary>最小块大小：1 KiB（再小表头开销会超过收益）。</summary>
        static constexpr SizeType MinBlockSize = 1024u;

        /// <summary>构造编码器。</summary>
        /// <param name="level">压缩等级。</param>
        /// <param name="blockSize">块大小，小于 <c>MinBlockSize</c> 时按最小值处理。</param>
        explicit DeflateEncoder(DeflateLevel level = DeflateLevel::Default,
                                SizeType blockSize = DefaultBlockSize) noexcept
            : level_(level)
            , blockSize_(blockSize < MinBlockSize ? MinBlockSize : blockSize)
            , totalInput_(0)
            , finished_(false)
        {}

        /// <summary>喂入一段输入，并把已凑满的块压缩后追加到 <paramref name="out"/>。</summary>
        /// <param name="data">输入数据；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 只有当缓冲达到块大小才会真正压块，因此输出可能为空——这是流式压缩的
        /// 正常行为，调用方不应据此判断"压缩没生效"。
        /// 写完最后一片后必须调用 <c>Finish</c>，否则产物缺少 BFINAL 块，
        /// 解压端会认为数据被截断。
        /// </remarks>
        bool Write(const UInt8* data, SizeType size, Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (finished_)
            {
                error = String("DeflateEncoder::Write: encoder is already finished");
                return false;
            }
            if (data == nullptr && size != 0)
            {
                error = String("DeflateEncoder::Write: data is null but size is not zero");
                return false;
            }
            if (size != 0)
            {
                pending_.PushRange(data, size);
                totalInput_ += static_cast<UInt64>(size);
            }

            // 只要缓冲够一块就压一块；留不超过一块的尾巴给下次。
            while (!finished_ && pending_.Count() >= blockSize_)
            {
                if (!EncodePending(out, false, error))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>把当前缓冲压成一个非最终块（不结束整条流）。</summary>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 用于"想尽快把已收数据发出去"的场景（例如长连接上的心跳刷新）。缓冲为空时
        /// 不产出任何字节：写一个空的非最终块只会浪费 5 字节，没有任何语义收益。
        /// </remarks>
        bool Flush(Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (finished_)
            {
                error = String("DeflateEncoder::Flush: encoder is already finished");
                return false;
            }
            if (pending_.Count() == 0)
            {
                return true;
            }
            return EncodePending(out, false, error);
        }

        /// <summary>压缩剩余数据并写出最终块，结束整条流。</summary>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 幂等：重复调用返回 true 且不再产出字节。即使从未写入任何数据，也会产出一个
        /// 只含块结束符的合法空流。
        /// </remarks>
        bool Finish(Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (finished_)
            {
                return true;
            }
            if (!EncodePending(out, true, error))
            {
                return false;
            }
            finished_ = true;
            return true;
        }

        /// <summary>尚未编码的输入字节数。</summary>
        /// <returns>0 ~ 块大小-1。</returns>
        [[nodiscard]] SizeType PendingBytes() const noexcept
        {
            return pending_.Count();
        }

        /// <summary>累计写入的输入字节数。</summary>
        /// <returns>已通过 <c>Write</c> 提交的总量。</returns>
        [[nodiscard]] UInt64 TotalInput() const noexcept
        {
            return totalInput_;
        }

        /// <summary>是否已经调用过 <c>Finish</c>。</summary>
        /// <returns>结束后返回 true。</returns>
        [[nodiscard]] bool IsFinished() const noexcept
        {
            return finished_;
        }

    private:
        /// <summary>把当前缓冲压成一块并更新窗口前缀。</summary>
        /// <param name="out">输出容器。</param>
        /// <param name="finalBlock">是否写 BFINAL 块。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        bool EncodePending(Collections::List<UInt8>& out, bool finalBlock, String& error)
        {
            BitWriter writer(out);
            writer.SeedRemainder(carryBits_, carryCount_);
            if (!Deflate::CompressBlocksInto(writer, window_.Data(), window_.Count(),
                                             pending_.Data(), pending_.Count(), level_,
                                             finalBlock, error))
            {
                return false;
            }
            if (finalBlock)
            {
                writer.AlignToByte();
                carryBits_ = 0;
                carryCount_ = 0;
            }
            else
            {
                // 不足一字节的位必须留给下一段接着写，否则下一块的块头会错位。
                writer.TakeRemainder(carryBits_, carryCount_);
            }
            RememberWindow();
            pending_.Clear();
            return true;
        }

        /// <summary>把刚编码的数据并入窗口，并裁剪到 32 KiB。</summary>
        /// <remarks>
        /// 窗口只需要保留"下一块可能回溯到的最近 32 KiB"。裁剪放在这里而不是每次
        /// 匹配时做，是因为它只在块边界发生，频率低且长度确定。
        /// </remarks>
        void RememberWindow()
        {
            if (pending_.Count() != 0)
            {
                window_.PushRange(pending_.Data(), pending_.Count());
            }
            if (window_.Count() > static_cast<SizeType>(Detail::WindowSize))
            {
                const SizeType surplus = window_.Count() - static_cast<SizeType>(Detail::WindowSize);
                window_.RemoveRange(0, static_cast<Int32>(surplus));
            }
        }

        /// <summary>压缩等级。</summary>
        DeflateLevel level_;
        /// <summary>块大小（原始字节）。</summary>
        SizeType blockSize_;
        /// <summary>尚未编码的输入。</summary>
        Collections::List<UInt8> pending_;
        /// <summary>最近 32 KiB 已编码数据，作为下一块的字典。</summary>
        Collections::List<UInt8> window_;
        /// <summary>累计输入字节数。</summary>
        UInt64 totalInput_;
        /// <summary>上一段遗留的缓冲位（0~7 位）。</summary>
        UInt32 carryBits_ = 0;
        /// <summary>遗留位数。</summary>
        UInt32 carryCount_ = 0;
        /// <summary>是否已结束。</summary>
        bool finished_;
    };

    // ========================================================================
    //  DeflateDecoder
    // ========================================================================
    /// <summary>增量 DEFLATE 解压器：分片输入、按块检查点、内存有界。</summary>
    /// <remarks>
    /// 内部保留"从最近一个未完成块的起点开始"的输入字节，因此输入缓冲上界是
    /// "一个块的压缩长度 + 本次分片长度"；另外保留最近 32 KiB 已交付数据，供下一块
    /// 做跨块回溯（否则跨块匹配会被判成距离越界）。已完成的块立即交付给调用方，
    /// 不在内部累积。
    /// 只支持无字典的流；需要预设字典时用 <c>Deflate::DecompressWithDictionary</c>
    /// 一次性解压（字典场景的数据量通常很小）。
    /// </remarks>
    class DeflateDecoder final
    {
    public:
        /// <summary>构造解码器。</summary>
        /// <param name="maxOutputBytes">允许的最大输出字节数（累计）。</param>
        /// <param name="enforceOutputLimit">true 时 0 表示严格零上限；false 时 0 表示不限。</param>
        explicit DeflateDecoder(SizeType maxOutputBytes = 0, bool enforceOutputLimit = false) noexcept
            : checkpointBit_(0)
            , totalOutput_(0)
            , maxOutputBytes_(maxOutputBytes)
            , enforceOutputLimit_(enforceOutputLimit)
            , complete_(false)
        {}

        /// <summary>喂入一段压缩数据，并尽可能多地把已完成的块解出来。</summary>
        /// <param name="data">压缩数据；<paramref name="size"/> 为 0 时可为 nullptr。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出容器，解出的字节被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>数据仍可能可解（含"还需要更多输入"）时返回 true。</returns>
        /// <remarks>
        /// 返回 true 不代表流已经结束：调用 <c>IsComplete</c> 判断。返回 false 表示
        /// 已确定不可解（保留块类型、输出超过上限、输入缓冲区异常），此时对象的
        /// 状态不再可信。
        /// 流结束后再写入的字节会被直接忽略（不缓冲、不解码）——多成员拼接与尾部
        /// 校验由容器层负责，在这里无限缓冲只会变成内存增长点。
        /// </remarks>
        bool Write(const UInt8* data, SizeType size, Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (data == nullptr && size != 0)
            {
                error = String("DeflateDecoder::Write: data is null but size is not zero");
                return false;
            }
            if (complete_)
            {
                // 流已结束：多出来的字节既不缓冲也不解码。缓冲会让"调用方一直写"
                // 变成无上限的内存增长，而多成员/尾部校验本来就该由容器层处理。
                return true;
            }
            if (size != 0)
            {
                buffer_.PushRange(data, size);
            }
            return Drain(out, nullptr, false, error);
        }

        /// <summary>按完成的 DEFLATE 块调用接收器，而不累计解压输出。</summary>
        /// <param name="data">压缩输入切片。</param>
        /// <param name="size">字节数。</param>
        /// <param name="onBlock">接收非空块输出；返回 false 立即中止。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>未发生解码或接收器错误时返回 true；输入可能仍需更多。</returns>
        /// <remarks>回调块在 DEFLATE 校验容器尾部之前交付；gzip 容器须将其视为暂定数据。</remarks>
        bool WriteStreaming(const UInt8* data, SizeType size,
                            const std::function<bool(const UInt8*, SizeType)>& onBlock, String& error)
        {
            error = String();
            if (data == nullptr && size != 0)
            {
                error = String("DeflateDecoder::WriteStreaming: data is null but size is not zero");
                return false;
            }
            if (complete_)
            {
                return true;
            }
            if (size != 0)
            {
                buffer_.PushRange(data, size);
            }
            Collections::List<UInt8> ignored;
            return Drain(ignored, &onBlock, false, error);
        }

        /// <summary>声明输入结束，并做最后一次解码尝试。</summary>
        /// <param name="out">输出容器，剩余字节被追加。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>流完整（见到 BFINAL 块）时返回 true。</returns>
        /// <remarks>
        /// 这是唯一会把"数据不够"升级成错误的入口：在此之前所有"读到一半"的失败都
        /// 被当成"还没收全"。因此调用方必须在确实没有更多数据时调用它，否则会把
        /// 合法但尚未收完的流传成截断错误。
        /// </remarks>
        bool Finish(Collections::List<UInt8>& out, String& error)
        {
            error = String();
            if (complete_)
            {
                return true;
            }
            if (!Drain(out, nullptr, true, error))
            {
                return false;
            }
            if (!complete_)
            {
                error = String("DeflateDecoder::Finish: stream ended before the final block");
                return false;
            }
            return true;
        }



        /// <summary>声明输入结束，并以块回调方式报告最后完成的输出。</summary>
        /// <param name="onBlock">接收最后的非空 DEFLATE 块。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>流完整结束时返回 true；截断或回调取消时返回 false。</returns>
        bool FinishStreaming(const std::function<bool(const UInt8*, SizeType)>& onBlock, String& error)
        {
            error = String();
            if (complete_)
            {
                return true;
            }
            Collections::List<UInt8> ignored;
            if (!Drain(ignored, &onBlock, true, error))
            {
                return false;
            }
            if (!complete_)
            {
                error = String("DeflateDecoder::FinishStreaming: stream ended before the final block");
                return false;
            }
            return true;
        }

        /// <summary>是否已经解到 BFINAL 块。</summary>
        /// <returns>流完整结束时返回 true。</returns>
        [[nodiscard]] bool IsComplete() const noexcept
        {
            return complete_;
        }

        /// <summary>当前未消费的输入字节数。</summary>
        /// <returns>缓冲长度；已完成时为最终块之后的残余字节数。</returns>
        [[nodiscard]] SizeType BufferedInput() const noexcept
        {
            return buffer_.Count();
        }

        /// <summary>把最终 DEFLATE 块之后的未消费输入移出解码器。</summary>
        /// <param name="out">接收尾随字节；调用前内容被覆写。</param>
        /// <returns>仅当已遇到最终块时返回 true；输出包含未消费的完整字节。</returns>
        /// <remarks>位流末尾向上取整到字节边界；末字节的填充位属于 DEFLATE，不返回。</remarks>
        bool TakeUnconsumedInput(Collections::List<UInt8>& out)
        {
            out.Clear();
            if (!complete_)
            {
                return false;
            }
            const SizeType consumed = static_cast<SizeType>((checkpointBit_ + 7ull) / 8ull);
            if (consumed < buffer_.Count())
            {
                buffer_.RemoveRange(0, static_cast<Int32>(consumed));
            }
            else
            {
                buffer_.Clear();
            }
            out = std::move(buffer_);
            checkpointBit_ = 0;
            return true;
        }

        /// <summary>累计交付给调用方的字节数。</summary>
        /// <returns>输出总量。</returns>
        [[nodiscard]] UInt64 TotalOutput() const noexcept
        {
            return totalOutput_;
        }

    private:
        /// <summary>反复解块，直到需要更多输入或流结束。</summary>
        /// <param name="out">输出容器。</param>
        /// <param name="endOfInput">调用方是否已声明没有更多数据。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>没有硬错误时返回 true。</returns>
        bool Drain(Collections::List<UInt8>& out,
                   const std::function<bool(const UInt8*, SizeType)>* onBlock,
                   bool endOfInput, String& error)
        {
            while (!complete_)
            {
                SizeType limit = 0;
                if (maxOutputBytes_ != 0 || enforceOutputLimit_)
                {
                    if (totalOutput_ >= static_cast<UInt64>(maxOutputBytes_) && !enforceOutputLimit_)
                    {
                        error = String("DeflateDecoder: output exceeds maxOutputBytes limit");
                        return false;
                    }
                    limit = totalOutput_ >= static_cast<UInt64>(maxOutputBytes_)
                        ? 0 : maxOutputBytes_ - static_cast<SizeType>(totalOutput_);
                }

                // 本块的输出先落在临时容器里：块内失败时整段丢弃，不需要"回滚 List"。
                Collections::List<UInt8> block;
                bool finished = false;
                UInt64 endBit = checkpointBit_;
                const InflateStatus status = Deflate::InflateOneBlock(
                    buffer_.Data(), buffer_.Count(), checkpointBit_, block, limit,
                    history_.Data(), history_.Count(), finished, endBit, error, enforceOutputLimit_);

                if (status == InflateStatus::Failed)
                {
                    return false;
                }
                if (status == InflateStatus::NeedMoreInput)
                {
                    if (endOfInput)
                    {
                        if (error.IsEmpty())
                        {
                            error = String("DeflateDecoder::Finish: truncated DEFLATE stream");
                        }
                        return false;
                    }
                    return true;
                }

                if (block.Count() != 0)
                {
                    totalOutput_ += static_cast<UInt64>(block.Count());
                    RememberHistory(block);
                }
                checkpointBit_ = endBit;
                Compact();
                if (block.Count() != 0)
                {
                    if (onBlock != nullptr)
                    {
                        if (!(*onBlock)(block.Data(), block.Count()))
                        {
                            error = String("DeflateDecoder::WriteStreaming: block receiver cancelled decoding");
                            return false;
                        }
                    }
                    else
                    {
                        out.PushRange(block.Data(), block.Count());
                    }
                }
                if (finished)
                {
                    complete_ = true;
                }
            }
            return true;
        }

        /// <summary>把刚落地的数据并入回溯窗口，并裁剪到 32 KiB。</summary>
        /// <param name="block">刚解码出来的一个块。</param>
        /// <remarks>
        /// 每个块是独立解出来的（sink 从 0 计数），因此"引用上一块的数据"必须由
        /// 解码器自己补上：把最近 32 KiB 已交付的数据当作字典，交给下一块做回溯。
        /// 少了这一步，跨块的匹配全部会被判成"距离越界"——而跨块匹配恰恰是流式
        /// 压缩率的来源。
        /// </remarks>
        void RememberHistory(const Collections::List<UInt8>& block)
        {
            if (block.Count() != 0)
            {
                history_.PushRange(block.Data(), block.Count());
            }
            if (history_.Count() > static_cast<SizeType>(Detail::WindowSize))
            {
                const SizeType surplus = history_.Count() - static_cast<SizeType>(Detail::WindowSize);
                history_.RemoveRange(0, static_cast<Int32>(surplus));
            }
        }

        /// <summary>丢掉检查点之前的整字节，保持缓冲有界。</summary>
        /// <remarks>
        /// 检查点可以停在字节中间，因此只能丢"检查点所在字节之前"的整字节，并把
        /// 检查点按丢掉的字节数回退。丢多了会让下一块从错误的位开始解。
        /// </remarks>
        void Compact()
        {
            const SizeType drop = static_cast<SizeType>(checkpointBit_ >> 3);
            if (drop == 0 || drop > buffer_.Count())
            {
                return;
            }
            buffer_.RemoveRange(0, static_cast<Int32>(drop));
            checkpointBit_ -= static_cast<UInt64>(drop) * 8ull;
        }

        /// <summary>尚未消费的输入（从当前检查点所在字节开始）。</summary>
        Collections::List<UInt8> buffer_;
        /// <summary>最近 32 KiB 已交付数据，作为下一块的回溯窗口。</summary>
        Collections::List<UInt8> history_;
        /// <summary>当前块在 <c>buffer_</c> 中的起始位偏移。</summary>
        UInt64 checkpointBit_;
        /// <summary>累计输出字节数。</summary>
        UInt64 totalOutput_;
        /// <summary>输出上限，0 表示不限。</summary>
        SizeType maxOutputBytes_;
        /// <summary>是否把零也视为硬上限，供外层容器逐成员精确分配剩余额度。</summary>
        bool enforceOutputLimit_;
        /// <summary>是否已见到 BFINAL 块。</summary>
        bool complete_;
    };
}  // namespace ASL::Compression
