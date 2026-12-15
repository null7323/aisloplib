#pragma once

// ============================================================================
//  ASL/Media/AudioCapture.h
//  录音采集 + 电平统计 —— 与 Media.h（WAV 解析 / 播放）互补
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 本头只做「从麦克风取 PCM」与「把 PCM 折成峰值/RMS/dBFS」，
//     不涉及播放、编码或 WAV 封装；写文件请配合 Media.h 的 WaveFormat。
//  2. 采集走 Win32 多媒体 API（waveIn*，链接 winmm.lib），
//     输出固定为交错 16 位小端 PCM —— 这与 WaveFile::Samples() 的布局一致，
//     可以直接喂给同一个波形消费者。
//  3. 数据流是「固定数量的预分配缓冲 + 自动重置事件」：
//       * 回调线程只调用 SetEvent，不分配内存、不加锁、不碰队列；
//       * Read() 是唯一的消费者，负责把完成的缓冲拷走并重新 AddBuffer。
//     因此一个 AudioCapture 实例同一时刻只允许一个线程调用 Read()。
//  4. 设备枚举只报告 WAVEINCAPSW 能给出的字段（名称、声道数）；
//     采样率/位深必须交由 waveInOpen 判定，Header 里不猜。
//  5. 所有失败路径都通过 bool + String&amp; error 返回，构造/析构/Stop 不抛异常。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../String.h"
#include "../Collections/List.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS

    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
    #include <mmsystem.h>

    #include <atomic>
    #include <cmath>
    #include <cstdio>
    #include <cstring>
    #include <mutex>

namespace ASL::Media
{
    namespace Detail
    {
        /// <summary>
        /// 把 UTF-16（Windows 的 wchar_t）转成库内统一使用的 UTF-8 <c>String</c>。
        /// </summary>
        /// <param name="text">以 NUL 结尾的 UTF-16 文本；为 nullptr 时返回空串。</param>
        /// <returns>UTF-8 文本；转换失败或输入为空时返回空串。</returns>
        /// <remarks>
        /// 仅使用 <c>WideCharToMultiByte(CP_UTF8)</c>，不依赖当前 ANSI 代码页，
        /// 所以设备名里的中文/日文不会因为系统区域设置而变成问号。
        /// </remarks>
        inline String WideToUtf8(const wchar_t* text)
        {
            if (text == nullptr)
            {
                return String();
            }
            const int required = ::WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0,
                                                       nullptr, nullptr);
            if (required <= 0)
            {
                return String();
            }
            Collections::List<char> utf8;
            utf8.Resize(static_cast<SizeType>(required));
            const int written = ::WideCharToMultiByte(CP_UTF8, 0, text, -1, utf8.Data(), required,
                                                      nullptr, nullptr);
            if (written <= 0)
            {
                return String();
            }
            SizeType length = static_cast<SizeType>(written);
            if (length > 0 && utf8[length - 1] == '\0')
            {
                --length;   // -1 长度包含结尾 NUL，String 不需要
            }
            return String(utf8.Data(), length);
        }

        /// <summary>
        /// 把 winmm 的 <c>MMRESULT</c> 转成可读错误文本。
        /// </summary>
        /// <param name="result">waveIn* 系列返回的错误码。</param>
        /// <returns>优先返回 <c>waveInGetErrorTextW</c> 的系统描述；失败时退回错误码数字。</returns>
        /// <remarks>
        /// 不抛异常。系统描述长度上限按 256 个 UTF-16 码元处理，足够覆盖 winmm 的短消息。
        /// </remarks>
        inline String WaveInErrorText(MMRESULT result)
        {
            wchar_t buffer[256] = {};
            const MMRESULT textResult = ::waveInGetErrorTextW(
                result, buffer, static_cast<UINT>(sizeof(buffer) / sizeof(buffer[0])));
            if (textResult == MMSYSERR_NOERROR)
            {
                String text = WideToUtf8(buffer);
                if (!text.IsEmpty())
                {
                    return text;
                }
            }
            char fallback[64] = {};
            std::snprintf(fallback, sizeof(fallback), "waveIn 错误码 %u",
                          static_cast<unsigned>(result));
            return String(fallback);
        }
    }  // namespace Detail

    // ========================================================================
    //  AudioCaptureDevice —— 单个录音输入设备的快照
    // ========================================================================
    /// <summary>
    /// 一个录音输入设备的只读描述，字段直接对应 <c>WAVEINCAPSW</c>。
    /// </summary>
    /// <remarks>
    /// <c>SampleRate</c> 与 <c>BitsPerSample</c> 恒为 0：Win32 的设备能力结构
    /// 只报告声道数与受支持格式的位掩码，不报告具体采样率/位深。某组采样参数
    /// 是否真的可用，只能由 <c>waveInOpen</c> 判定（见 <see cref="AudioCapture::Open"/>）。
    /// <c>Index</c> 只在同一次系统设备列表内稳定；热插拔后应重新枚举。
    /// </remarks>
    struct AudioCaptureDevice
    {
        /// <summary>传给 <c>waveInOpen</c> 的设备序号；0 表示系统默认录音设备。</summary>
        UInt32 Index = 0;
        /// <summary>设备显示名（UTF-8，来自 <c>WAVEINCAPSW::szPname</c>）。</summary>
        String Name;
        /// <summary>设备报告的声道数；0 表示驱动没有给出有效值。</summary>
        UInt32 Channels = 0;
        /// <summary>采样率（Hz）。winmm 不提供该字段，恒为 0，需用 waveInOpen 探测。</summary>
        UInt32 SampleRate = 0;
        /// <summary>位深（bit）。winmm 不提供该字段，恒为 0，需用 waveInOpen 探测。</summary>
        UInt32 BitsPerSample = 0;
    };

    // ========================================================================
    //  AudioCaptureDevices —— 设备枚举
    // ========================================================================
    /// <summary>
    /// 录音输入设备的枚举入口，对应 <c>waveInGetNumDevs</c> + <c>waveInGetDevCapsW</c>。
    /// </summary>
    /// <remarks>
    /// 枚举是同步的、无状态的：每次调用都会重新查询 winmm。没有麦克风、驱动拒绝
    /// 查询或系统没有 winmm 时返回空列表而不是错误码，调用方用 <c>IsEmpty()</c>
    /// 判断即可。枚举不会打开设备，也不会触发权限提示。
    /// </remarks>
    class AudioCaptureDevices final
    {
    public:
        /// <summary>
        /// 枚举当前所有可查询的录音输入设备。
        /// </summary>
        /// <returns>
        /// 设备列表，顺序与 winmm 的设备序号一致；单个设备的能力查询失败会被跳过。
        /// 系统无录音设备或枚举不可用时返回空列表。
        /// </returns>
        /// <remarks>
        /// 不抛异常。列表里的 <c>Index</c> 就是后续 <c>AudioCapture::Open</c> 的
        /// <c>deviceIndex</c>。若设备在枚举与打开之间被拔掉，Open 会返回失败。
        /// </remarks>
        [[nodiscard]] static Collections::List<AudioCaptureDevice> Enumerate()
        {
            Collections::List<AudioCaptureDevice> devices;
            const UINT deviceCount = ::waveInGetNumDevs();
            for (UINT index = 0; index < deviceCount; ++index)
            {
                WAVEINCAPSW caps = {};
                const MMRESULT result = ::waveInGetDevCapsW(static_cast<UINT_PTR>(index), &caps,
                                                            sizeof(caps));
                if (result != MMSYSERR_NOERROR)
                {
                    continue;   // 驱动拒绝或设备刚被移除：跳过该项，不影响其余设备
                }
                AudioCaptureDevice device;
                device.Index = static_cast<UInt32>(index);
                device.Name = Detail::WideToUtf8(caps.szPname);
                device.Channels = static_cast<UInt32>(caps.wChannels);
                devices.PushBack(device);
            }
            return devices;
        }

        /// <summary>
        /// 返回系统报告的录音设备数量（不逐个查询设备能力）。
        /// </summary>
        /// <returns>设备数量；没有录音设备或 winmm 不可用时为 0。</returns>
        /// <remarks>
        /// 该值与 <c>Enumerate().Count()</c> 可能不同：后者会剔除能力查询失败的设备。
        /// </remarks>
        [[nodiscard]] static SizeType Count()
        {
            return static_cast<SizeType>(::waveInGetNumDevs());
        }
    };

    // ========================================================================
    //  AudioLevel —— 一段 PCM 的电平快照
    // ========================================================================
    /// <summary>
    /// 一段交错 16 位 PCM 的电平统计结果。
    /// </summary>
    /// <remarks>
    /// <c>Peak</c> 与 <c>Rms</c> 都归一化到满量程 32767，取值范围 0..1（负满幅 -32768
    /// 会被钳到 1）。<c>Dbfs</c> 由峰值换算：<c>20*log10(Peak)</c>；静音时钳到 -96，
    /// 因此该字段永远落在 [-96, 0]。
    /// </remarks>
    struct AudioLevel
    {
        /// <summary>绝对峰值，0 = 静音，1 = 满量程。</summary>
        Float32 Peak = 0.0f;
        /// <summary>均方根电平，0 = 静音，1 = 满量程。</summary>
        Float32 Rms = 0.0f;
        /// <summary>峰值对应的 dBFS；<c>Peak &lt;= 0</c> 时为 -96。</summary>
        Float32 Dbfs = -96.0f;
    };

    // ========================================================================
    //  AudioLevelMeter —— 电平分析 + 指数平滑
    // ========================================================================
    /// <summary>
    /// 把交错 16 位 PCM 折算成 <see cref="AudioLevel"/>，并提供可选的指数平滑。
    /// </summary>
    /// <remarks>
    /// 分析函数本身无状态、不分配内存（<c>AnalyzePerChannel</c> 的返回列表除外），
    /// 可以在音频线程或界面线程调用。平滑状态是对象的成员，因此一个实例只应被
    /// 一个线程驱动；<c>Analyze</c> / <c>AnalyzePerChannel</c> 不受平滑影响。
    /// </remarks>
    class AudioLevelMeter final
    {
    private:
        Float32 smoothingAlpha = 0.5f;
        AudioLevel smoothedState;

        /// <summary>由归一化峰值换算 dBFS，并把静音/负值钳到 -96。</summary>
        /// <param name="peak">0..1 的归一化峰值。</param>
        /// <returns>[-96, 0] 区间内的 dBFS。</returns>
        [[nodiscard]] static Float32 ComputeDbfs(Float32 peak) noexcept
        {
            if (!(peak > 0.0f))
            {
                return -96.0f;
            }
            Float32 dbfs = 20.0f * std::log10(peak);
            if (dbfs < -96.0f)
            {
                dbfs = -96.0f;
            }
            return dbfs;
        }

        /// <summary>把「绝对样本峰值 + 平方和 + 样本数」折算成 AudioLevel。</summary>
        /// <param name="peakMagnitude">以整数样本计的绝对峰值（0..32768）。</param>
        /// <param name="sumSquares">以 32767 归一化后的平方和。</param>
        /// <param name="sampleCount">参与统计的样本总数（含所有声道）。</param>
        /// <returns>归一化后的电平；样本数为 0 时返回静音值。</returns>
        [[nodiscard]] static AudioLevel MakeLevel(Float32 peakMagnitude, Float64 sumSquares,
                                                  SizeType sampleCount) noexcept
        {
            AudioLevel level;
            if (sampleCount == 0)
            {
                return level;
            }
            Float32 peak = peakMagnitude / 32767.0f;
            if (peak > 1.0f)
            {
                peak = 1.0f;
            }
            Float64 rms = std::sqrt(sumSquares / static_cast<Float64>(sampleCount));
            if (rms > 1.0)
            {
                rms = 1.0;
            }
            level.Peak = peak;
            level.Rms = static_cast<Float32>(rms);
            level.Dbfs = ComputeDbfs(peak);
            return level;
        }

    public:
        /// <summary>
        /// 分析交错 16 位 PCM：所有声道合并成一路峰值/RMS。
        /// </summary>
        /// <param name="samples">交错样本首地址；为 nullptr 时返回静音。</param>
        /// <param name="frameCount">帧数（每帧包含 <paramref name="channels"/> 个样本）。</param>
        /// <param name="channels">声道数；为 0 时返回静音。</param>
        /// <returns>合并后的电平；无有效样本时 Peak=0、Rms=0、Dbfs=-96。</returns>
        /// <remarks>
        /// 输入不做对齐假设，按 <c>Int16</c> 逐样本读取。调用方需保证
        /// <c>frameCount * channels</c> 个样本确实可读；本函数不做越界检查。
        /// </remarks>
        [[nodiscard]] AudioLevel Analyze(const Int16* samples, SizeType frameCount,
                                         UInt32 channels) const
        {
            if (samples == nullptr || frameCount == 0 || channels == 0)
            {
                return AudioLevel();
            }
            const SizeType totalSamples = frameCount * static_cast<SizeType>(channels);
            Float32 peakMagnitude = 0.0f;
            Float64 sumSquares = 0.0;
            for (SizeType i = 0; i < totalSamples; ++i)
            {
                const Int32 raw = static_cast<Int32>(samples[i]);
                const Int32 magnitude = raw < 0 ? -raw : raw;
                if (static_cast<Float32>(magnitude) > peakMagnitude)
                {
                    peakMagnitude = static_cast<Float32>(magnitude);
                }
                const Float64 normalized = static_cast<Float64>(raw) / 32767.0;
                sumSquares += normalized * normalized;
            }
            return MakeLevel(peakMagnitude, sumSquares, totalSamples);
        }

        /// <summary>
        /// 分析交错 16 位 PCM：每个声道独立计算峰值/RMS。
        /// </summary>
        /// <param name="samples">交错样本首地址；为 nullptr 时返回全静音列表。</param>
        /// <param name="frameCount">帧数（每帧包含 <paramref name="channels"/> 个样本）。</param>
        /// <param name="channels">声道数；为 0 时返回空列表。</param>
        /// <returns>
        /// 长度恰为 <paramref name="channels"/> 的列表，第 i 项对应第 i 个声道；
        /// 没有样本时每一项都是 Peak=0、Rms=0、Dbfs=-96。
        /// </returns>
        /// <remarks>
        /// 返回列表按声道数分配一次，不在逐帧循环里扩容。调用方需保证
        /// <c>frameCount * channels</c> 个样本确实可读。
        /// </remarks>
        [[nodiscard]] Collections::List<AudioLevel> AnalyzePerChannel(const Int16* samples,
                                                                      SizeType frameCount,
                                                                      UInt32 channels) const
        {
            Collections::List<AudioLevel> levels;
            if (channels == 0)
            {
                return levels;
            }
            levels.Resize(static_cast<SizeType>(channels));
            if (samples == nullptr || frameCount == 0)
            {
                return levels;
            }

            Collections::List<Float32> peakMagnitudes;
            Collections::List<Float64> sumSquares;
            peakMagnitudes.Resize(static_cast<SizeType>(channels));
            sumSquares.Resize(static_cast<SizeType>(channels));

            const SizeType channelCount = static_cast<SizeType>(channels);
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                const SizeType base = frame * channelCount;
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    const Int32 raw = static_cast<Int32>(samples[base + channel]);
                    const Int32 magnitude = raw < 0 ? -raw : raw;
                    if (static_cast<Float32>(magnitude) > peakMagnitudes[channel])
                    {
                        peakMagnitudes[channel] = static_cast<Float32>(magnitude);
                    }
                    const Float64 normalized = static_cast<Float64>(raw) / 32767.0;
                    sumSquares[channel] += normalized * normalized;
                }
            }

            for (SizeType channel = 0; channel < channelCount; ++channel)
            {
                levels[channel] = MakeLevel(peakMagnitudes[channel], sumSquares[channel],
                                            frameCount);
            }
            return levels;
        }

        /// <summary>
        /// 设置指数平滑系数。
        /// </summary>
        /// <param name="alpha">新值权重，合法区间 (0,1]；越大越跟随当前值。</param>
        /// <remarks>
        /// 超出区间的值会被钳住：<c>alpha &lt;= 0</c> 或 NaN 视为 1（等同不平滑），
        /// <c>alpha &gt; 1</c> 视为 1。默认值为 0.5。该设置只影响
        /// <see cref="Smoothed"/>，不会改变 <see cref="Analyze"/> 的即时结果。
        /// </remarks>
        void SetSmoothing(Float32 alpha)
        {
            if (!(alpha > 0.0f) || alpha > 1.0f)
            {
                smoothingAlpha = 1.0f;
            }
            else
            {
                smoothingAlpha = alpha;
            }
        }

        /// <summary>
        /// 对当前电平做一次指数平滑，并保存结果供下一次调用使用。
        /// </summary>
        /// <param name="current">本次测量的即时电平（通常来自 Analyze）。</param>
        /// <returns>平滑后的电平：<c>old*(1-alpha) + current*alpha</c>。</returns>
        /// <remarks>
        /// 首次调用以「全零」为旧值，因此结果等于 <c>current*alpha</c>。
        /// <c>Dbfs</c> 不参与插值，而是由平滑后的 <c>Peak</c> 重新换算，
        /// 保证三个字段始终自洽。函数会改写内部状态，不能声明为 const，
        /// 也不要让多个线程同时调用同一个实例。
        /// </remarks>
        AudioLevel Smoothed(const AudioLevel& current)
        {
            const Float32 keep = 1.0f - smoothingAlpha;
            smoothedState.Peak = smoothedState.Peak * keep + current.Peak * smoothingAlpha;
            smoothedState.Rms = smoothedState.Rms * keep + current.Rms * smoothingAlpha;
            smoothedState.Dbfs = ComputeDbfs(smoothedState.Peak);
            return smoothedState;
        }
    };

    // ========================================================================
    //  AudioCaptureStats —— 累计统计
    // ========================================================================
    /// <summary>
    /// 一个采集会话的累计统计快照。
    /// </summary>
    /// <remarks>
    /// <c>Peak</c> 是整个会话出现过的最大峰值，<c>Rms</c> 是全部已采集样本的总体
    /// 均方根（不是各段 RMS 的平均）。两者都按满量程 32767 归一化。
    /// </remarks>
    struct AudioCaptureStats
    {
        /// <summary>已交付给调用方的总帧数（每帧含全部声道）。</summary>
        UInt64 Frames = 0;
        /// <summary>已交付的非空缓冲数量。</summary>
        UInt64 Buffers = 0;
        /// <summary>溢出次数：零字节完成、重新入队失败或队列被填满的累计。</summary>
        UInt64 Overruns = 0;
        /// <summary>会话内最大峰值，0..1。</summary>
        Float32 Peak = 0.0f;
        /// <summary>会话总体 RMS，0..1。</summary>
        Float32 Rms = 0.0f;

        /// <summary>
        /// 生成便于日志输出的单行文本。
        /// </summary>
        /// <returns>
        /// 形如 <c>Frames=48000 Buffers=12 Overruns=0 Peak=0.8123 Rms=0.2045</c>
        /// 的字符串；格式化失败时返回空串。
        /// </returns>
        /// <remarks>
        /// 峰值与 RMS 固定保留 4 位小数；整数使用十进制无符号表示，不依赖区域设置。
        /// </remarks>
        [[nodiscard]] String ToText() const
        {
            char buffer[160] = {};
            const int written = std::snprintf(
                buffer, sizeof(buffer), "Frames=%llu Buffers=%llu Overruns=%llu Peak=%.4f Rms=%.4f",
                static_cast<unsigned long long>(Frames),
                static_cast<unsigned long long>(Buffers),
                static_cast<unsigned long long>(Overruns),
                static_cast<double>(Peak), static_cast<double>(Rms));
            if (written <= 0)
            {
                return String();
            }
            const SizeType length = static_cast<SizeType>(written) < sizeof(buffer)
                                        ? static_cast<SizeType>(written)
                                        : sizeof(buffer) - 1;
            return String(buffer, length);
        }
    };

    // ========================================================================
    //  AudioCapture —— waveIn 录音采集
    // ========================================================================
    /// <summary>
    /// 基于 <c>waveIn*</c> 的 16 位交错 PCM 录音器。
    /// </summary>
    /// <remarks>
    /// 生命周期分三段：<see cref="Open"/> 分配并提交固定数量的缓冲，
    /// <see cref="Start"/> 让驱动开始录音，<see cref="Read"/> 取走已完成的数据并
    /// 重新入队。对象持有 Win32 句柄，因此禁止拷贝；析构会自动 Stop、Reset、
    /// UnprepareHeader 并 Close。
    /// 线程约束：<c>Open</c>/<c>Start</c>/<c>Stop</c>/<c>Read</c> 必须由同一个控制线程
    /// 串行调用；驱动回调线程只执行 <c>SetEvent</c>，不会分配内存或加锁。
    /// </remarks>
    class AudioCapture final
    {
    private:
        /// <summary>预分配缓冲数量：4 段可以在消费不及时吸收约 4 个 bufferMs。</summary>
        static constexpr UInt32 BufferCount = 4;

        HWAVEIN handle = nullptr;
        HANDLE wakeEvent = nullptr;
        WAVEFORMATEX format = {};
        Collections::List<WAVEHDR> headers;
        Collections::List<Byte> storage;

        UInt32 blockAlign = 0;
        UInt32 bufferBytes = 0;
        bool open = false;
        bool running = false;

        std::atomic<UInt64> capturedFrames{0};
        std::atomic<UInt64> capturedBuffers{0};
        std::atomic<UInt64> droppedBuffers{0};

        mutable std::mutex statsMutex;
        mutable Float32 globalPeak = 0.0f;
        mutable Float64 sumSquares = 0.0;
        mutable UInt64 analyzedSamples = 0;

        /// <summary>
        /// waveIn 回调：只把自动重置事件置位，唤醒 <see cref="Read"/>。
        /// </summary>
        /// <param name="message">winmm 消息；只关心 <c>WIM_DATA</c>。</param>
        /// <param name="instance">创建时传入的 <c>this</c>。</param>
        /// <remarks>
        /// 该函数运行在驱动线程。除 <c>SetEvent</c> 外不做任何事：不分配内存、
        /// 不加锁、不访问缓冲队列，避免把驱动线程拖进用户态竞争。
        /// </remarks>
        static void CALLBACK WaveInCallback(HWAVEIN, UINT message, DWORD_PTR instance, DWORD_PTR,
                                            DWORD_PTR)
        {
            if (message != WIM_DATA)
            {
                return;
            }
            AudioCapture* self = reinterpret_cast<AudioCapture*>(instance);
            if (self != nullptr && self->wakeEvent != nullptr)
            {
                ::SetEvent(self->wakeEvent);
            }
        }

        /// <summary>
        /// 释放全部 Win32 资源：Stop、Reset、UnprepareHeader、waveInClose、CloseHandle。
        /// </summary>
        /// <remarks>
        /// 可在任意打开阶段调用；对未打开的对象是空操作。忽略所有 MMRESULT：
        /// 清理阶段没有可恢复的错误，继续释放剩余资源比中途返回更重要。
        /// </remarks>
        void CloseInternal() noexcept
        {
            if (handle != nullptr)
            {
                ::waveInStop(handle);
                ::waveInReset(handle);
                for (SizeType i = 0; i < headers.Count(); ++i)
                {
                    if ((headers[i].dwFlags & WHDR_PREPARED) != 0)
                    {
                        (void)::waveInUnprepareHeader(handle, &headers[i], sizeof(WAVEHDR));
                    }
                }
                (void)::waveInClose(handle);
                handle = nullptr;
            }
            if (wakeEvent != nullptr)
            {
                (void)::CloseHandle(wakeEvent);
                wakeEvent = nullptr;
            }
            headers.Clear();
            storage.Clear();
            open = false;
            running = false;
        }

        /// <summary>把已经脱离队列的缓冲重新提交给驱动。</summary>
        /// <returns>全部成功返回 true；首个失败时返回 false 并写入 error。</returns>
        /// <param name="error">失败时写入可读错误文本。</param>
        /// <remarks>
        /// Start 在 Stop 之后重启时会用到：waveInReset 会把所有缓冲以 WHDR_DONE
        /// 归还，必须重新 AddBuffer 才能继续采集。正在队列中的缓冲会被跳过。
        /// </remarks>
        [[nodiscard]] bool RequeueBuffers(String& error)
        {
            for (SizeType i = 0; i < headers.Count(); ++i)
            {
                WAVEHDR& header = headers[i];
                if ((header.dwFlags & WHDR_INQUEUE) != 0)
                {
                    continue;
                }
                header.dwFlags &= ~WHDR_DONE;
                header.dwBytesRecorded = 0;
                const MMRESULT result = ::waveInAddBuffer(handle, &header, sizeof(WAVEHDR));
                if (result != MMSYSERR_NOERROR)
                {
                    error = Detail::WaveInErrorText(result);
                    return false;
                }
            }
            return true;
        }

    public:
        /// <summary>构造一个未打开、未运行的采集器。</summary>
        AudioCapture() noexcept = default;

        /// <summary>构造 <c>AudioCapture</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const AudioCapture&amp;</c>。</param>
        AudioCapture(const AudioCapture&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const AudioCapture&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        AudioCapture& operator=(const AudioCapture&) = delete;

        /// <summary>
        /// 停止并关闭采集器；未打开时为空操作。
        /// </summary>
        /// <remarks>
        /// 会先 waveInStop/Reset，再对每个已准备缓冲 UnprepareHeader，最后
        /// waveInClose 并关闭事件句柄。不抛异常，所有错误码都被忽略。
        /// </remarks>
        ~AudioCapture() noexcept
        {
            CloseInternal();
        }

        /// <summary>
        /// 打开指定录音设备并准备好固定数量的采集缓冲。
        /// </summary>
        /// <param name="deviceIndex">
        /// 来自 <see cref="AudioCaptureDevices::Enumerate"/> 的 <c>Index</c>；
        /// <c>WAVE_MAPPER</c>（0xFFFFFFFF）表示让系统选择默认设备。
        /// </param>
        /// <param name="sampleRate">期望采样率（Hz），必须大于 0。</param>
        /// <param name="channels">期望声道数，必须大于 0 且能让 blockAlign 放进 UInt16。</param>
        /// <param name="bufferMs">
        /// 单块缓冲的时长（毫秒）；0 表示使用 100ms，超过 10000ms 会被钳到 10000ms。
        /// </param>
        /// <param name="error">失败时写入原因（含 winmm 错误码文本）；成功时清空。</param>
        /// <returns>设备接受该格式且缓冲全部准备成功时返回 true，否则返回 false。</returns>
        /// <remarks>
        /// 设备是否真正支持 <paramref name="sampleRate"/> / <paramref name="channels"/>
        /// 完全由 <c>waveInOpen</c> 判定，本函数不做能力猜测。若对象已打开，会先按
        /// 析构流程关闭旧会话再重开。成功打开后累计统计（Frames/Buffers/Overruns/
        /// Peak/Rms）归零。会同步创建 4 个缓冲并全部 AddBuffer，但不开始录音。
        /// </remarks>
        [[nodiscard]] bool Open(UInt32 deviceIndex, UInt32 sampleRate, UInt32 channels,
                                UInt32 bufferMs, String& error)
        {
            error = String();
            CloseInternal();

            if (sampleRate == 0)
            {
                error = "采样率必须大于 0";
                return false;
            }
            if (channels == 0 || channels > 0xFFFFu / 2u)
            {
                error = "声道数无效：必须大于 0 且 blockAlign 能放进 16 位";
                return false;
            }

            const UInt64 blockAlignValue = static_cast<UInt64>(channels) * 2u;
            const UInt64 byteRateValue = static_cast<UInt64>(sampleRate) * blockAlignValue;
            if (byteRateValue > 0xFFFFFFFFull)
            {
                error = "采样率与声道数组合超出 WAVEFORMATEX 的 32 位字节率范围";
                return false;
            }

            if (bufferMs == 0)
            {
                bufferMs = 100;
            }
            if (bufferMs > 10000)
            {
                bufferMs = 10000;
            }

            UInt64 bytesPerBuffer = byteRateValue * bufferMs / 1000u;
            if (bytesPerBuffer < blockAlignValue)
            {
                bytesPerBuffer = blockAlignValue;   // 至少容纳一帧
            }
            bytesPerBuffer =
                ((bytesPerBuffer + blockAlignValue - 1u) / blockAlignValue) * blockAlignValue;
            const UInt64 totalBytes = bytesPerBuffer * BufferCount;
            if (bytesPerBuffer > 0xFFFFFFFFull || totalBytes > (64ull * 1024ull * 1024ull))
            {
                error = "录音缓冲尺寸过大（超过 64MB），请降低 bufferMs 或采样率";
                return false;
            }

            this->blockAlign = static_cast<UInt32>(blockAlignValue);
            this->bufferBytes = static_cast<UInt32>(bytesPerBuffer);

            format = {};
            format.wFormatTag = WAVE_FORMAT_PCM;
            format.nChannels = static_cast<WORD>(channels);
            format.nSamplesPerSec = sampleRate;
            format.nAvgBytesPerSec = static_cast<DWORD>(byteRateValue);
            format.nBlockAlign = static_cast<WORD>(blockAlignValue);
            format.wBitsPerSample = 16;
            format.cbSize = 0;

            capturedFrames.store(0);
            capturedBuffers.store(0);
            droppedBuffers.store(0);
            {
                std::lock_guard<std::mutex> guard(statsMutex);
                globalPeak = 0.0f;
                sumSquares = 0.0;
                analyzedSamples = 0;
            }

            wakeEvent = ::CreateEventW(nullptr, FALSE, FALSE, nullptr);
            if (wakeEvent == nullptr)
            {
                error = "创建采集唤醒事件失败（CreateEventW）";
                CloseInternal();
                return false;
            }

            const MMRESULT openResult = ::waveInOpen(
                &handle, static_cast<UINT_PTR>(deviceIndex), &format,
                reinterpret_cast<DWORD_PTR>(&AudioCapture::WaveInCallback),
                reinterpret_cast<DWORD_PTR>(this), CALLBACK_FUNCTION);
            if (openResult != MMSYSERR_NOERROR)
            {
                error = Detail::WaveInErrorText(openResult);
                CloseInternal();
                return false;
            }

            storage.Resize(static_cast<SizeType>(totalBytes));
            headers.Resize(static_cast<SizeType>(BufferCount));
            for (SizeType i = 0; i < headers.Count(); ++i)
            {
                WAVEHDR& header = headers[i];
                header.lpData = reinterpret_cast<LPSTR>(storage.Data() + i * bufferBytes);
                header.dwBufferLength = bufferBytes;
                header.dwBytesRecorded = 0;
                header.dwUser = 0;
                header.dwFlags = 0;
                header.dwLoops = 0;
                const MMRESULT prepareResult =
                    ::waveInPrepareHeader(handle, &header, sizeof(WAVEHDR));
                if (prepareResult != MMSYSERR_NOERROR)
                {
                    error = Detail::WaveInErrorText(prepareResult);
                    CloseInternal();
                    return false;
                }
            }

            if (!RequeueBuffers(error))
            {
                CloseInternal();
                return false;
            }

            open = true;
            return true;
        }

        /// <summary>
        /// 让驱动开始（或在 Stop 之后恢复）录音。
        /// </summary>
        /// <param name="error">失败时写入原因；成功时清空。</param>
        /// <returns>已打开且 waveInStart 成功时返回 true；重复 Start 返回 false。</returns>
        /// <remarks>
        /// Start 会先把 Stop/Reset 归还的缓冲重新入队，然后再调用 <c>waveInStart</c>。
        /// 重复调用不会隐式成功，便于调用方发现状态机错误。该函数不阻塞。
        /// </remarks>
        [[nodiscard]] bool Start(String& error)
        {
            error = String();
            if (!open || handle == nullptr)
            {
                error = "设备尚未打开，请先调用 Open";
                return false;
            }
            if (running)
            {
                error = "采集已经在运行";
                return false;
            }
            ::ResetEvent(wakeEvent);
            if (!RequeueBuffers(error))
            {
                return false;
            }
            const MMRESULT result = ::waveInStart(handle);
            if (result != MMSYSERR_NOERROR)
            {
                error = Detail::WaveInErrorText(result);
                return false;
            }
            running = true;
            return true;
        }

        /// <summary>
        /// 等待并取走已完成缓冲中的 PCM，追加到 <paramref name="out"/> 末尾。
        /// </summary>
        /// <param name="out">输出列表；数据以交错 16 位小端样本追加，不清空原有内容。</param>
        /// <param name="timeoutMs">
        /// 最长等待毫秒数；负数表示无限等待。0 表示只检查当前已完成的缓冲。
        /// </param>
        /// <param name="error">失败时写入原因；成功时清空。</param>
        /// <returns>至少取到一段非空数据时返回 true；超时或未运行时返回 false。</returns>
        /// <remarks>
        /// 一次调用会排空所有已完成的缓冲，并把它们重新 AddBuffer。返回 true 时
        /// <paramref name="out"/> 至少增长了 1 个样本。超时会返回 false 且
        /// <paramref name="error"/> 非空（区别于「设备正常但没有声音」）。
        /// Read 是唯一消费者：同一实例的 Read 不可并发，也不能与 Stop/析构并发。
        /// 队列被填满（4 个缓冲同时完成）说明消费过慢，计一次 Overruns。
        /// </remarks>
        [[nodiscard]] bool Read(Collections::List<Int16>& out, Int32 timeoutMs, String& error)
        {
            error = String();
            if (!running || handle == nullptr)
            {
                error = "采集未运行，请先调用 Start";
                return false;
            }

            const ULONGLONG startTick = ::GetTickCount64();
            SizeType doneCount = 0;
            for (;;)
            {
                DWORD waitTimeout = INFINITE;
                if (timeoutMs >= 0)
                {
                    const ULONGLONG elapsed = ::GetTickCount64() - startTick;
                    const ULONGLONG budget = static_cast<ULONGLONG>(timeoutMs);
                    waitTimeout = (elapsed < budget) ? static_cast<DWORD>(budget - elapsed) : 0;
                }

                const DWORD waitResult = ::WaitForSingleObject(wakeEvent, waitTimeout);
                if (waitResult == WAIT_TIMEOUT)
                {
                    error = "等待音频数据超时";
                    return false;
                }
                if (waitResult != WAIT_OBJECT_0)
                {
                    error = "等待音频数据失败（WaitForSingleObject）";
                    return false;
                }

                doneCount = 0;
                Float32 batchPeak = 0.0f;
                Float64 batchSumSquares = 0.0;
                UInt64 batchSamples = 0;
                UInt64 batchFrames = 0;
                UInt64 batchBuffers = 0;
                UInt64 batchDrops = 0;

                for (SizeType i = 0; i < headers.Count(); ++i)
                {
                    WAVEHDR& header = headers[i];
                    if ((header.dwFlags & WHDR_DONE) == 0)
                    {
                        continue;
                    }
                    ++doneCount;
                    if (header.dwBytesRecorded >= blockAlign)
                    {
                        const SizeType sampleCount =
                            static_cast<SizeType>(header.dwBytesRecorded) / sizeof(Int16);
                        const SizeType oldCount = out.Count();
                        out.Resize(oldCount + sampleCount);
                        std::memcpy(out.Data() + oldCount, header.lpData,
                                    sampleCount * sizeof(Int16));

                        for (SizeType sample = 0; sample < sampleCount; ++sample)
                        {
                            const Int32 raw = static_cast<Int32>(out[oldCount + sample]);
                            const Int32 magnitude = raw < 0 ? -raw : raw;
                            if (static_cast<Float32>(magnitude) > batchPeak)
                            {
                                batchPeak = static_cast<Float32>(magnitude);
                            }
                            const Float64 normalized = static_cast<Float64>(raw) / 32767.0;
                            batchSumSquares += normalized * normalized;
                        }
                        batchSamples += sampleCount;
                        batchFrames += header.dwBytesRecorded / blockAlign;
                        ++batchBuffers;
                    }
                    else
                    {
                        // 零字节完成通常意味着设备被拔出/驱动停止，算一次溢出
                        ++batchDrops;
                    }

                    header.dwFlags &= ~WHDR_DONE;
                    header.dwBytesRecorded = 0;
                    const MMRESULT addResult =
                        ::waveInAddBuffer(handle, &header, sizeof(WAVEHDR));
                    if (addResult != MMSYSERR_NOERROR)
                    {
                        ++batchDrops;   // 重新入队失败：这段缓冲不再可用
                    }
                }

                if (doneCount >= headers.Count())
                {
                    ++batchDrops;   // 队列被填满：消费者没能及时取走
                }

                if (batchFrames > 0)
                {
                    capturedFrames.fetch_add(batchFrames);
                }
                if (batchBuffers > 0)
                {
                    capturedBuffers.fetch_add(batchBuffers);
                }
                if (batchDrops > 0)
                {
                    droppedBuffers.fetch_add(batchDrops);
                }
                if (batchSamples > 0)
                {
                    std::lock_guard<std::mutex> guard(statsMutex);
                    if (batchPeak > globalPeak)
                    {
                        globalPeak = batchPeak;
                    }
                    sumSquares += batchSumSquares;
                    analyzedSamples += batchSamples;
                }

                if (doneCount > 0)
                {
                    return true;
                }

                if (timeoutMs >= 0)
                {
                    const ULONGLONG elapsed = ::GetTickCount64() - startTick;
                    if (elapsed >= static_cast<ULONGLONG>(timeoutMs))
                    {
                        error = "等待音频数据超时";
                        return false;
                    }
                }
                // 否则继续等：这是一次陈旧事件（对应缓冲已被别处取走）
            }
        }

        /// <summary>
        /// 停止录音并让驱动归还仍在队列中的缓冲。
        /// </summary>
        /// <remarks>
        /// 依次调用 <c>waveInStop</c> 与 <c>waveInReset</c>，把 <c>running</c> 置为
        /// false；不关闭设备、不释放缓冲。再次 <see cref="Start"/> 会自动重新入队。
        /// 可重复调用；未打开或未运行时为空操作。不抛异常。
        /// </remarks>
        void Stop() noexcept
        {
            if (handle == nullptr)
            {
                running = false;
                return;
            }
            if (running)
            {
                (void)::waveInStop(handle);
            }
            (void)::waveInReset(handle);
            running = false;
        }

        /// <summary>
        /// 返回当前会话的累计统计快照。
        /// </summary>
        /// <returns>
        /// Frames/Buffers/Overruns 为原子计数的即时值；Peak 为会话内全局峰值，
        /// Rms 为全部已分析样本的总体均方根。未采集到数据时 Peak=Rms=0。
        /// </returns>
        /// <remarks>
        /// 计数器使用原子变量，Peak/Rms 由短临界区保护，因此可以从监控线程调用；
        /// 但两者不是同一个原子快照，极端并发下 Frames 与 Peak 可能相差一两个缓冲。
        /// 统计在每次成功 Open 时归零。
        /// </remarks>
        [[nodiscard]] AudioCaptureStats Stats() const
        {
            AudioCaptureStats stats;
            stats.Frames = capturedFrames.load();
            stats.Buffers = capturedBuffers.load();
            stats.Overruns = droppedBuffers.load();
            std::lock_guard<std::mutex> guard(statsMutex);
            stats.Peak = globalPeak;
            if (analyzedSamples > 0)
            {
                Float64 rms = std::sqrt(sumSquares / static_cast<Float64>(analyzedSamples));
                if (rms > 1.0)
                {
                    rms = 1.0;
                }
                stats.Rms = static_cast<Float32>(rms);
            }
            return stats;
        }

        /// <summary>已累计交付给调用方的帧数（全部声道合计为 frameCount × channels）。</summary>
        /// <returns>自本次 Open 成功以来的总帧数。</returns>
        [[nodiscard]] UInt64 CapturedFrames() const noexcept
        {
            return capturedFrames.load();
        }

        /// <summary>已累计丢弃的缓冲数量。</summary>
        /// <returns>零字节完成、重新入队失败与队列填满三类事件的总和。</returns>
        [[nodiscard]] UInt64 DroppedBuffers() const noexcept
        {
            return droppedBuffers.load();
        }

        /// <summary>设备是否已经成功打开。</summary>
        /// <returns>Open 成功且尚未析构时返回 true。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return open && handle != nullptr;
        }

        /// <summary>采集是否正在运行。</summary>
        /// <returns>Start 成功且尚未 Stop 时返回 true。</returns>
        [[nodiscard]] bool IsRunning() const noexcept
        {
            return running;
        }
    };
}  // namespace ASL::Media

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
