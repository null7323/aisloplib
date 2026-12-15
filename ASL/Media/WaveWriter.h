#pragma once

// ============================================================================
//  ASL/Media/WaveWriter.h
//  RIFF/WAVE  PCM 与 IEEE float 文件写入器
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Media.h 里的 WaveFile 能解析并解码 WAV，却没有反向操作：从麦克风或合成器拿到
//  16 位交错样本后，调用方只能手写 RIFF 块头。手写时最容易错的是 RIFF 长度是否
//  含填充字节、ByteRate/BlockAlign 是否按声道数计算，以及 24 位样本的符号扩展。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * 8/16/24/32 位 PCM 与 32/64 位 IEEE float；
//  * 交错样本输入（Int16），按目标格式量化写出；
//  * 正确的 fmt/data 块、奇数字节填充与 RIFF 长度；
//  * 可输出到内存缓冲或文件。
//
//  失败语义
//  --------------------------------------------------------------------------
//  构造时校验格式参数；写入逐段进行，任何一段样本数不匹配都会在 error 中说明。
//  写文件失败时返回 false，不留下半截文件（先写内存，最后一次性落盘）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../IO/File.h"
#include "../String.h"

#include <cstdio>
#include <cstring>

namespace ASL::Media
{
    // ========================================================================
    //  WaveWriter
    // ========================================================================
    /// <summary>把 16 位交错样本写成 RIFF/WAVE 字节流。</summary>
    /// <remarks>
    /// 输入统一用 Int16（与 <c>WaveFile::Samples()</c> 的输出一致），写出时按目标
    /// 格式量化。内部保留原始字节直到 <c>ToBytes</c>/<c>Save</c>，因此可以多次
    /// 追加、一次成文，避免"先写头再回填"在网络流上无法 seek 的问题。
    /// </remarks>
    class WaveWriter final
    {
    private:
        /// <summary>声道数。</summary>
        UInt16 channels_;
        /// <summary>采样率。</summary>
        UInt32 sampleRate_;
        /// <summary>每样本位数。</summary>
        UInt16 bitsPerSample_;
        /// <summary>是否使用 IEEE float 格式。</summary>
        bool floating_;
        /// <summary>已写入的原始字节。</summary>
        Collections::List<Byte> data_;
        /// <summary>已写入的交错样本个数（每声道各算一个）。</summary>
        SizeType sampleCount_;

        /// <summary>按小端写入 16 位整数。</summary>
        /// <param name="value">要写入的值。</param>
        /// <param name="out">输出缓冲。</param>
        static void Write16(UInt16 value, Collections::List<Byte>& out) noexcept
        {
            out.PushBack(static_cast<Byte>(value & 0xFFu));
            out.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
        }

        /// <summary>按小端写入 32 位整数。</summary>
        /// <param name="value">要写入的值。</param>
        /// <param name="out">输出缓冲。</param>
        static void Write32(UInt32 value, Collections::List<Byte>& out) noexcept
        {
            out.PushBack(static_cast<Byte>(value & 0xFFu));
            out.PushBack(static_cast<Byte>((value >> 8) & 0xFFu));
            out.PushBack(static_cast<Byte>((value >> 16) & 0xFFu));
            out.PushBack(static_cast<Byte>((value >> 24) & 0xFFu));
        }

        /// <summary>写一个样本到数据缓冲。</summary>
        /// <param name="sample">有符号 16 位样本。</param>
        void WriteSample(Int16 sample) noexcept
        {
            if (floating_)
            {
                if (bitsPerSample_ == 32)
                {
                    const Float32 value = static_cast<Float32>(sample) / 32768.0f;
                    UInt32 bits = 0;
                    std::memcpy(&bits, &value, sizeof(bits));
                    Write32(bits, data_);
                }
                else
                {
                    const Float64 value = static_cast<Float64>(sample) / 32768.0;
                    UInt64 bits = 0;
                    std::memcpy(&bits, &value, sizeof(bits));
                    Write32(static_cast<UInt32>(bits & 0xFFFFFFFFull), data_);
                    Write32(static_cast<UInt32>(bits >> 32), data_);
                }
                return;
            }

            switch (bitsPerSample_)
            {
            case 8:
                data_.PushBack(static_cast<Byte>((static_cast<Int32>(sample) >> 8) + 128));
                break;
            case 16:
                Write16(static_cast<UInt16>(static_cast<Int16>(sample)), data_);
                break;
            case 24:
            {
                const UInt32 wide = static_cast<UInt32>(static_cast<Int32>(sample) << 8);
                data_.PushBack(static_cast<Byte>(wide & 0xFFu));
                data_.PushBack(static_cast<Byte>((wide >> 8) & 0xFFu));
                data_.PushBack(static_cast<Byte>((wide >> 16) & 0xFFu));
                break;
            }
            case 32:
                Write32(static_cast<UInt32>(static_cast<Int32>(sample) << 16), data_);
                break;
            default:
                break;
            }
        }

    public:
        /// <summary>构造 WAV 写入器。</summary>
        /// <param name="channelCount">声道数，1~65535。</param>
        /// <param name="rate">采样率，必须大于 0。</param>
        /// <param name="bits">每样本位数；PCM 支持 8/16/24/32，float 支持 32/64。</param>
        /// <param name="isFloat">是否写 IEEE float 格式。</param>
        explicit WaveWriter(UInt16 channelCount = 1, UInt32 rate = 44100,
                            UInt16 bits = 16, bool isFloat = false) noexcept
            : channels_(channelCount)
            , sampleRate_(rate)
            , bitsPerSample_(bits)
            , floating_(isFloat)
            , sampleCount_(0)
        {}

        /// <summary>判断当前格式是否可用。</summary>
        /// <returns>声道数、采样率与位深均合法时返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            if (channels_ == 0 || sampleRate_ == 0)
            {
                return false;
            }
            return floating_ ? (bitsPerSample_ == 32 || bitsPerSample_ == 64)
                             : (bitsPerSample_ == 8 || bitsPerSample_ == 16 ||
                                bitsPerSample_ == 24 || bitsPerSample_ == 32);
        }

        /// <summary>追加一段交错样本。</summary>
        /// <param name="samples">样本数组，按帧交错（L R L R ...）。</param>
        /// <param name="count">样本值个数，必须是声道数的整数倍。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 拒绝非整帧输入：WAV 的 data 块以帧为单位，半帧数据既无法计算时长，
        /// 也会让下游解码器把下一帧的两个声道错位。
        /// </remarks>
        bool Write(const Int16* samples, SizeType count, String& error)
        {
            error = String();
            if (!IsValid())
            {
                error = String("WaveWriter: invalid format");
                return false;
            }
            if (samples == nullptr && count != 0)
            {
                error = String("WaveWriter: samples is null but count is not zero");
                return false;
            }
            if (count % channels_ != 0)
            {
                error = String("WaveWriter: sample count is not a whole number of frames");
                return false;
            }
            for (SizeType index = 0; index < count; ++index)
            {
                WriteSample(samples[index]);
            }
            sampleCount_ += count;
            return true;
        }

        /// <summary>已写入的样本值个数。</summary>
        /// <returns>交错样本数，等于帧数乘声道数。</returns>
        [[nodiscard]] SizeType SampleCount() const noexcept
        {
            return sampleCount_;
        }

        /// <summary>已写入的帧数。</summary>
        /// <returns>完整帧数。</returns>
        [[nodiscard]] SizeType FrameCount() const noexcept
        {
            return sampleCount_ / (channels_ == 0 ? 1u : channels_);
        }

        /// <summary>当前 data 块的字节数。</summary>
        /// <returns>未计填充字节的原始数据长度。</returns>
        [[nodiscard]] UInt32 DataBytes() const noexcept
        {
            return static_cast<UInt32>(data_.Count());
        }

        /// <summary>生成完整的 WAVE 字节流。</summary>
        /// <returns>包含 RIFF 头、fmt 块、data 块与必要填充的字节序列。</returns>
        /// <remarks>
        /// RIFF 长度包含末尾的 1 字节填充（若有），因为填充是 RIFF 块的一部分；
        /// 但 data 块的 LENGTH 不包含填充，这是 WAV 规范最容易写反的一处。
        /// </remarks>
        [[nodiscard]] Collections::List<Byte> ToBytes() const
        {
            Collections::List<Byte> out;
            out.PushBack('R'); out.PushBack('I'); out.PushBack('F'); out.PushBack('F');
            const UInt32 pad = static_cast<UInt32>(data_.Count() & 1u);
            const UInt32 riffSize = 4u /* WAVE */ + 24u /* fmt chunk */ +
                                    8u + static_cast<UInt32>(data_.Count()) + pad;
            Write32(riffSize, out);
            out.PushBack('W'); out.PushBack('A'); out.PushBack('V'); out.PushBack('E');

            out.PushBack('f'); out.PushBack('m'); out.PushBack('t'); out.PushBack(' ');
            Write32(16u, out);
            Write16(floating_ ? 3u : 1u, out);
            Write16(channels_, out);
            Write32(sampleRate_, out);
            const UInt32 blockAlign = static_cast<UInt32>(channels_) * bitsPerSample_ / 8u;
            Write32(sampleRate_ * blockAlign, out);
            Write16(static_cast<UInt16>(blockAlign), out);
            Write16(bitsPerSample_, out);

            out.PushBack('d'); out.PushBack('a'); out.PushBack('t'); out.PushBack('a');
            Write32(static_cast<UInt32>(data_.Count()), out);
            if (data_.Count() != 0)
            {
                out.PushRange(data_.Data(), data_.Count());
            }
            if (pad != 0)
            {
                out.PushBack(0);
            }
            return out;
        }

        /// <summary>把完整 WAVE 流写到文件。</summary>
        /// <param name="path">目标路径。</param>
        /// <param name="error">失败原因；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>写失败时不留下半截文件：内容先在内存完整生成，再一次性落盘。</remarks>
        bool Save(const String& path, String& error) const
        {
            error = String();
            if (!IsValid())
            {
                error = String("WaveWriter: invalid format");
                return false;
            }
            const Collections::List<Byte> bytes = ToBytes();
            return IO::File::WriteAllBytes(path, bytes);
        }

        /// <summary>清空已写入的样本，保留格式。</summary>
        void Clear() noexcept
        {
            data_.Clear();
            sampleCount_ = 0;
        }
    };
}  // namespace ASL::Media
