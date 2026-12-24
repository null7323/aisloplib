#pragma once

// ============================================================================
//  ASL/Compression/SimpleCodecs.h
//  轻量字节流编解码原语 —— VarInt / RLE / Delta / BitPacking / Base64Url /
//  字节分布统计
//
//  定位
//  --------------------------------------------------------------------------
//  这一族不做通用压缩，只处理"结构化数据里反复出现的小模式"：
//    * 倒排索引的文档号 / 词频单调递增，用 VarInt + Delta 后每项常常只占
//      1~2 字节，比定长 4/8 字节省一个数量级；
//    * 列式存储的取值域只有几十个，用 BitPacking 把 32 位槽位压到 5~6 位；
//    * 时序数据相邻采样值差值集中在 0 附近，字节差分后大片 0x00 正好交给 RLE；
//    * Base64Url 用于把二进制塞进 URL / 文件名 / JWT 段，不需要转义。
//
//  本文件刻意自包含
//  --------------------------------------------------------------------------
//  Deflate.h 属于"重型"编解码器，引入它会牵进 LZ77、Huffman 与 CRC 引擎。
//  上面这些原语只需要 List / String / Types 三个基础头，把依赖压到最小意味着
//  任何模块都能单独包含本头而不被迫拉入压缩器代码。因此本文件不引用 Deflate.h，
//  也不与其共享 Detail 命名空间（避免两个头同时被包含时名字撞车）。
//
//  失败语义（全文件统一）
//  --------------------------------------------------------------------------
//  1. 不抛异常：所有可能失败的入口返回 bool，false 表示"输入不可信或参数非法"；
//     调用方若传了 String&amp; error，本文件会写入一句可读原因，成功时清空它。
//  2. 绝不按流里声明的长度直接分配内存：解码头先把声明长度与剩余输入字节数
//     对照，再决定是否写入，越界一律返回 false 而不是读越界内存。
//  3. 失败后输出容器保持"空"状态（解码类入口会清空 out），不会留下半截数据
//     让调用方误以为成功。
//  4. 编码类入口不做"尽力而为"的截断：输出上限不够就整体失败，宁可让上层
//     换一种编码，也不产出一个看起来合法、实际被截断的字节流。
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//  * VarInt 对应 System.IO.Compression 里 LEB128 的通用写法（protobuf 的
//    base-128 varint 同格式）；Int64 走 ZigZag，对应 protobuf 的 sint64。
//  * BitPacking 对应 System.Memory / 列式存储里的 bit-packing 原语。
//  * Base64Url 与 System.Buffers.Text.Base64Url 的字母表一致（'-'/'_'）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <cmath>

namespace ASL::Compression
{
    // ========================================================================
    //  内部辅助：错误槽与边界检查
    //
    //  放进独立的 SimpleCodecsDetail 而不是 Deflate.h 的 Detail：两个头可能被
    //  同一个 TU 同时包含，共用命名空间就意味着两边的辅助函数必须永不重名，
    //  这个约束会随着文件增长越来越难维持。
    // ========================================================================
    namespace SimpleCodecsDetail
    {
        /// <summary>把失败原因写入调用方提供的错误槽。</summary>
        /// <param name="error">接收人类可读原因的输出串，成功后由调用方清空。</param>
        /// <param name="message">以 NUL 结尾的静态说明文本。</param>
        /// <remarks>消息文本一律来自本文件的字符串字面量，不做格式化，因此不会抛异常。</remarks>
        inline void SetError(String& error, const char* message)
        {
            error = String(message);
        }

        /// <summary>成功路径上清空错误槽，避免上一次失败的消息残留造成误判。</summary>
        /// <param name="error">待清空的错误槽。</param>
        /// <remarks>noexcept；只把长度归零，不释放缓冲区。</remarks>
        inline void ClearError(String& error) noexcept
        {
            error.Clear();
        }

        /// <summary>判断"已有 current 字节再追加 additional 字节是否突破 limit"。</summary>
        /// <param name="current">已经产出的字节数或元素数。</param>
        /// <param name="additional">本次准备追加的数量。</param>
        /// <param name="limit">调用方给定的硬上限。</param>
        /// <returns>会突破上限时返回 true；先比较 current 再比较差值，避免加法溢出。</returns>
        [[nodiscard]] inline bool ExceedsLimit(SizeType current, SizeType additional, SizeType limit) noexcept
        {
            return current > limit || additional > limit - current;
        }

        /// <summary>ZigZag 映射：把有符号整数折成无符号，使绝对值小的负数也落在小编码上。</summary>
        /// <param name="value">待映射的有符号值。</param>
        /// <returns>0,-1,1,-2,2 依次映射为 0,1,2,3,4。</returns>
        /// <remarks>
        /// 用"符号位全 1 掩码"的写法而不是 <c>value &gt;&gt; 63</c>：右移负数在
        /// C++20 之前是实现定义行为，掩码写法在补码表示下与算术右移等价，且不依赖
        /// 编译器选项。
        /// </remarks>
        [[nodiscard]] inline UInt64 ZigZagEncode(Int64 value) noexcept
        {
            const UInt64 bits = static_cast<UInt64>(value);
            const UInt64 signMask = (value < 0) ? ~static_cast<UInt64>(0) : static_cast<UInt64>(0);
            return (bits << 1) ^ signMask;
        }

        /// <summary>ZigZag 逆映射：还原 ZigZagEncode 之前的整数。</summary>
        /// <param name="encoded">ZigZag 编码后的无符号值。</param>
        /// <returns>原始有符号整数；低位的符号标记决定高位是否取反。</returns>
        /// <remarks>无符号转有符号在 C++20 起明确定义为按模 2^64 解释，因此 INT64_MIN 也能原样还原。</remarks>
        [[nodiscard]] inline Int64 ZigZagDecode(UInt64 encoded) noexcept
        {
            const UInt64 signMask = (encoded & 1u) ? ~static_cast<UInt64>(0) : static_cast<UInt64>(0);
            return static_cast<Int64>((encoded >> 1) ^ signMask);
        }
    }  // namespace SimpleCodecsDetail

    // ========================================================================
    //  VarInt —— LEB128 变长整数
    //
    //  布局
    //  ----------------------------------------------------------------------
    //  每个字节贡献 7 个数据位（低 7 位），最高位是"还有后续"标记：
    //      0xxxxxxx              值 0..127，1 字节
    //      1xxxxxxx 0xxxxxxx     值 128..16383，2 字节
    //  ...
    //  数据位按"低位在前"排列：第一个字节承载 bits 0..6，第二个字节承载
    //  bits 7..13，依此类推。UInt64 最多 10 字节（9*7 = 63 位，第 10 字节只剩
    //  1 个有效位）。
    // ========================================================================
    /// <summary>类型 <c>VarInt</c>：职责与用法见下列公开成员。</summary>
    class VarInt final
    {
    public:
        /// <summary>把无符号值按 LEB128 追加到字节列表尾部。</summary>
        /// <param name="out">输出列表；已有内容保留，新字节追加在末尾。</param>
        /// <param name="value">待编码的 64 位无符号值。</param>
        /// <remarks>写入 1..10 字节；不检查容量上限，列表扩容失败由 List 的分配器负责。</remarks>
        static void WriteUInt64(Collections::List<UInt8>& out, UInt64 value)
        {
            while (value >= 0x80u)
            {
                out.PushBack(static_cast<UInt8>((value & 0x7Fu) | 0x80u));
                value >>= 7;
            }
            out.PushBack(static_cast<UInt8>(value));
        }

        /// <summary>把无符号值编码到调用方的固定缓冲区。</summary>
        /// <param name="output">目标缓冲区首地址；为 nullptr 时视为容量不足。</param>
        /// <param name="capacity">缓冲区可写字节数。</param>
        /// <param name="value">待编码的 64 位无符号值。</param>
        /// <returns>实际写入的字节数（1..10）；容量不足时返回 0 且一个字节都不写。</returns>
        /// <remarks>
        /// 先算 EncodedSize 再逐字节写，因此不会出现"写了一半才发现放不下"的
        /// 半成品缓冲。返回 0 与合法的 0 字节输出不可能混淆：LEB128 至少 1 字节。
        /// </remarks>
        [[nodiscard]] static SizeType WriteUInt64(UInt8* output, SizeType capacity, UInt64 value)
        {
            if (output == nullptr)
            {
                return 0;
            }

            const SizeType required = EncodedSize(value);
            if (capacity < required)
            {
                return 0;
            }

            SizeType index = 0;
            while (value >= 0x80u)
            {
                output[index++] = static_cast<UInt8>((value & 0x7Fu) | 0x80u);
                value >>= 7;
            }
            output[index++] = static_cast<UInt8>(value);
            return index;
        }

        /// <summary>从字节流中读取一个 LEB128 无符号整数。</summary>
        /// <param name="data">输入缓冲区首地址，可指向流的中间位置。</param>
        /// <param name="size">缓冲区总字节数。</param>
        /// <param name="offset">输入输出参数：进入时是起始下标，成功时推进到编码末尾。</param>
        /// <param name="value">成功后写入解析出的值。</param>
        /// <returns>成功返回 true；截断、超过 10 字节、第 10 字节高位越界或非最短编码返回 false。</returns>
        /// <remarks>
        /// 四类拒绝理由与判定方式：
        /// 1. 截断：还没遇到"最高位为 0"的终止字节就耗尽 size；
        /// 2. 超过 10 字节：第 10 个字节仍带续位标记，继续读会超出 UInt64 的 64 位；
        /// 3. 溢出：第 10 个字节的有效位只能是 0 或 1（它对应 bits 63），
        ///    大于 1 就说明这个数无法用 64 位表示；
        /// 4. 非最短编码：多字节编码的最后一个字节有效位为 0，说明该值本可以用更少
        ///    字节表示。接受它会破坏"同一值只有一种编码"的前提，从而让基于字节
        ///    比较的去重 / 签名失效，因此按损坏输入处理。
        /// 失败时 offset 与 value 均保持进入时的值不变，调用方可以安全重试。
        /// </remarks>
        [[nodiscard]] static bool ReadUInt64(const UInt8* data, SizeType size, SizeType& offset, UInt64& value)
        {
            if (data == nullptr || offset >= size)
            {
                return false;
            }

            UInt64 result = 0;
            SizeType cursor = offset;

            for (SizeType index = 0; index < 10; ++index)
            {
                if (cursor >= size)
                {
                    // 续位仍为 1 但缓冲区已经到头：编码被截断。
                    return false;
                }

                const UInt8 byte = data[cursor++];
                const UInt64 payload = static_cast<UInt64>(byte & 0x7Fu);

                if (index == 9 && payload > 1u)
                {
                    // 第 10 字节只剩 bits 63 这一位可用，更大的值超出 UInt64。
                    return false;
                }

                result |= payload << (index * 7);

                if ((byte & 0x80u) == 0)
                {
                    if (index > 0 && payload == 0)
                    {
                        // 最后一个字节没有任何有效位：存在更短的等价编码。
                        return false;
                    }
                    offset = cursor;
                    value = result;
                    return true;
                }
            }

            // 连续 10 个字节都带续位：编码长度超过 64 位整数所需的上限。
            return false;
        }

        /// <summary>把有符号值按 ZigZag + LEB128 追加到字节列表尾部。</summary>
        /// <param name="out">输出列表；新字节追加在末尾。</param>
        /// <param name="value">待编码的有符号 64 位整数。</param>
        /// <remarks>
        /// 先做 ZigZag 再走 UInt64 编码，使 -1 只占 1 字节、-2 也只要 1 字节。
        /// 若直接按补码写 LEB128，负数会固定占满 10 字节。
        /// </remarks>
        static void WriteInt64(Collections::List<UInt8>& out, Int64 value)
        {
            WriteUInt64(out, SimpleCodecsDetail::ZigZagEncode(value));
        }

        /// <summary>从字节流中读取一个 ZigZag + LEB128 有符号整数。</summary>
        /// <param name="data">输入缓冲区首地址。</param>
        /// <param name="size">缓冲区总字节数。</param>
        /// <param name="offset">输入输出参数：成功时推进到编码末尾。</param>
        /// <param name="value">成功后写入还原出的有符号值。</param>
        /// <returns>底层 UInt64 读取失败时返回 false；此时 offset 与 value 不变。</returns>
        /// <remarks>拒绝条件与 ReadUInt64 完全一致，只是多一步 ZigZag 逆映射。</remarks>
        [[nodiscard]] static bool ReadInt64(const UInt8* data, SizeType size, SizeType& offset, Int64& value)
        {
            UInt64 encoded = 0;
            if (!ReadUInt64(data, size, offset, encoded))
            {
                return false;
            }
            value = SimpleCodecsDetail::ZigZagDecode(encoded);
            return true;
        }

        /// <summary>计算某个值编码后的字节数，不实际写入。</summary>
        /// <param name="value">待估算的无符号值。</param>
        /// <returns>1（值小于 128）到 10（值不小于 2^63）之间的字节数。</returns>
        /// <remarks>
        /// 与 WriteUInt64 共用"每次吃掉 7 位"的规则，因此返回值恒等于实际写入
        /// 字节数；调用方可以据此预分配缓冲或判断容量是否足够。
        /// </remarks>
        [[nodiscard]] static SizeType EncodedSize(UInt64 value) noexcept
        {
            SizeType count = 1;
            while (value >= 0x80u)
            {
                value >>= 7;
                ++count;
            }
            return count;
        }
    };

    // ========================================================================
    //  Rle —— 字节游程编码
    //
    //  段格式（每段 1 个控制字节 + 数据）
    //  ----------------------------------------------------------------------
    //  控制字节最高位区分段类型，低 7 位存放"长度减 1"：
    //      1ccccccc v         重复段：把值 v 连续写 (c + 1) 次，c 取值 0..127
    //                         即单段 1..128 字节，段体固定 1 字节
    //      0ccccccc b0..bc    字面量段：原样搬运 (c + 1) 个字节，c 取值 0..127
    //                         即单段 1..128 字节，段体长度等于段内字节数
    //  这样每段自带长度，解码只依赖当前指针和剩余字节数，不需要任何外部索引；
    //  同时"低 7 位 + 1"的编码保证长度永不为 0，解码循环不可能原地打转。
    //
    //  编码策略
    //  ----------------------------------------------------------------------
    //  贪心：连续相同字节达到 3 个及以上才值得用重复段（3 个字面量要 4 字节，
    //  重复段只要 2 字节；2 个相同字节用重复段反而多花 1 字节），否则把它们
    //  并进字面量段，直到遇到下一个 3 连或攒满 128 字节。
    // ========================================================================
    /// <summary>类型 <c>Rle</c>：职责与用法见下列公开成员。</summary>
    class Rle final
    {
    private:
        /// <summary>单段最多容纳的字节数；由控制字节低 7 位的表示范围决定。</summary>
        static constexpr SizeType MaxSegmentLength = 128;

        /// <summary>值得改用重复段的最短游程；低于该长度时重复段不省字节。</summary>
        static constexpr SizeType MinWorthwhileRun = 3;

        /// <summary>判断从 position 起是否存在至少 3 个相同字节。</summary>
        /// <param name="input">输入缓冲首地址。</param>
        /// <param name="position">待检查的下标，须小于 size。</param>
        /// <param name="size">输入缓冲总字节数。</param>
        /// <returns>剩余字节不足 3 个或前 3 个字节不全相同时返回 false。</returns>
        [[nodiscard]] static bool StartsTriple(const UInt8* input, SizeType position, SizeType size) noexcept
        {
            if (size - position < 3)
            {
                return false;
            }
            return input[position] == input[position + 1] && input[position] == input[position + 2];
        }

    public:
        /// <summary>把一段字节编码成游程格式并写入 out。</summary>
        /// <param name="input">输入字节首地址；size 为 0 时可为 nullptr。</param>
        /// <param name="size">输入字节数。</param>
        /// <param name="out">输出列表；进入时先被清空，成功后内容是完整编码流。</param>
        /// <param name="maxOutputBytes">本次允许产出的最大字节数；0 表示不允许任何输出。</param>
        /// <param name="error">失败原因的输出槽，成功时被清空。</param>
        /// <returns>编码完成返回 true；输入为空指针、或输出会超过上限时返回 false 并清空 out。</returns>
        /// <remarks>
        /// 上限在写入每一段之前检查（用段所需字节数与已产出字节数比较），因此
        /// 失败时不会留下一个"看似合法但被截断"的流。
        /// </remarks>
        [[nodiscard]] static bool Encode(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                                         SizeType maxOutputBytes, String& error)
        {
            out.Clear();
            out.Reserve(size);

            if (size == 0)
            {
                SimpleCodecsDetail::ClearError(error);
                return true;
            }

            if (input == nullptr)
            {
                SimpleCodecsDetail::SetError(error, "Rle::Encode 输入指针为空但长度非零");
                return false;
            }

            SizeType produced = 0;
            SizeType position = 0;

            while (position < size)
            {
                SizeType runLength = 1;
                while (runLength < MaxSegmentLength && position + runLength < size &&
                       input[position + runLength] == input[position])
                {
                    ++runLength;
                }

                if (runLength >= MinWorthwhileRun)
                {
                    if (SimpleCodecsDetail::ExceedsLimit(produced, 2, maxOutputBytes))
                    {
                        out.Clear();
                        SimpleCodecsDetail::SetError(error, "Rle::Encode 输出超过 maxOutputBytes 上限");
                        return false;
                    }
                    out.PushBack(static_cast<UInt8>(0x80u | static_cast<UInt8>(runLength - 1)));
                    out.PushBack(input[position]);
                    produced += 2;
                    position += runLength;
                    continue;
                }

                // 字面量段：至少吞掉 1 字节，之后一遇到 3 连起点就收尾，
                // 让重复段从那个位置开始，避免把可压缩的游程切碎。
                const SizeType literalStart = position;
                ++position;
                while (position < size && (position - literalStart) < MaxSegmentLength)
                {
                    if (StartsTriple(input, position, size))
                    {
                        break;
                    }
                    ++position;
                }

                const SizeType literalLength = position - literalStart;
                if (SimpleCodecsDetail::ExceedsLimit(produced, literalLength + 1, maxOutputBytes))
                {
                    out.Clear();
                    SimpleCodecsDetail::SetError(error, "Rle::Encode 输出超过 maxOutputBytes 上限");
                    return false;
                }

                out.PushBack(static_cast<UInt8>(literalLength - 1));
                for (SizeType index = 0; index < literalLength; ++index)
                {
                    out.PushBack(input[literalStart + index]);
                }
                produced += literalLength + 1;
            }

            SimpleCodecsDetail::ClearError(error);
            return true;
        }

        /// <summary>把游程格式的字节流还原成原始数据。</summary>
        /// <param name="input">编码流首地址；size 为 0 时可为 nullptr。</param>
        /// <param name="size">编码流字节数。</param>
        /// <param name="out">输出列表；进入时先被清空，失败时同样被清空。</param>
        /// <param name="maxOutputBytes">解压结果允许的最大字节数，用于拦截解压炸弹。</param>
        /// <param name="error">失败原因的输出槽，成功时被清空。</param>
        /// <returns>成功返回 true；指针为空、段体被截断、或结果超过上限时返回 false。</returns>
        /// <remarks>
        /// 所有读取都先比较"剩余字节数"再访问，因此损坏的流只会得到 false，
        /// 不会读越界。重复段的长度为 1 或 2 属于合法但非最优编码，解码器照样
        /// 接受——格式校验只负责"结构完整"，不负责"重新编码能得到相同字节"。
        /// </remarks>
        [[nodiscard]] static bool Decode(const UInt8* input, SizeType size, Collections::List<UInt8>& out,
                                         SizeType maxOutputBytes, String& error)
        {
            out.Clear();
            out.Reserve(size);

            if (size == 0)
            {
                SimpleCodecsDetail::ClearError(error);
                return true;
            }

            if (input == nullptr)
            {
                SimpleCodecsDetail::SetError(error, "Rle::Decode 输入指针为空但长度非零");
                return false;
            }

            SizeType position = 0;

            while (position < size)
            {
                const UInt8 control = input[position++];
                const bool isRepeat = (control & 0x80u) != 0;
                const SizeType length = static_cast<SizeType>(control & 0x7Fu) + 1;

                if (isRepeat)
                {
                    if (position >= size)
                    {
                        // 重复段缺少它要复制的那个字节。
                        out.Clear();
                        SimpleCodecsDetail::SetError(error, "Rle::Decode 重复段缺少值字节（流被截断）");
                        return false;
                    }
                    if (SimpleCodecsDetail::ExceedsLimit(out.Count(), length, maxOutputBytes))
                    {
                        out.Clear();
                        SimpleCodecsDetail::SetError(error, "Rle::Decode 输出超过 maxOutputBytes 上限");
                        return false;
                    }
                    const UInt8 value = input[position++];
                    for (SizeType index = 0; index < length; ++index)
                    {
                        out.PushBack(value);
                    }
                }
                else
                {
                    if (length > size - position)
                    {
                        // 字面量段声明的字节数超过剩余输入：典型的长度字段被篡改。
                        out.Clear();
                        SimpleCodecsDetail::SetError(error, "Rle::Decode 字面量段长度超过剩余输入");
                        return false;
                    }
                    if (SimpleCodecsDetail::ExceedsLimit(out.Count(), length, maxOutputBytes))
                    {
                        out.Clear();
                        SimpleCodecsDetail::SetError(error, "Rle::Decode 输出超过 maxOutputBytes 上限");
                        return false;
                    }
                    for (SizeType index = 0; index < length; ++index)
                    {
                        out.PushBack(input[position++]);
                    }
                }
            }

            SimpleCodecsDetail::ClearError(error);
            return true;
        }

        /// <summary>按与 Encode 相同的贪心策略估算编码后的字节数。</summary>
        /// <param name="input">输入字节首地址；size 为 0 时可为 nullptr。</param>
        /// <param name="size">输入字节数。</param>
        /// <returns>编码器将产出的精确字节数；输入为空指针时返回 0。</returns>
        /// <remarks>
        /// 估算与 Encode 走同一套分段规则，因此返回值不是宽松上界而是精确值，
        /// 可以直接拿来和原始长度比较决定"是否值得压缩"。最坏情况（完全随机、
        /// 无 3 连）约为 size + size / 128 字节。
        /// </remarks>
        [[nodiscard]] static SizeType EstimateEncodedSize(const UInt8* input, SizeType size) noexcept
        {
            if (input == nullptr || size == 0)
            {
                return 0;
            }

            SizeType total = 0;
            SizeType position = 0;

            while (position < size)
            {
                SizeType runLength = 1;
                while (runLength < MaxSegmentLength && position + runLength < size &&
                       input[position + runLength] == input[position])
                {
                    ++runLength;
                }

                if (runLength >= MinWorthwhileRun)
                {
                    total += 2;
                    position += runLength;
                    continue;
                }

                const SizeType literalStart = position;
                ++position;
                while (position < size && (position - literalStart) < MaxSegmentLength)
                {
                    if (StartsTriple(input, position, size))
                    {
                        break;
                    }
                    ++position;
                }
                total += (position - literalStart) + 1;
            }

            return total;
        }
    };

    // ========================================================================
    //  Delta —— 一阶差分
    //
    //  第 i 项存放 input[i] - input[i - 1]，第 0 项原样保留（没有前驱）。
    //  单调递增的序列（倒排索引的文档号、时间戳）差分后全是小正数，再交给
    //  VarInt 就只剩 1~2 字节；时序数据的字节差分则把缓慢变化的曲线变成大片
    //  0x00，正好被 RLE 吃掉。
    // ========================================================================
    /// <summary>类型 <c>Delta</c>：职责与用法见下列公开成员。</summary>
    class Delta final
    {
    public:
        /// <summary>对 Int64 序列做一阶差分。</summary>
        /// <param name="input">输入序列首地址；count 为 0 时可为 nullptr。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="out">输出列表；进入时先被清空，成功后元素个数与输入相同。</param>
        /// <remarks>
        /// 减法在 UInt64 域内完成再转回 Int64，因此即使相邻两项跨满整个
        /// 64 位取值范围（例如 INT64_MAX 后面跟 INT64_MIN）也不会触发有符号
        /// 溢出这一未定义行为；结果按模 2^64 解释，DecodeI64 可以原样还原。
        /// </remarks>
        static void EncodeI64(const Int64* input, SizeType count, Collections::List<Int64>& out)
        {
            out.Clear();
            if (input == nullptr || count == 0)
            {
                return;
            }

            out.Reserve(count);
            out.PushBack(input[0]);
            for (SizeType index = 1; index < count; ++index)
            {
                const UInt64 previous = static_cast<UInt64>(input[index - 1]);
                const UInt64 current = static_cast<UInt64>(input[index]);
                out.PushBack(static_cast<Int64>(current - previous));
            }
        }

        /// <summary>把一阶差分还原成原序列。</summary>
        /// <param name="input">差分序列首地址；count 为 0 时可为 nullptr。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="out">输出列表；进入时先被清空，成功后元素个数与输入相同。</param>
        /// <remarks>前缀和同样在 UInt64 域内累加，与 EncodeI64 的模 2^64 语义严格互逆。</remarks>
        static void DecodeI64(const Int64* input, SizeType count, Collections::List<Int64>& out)
        {
            out.Clear();
            if (input == nullptr || count == 0)
            {
                return;
            }

            out.Reserve(count);
            UInt64 accumulator = static_cast<UInt64>(input[0]);
            out.PushBack(static_cast<Int64>(accumulator));
            for (SizeType index = 1; index < count; ++index)
            {
                accumulator += static_cast<UInt64>(input[index]);
                out.PushBack(static_cast<Int64>(accumulator));
            }
        }

        /// <summary>对字节流做一阶差分（模 256）。</summary>
        /// <param name="input">输入字节首地址；size 为 0 时可为 nullptr。</param>
        /// <param name="size">输入字节数。</param>
        /// <param name="out">输出列表；进入时先被清空，成功后字节数不变。</param>
        /// <remarks>首字节原样输出；每个后续字节等于"当前减前一个"，按 256 取模。</remarks>
        static void EncodeBytes(const UInt8* input, SizeType size, Collections::List<UInt8>& out)
        {
            out.Clear();
            if (input == nullptr || size == 0)
            {
                return;
            }

            out.Reserve(size);
            out.PushBack(input[0]);
            for (SizeType index = 1; index < size; ++index)
            {
                const UInt8 difference = static_cast<UInt8>(input[index] - input[index - 1]);
                out.PushBack(difference);
            }
        }

        /// <summary>把字节差分还原成原始字节流。</summary>
        /// <param name="input">差分字节流首地址；size 为 0 时可为 nullptr。</param>
        /// <param name="size">字节数。</param>
        /// <param name="out">输出列表；进入时先被清空，成功后字节数不变。</param>
        /// <remarks>累加在 UInt8 内完成，模 256 的回绕与 EncodeBytes 一致。</remarks>
        static void DecodeBytes(const UInt8* input, SizeType size, Collections::List<UInt8>& out)
        {
            out.Clear();
            if (input == nullptr || size == 0)
            {
                return;
            }

            out.Reserve(size);
            UInt8 accumulator = input[0];
            out.PushBack(accumulator);
            for (SizeType index = 1; index < size; ++index)
            {
                accumulator = static_cast<UInt8>(accumulator + input[index]);
                out.PushBack(accumulator);
            }
        }
    };

    // ========================================================================
    //  BitPacking —— 定宽整数紧密打包
    //
    //  位序（本文件最容易写错的地方）
    //  ----------------------------------------------------------------------
    //  **LSB-first**：一个值的低位先进字节的低位。把值往累加器的高于已填位数
    //  处放置，攒够 8 位就从低位吐出一个字节，余下的位右移继续使用。举例，
    //  bitWidth = 5、值依次为 0b00001、0b00010、0b00011：
    //      字节 0 的 bit0..4 是第一个值，bit5..7 是第二个值的低 3 位，
    //      字节 1 的 bit0..1 是第二个值的高 2 位，bit2..6 是第三个值。
    //  因此"第 i 个值占据第 i*bitWidth .. (i+1)*bitWidth-1 位，位号从缓冲
    //  起点按字节低到高连续编号"。这与 Deflate 的 LSB-first 位流一致，但两者
    //  没有任何共享代码——需要互相嵌入时按字节对齐即可。
    //  最后一个字节若没填满，高位补 0；解码不校验这些填充位（便于接受别的
    //  实现写出的流），只按 count 还原前 count 个值。
    // ========================================================================
    /// <summary>类型 <c>BitPacking</c>：职责与用法见下列公开成员。</summary>
    class BitPacking final
    {
    public:
        /// <summary>把取值范围在 [0, 2^bitWidth) 的整数序列打包成字节流。</summary>
        /// <param name="values">输入值数组；count 为 0 时可为 nullptr。</param>
        /// <param name="count">值的个数。</param>
        /// <param name="bitWidth">每个值的位宽，必须落在 1..32。</param>
        /// <param name="out">输出列表；进入时先被清空，成功后长度等于 PackedSize。</param>
        /// <param name="error">失败原因的输出槽，成功时被清空。</param>
        /// <returns>成功返回 true；位宽非法、指针为空、或某个值超出位宽可表示范围时返回 false。</returns>
        /// <remarks>
        /// 越界值不截断也不取模：静默丢高位会让解包结果与原数据不符，而且这类
        /// 错误在列式存储里往往要等到下游聚合才发现，所以按失败处理并清空 out。
        /// </remarks>
        [[nodiscard]] static bool Pack(const UInt32* values, SizeType count, UInt32 bitWidth,
                                       Collections::List<UInt8>& out, String& error)
        {
            out.Clear();

            if (bitWidth < 1u || bitWidth > 32u)
            {
                SimpleCodecsDetail::SetError(error, "BitPacking::Pack 位宽必须落在 1..32");
                return false;
            }

            if (count == 0)
            {
                SimpleCodecsDetail::ClearError(error);
                return true;
            }

            if (values == nullptr)
            {
                SimpleCodecsDetail::SetError(error, "BitPacking::Pack 值数组为空但个数非零");
                return false;
            }

            const SizeType packedSize = PackedSize(count, bitWidth);
            if (packedSize == 0)
            {
                SimpleCodecsDetail::SetError(error, "BitPacking::Pack 打包后长度溢出 SizeType");
                return false;
            }

            const UInt64 limit = (bitWidth == 32u) ? 0xFFFFFFFFull : ((static_cast<UInt64>(1) << bitWidth) - 1ull);

            out.Reserve(packedSize);

            UInt64 accumulator = 0;
            UInt32 bitsInAccumulator = 0;

            for (SizeType index = 0; index < count; ++index)
            {
                const UInt64 value = static_cast<UInt64>(values[index]);
                if (value > limit)
                {
                    out.Clear();
                    SimpleCodecsDetail::SetError(error, "BitPacking::Pack 存在超出位宽可表示范围的值");
                    return false;
                }

                accumulator |= value << bitsInAccumulator;
                bitsInAccumulator += bitWidth;

                while (bitsInAccumulator >= 8u)
                {
                    out.PushBack(static_cast<UInt8>(accumulator & 0xFFull));
                    accumulator >>= 8;
                    bitsInAccumulator -= 8u;
                }
            }

            if (bitsInAccumulator > 0)
            {
                // 尾部不足一字节的剩余位：高位补 0 后落成最后一个字节。
                out.PushBack(static_cast<UInt8>(accumulator & 0xFFull));
            }

            SimpleCodecsDetail::ClearError(error);
            return true;
        }

        /// <summary>把打包后的字节流还原成整数序列。</summary>
        /// <param name="data">打包流首地址；count 为 0 时可为 nullptr。</param>
        /// <param name="size">打包流可用字节数，允许大于 PackedSize（尾部多余字节被忽略）。</param>
        /// <param name="count">要还原的值的个数。</param>
        /// <param name="bitWidth">每个值的位宽，必须落在 1..32，且与打包时一致。</param>
        /// <param name="out">输出列表；进入时先被清空，成功后长度等于 count。</param>
        /// <param name="error">失败原因的输出槽，成功时被清空。</param>
        /// <returns>成功返回 true；位宽非法、指针为空、或 size 小于 PackedSize 时返回 false。</returns>
        /// <remarks>
        /// 每次取位前都保证"当前字节下标小于 size"：字节数由 PackedSize 精确算好
        /// 并与 size 比较过，因此循环内的读取不可能越界。
        /// </remarks>
        [[nodiscard]] static bool Unpack(const UInt8* data, SizeType size, SizeType count, UInt32 bitWidth,
                                         Collections::List<UInt32>& out, String& error)
        {
            out.Clear();

            if (bitWidth < 1u || bitWidth > 32u)
            {
                SimpleCodecsDetail::SetError(error, "BitPacking::Unpack 位宽必须落在 1..32");
                return false;
            }

            if (count == 0)
            {
                SimpleCodecsDetail::ClearError(error);
                return true;
            }

            const SizeType packedSize = PackedSize(count, bitWidth);
            if (packedSize == 0)
            {
                SimpleCodecsDetail::SetError(error, "BitPacking::Unpack 所需长度溢出 SizeType");
                return false;
            }

            if (data == nullptr)
            {
                SimpleCodecsDetail::SetError(error, "BitPacking::Unpack 输入指针为空但个数非零");
                return false;
            }

            if (size < packedSize)
            {
                SimpleCodecsDetail::SetError(error, "BitPacking::Unpack 输入长度小于 PackedSize");
                return false;
            }

            const UInt64 mask = (bitWidth == 32u) ? 0xFFFFFFFFull : ((static_cast<UInt64>(1) << bitWidth) - 1ull);

            out.Reserve(count);

            UInt64 accumulator = 0;
            UInt32 bitsInAccumulator = 0;
            SizeType readIndex = 0;

            for (SizeType index = 0; index < count; ++index)
            {
                while (bitsInAccumulator < bitWidth)
                {
                    accumulator |= static_cast<UInt64>(data[readIndex++]) << bitsInAccumulator;
                    bitsInAccumulator += 8u;
                }

                out.PushBack(static_cast<UInt32>(accumulator & mask));
                accumulator >>= bitWidth;
                bitsInAccumulator -= bitWidth;
            }

            SimpleCodecsDetail::ClearError(error);
            return true;
        }

        /// <summary>计算打包 count 个 bitWidth 位整数所需的字节数。</summary>
        /// <param name="count">值的个数。</param>
        /// <param name="bitWidth">每个值的位宽，必须落在 1..32。</param>
        /// <returns>向上取整的字节数；位宽非法或 count*bitWidth 溢出 SizeType 时返回 0。</returns>
        /// <remarks>
        /// 公式为 (count * bitWidth + 7) / 8。返回值与 Pack 实际写入的字节数
        /// 严格一致：Pack 每攒满 8 位吐 1 字节，尾部不足 8 位的余数再补 1 字节，
        /// 正好是向上取整。例：count = 100、bitWidth = 5 时为 (500 + 7) / 8 = 63。
        /// </remarks>
        [[nodiscard]] static SizeType PackedSize(SizeType count, UInt32 bitWidth) noexcept
        {
            if (bitWidth < 1u || bitWidth > 32u)
            {
                return 0;
            }

            const SizeType maximum = static_cast<SizeType>(-1);
            if (count > (maximum - 7u) / static_cast<SizeType>(bitWidth))
            {
                return 0;
            }
            return (count * static_cast<SizeType>(bitWidth) + 7u) / 8u;
        }

        /// <summary>计算恰好装下给定最大值所需的最小位宽。</summary>
        /// <param name="maxValue">取值上界（含自身），即序列中的最大元素。</param>
        /// <returns>1..32 之间的位宽；maxValue 为 0 时返回 1。</returns>
        /// <remarks>
        /// 0 也返回 1 而不是 0：位宽 0 无法表示任何值，也会让 PackedSize 变成
        /// 0，调用方拿它去调 Pack 只会得到参数错误。按 1 位处理可以让"全零列"
        /// 正常走完打包路径。
        /// </remarks>
        [[nodiscard]] static UInt32 RequiredBitWidth(UInt32 maxValue) noexcept
        {
            if (maxValue == 0u)
            {
                return 1u;
            }

            UInt32 width = 0;
            UInt32 probe = maxValue;
            while (probe != 0u)
            {
                ++width;
                probe >>= 1;
            }
            return width;
        }
    };

    // ========================================================================
    //  Base64UrlCodec —— URL 安全 Base64
    //
    //  为什么不叫 Base64Url
    //  ----------------------------------------------------------------------
    //  本库已经有 ASL::Buffers::Text::Base64Url（供 JWT 等使用）。同名类虽然
    //  位于不同命名空间、本身不构成重定义，但只要用户写了 using namespace
    //  ASL::Buffers::Text，非限定名 Base64Url 就会产生二义。为避免这种"换个
    //  using 就编译失败"的隐患，这里命名为 Base64UrlCodec。
    //
    //  字母表与填充
    //  ----------------------------------------------------------------------
    //  RFC 4648 §5：A-Z a-z 0-9 之后用 '-' 表示 62、'_' 表示 63，不使用
    //  '+' 与 '/'。默认不写 '=' 填充（URL 场景更短，也能直接做文件名）；
    //  padding 为 true 时才补齐到 4 的倍数。解码两种输入都接受。
    // ========================================================================
    /// <summary>类型 <c>Base64UrlCodec</c>：职责与用法见下列公开成员。</summary>
    class Base64UrlCodec final
    {
    private:
        /// <summary>URL 安全字母表：下标 0..63 依次对应 A-Z、a-z、0-9、'-'、'_'。</summary>
        static constexpr char Alphabet[] =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

        /// <summary>把 6 位值映射回 0..63，非法字符返回 -1。</summary>
        /// <param name="character">待映射的字符。</param>
        /// <returns>0..63；'-' 与 '_' 之外的标点、'='、空白一律返回 -1。</returns>
        /// <remarks>严格只认 URL 安全字母表：标准变体的 '+' '/' 在这里按非法字符拒绝。</remarks>
        [[nodiscard]] static Int32 DecodeDigit(char character) noexcept
        {
            if (character >= 'A' && character <= 'Z')
            {
                return static_cast<Int32>(character - 'A');
            }
            if (character >= 'a' && character <= 'z')
            {
                return static_cast<Int32>(character - 'a') + 26;
            }
            if (character >= '0' && character <= '9')
            {
                return static_cast<Int32>(character - '0') + 52;
            }
            if (character == '-')
            {
                return 62;
            }
            if (character == '_')
            {
                return 63;
            }
            return -1;
        }

    public:
        /// <summary>把字节序列编码成 URL 安全 Base64 文本。</summary>
        /// <param name="data">输入字节首地址；size 为 0 时可为 nullptr。</param>
        /// <param name="size">输入字节数。</param>
        /// <param name="padding">true 时输出末尾补 '=' 到 4 的倍数；默认 false 不补。</param>
        /// <returns>编码结果；输入长度为 0 时返回空串。</returns>
        /// <remarks>
        /// 输出长度 = (size / 3) * 4 + (余 1 字节 ? 2 : 余 2 字节 ? 3 : 0)，
        /// 开启填充时每个不完整组再补 1 或 2 个 '='。编码不做换行、不分块。
        /// </remarks>
        [[nodiscard]] static String Encode(const UInt8* data, SizeType size, bool padding = false)
        {
            if (data == nullptr || size == 0)
            {
                return String();
            }

            const SizeType fullGroups = size / 3;
            const SizeType remainder = size % 3;
            SizeType encodedLength = fullGroups * 4;
            if (remainder != 0)
            {
                encodedLength += padding ? 4 : (remainder + 1);
            }

            String result(static_cast<char>(0), encodedLength);
            char* buffer = result.MutableData();

            SizeType inputIndex = 0;
            SizeType outputIndex = 0;

            while (size - inputIndex >= 3)
            {
                const UInt32 group = (static_cast<UInt32>(data[inputIndex]) << 16) |
                                     (static_cast<UInt32>(data[inputIndex + 1]) << 8) |
                                     static_cast<UInt32>(data[inputIndex + 2]);
                buffer[outputIndex++] = Alphabet[(group >> 18) & 0x3Fu];
                buffer[outputIndex++] = Alphabet[(group >> 12) & 0x3Fu];
                buffer[outputIndex++] = Alphabet[(group >> 6) & 0x3Fu];
                buffer[outputIndex++] = Alphabet[group & 0x3Fu];
                inputIndex += 3;
            }

            if (remainder != 0)
            {
                UInt32 tail = static_cast<UInt32>(data[inputIndex]) << 16;
                if (remainder == 2)
                {
                    tail |= static_cast<UInt32>(data[inputIndex + 1]) << 8;
                }

                buffer[outputIndex++] = Alphabet[(tail >> 18) & 0x3Fu];
                buffer[outputIndex++] = Alphabet[(tail >> 12) & 0x3Fu];
                if (remainder == 2)
                {
                    buffer[outputIndex++] = Alphabet[(tail >> 6) & 0x3Fu];
                }

                if (padding)
                {
                    if (remainder == 1)
                    {
                        buffer[outputIndex++] = '=';
                        buffer[outputIndex++] = '=';
                    }
                    else
                    {
                        buffer[outputIndex++] = '=';
                    }
                }
            }

            return result;
        }

        /// <summary>解码 URL 安全 Base64 文本。</summary>
        /// <param name="text">待解码文本，可带也可不带 '=' 填充。</param>
        /// <param name="out">输出列表；进入时先被清空，失败时同样被清空。</param>
        /// <param name="error">失败原因的输出槽，成功时被清空。</param>
        /// <returns>成功返回 true；出现非法字符、长度模 4 余 1、或填充数量与长度不匹配时返回 false。</returns>
        /// <remarks>
        /// 校验顺序：先按字符扫描确认全部落在字母表或尾部 '=' 上，再校验长度与
        /// 填充的对应关系。长度为 1（模 4 余 1）的不完整组无法产生任何完整
        /// 字节，按损坏输入拒绝；末组多余的低位（非规范编码的残留位）被丢弃，
        /// 与主流解码器行为一致。
        /// </remarks>
        [[nodiscard]] static bool Decode(const StringView& text, Collections::List<UInt8>& out, String& error)
        {
            out.Clear();

            const char* characters = text.Data();
            const SizeType length = text.Length();

            if (length == 0)
            {
                SimpleCodecsDetail::ClearError(error);
                return true;
            }

            if (characters == nullptr)
            {
                SimpleCodecsDetail::SetError(error, "Base64UrlCodec::Decode 文本指针为空但长度非零");
                return false;
            }

            SizeType paddingCount = 0;
            while (paddingCount < length && characters[length - 1 - paddingCount] == '=')
            {
                ++paddingCount;
            }

            if (paddingCount > 2)
            {
                SimpleCodecsDetail::SetError(error, "Base64UrlCodec::Decode '=' 填充超过 2 个");
                return false;
            }

            const SizeType coreLength = length - paddingCount;
            const SizeType remainder = coreLength % 4;

            if (remainder == 1)
            {
                SimpleCodecsDetail::SetError(error, "Base64UrlCodec::Decode 有效字符数模 4 余 1，缺少完整组");
                return false;
            }

            if (paddingCount > 0)
            {
                const SizeType expectedPadding = (4 - remainder) % 4;
                if (paddingCount != expectedPadding)
                {
                    SimpleCodecsDetail::SetError(error, "Base64UrlCodec::Decode 填充数量与有效长度不匹配");
                    return false;
                }
            }

            SizeType outputLength = (coreLength / 4) * 3;
            if (remainder == 2)
            {
                outputLength += 1;
            }
            else if (remainder == 3)
            {
                outputLength += 2;
            }

            out.Reserve(outputLength);

            UInt32 accumulator = 0;
            UInt32 bitsInAccumulator = 0;

            for (SizeType index = 0; index < coreLength; ++index)
            {
                const Int32 digit = DecodeDigit(characters[index]);
                if (digit < 0)
                {
                    out.Clear();
                    SimpleCodecsDetail::SetError(error, "Base64UrlCodec::Decode 含非法字符（只接受 URL 安全字母表）");
                    return false;
                }

                accumulator = (accumulator << 6) | static_cast<UInt32>(digit);
                bitsInAccumulator += 6u;

                if (bitsInAccumulator >= 8u)
                {
                    bitsInAccumulator -= 8u;
                    out.PushBack(static_cast<UInt8>((accumulator >> bitsInAccumulator) & 0xFFu));
                }
            }

            SimpleCodecsDetail::ClearError(error);
            return true;
        }
    };

    // ========================================================================
    //  ByteHistogram / ByteStatistics —— 编码选型辅助统计
    //
    //  在决定"该用 RLE、Delta 还是直接存"之前，先看一眼数据形状：
    //    * 熵接近 8 且 DistinctBytes 大 → 已接近随机，简单编码只会变大；
    //    * 熵接近 0、MostFrequentRatio 接近 1 → RLE 收益极高；
    //    * AverageRunLength 明显大于 2 → RLE 的重复段能持续命中。
    // ========================================================================
    /// <summary>类型 <c>ByteHistogram</c>：职责与用法见下列公开成员。</summary>
    struct ByteHistogram final
    {
        /// <summary>每个字节值（0..255）出现的次数；下标即字节值。</summary>
        UInt64 Counts[256] = {};

        /// <summary>参与统计的总字节数，恒等于 Counts 各元素之和。</summary>
        UInt64 Total = 0;

        /// <summary>按各字节出现频率计算香农熵，单位 bit/byte。</summary>
        /// <returns>0..8 之间的值；总字节数为 0 时返回 0，单一字节主导时也趋近 0。</returns>
        /// <remarks>
        /// 公式为 -Σ p·log2(p)，只对出现过的字节求和。空输入直接返回 0 而不做
        /// 除法，避免 0/0 产生 NaN；浮点误差可能让结果略微越过 8，出口处截断
        /// 到 [0, 8] 以符合"每字节最多 8 位"的物理含义。
        /// </remarks>
        [[nodiscard]] double EntropyBitsPerByte() const noexcept
        {
            if (Total == 0)
            {
                return 0.0;
            }

            const double total = static_cast<double>(Total);
            double entropy = 0.0;

            for (UInt32 index = 0; index < 256u; ++index)
            {
                if (Counts[index] == 0)
                {
                    continue;
                }
                const double probability = static_cast<double>(Counts[index]) / total;
                entropy -= probability * std::log2(probability);
            }

            if (entropy < 0.0)
            {
                return 0.0;
            }
            return entropy > 8.0 ? 8.0 : entropy;
        }

        /// <summary>返回出现次数最多的字节值。</summary>
        /// <returns>0..255；总字节数为 0 时返回 0。</returns>
        /// <remarks>次数相同时取下标较小者，保证同一份数据每次得到相同结果（便于测试与日志比对）。</remarks>
        [[nodiscard]] UInt8 MostFrequent() const noexcept
        {
            if (Total == 0)
            {
                return 0;
            }

            UInt8 best = 0;
            UInt64 bestCount = Counts[0];
            for (UInt32 index = 1; index < 256u; ++index)
            {
                if (Counts[index] > bestCount)
                {
                    bestCount = Counts[index];
                    best = static_cast<UInt8>(index);
                }
            }
            return best;
        }

        /// <summary>返回最高频字节所占的比例。</summary>
        /// <returns>0..1 之间的比值；总字节数为 0 时返回 0（不做除法）。</returns>
        /// <remarks>该值接近 1 说明数据几乎由单一字节构成，是 RLE 最理想的输入。</remarks>
        [[nodiscard]] double MostFrequentRatio() const noexcept
        {
            if (Total == 0)
            {
                return 0.0;
            }
            return static_cast<double>(Counts[MostFrequent()]) / static_cast<double>(Total);
        }

        /// <summary>统计出现过的不同字节值个数。</summary>
        /// <returns>0..256；空输入返回 0。</returns>
        /// <remarks>与熵配合判断数据规模：256 种字节均匀分布时该值为 256 且熵接近 8。</remarks>
        [[nodiscard]] SizeType DistinctBytes() const noexcept
        {
            SizeType distinct = 0;
            for (UInt32 index = 0; index < 256u; ++index)
            {
                if (Counts[index] != 0)
                {
                    ++distinct;
                }
            }
            return distinct;
        }
    };

    /// <summary>类型 <c>ByteStatistics</c>：职责与用法见下列公开成员。</summary>
    class ByteStatistics final
    {
    public:
        /// <summary>扫描一段字节，统计频次分布。</summary>
        /// <param name="data">输入字节首地址；size 为 0 时可为 nullptr。</param>
        /// <param name="size">输入字节数。</param>
        /// <returns>填充完毕的直方图；空输入得到 Total 为 0 的全零结构。</returns>
        /// <remarks>单趟扫描，O(size) 时间、常数空间；不改动输入。</remarks>
        [[nodiscard]] static ByteHistogram Analyze(const UInt8* data, SizeType size) noexcept
        {
            ByteHistogram histogram;
            if (data == nullptr || size == 0)
            {
                return histogram;
            }

            for (SizeType index = 0; index < size; ++index)
            {
                ++histogram.Counts[data[index]];
            }
            histogram.Total = static_cast<UInt64>(size);
            return histogram;
        }

        /// <summary>计算平均游程长度（相邻相同字节算一段）。</summary>
        /// <param name="data">输入字节首地址；size 为 0 时可为 nullptr。</param>
        /// <param name="size">输入字节数。</param>
        /// <returns>size / 游程段数；空输入返回 0。</returns>
        /// <remarks>
        /// 该值大于 2 通常意味着 RLE 有收益：平均每段超过 2 字节时，重复段
        /// （2 字节开销）比字面量（n + 1 字节）更省。返回值是实数，便于观察
        /// "接近 3 但没到"这种临界数据。
        /// </remarks>
        [[nodiscard]] static double AverageRunLength(const UInt8* data, SizeType size) noexcept
        {
            if (data == nullptr || size == 0)
            {
                return 0.0;
            }

            SizeType runCount = 1;
            for (SizeType index = 1; index < size; ++index)
            {
                if (data[index] != data[index - 1])
                {
                    ++runCount;
                }
            }
            return static_cast<double>(size) / static_cast<double>(runCount);
        }
    };

}  // namespace ASL::Compression
