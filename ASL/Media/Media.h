#pragma once

// ============================================================================
//  ASL/Media/Media.h
//  Media 门类 —— 对应 System.Media（SystemSounds / SoundPlayer / WaveFormat）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 这是平台绑定模块，整体受 ASL_ENABLE_MEDIA 控制（默认开）。
//  2. WaveFile 是真正的 RIFF/WAVE 解析器：按块遍历 fmt / data，
//     支持 PCM(8/16/24/32 位)、IEEE float(32/64 位) 与扩展格式（WAVE_FORMAT_EXTENSIBLE），
//     并把 PCM 数据按需解码成统一的 16 位交错样本。
//     ——这样"能不能播"不再靠猜，Load() 就能给出确定结论。
//  3. SoundPlayer 支持两种来源：
//       * 文件路径  → Windows 用 PlaySoundW(SND_FILENAME)；
//       * 内存映像  → Windows 用 PlaySoundW(SND_MEMORY)，缓冲由本对象持有。
//     非 Windows 平台没有内置音频后端，Play 会如实返回 false，
//     但 WaveFile 的解析/解码仍然可用来做格式转换或校验。
//  4. 若定义了 ASL_MEDIA_ALSA 且系统有 <alsa/asoundlib.h>，POSIX 侧走 ALSA。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../IO/File.h"
#include "WaveWriter.h"

#include <cstdio>
#include <cstring>

#if ASL_ENABLE_MEDIA

#if ASL_PLATFORM_WINDOWS
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
    #include <mmsystem.h>
#elif defined(ASL_MEDIA_ALSA) && __has_include(<alsa/asoundlib.h>)
    #define ASL_MEDIA_HAS_ALSA 1
    #include <alsa/asoundlib.h>
#endif

namespace ASL::Media
{
    // ========================================================================
    //  WaveFormat —— 对应 NAudio 风格 / WAVEFORMATEX 的常用字段
    // ========================================================================
    /// <summary>类型 <c>WaveFormat</c>：职责与用法见下列公开成员。</summary>
    struct WaveFormat
    {
        /// <summary>1 = PCM，3 = IEEE float，0xFFFE = EXTENSIBLE</summary>
        UInt16 FormatTag = 0;
        /// <summary>保存 <c>Channels</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 Channels = 0;
        /// <summary>保存 <c>SampleRate</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 SampleRate = 0;
        /// <summary>保存 <c>ByteRate</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 ByteRate = 0;
        /// <summary>保存 <c>BlockAlign</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 BlockAlign = 0;
        /// <summary>保存 <c>BitsPerSample</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 BitsPerSample = 0;

        /// <summary>判断 <c>IsPcm</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsPcm() const noexcept { return FormatTag == 1 || FormatTag == 0xFFFE; }
        /// <summary>判断 <c>IsFloat</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsFloat() const noexcept { return FormatTag == 3; }
        /// <summary>判断 <c>IsValid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return Channels > 0 && SampleRate > 0 && BitsPerSample > 0;
        }
    };

    // ========================================================================
    //  WaveFile —— RIFF/WAVE 解析 + 16 位交错样本解码
    // ========================================================================
    /// <summary>类型 <c>WaveFile</c>：职责与用法见下列公开成员。</summary>
    class WaveFile
    {
    private:
        /// <summary>保存 <c>format</c> 的状态；类型与取值范围见声明。</summary>
        WaveFormat format;
        Collections::List<Byte> rawData;      // data 块原始字节
        mutable Collections::List<Int16> samples;   // 解码后的 16 位交错样本
        /// <summary>保存 <c>decoded</c> 的状态；类型与取值范围见声明。</summary>
        mutable bool decoded;

        /// <summary>执行 <c>ReadUInt16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt16 ReadUInt16(const Byte* data) noexcept
        {
            return static_cast<UInt16>(data[0] | (static_cast<UInt16>(data[1]) << 8));
        }

        /// <summary>执行 <c>ReadUInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 ReadUInt32(const Byte* data) noexcept
        {
            return static_cast<UInt32>(data[0]) | (static_cast<UInt32>(data[1]) << 8) |
                   (static_cast<UInt32>(data[2]) << 16) | (static_cast<UInt32>(data[3]) << 24);
        }

    public:
        /// <summary>提供 <c>WaveFile</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        WaveFile() noexcept
            : decoded(false)
        {}

        /// <summary>由 RIFF/WAVE 字节流解析</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Load(const Byte* data, ASL::SizeType length)
        {
            format = WaveFormat();
            rawData.Clear();
            samples.Clear();
            decoded = false;

            if (data == nullptr || length < 12 ||
                std::memcmp(data, "RIFF", 4) != 0 || std::memcmp(data + 8, "WAVE", 4) != 0)
            {
                return false;
            }

            bool sawFormat = false;
            ASL::SizeType offset = 12;
            while (offset + 8 <= length)
            {
                const char* chunkId = reinterpret_cast<const char*>(data + offset);
                const UInt32 chunkSize = ReadUInt32(data + offset + 4);
                const ASL::SizeType chunkData = offset + 8;
                if (chunkData + chunkSize > length)
                {
                    return false;
                }

                if (std::memcmp(chunkId, "fmt ", 4) == 0 && chunkSize >= 16)
                {
                    format.FormatTag = ReadUInt16(data + chunkData);
                    format.Channels = ReadUInt16(data + chunkData + 2);
                    format.SampleRate = ReadUInt32(data + chunkData + 4);
                    format.ByteRate = ReadUInt32(data + chunkData + 8);
                    format.BlockAlign = ReadUInt16(data + chunkData + 12);
                    format.BitsPerSample = ReadUInt16(data + chunkData + 14);
                    // WAVE_FORMAT_EXTENSIBLE：真实格式在前 2 字节的 SubFormat GUID 里
                    if (format.FormatTag == 0xFFFE && chunkSize >= 40)
                    {
                        format.FormatTag = ReadUInt16(data + chunkData + 24);
                    }
                    sawFormat = true;
                }
                else if (std::memcmp(chunkId, "data", 4) == 0)
                {
                    rawData.Reserve(chunkSize);
                    for (UInt32 i = 0; i < chunkSize; ++i)
                    {
                        rawData.PushBack(data[chunkData + i]);
                    }
                }

                // 块按偶数字节对齐
                offset = chunkData + chunkSize + (chunkSize & 1u);
            }

            return sawFormat && format.IsValid() && !rawData.IsEmpty();
        }

        /// <summary>执行 <c>Load</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Load(const String& path)
        {
            Collections::List<Byte> content = IO::File::ReadAllBytes(path);
            if (content.IsEmpty())
            {
                return false;
            }
            return Load(content.Data(), content.Count());
        }

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Format</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] const WaveFormat& Format() const noexcept { return format; }

        /// <summary>时长（秒）</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Float64 Duration() const noexcept
        {
            if (!format.IsValid() || format.ByteRate == 0)
            {
                return 0.0;
            }
            return static_cast<Float64>(rawData.Count()) / static_cast<Float64>(format.ByteRate);
        }

        /// <summary>帧数（每帧含全部声道）</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] ASL::SizeType FrameCount() const noexcept
        {
            if (format.BlockAlign == 0)
            {
                return 0;
            }
            return rawData.Count() / format.BlockAlign;
        }

        /// <summary>提供 <c>RawData</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Byte>& RawData() const noexcept { return rawData; }

        /// <summary>解码成 16 位交错 PCM（8 位无符号 → 有符号、24/32 位取高 16 位、float 截断）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Int16>& Samples() const
        {
            if (decoded)
            {
                return samples;
            }
            decoded = true;
            samples.Clear();
            if (!format.IsValid())
            {
                return samples;
            }

            const ASL::SizeType frameCount = FrameCount();
            const ASL::SizeType totalSamples = frameCount * format.Channels;
            samples.Reserve(totalSamples);

            const ASL::SizeType bytesPerSample = format.BitsPerSample / 8;
            if (bytesPerSample == 0 || rawData.Count() < totalSamples * bytesPerSample)
            {
                return samples;
            }

            for (ASL::SizeType i = 0; i < totalSamples; ++i)
            {
                const Byte* source = rawData.Data() + i * bytesPerSample;
                Int32 value = 0;
                if (format.IsFloat() && (format.BitsPerSample == 32 || format.BitsPerSample == 64))
                {
                    if (format.BitsPerSample == 32)
                    {
                        Float32 single = 0.0f;
                        std::memcpy(&single, source, 4);
                        value = static_cast<Int32>(single * 32767.0f);
                    }
                    else
                    {
                        Float64 wide = 0.0;
                        std::memcpy(&wide, source, 8);
                        value = static_cast<Int32>(wide * 32767.0);
                    }
                }
                else
                {
                    switch (format.BitsPerSample)
                    {
                        case 8:
                            value = (static_cast<Int32>(source[0]) - 128) * 256;
                            break;
                        case 16:
                            value = static_cast<Int16>(ReadUInt16(source));
                            break;
                        case 24:
                        {
                            const Int32 raw = static_cast<Int32>(source[0]) |
                                              (static_cast<Int32>(source[1]) << 8) |
                                              (static_cast<Int32>(source[2]) << 16);
                            const Int32 signExtended = (raw & 0x800000) != 0 ? raw - 0x1000000 : raw;
                            value = signExtended / 256;
                            break;
                        }
                        case 32:
                            value = static_cast<Int32>(ReadUInt32(source)) / 65536;
                            break;
                        default:
                            value = 0;
                            break;
                    }
                }
                if (value < -32768)
                {
                    value = -32768;
                }
                if (value > 32767)
                {
                    value = 32767;
                }
                samples.PushBack(static_cast<Int16>(value));
            }
            return samples;
        }
    };

    // ========================================================================
    //  SystemSounds
    // ========================================================================
    /// <summary>类型 <c>SystemSoundType</c>：职责与用法见下列公开成员。</summary>
    enum class SystemSoundType : UInt8
    {
        /// <summary>枚举值 <c>Beep</c>。</summary>
        Beep = 0,
        /// <summary>枚举值 <c>Asterisk</c>。</summary>
        Asterisk = 1,
        /// <summary>枚举值 <c>Exclamation</c>。</summary>
        Exclamation = 2,
        /// <summary>枚举值 <c>Hand</c>。</summary>
        Hand = 3,
        /// <summary>枚举值 <c>Question</c>。</summary>
        Question = 4,
    };

    /// <summary>类型 <c>SystemSounds</c>：职责与用法见下列公开成员。</summary>
    class SystemSounds
    {
    private:
        /// <summary>提供 <c>PlaySystemSound</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="win32Sound">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void PlaySystemSound(UInt32 win32Sound) noexcept
        {
#if ASL_PLATFORM_WINDOWS
            (void)::MessageBeep(win32Sound);
#else
            (void)win32Sound;
            std::fputc('\a', stdout);
            std::fflush(stdout);
#endif
        }

    public:
        /// <summary>提供 <c>Beep</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Beep() noexcept
        {
#if ASL_PLATFORM_WINDOWS
            (void)::Beep(800, 200);   // 不依赖主题音效，一定能听见
#else
            std::fputc('\a', stdout);
            std::fflush(stdout);
#endif
        }

        /// <summary>提供 <c>Asterisk</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Asterisk() noexcept { PlaySystemSound(0x00000040u); }
        /// <summary>提供 <c>Exclamation</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Exclamation() noexcept { PlaySystemSound(0x00000030u); }
        /// <summary>提供 <c>Hand</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Hand() noexcept { PlaySystemSound(0x00000010u); }
        /// <summary>提供 <c>Question</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Question() noexcept { PlaySystemSound(0x00000020u); }

        /// <summary>提供 <c>Play</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="type">类型标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Play(SystemSoundType type) noexcept
        {
            switch (type)
            {
                case SystemSoundType::Asterisk: Asterisk(); break;
                case SystemSoundType::Exclamation: Exclamation(); break;
                case SystemSoundType::Hand: Hand(); break;
                case SystemSoundType::Question: Question(); break;
                default: Beep(); break;
            }
        }
    };

    // ========================================================================
    //  SoundPlayer
    // ========================================================================
    /// <summary>类型 <c>SoundPlayer</c>：职责与用法见下列公开成员。</summary>
    class SoundPlayer
    {
    private:
        /// <summary>保存 <c>soundLocation</c> 的状态；类型与取值范围见声明。</summary>
        String soundLocation;
        Collections::List<Byte> memoryWav;    // 内存来源（SND_MEMORY 需要缓冲常驻）
        /// <summary>保存 <c>wave</c> 的状态；类型与取值范围见声明。</summary>
        WaveFile wave;
        /// <summary>保存 <c>loadCompleted</c> 的状态；类型与取值范围见声明。</summary>
        bool loadCompleted;
        /// <summary>保存 <c>loadedOk</c> 的状态；类型与取值范围见声明。</summary>
        bool loadedOk;

        /// <summary>提供 <c>PlayFile</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="async">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool PlayFile(bool async) const
        {
#if ASL_PLATFORM_WINDOWS
            if (soundLocation.IsEmpty() || !IO::File::Exists(soundLocation))
            {
                // 异步 PlaySound 对"文件不存在"也会返回 1，必须先自己确认
                return false;
            }
            wchar_t buffer[512];
            const int converted = ::MultiByteToWideChar(CP_UTF8, 0, soundLocation.CStr(), -1, buffer,
                                                       static_cast<int>(sizeof(buffer) / sizeof(buffer[0])));
            if (converted <= 0)
            {
                return false;
            }
            const DWORD flags = SND_FILENAME | (async ? SND_ASYNC : SND_SYNC);
            return ::PlaySoundW(buffer, nullptr, flags) != 0;
#elif defined(ASL_MEDIA_HAS_ALSA)
            return PlayAlsa();
#else
            (void)async;
            return false;   // 本平台没有内置音频后端
#endif
        }

#if defined(ASL_MEDIA_HAS_ALSA)
        [[nodiscard]] bool PlayAlsa() const
        {
            const Collections::List<Int16>& samples = wave.Samples();
            if (samples.IsEmpty())
            {
                return false;
            }
            snd_pcm_t* handle = nullptr;
            if (snd_pcm_open(&handle, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0)
            {
                return false;
            }
            const WaveFormat& format = wave.Format();
            (void)snd_pcm_set_params(handle, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED,
                                     format.Channels, format.SampleRate, 1, 500000);
            const snd_pcm_sframes_t written = snd_pcm_writei(handle, samples.Data(), wave.FrameCount());
            snd_pcm_drain(handle);
            snd_pcm_close(handle);
            return written >= 0;
        }
#endif

    public:
        /// <summary>提供 <c>SoundPlayer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SoundPlayer() noexcept
            : loadCompleted(false)
            , loadedOk(false)
        {}

        /// <summary>提供 <c>SoundPlayer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SoundPlayer(const String& path)
            : soundLocation(path)
            , loadCompleted(false)
            , loadedOk(false)
        {}

        /// <summary>由内存里的 WAV 字节构造（对应 SoundPlayer(Stream)）</summary>
        /// <param name="wavBytes">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SoundPlayer(const Collections::List<Byte>& wavBytes)
            : memoryWav(wavBytes)
            , loadCompleted(false)
            , loadedOk(false)
        {}

        // --------------------------------------------------------------------
        // 来源
        // --------------------------------------------------------------------
        /// <summary>提供 <c>SoundLocation</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& SoundLocation() const noexcept { return soundLocation; }

        /// <summary>设置 <c>SetSoundLocation</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetSoundLocation(const String& path)
        {
            soundLocation = path;
            memoryWav.Clear();
            loadCompleted = false;
            loadedOk = false;
        }

        /// <summary>对应 SoundPlayer.Stream</summary>
        /// <param name="wavBytes">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetStream(const Collections::List<Byte>& wavBytes)
        {
            memoryWav = wavBytes;
            soundLocation = String();
            loadCompleted = false;
            loadedOk = false;
        }

        /// <summary>判断当前对象是否具有 <c>HasStream</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasStream() const noexcept { return !memoryWav.IsEmpty(); }

        // --------------------------------------------------------------------
        // 加载
        // --------------------------------------------------------------------
        /// <summary>对应 SoundPlayer.Load：真正解析 WAV，失败时 IsLoadCompleted 为 false</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Load()
        {
            loadCompleted = false;
            loadedOk = false;
            if (!memoryWav.IsEmpty())
            {
                loadedOk = wave.Load(memoryWav.Data(), memoryWav.Count());
            }
            else if (!soundLocation.IsEmpty())
            {
                loadedOk = wave.Load(soundLocation);
            }
            loadCompleted = true;
        }

        /// <summary>执行 <c>LoadAsync</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void LoadAsync()
        {
            Load();
        }

        /// <summary>判断 <c>IsLoadCompleted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsLoadCompleted() const noexcept { return loadCompleted; }

        /// <summary>解析是否成功（.NET 里 Load 失败会抛异常，这里用返回值 + 该属性）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return loadedOk; }

        /// <summary>提供 <c>Format</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] const WaveFormat& Format() const noexcept { return wave.Format(); }
        /// <summary>提供 <c>Wave</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const WaveFile& Wave() const noexcept { return wave; }

        // --------------------------------------------------------------------
        // 播放
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Play</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Play() const
        {
            return PlayInternal(true);
        }

        /// <summary>提供 <c>PlaySync</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool PlaySync() const
        {
            return PlayInternal(false);
        }

        /// <summary>提供 <c>Stop</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Stop() noexcept
        {
#if ASL_PLATFORM_WINDOWS
            (void)::PlaySoundW(nullptr, nullptr, 0);
#elif defined(ASL_MEDIA_HAS_ALSA)
            // ALSA 版本是同步播放，没有需要停止的后台流
#endif
        }

    private:
        /// <summary>提供 <c>PlayInternal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="async">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool PlayInternal(bool async) const
        {
#if ASL_PLATFORM_WINDOWS
            if (!memoryWav.IsEmpty())
            {
                // SND_MEMORY 要求内存在播放期间有效：memoryWav 是成员，满足要求
                const DWORD flags = SND_MEMORY | SND_NODEFAULT | (async ? SND_ASYNC : SND_SYNC);
                return ::PlaySoundW(reinterpret_cast<LPCWSTR>(memoryWav.Data()), nullptr, flags) != 0;
            }
            return PlayFile(async);
#else
            return PlayFile(async);
#endif
        }
    };
}  // namespace ASL::Media

#endif  // ASL_ENABLE_MEDIA
