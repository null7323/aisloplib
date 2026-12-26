# ASL API 参考 · Media

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 5 |
| 类型 / 别名 | 18 |
| 方法 / 函数 | 80 |
| 字段 | 19 |
| 枚举值 | 8 |
| 符号总数 | 125 |
| 已文档化 | 125 |

## 头文件

- `ASL/Media/AudioCapture.h`
- `ASL/Media/AudioSamplePerfKernels.h`
- `ASL/Media/Media.h`
- `ASL/Media/WaveResampler.h`
- `ASL/Media/WaveWriter.h`

## ASL/Media/AudioCapture.h

#### `WideToUtf8`（方法）

```cpp
inline String WideToUtf8(const wchar_t* text)
```

把 UTF-16（Windows 的 wchar_t）转成库内统一使用的 UTF-8 `String`。

- 参数 `text`：以 NUL 结尾的 UTF-16 文本；为 nullptr 时返回空串。
- 返回：UTF-8 文本；转换失败或输入为空时返回空串。
- 说明：仅使用 `WideCharToMultiByte(CP_UTF8)`，不依赖当前 ANSI 代码页， 所以设备名里的中文/日文不会因为系统区域设置而变成问号。
#### `WaveInErrorText`（方法）

```cpp
inline String WaveInErrorText(MMRESULT result)
```

把 winmm 的 `MMRESULT` 转成可读错误文本。

- 参数 `result`：waveIn* 系列返回的错误码。
- 返回：优先返回 `waveInGetErrorTextW` 的系统描述；失败时退回错误码数字。
- 说明：不抛异常。系统描述长度上限按 256 个 UTF-16 码元处理，足够覆盖 winmm 的短消息。
#### `AudioCaptureDevice`（类型）

```cpp
struct AudioCaptureDevice {
```

一个录音输入设备的只读描述，字段直接对应 `WAVEINCAPSW`。

- 说明：`SampleRate` 与 `BitsPerSample` 恒为 0：Win32 的设备能力结构 只报告声道数与受支持格式的位掩码，不报告具体采样率/位深。某组采样参数 是否真的可用，只能由 `waveInOpen` 判定（见 `AudioCapture::Open`）。 `Index` 只在同一次系统设备列表内稳定；热插拔后应重新枚举。
#### `AudioCaptureDevice::Index`（字段）

```cpp
UInt32 Index
```

传给 `waveInOpen` 的设备序号；0 表示系统默认录音设备。

#### `AudioCaptureDevice::Name`（字段）

```cpp
String Name
```

设备显示名（UTF-8，来自 `WAVEINCAPSW::szPname`）。

#### `AudioCaptureDevice::Channels`（字段）

```cpp
UInt32 Channels
```

设备报告的声道数；0 表示驱动没有给出有效值。

#### `AudioCaptureDevice::SampleRate`（字段）

```cpp
UInt32 SampleRate
```

采样率（Hz）。winmm 不提供该字段，恒为 0，需用 waveInOpen 探测。

#### `AudioCaptureDevice::BitsPerSample`（字段）

```cpp
UInt32 BitsPerSample
```

位深（bit）。winmm 不提供该字段，恒为 0，需用 waveInOpen 探测。

#### `AudioCaptureDevices`（类型）

```cpp
class AudioCaptureDevices final {
```

录音输入设备的枚举入口，对应 `waveInGetNumDevs` + `waveInGetDevCapsW`。

- 说明：枚举是同步的、无状态的：每次调用都会重新查询 winmm。没有麦克风、驱动拒绝 查询或系统没有 winmm 时返回空列表而不是错误码，调用方用 `IsEmpty()` 判断即可。枚举不会打开设备，也不会触发权限提示。
#### `AudioCaptureDevices::Enumerate`（方法）

```cpp
static Collections::List<AudioCaptureDevice> Enumerate()
```

枚举当前所有可查询的录音输入设备。

- 返回：设备列表，顺序与 winmm 的设备序号一致；单个设备的能力查询失败会被跳过。 系统无录音设备或枚举不可用时返回空列表。
- 说明：不抛异常。列表里的 `Index` 就是后续 `AudioCapture::Open` 的 `deviceIndex`。若设备在枚举与打开之间被拔掉，Open 会返回失败。
#### `AudioCaptureDevices::Count`（方法）

```cpp
static SizeType Count()
```

返回系统报告的录音设备数量（不逐个查询设备能力）。

- 返回：设备数量；没有录音设备或 winmm 不可用时为 0。
- 说明：该值与 `Enumerate().Count()` 可能不同：后者会剔除能力查询失败的设备。
#### `AudioLevel`（类型）

```cpp
struct AudioLevel {
```

一段交错 16 位 PCM 的电平统计结果。

- 说明：`Peak` 与 `Rms` 都归一化到满量程 32767，取值范围 0..1（负满幅 -32768 会被钳到 1）。`Dbfs` 由峰值换算：`20*log10(Peak)`；静音时钳到 -96， 因此该字段永远落在 [-96, 0]。
#### `AudioLevel::Peak`（字段）

```cpp
Float32 Peak = 0.0f
```

绝对峰值，0 = 静音，1 = 满量程。

#### `AudioLevel::Rms`（字段）

```cpp
Float32 Rms = 0.0f
```

均方根电平，0 = 静音，1 = 满量程。

#### `AudioLevel::Dbfs`（字段）

```cpp
Float32 Dbfs = -96.0f
```

峰值对应的 dBFS；`Peak <= 0` 时为 -96。

#### `AudioLevelMeter`（类型）

```cpp
class AudioLevelMeter final {
```

把交错 16 位 PCM 折算成 `AudioLevel`，并提供可选的指数平滑。

- 说明：分析函数本身无状态、不分配内存（`AnalyzePerChannel` 的返回列表除外）， 可以在音频线程或界面线程调用。平滑状态是对象的成员，因此一个实例只应被 一个线程驱动；`Analyze` / `AnalyzePerChannel` 不受平滑影响。
#### `AudioLevelMeter::Analyze`（方法）

```cpp
AudioLevel Analyze(const Int16* samples, SizeType frameCount, UInt32 channels) const
```

分析交错 16 位 PCM：所有声道合并成一路峰值/RMS。

- 参数 `samples`：交错样本首地址；为 nullptr 时返回静音。
- 参数 `frameCount`：帧数（每帧包含 个样本）。
- 参数 `channels`：声道数；为 0 时返回静音。
- 返回：合并后的电平；无有效样本时 Peak=0、Rms=0、Dbfs=-96。
- 说明：输入不做对齐假设，按 `Int16` 逐样本读取。调用方需保证 `frameCount * channels` 个样本确实可读；本函数不做越界检查。
#### `AudioLevelMeter::AnalyzePerChannel`（方法）

```cpp
Collections::List<AudioLevel> AnalyzePerChannel(const Int16* samples, SizeType frameCount, UInt32 channels) const
```

分析交错 16 位 PCM：每个声道独立计算峰值/RMS。

- 参数 `samples`：交错样本首地址；为 nullptr 时返回全静音列表。
- 参数 `frameCount`：帧数（每帧包含 个样本）。
- 参数 `channels`：声道数；为 0 时返回空列表。
- 返回：长度恰为 的列表，第 i 项对应第 i 个声道； 没有样本时每一项都是 Peak=0、Rms=0、Dbfs=-96。
- 说明：返回列表按声道数分配一次，不在逐帧循环里扩容。调用方需保证 `frameCount * channels` 个样本确实可读。
#### `AudioLevelMeter::SetSmoothing`（方法）

```cpp
void SetSmoothing(Float32 alpha)
```

设置指数平滑系数。

- 参数 `alpha`：新值权重，合法区间 (0,1]；越大越跟随当前值。
- 说明：超出区间的值会被钳住：`alpha <= 0` 或 NaN 视为 1（等同不平滑）， `alpha > 1` 视为 1。默认值为 0.5。该设置只影响 `Smoothed`，不会改变 `Analyze` 的即时结果。
#### `AudioLevelMeter::Smoothed`（方法）

```cpp
AudioLevel Smoothed(const AudioLevel& current)
```

对当前电平做一次指数平滑，并保存结果供下一次调用使用。

- 参数 `current`：本次测量的即时电平（通常来自 Analyze）。
- 返回：平滑后的电平：`old*(1-alpha) + current*alpha`。
- 说明：首次调用以「全零」为旧值，因此结果等于 `current*alpha`。 `Dbfs` 不参与插值，而是由平滑后的 `Peak` 重新换算， 保证三个字段始终自洽。函数会改写内部状态，不能声明为 const， 也不要让多个线程同时调用同一个实例。
#### `AudioCaptureStats`（类型）

```cpp
struct AudioCaptureStats {
```

一个采集会话的累计统计快照。

- 说明：`Peak` 是整个会话出现过的最大峰值，`Rms` 是全部已采集样本的总体 均方根（不是各段 RMS 的平均）。两者都按满量程 32767 归一化。
#### `AudioCaptureStats::Frames`（字段）

```cpp
UInt64 Frames
```

已交付给调用方的总帧数（每帧含全部声道）。

#### `AudioCaptureStats::Buffers`（字段）

```cpp
UInt64 Buffers
```

已交付的非空缓冲数量。

#### `AudioCaptureStats::Overruns`（字段）

```cpp
UInt64 Overruns
```

溢出次数：零字节完成、重新入队失败或队列被填满的累计。

#### `AudioCaptureStats::Peak`（字段）

```cpp
Float32 Peak = 0.0f
```

会话内最大峰值，0..1。

#### `AudioCaptureStats::Rms`（字段）

```cpp
Float32 Rms = 0.0f
```

会话总体 RMS，0..1。

#### `AudioCaptureStats::ToText`（方法）

```cpp
String ToText() const
```

生成便于日志输出的单行文本。

- 返回：形如 `Frames=48000 Buffers=12 Overruns=0 Peak=0.8123 Rms=0.2045` 的字符串；格式化失败时返回空串。
- 说明：峰值与 RMS 固定保留 4 位小数；整数使用十进制无符号表示，不依赖区域设置。
#### `AudioCapture`（类型）

```cpp
class AudioCapture final {
```

基于 `waveIn*` 的 16 位交错 PCM 录音器。

- 说明：生命周期分三段：`Open` 分配并提交固定数量的缓冲， `Start` 让驱动开始录音，`Read` 取走已完成的数据并 重新入队。对象持有 Win32 句柄，因此禁止拷贝；析构会自动 Stop、Reset、 UnprepareHeader 并 Close。 线程约束：`Open`/`Start`/`Stop`/`Read` 必须由同一个控制线程 串行调用；驱动回调线程只执行 `SetEvent`，不会分配内存或加锁。
#### `AudioCapture::AudioCapture`（方法）

```cpp
AudioCapture() noexcept
```

构造一个未打开、未运行的采集器。

#### `AudioCapture::AudioCapture`（方法）

```cpp
AudioCapture(const AudioCapture&)
```

构造 `AudioCapture`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const AudioCapture&`。
#### `AudioCapture::operator`（方法）

```cpp
AudioCapture& operator=(const AudioCapture&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const AudioCapture&`。
- 返回：操作结果。
#### `AudioCapture::~AudioCapture`（方法）

```cpp
~AudioCapture() noexcept
```

停止并关闭采集器；未打开时为空操作。

- 说明：会先 waveInStop/Reset，再对每个已准备缓冲 UnprepareHeader，最后 waveInClose 并关闭事件句柄。不抛异常，所有错误码都被忽略。
#### `AudioCapture::Open`（方法）

```cpp
bool Open(UInt32 deviceIndex, UInt32 sampleRate, UInt32 channels, UInt32 bufferMs, String& error)
```

打开指定录音设备并准备好固定数量的采集缓冲。

- 参数 `deviceIndex`：来自 `AudioCaptureDevices::Enumerate` 的 `Index`； `WAVE_MAPPER`（0xFFFFFFFF）表示让系统选择默认设备。
- 参数 `sampleRate`：期望采样率（Hz），必须大于 0。
- 参数 `channels`：期望声道数，必须大于 0 且能让 blockAlign 放进 UInt16。
- 参数 `bufferMs`：单块缓冲的时长（毫秒）；0 表示使用 100ms，超过 10000ms 会被钳到 10000ms。
- 参数 `error`：失败时写入原因（含 winmm 错误码文本）；成功时清空。
- 返回：设备接受该格式且缓冲全部准备成功时返回 true，否则返回 false。
- 说明：设备是否真正支持 / 完全由 `waveInOpen` 判定，本函数不做能力猜测。若对象已打开，会先按 析构流程关闭旧会话再重开。成功打开后累计统计（Frames/Buffers/Overruns/ Peak/Rms）归零。会同步创建 4 个缓冲并全部 AddBuffer，但不开始录音。
#### `AudioCapture::Start`（方法）

```cpp
bool Start(String& error)
```

让驱动开始（或在 Stop 之后恢复）录音。

- 参数 `error`：失败时写入原因；成功时清空。
- 返回：已打开且 waveInStart 成功时返回 true；重复 Start 返回 false。
- 说明：Start 会先把 Stop/Reset 归还的缓冲重新入队，然后再调用 `waveInStart`。 重复调用不会隐式成功，便于调用方发现状态机错误。该函数不阻塞。
#### `AudioCapture::Read`（方法）

```cpp
bool Read(Collections::List<Int16>& out, Int32 timeoutMs, String& error)
```

等待并取走已完成缓冲中的 PCM，追加到 末尾。

- 参数 `out`：输出列表；数据以交错 16 位小端样本追加，不清空原有内容。
- 参数 `timeoutMs`：最长等待毫秒数；负数表示无限等待。0 表示只检查当前已完成的缓冲。
- 参数 `error`：失败时写入原因；成功时清空。
- 返回：至少取到一段非空数据时返回 true；超时或未运行时返回 false。
- 说明：一次调用会排空所有已完成的缓冲，并把它们重新 AddBuffer。返回 true 时 至少增长了 1 个样本。超时会返回 false 且 非空（区别于「设备正常但没有声音」）。 Read 是唯一消费者：同一实例的 Read 不可并发，也不能与 Stop/析构并发。 队列被填满（4 个缓冲同时完成）说明消费过慢，计一次 Overruns。
#### `AudioCapture::Stop`（方法）

```cpp
void Stop() noexcept
```

停止录音并让驱动归还仍在队列中的缓冲。

- 说明：依次调用 `waveInStop` 与 `waveInReset`，把 `running` 置为 false；不关闭设备、不释放缓冲。再次 `Start` 会自动重新入队。 可重复调用；未打开或未运行时为空操作。不抛异常。
#### `AudioCapture::Stats`（方法）

```cpp
AudioCaptureStats Stats() const
```

返回当前会话的累计统计快照。

- 返回：Frames/Buffers/Overruns 为原子计数的即时值；Peak 为会话内全局峰值， Rms 为全部已分析样本的总体均方根。未采集到数据时 Peak=Rms=0。
- 说明：计数器使用原子变量，Peak/Rms 由短临界区保护，因此可以从监控线程调用； 但两者不是同一个原子快照，极端并发下 Frames 与 Peak 可能相差一两个缓冲。 统计在每次成功 Open 时归零。
#### `AudioCapture::CapturedFrames`（方法）

```cpp
UInt64 CapturedFrames() const noexcept
```

已累计交付给调用方的帧数（全部声道合计为 frameCount × channels）。

- 返回：自本次 Open 成功以来的总帧数。
#### `AudioCapture::DroppedBuffers`（方法）

```cpp
UInt64 DroppedBuffers() const noexcept
```

已累计丢弃的缓冲数量。

- 返回：零字节完成、重新入队失败与队列填满三类事件的总和。
#### `AudioCapture::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

设备是否已经成功打开。

- 返回：Open 成功且尚未析构时返回 true。
#### `AudioCapture::IsRunning`（方法）

```cpp
bool IsRunning() const noexcept
```

采集是否正在运行。

- 返回：Start 成功且尚未 Stop 时返回 true。
## ASL/Media/AudioSamplePerfKernels.h

#### `AudioSamplePerfKernels`（类型）

```cpp
class AudioSamplePerfKernels final {
```

音频样本缩放与窗口内核。

#### `AudioSamplePerfKernels::AudioSamplePerfKernels`（方法）

```cpp
AudioSamplePerfKernels()
```

静态类，禁止实例化。

#### `AudioSamplePerfKernels::AudioSamplePerfKernelsPrefixSum`（方法）

```cpp
static void AudioSamplePerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
```

就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `dst`：输出前缀和数组。
- 返回：无。
#### `AudioSamplePerfKernels::AudioSamplePerfKernelsSlidingSum`（方法）

```cpp
static void AudioSamplePerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
#### `AudioSamplePerfKernels::AudioSamplePerfKernelsCountByte`（方法）

```cpp
static SizeType AudioSamplePerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
## ASL/Media/Media.h

#### `WaveFormat`（类型）

```cpp
struct WaveFormat {
```

类型 `WaveFormat`：职责与用法见下列公开成员。

#### `WaveFormat::FormatTag`（字段）

```cpp
UInt16 FormatTag
```

1 = PCM，3 = IEEE float，0xFFFE = EXTENSIBLE

#### `WaveFormat::Channels`（字段）

```cpp
UInt16 Channels
```

保存 `Channels` 的状态；类型与取值范围见声明。

#### `WaveFormat::SampleRate`（字段）

```cpp
UInt32 SampleRate
```

保存 `SampleRate` 的状态；类型与取值范围见声明。

#### `WaveFormat::ByteRate`（字段）

```cpp
UInt32 ByteRate
```

保存 `ByteRate` 的状态；类型与取值范围见声明。

#### `WaveFormat::BlockAlign`（字段）

```cpp
UInt16 BlockAlign
```

保存 `BlockAlign` 的状态；类型与取值范围见声明。

#### `WaveFormat::BitsPerSample`（字段）

```cpp
UInt16 BitsPerSample
```

保存 `BitsPerSample` 的状态；类型与取值范围见声明。

#### `WaveFormat::IsPcm`（方法）

```cpp
bool IsPcm() const noexcept
```

判断 `IsPcm` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `WaveFormat::IsFloat`（方法）

```cpp
bool IsFloat() const noexcept
```

判断 `IsFloat` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `WaveFormat::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断 `IsValid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `WaveFile`（类型）

```cpp
class WaveFile {
```

类型 `WaveFile`：职责与用法见下列公开成员。

#### `WaveFile::WaveFile`（方法）

```cpp
WaveFile() noexcept : decoded(false)
```

提供 `WaveFile` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WaveFile::Load`（方法）

```cpp
bool Load(const Byte* data, ASL::SizeType length)
```

由 RIFF/WAVE 字节流解析

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WaveFile::Load`（方法）

```cpp
bool Load(const String& path)
```

执行 `Load` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WaveFile::Format`（方法）

```cpp
const WaveFormat& Format() const noexcept
```

提供 `Format` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `WaveFile::Duration`（方法）

```cpp
Float64 Duration() const noexcept
```

时长（秒）

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `WaveFile::FrameCount`（方法）

```cpp
ASL::SizeType FrameCount() const noexcept
```

帧数（每帧含全部声道）

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `WaveFile::RawData`（方法）

```cpp
const Collections::List<Byte>& RawData() const noexcept
```

提供 `RawData` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WaveFile::Samples`（方法）

```cpp
const Collections::List<Int16>& Samples() const
```

解码成 16 位交错 PCM（8 位无符号 → 有符号、24/32 位取高 16 位、float 截断）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemSoundType`（类型）

```cpp
enum class SystemSoundType : UInt8 {
```

类型 `SystemSoundType`：职责与用法见下列公开成员。

#### `Beep`（枚举值）

```cpp
Beep = 0
```

枚举值 `Beep`。

#### `Asterisk`（枚举值）

```cpp
Asterisk = 1
```

枚举值 `Asterisk`。

#### `Exclamation`（枚举值）

```cpp
Exclamation = 2
```

枚举值 `Exclamation`。

#### `Hand`（枚举值）

```cpp
Hand = 3
```

枚举值 `Hand`。

#### `Question`（枚举值）

```cpp
Question = 4
```

枚举值 `Question`。

#### `SystemSounds`（类型）

```cpp
class SystemSounds {
```

类型 `SystemSounds`：职责与用法见下列公开成员。

#### `SystemSounds::Beep`（方法）

```cpp
static void Beep() noexcept
```

提供 `Beep` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemSounds::Asterisk`（方法）

```cpp
static void Asterisk() noexcept
```

提供 `Asterisk` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemSounds::Exclamation`（方法）

```cpp
static void Exclamation() noexcept
```

提供 `Exclamation` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemSounds::Hand`（方法）

```cpp
static void Hand() noexcept
```

提供 `Hand` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemSounds::Question`（方法）

```cpp
static void Question() noexcept
```

提供 `Question` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemSounds::Play`（方法）

```cpp
static void Play(SystemSoundType type) noexcept
```

提供 `Play` 相关的功能；具体语义见实现。

- 参数 `type`：类型标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SoundPlayer`（类型）

```cpp
class SoundPlayer {
```

类型 `SoundPlayer`：职责与用法见下列公开成员。

#### `SoundPlayer::SoundPlayer`（方法）

```cpp
SoundPlayer() noexcept : loadCompleted(false) , loadedOk(false)
```

提供 `SoundPlayer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SoundPlayer::SoundPlayer`（方法）

```cpp
explicit SoundPlayer(const String& path) : soundLocation(path) , loadCompleted(false) , loadedOk(false)
```

提供 `SoundPlayer` 相关的功能；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SoundPlayer::SoundPlayer`（方法）

```cpp
explicit SoundPlayer(const Collections::List<Byte>& wavBytes) : memoryWav(wavBytes) , loadCompleted(false) , loadedOk(false)
```

由内存里的 WAV 字节构造（对应 SoundPlayer(Stream)）

- 参数 `wavBytes`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SoundPlayer::SoundLocation`（方法）

```cpp
const String& SoundLocation() const noexcept
```

提供 `SoundLocation` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SoundPlayer::SetSoundLocation`（方法）

```cpp
void SetSoundLocation(const String& path)
```

设置 `SetSoundLocation` 对应的值；校验与副作用见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SoundPlayer::SetStream`（方法）

```cpp
void SetStream(const Collections::List<Byte>& wavBytes)
```

对应 SoundPlayer.Stream

- 参数 `wavBytes`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SoundPlayer::HasStream`（方法）

```cpp
bool HasStream() const noexcept
```

判断当前对象是否具有 `HasStream` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SoundPlayer::Load`（方法）

```cpp
void Load()
```

对应 SoundPlayer.Load：真正解析 WAV，失败时 IsLoadCompleted 为 false

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SoundPlayer::LoadAsync`（方法）

```cpp
void LoadAsync()
```

执行 `LoadAsync` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SoundPlayer::IsLoadCompleted`（方法）

```cpp
bool IsLoadCompleted() const noexcept
```

判断 `IsLoadCompleted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SoundPlayer::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

解析是否成功（.NET 里 Load 失败会抛异常，这里用返回值 + 该属性）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SoundPlayer::Format`（方法）

```cpp
const WaveFormat& Format() const noexcept
```

提供 `Format` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `SoundPlayer::Wave`（方法）

```cpp
const WaveFile& Wave() const noexcept
```

提供 `Wave` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SoundPlayer::Play`（方法）

```cpp
bool Play() const
```

提供 `Play` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SoundPlayer::PlaySync`（方法）

```cpp
bool PlaySync() const
```

提供 `PlaySync` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SoundPlayer::Stop`（方法）

```cpp
static void Stop() noexcept
```

提供 `Stop` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Media/WaveResampler.h

#### `ResampleQuality`（类型）

```cpp
enum class ResampleQuality : UInt8 {
```

重采样插值质量。`Nearest` 最快但混叠最重；`Linear` 为默认折中； `Cubic` 用 Catmull-Rom 四点核，通带更平但会在阶跃处过冲（可能超过 ±1）。

#### `Nearest`（枚举值）

```cpp
Nearest = 0
```

最近邻：取距离源坐标最近的整点样本，无插值、无滤波。

#### `Linear`（枚举值）

```cpp
Linear = 1
```

线性插值：两点加权，单调不外扩，但高频衰减明显。

#### `Cubic`（枚举值）

```cpp
Cubic = 2
```

Catmull-Rom 三次插值：四点核，可能过冲（输出可超出 [-1,1]）。

#### `WaveResampler`（类型）

```cpp
class WaveResampler final {
```

单声道 Float32 重采样。ratio = 目标采样率 / 源采样率： ratio 小于 1 为降采样，大于 1 为升采样，等于 1 为原样复制。 输出长度恒为 `floor(inputCount * ratio)`，与 ratio 是否为整数无关。

- 说明：降采样（ratio 小于 1）时 `Linear` / `Cubic` 会先对源做一次盒式低通， 窗口长度为 `ceil(1/ratio)`，用于压掉超出目标奈奎斯特频率的分量；这是 一阶矩形窗近似，旁瓣大、阻带衰减差，只保证"不出现严重的整体混叠"， 不保证专业指标。`Nearest` 故意不做滤波（保持它"最便宜"的语义）。 升采样时三种质量都不滤波（不会有混叠，只有镜像，而镜像由插值核自身抑制）。
#### `WaveResampler::Resample`（方法）

```cpp
static Collections::List<Float32> Resample(const Float32* input, SizeType inputCount, double ratio, ResampleQuality quality)
```

单声道 Float32 重采样；输出长度 = `floor(inputCount * ratio)`。

- 参数 `input`：源样本首地址；为 nullptr 或 inputCount 为 0 时返回空列表。
- 参数 `inputCount`：源样本个数（单声道，即帧数）。
- 参数 `ratio`：目标采样率 / 源采样率，必须大于 0；非正或 NaN 时返回空列表。
- 参数 `quality`：插值核；降采样时 Linear/Cubic 会先做盒式低通。
- 返回：长度为 `floor(inputCount * ratio)` 的新列表；该值小于 1 时返回空列表。
- 说明：第 i 个输出样本对应源坐标 `i / ratio`，首样本对齐源首样本，尾样本可能不覆盖 最后一个源样本（这是"先定长度再取点"的必然结果，不额外补齐）。 三次插值可能过冲，输出不做 [-1,1] 夹取，交由后续 PcmConverter 负责饱和。
#### `WaveResampler::SampleLinear`（方法）

```cpp
static Float32 SampleLinear(const Float32* input, SizeType inputCount, double position) noexcept
```

线性插值取单点：position 为源样本坐标（可为小数），越界按端点钳制。

- 参数 `input`：源样本首地址；nullptr 或 inputCount 为 0 时返回 0。
- 参数 `inputCount`：源样本个数。
- 参数 `position`：源坐标；小于 0 钳到 0，大于 inputCount-1 钳到末尾。
- 返回：插值结果；单样本输入时恒返回该样本。
- 说明：position 为 NaN 时按 0 处理（不返回 NaN）。插值结果不会超出两端样本的范围。
#### `WaveResampler::SampleCubic`（方法）

```cpp
static Float32 SampleCubic(const Float32* input, SizeType inputCount, double position) noexcept
```

Catmull-Rom 四次点插值（p[-1], p[0], p[1], p[2]），越界下标按端点复制。

- 参数 `input`：源样本首地址；nullptr 或 inputCount 为 0 时返回 0。
- 参数 `inputCount`：源样本个数；少于 3 个时退化为线性插值。
- 参数 `position`：源坐标；越界钳到 [0, inputCount-1]。
- 返回：插值结果。可能超出相邻样本的范围（阶跃处过冲），不在此处夹取。
- 说明：核函数为 (1/2)(2p1 + (-p0+p2)t + (2p0-5p1+4p2-p3)t^2 + (-p0+3p1-3p2+p3)t^3)， 一阶连续、二阶不连续，故极值附近会有约 6% 的过冲；用于音频可接受， 但若下游假定 |x| 小于等于 1，必须先饱和。
#### `ChannelConverter`（类型）

```cpp
class ChannelConverter final {
```

交错 Float32 PCM 的声道数转换。只做"按位置搬运 / 等权相加"，不做 任何声道语义解释（不区分左右、不做 Dolby 矩阵、不含 HRTF）。

- 说明：规则表（source 为源声道数，target 为目标声道数）： source == target：原样复制； target == 1：取前两个声道的平均值（source 为 1 时直接复制）； target == 2：source 为 1 时两声道都复制该样本，否则取前两个声道； target 大于 2：source 为 1 时该样本填满所有声道（同 UpmixFromMono）， 否则只有前两个声道有值，第 3 声道起置 0（不臆造环绕声内容）。 源声道数大于 2 时只读取前两个声道，其余声道被丢弃 —— 这是刻意的简化， 避免把中置/环绕无条件混进左右声道。需要"全声道等权混音"请用 DownmixToMono。
#### `ChannelConverter::Convert`（方法）

```cpp
static Collections::List<Float32> Convert(const Float32* interleaved, SizeType frameCount, UInt32 sourceChannels, UInt32 targetChannels)
```

交错 PCM 声道数转换；输出帧数等于输入帧数。

- 参数 `interleaved`：交错样本首地址；nullptr 或 frameCount 为 0 时返回空列表。
- 参数 `frameCount`：帧数（每帧含 sourceChannels 个样本）。
- 参数 `sourceChannels`：源声道数，必须大于 0。
- 参数 `targetChannels`：目标声道数，必须大于 0。
- 返回：长度为 `frameCount * targetChannels` 的新列表；任一参数非法时为空。
- 说明：不做归一化：mono→stereo 复制后总功率上升 3 dB，stereo→mono 平均后下降 3 dB。
#### `ChannelConverter::DownmixToMono`（方法）

```cpp
static Collections::List<Float32> DownmixToMono(const Float32* interleaved, SizeType frameCount, UInt32 channels)
```

交错 Float32 混音成单声道：对每帧的全部声道等权平均。

- 参数 `interleaved`：交错样本首地址；nullptr 或 frameCount 为 0 时返回空列表。
- 参数 `frameCount`：帧数。
- 参数 `channels`：声道数，必须大于 0；为 1 时等价于复制。
- 返回：长度为 `frameCount` 的新列表。
- 说明：与 Convert(target=1) 的差别：这里对全部声道等权平均（含 LFE、含环绕）， Convert 只取前两个声道。全幅多声道叠加可能超过 ±1，此处不做夹取。
#### `ChannelConverter::UpmixFromMono`（方法）

```cpp
static Collections::List<Float32> UpmixFromMono(const Float32* mono, SizeType frameCount, UInt32 targetChannels)
```

单声道扩展成 targetChannels 路交错：同一帧的所有声道取相同样本。

- 参数 `mono`：单声道样本首地址；nullptr 或 frameCount 为 0 时返回空列表。
- 参数 `frameCount`：帧数。
- 参数 `targetChannels`：目标声道数，必须大于 0。
- 返回：长度为 `frameCount * targetChannels` 的新列表。
- 说明：纯复制，不做衰减：把单声道铺到 N 路后总能量是 N 倍，播放端需自己降增益。
#### `PcmConverter`（类型）

```cpp
class PcmConverter final {
```

定点 PCM 与 Float32 [-1,1] 之间的逐样本互转。全部为小端字节序， 手工拼字节而不依赖宿主字节序，因此在大小端平台上行为一致。

- 说明：满幅口径：16 位除以 32768（不是 32767），24 位除以 8388608。好处是负满幅 -32768 / -8388608 精确等于 -1.0，且 16 位往返严格无损；代价是 +1.0 不可达， 正向最大值为 32767/32768 = 0.99997（24 位为 0.99999988）。 反向转换统一"四舍五入 + 饱和"：超出 [-1,1] 的输入先夹取，因此上位机 传来的 Float32 即使越界也不会回绕成反相噪声。
#### `PcmConverter::FromInt16`（方法）

```cpp
static Collections::List<Float32> FromInt16(const Int16* samples, SizeType count)
```

16 位小端交错样本转 Float32 [-1,1]，除以 32768。

- 参数 `samples`：16 位样本首地址；nullptr 或 count 为 0 时返回空列表。
- 参数 `count`：样本个数（含全部声道，即 frameCount * channels）。
- 返回：长度等于 count 的新列表；-32768 映射为 -1.0，32767 映射为 0.99997。
- 说明：转换是精确的（除以 2 的幂只是改指数），不引入舍入误差。
#### `PcmConverter::ToInt16`（方法）

```cpp
static Collections::List<Int16> ToInt16(const Float32* samples, SizeType count)
```

Float32 转 16 位小端，四舍五入并夹到 [-32768, 32767]。

- 参数 `samples`：Float32 样本首地址；nullptr 或 count 为 0 时返回空列表。
- 参数 `count`：样本个数。
- 返回：长度等于 count 的新列表；NaN 输出 0，越界输入饱和而非回绕。
- 说明：与 FromInt16 互逆：16 位整数往返后逐样本完全相等。
#### `PcmConverter::FromInt24`（方法）

```cpp
static Collections::List<Float32> FromInt24(const UInt8* bytes, SizeType byteCount)
```

24 位小端字节流转 Float32，按 2^23 归一化。

- 参数 `bytes`：字节流首地址；nullptr 或 byteCount 小于 3 时返回空列表。
- 参数 `byteCount`：字节数；不是 3 的倍数时末尾不足一个样本的字节被忽略。
- 返回：样本个数为 `byteCount / 3` 的新列表。
- 说明：符号扩展后除以 8388608：0x800000 → -1.0，0x7FFFFF → 0.99999988。
#### `PcmConverter::ToInt24`（方法）

```cpp
static Collections::List<UInt8> ToInt24(const Float32* samples, SizeType count)
```

Float32 转 24 位小端，四舍五入并夹到 [-8388608, 8388607]。

- 参数 `samples`：Float32 样本首地址；nullptr 或 count 为 0 时返回空列表。
- 参数 `count`：样本个数。
- 返回：长度为 `count * 3` 的字节流。
- 说明：输入 +1.0 无法用 24 位有符号数表示（最大 0.99999988），会被饱和到 0x7FFFFF， 因此往返误差在正满幅处为 1 LSB（约 1.19e-7）；其余样本往返误差不超过半个 LSB。
#### `WaveFormatConverter`（类型）

```cpp
class WaveFormatConverter final {
```

以 16 位交错 PCM 为公共交换格式的整体格式转换（采样率 + 声道数一次完成）。 内部流水线：Int16 → Float32 → 声道转换 → 逐声道重采样 → 重新交错 → Int16。

- 说明：顺序固定为"先声道后采样率"，理由与后果： 先降混/扩声可以只对目标声道数做重采样，计算量从 `frameCount * sourceChannels * 核长度` 降到 `frameCount * targetChannels * 核长度`，多声道源收益明显； 降混与线性插值都是线性算子，理论上可交换，所以两条路径的数值结果相同； 只有中间结果被 Int16 夹取时才会出现差异 —— 本流水线全程用 Float32 中间量， 只在最后夹一次，因此差别可忽略； 反过来先重采样再降混会先产生更多中间样本（升采样时尤其浪费），故不采用。 其余近似性（盒式低通、线性/三次插值、+1.0 饱和）与 WaveResampler / PcmConverter 完全一致，见各自的类注释。
#### `WaveFormatConverter::Convert`（方法）

```cpp
static Collections::List<Int16> Convert(const Int16* interleaved, SizeType frameCount, const WaveFormat& source, const WaveFormat& target, ResampleQuality quality = ResampleQuality::Linear)
```

一次完成采样率与声道数转换，输入输出均为 16 位交错 PCM。

- 参数 `interleaved`：源交错样本首地址；nullptr 或 frameCount 为 0 时返回空列表。
- 参数 `frameCount`：源帧数（每帧含 source.Channels 个样本）。
- 参数 `source`：源格式，只用 Channels 与 SampleRate（用 IsValid 校验）；
- 参数 `target`：目标格式，只用 Channels 与 SampleRate；
- 参数 `quality`：重采样质量，默认线性插值。
- 返回：目标格式的交错 Int16 样本，帧数为 `floor(frameCount * target.SampleRate / source.SampleRate)`； 采样率相同时帧数不变。任一格式非法时返回空列表。
- 说明：位深不在本函数职责内（输入输出都是 16 位）；若 target.BitsPerSample 不是 16， 该字段被忽略 —— 需要 24/32 位请配合 PcmConverter 使用。 输出帧数由整数运算与 floor 决定，不与输入帧数做任何取整补偿，因此 分多段连续转换时每段会各丢不足 1 帧（总长可能比整段转换少几帧）。
#### `WaveFormatConverter::ConvertSampleRate`（方法）

```cpp
static Collections::List<Int16> ConvertSampleRate(const Int16* interleaved, SizeType frameCount, UInt32 channels, UInt32 sourceRate, UInt32 targetRate, ResampleQuality quality = ResampleQuality::Linear)
```

只改采样率，保持交错布局与声道数不变。

- 参数 `interleaved`：源交错样本首地址；nullptr 或 frameCount 为 0 时返回空列表。
- 参数 `frameCount`：源帧数。
- 参数 `channels`：声道数，必须大于 0。
- 参数 `sourceRate`：源采样率（Hz），必须大于 0。
- 参数 `targetRate`：目标采样率（Hz），必须大于 0。
- 参数 `quality`：重采样质量，默认线性插值。
- 返回：帧数为 `floor(frameCount * targetRate / sourceRate)` 的交错 Int16 样本。
- 说明：内部用一个只填 Channels / SampleRate / BitsPerSample 的最小 WaveFormat （FormatTag 置 1 表示 PCM，ByteRate / BlockAlign 留 0）转调 Convert。 逐声道独立重采样，声道间相位一致（同一 position 序列），不会破坏立体声成像。
## ASL/Media/WaveWriter.h

#### `WaveWriter`（类型）

```cpp
class WaveWriter final {
```

把 16 位交错样本写成 RIFF/WAVE 字节流。

- 说明：输入统一用 Int16（与 `WaveFile::Samples()` 的输出一致），写出时按目标 格式量化。内部保留原始字节直到 `ToBytes`/`Save`，因此可以多次 追加、一次成文，避免"先写头再回填"在网络流上无法 seek 的问题。
#### `WaveWriter::WaveWriter`（方法）

```cpp
explicit WaveWriter(UInt16 channelCount = 1, UInt32 rate = 44100, UInt16 bits = 16, bool isFloat = false) noexcept : channels_(channelCount) , sampleRate_(rate) , bitsPerSample_(bits) , floating_(isFloat) , sampleCount_(0)
```

构造 WAV 写入器。

- 参数 `channelCount`：声道数，1~65535。
- 参数 `rate`：采样率，必须大于 0。
- 参数 `bits`：每样本位数；PCM 支持 8/16/24/32，float 支持 32/64。
- 参数 `isFloat`：是否写 IEEE float 格式。
#### `WaveWriter::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断当前格式是否可用。

- 返回：声道数、采样率与位深均合法时返回 true。
#### `WaveWriter::Write`（方法）

```cpp
bool Write(const Int16* samples, SizeType count, String& error)
```

追加一段交错样本。

- 参数 `samples`：样本数组，按帧交错（L R L R ...）。
- 参数 `count`：样本值个数，必须是声道数的整数倍。
- 参数 `error`：失败原因；成功时清空。
- 返回：成功返回 true。
- 说明：拒绝非整帧输入：WAV 的 data 块以帧为单位，半帧数据既无法计算时长， 也会让下游解码器把下一帧的两个声道错位。
#### `WaveWriter::SampleCount`（方法）

```cpp
SizeType SampleCount() const noexcept
```

已写入的样本值个数。

- 返回：交错样本数，等于帧数乘声道数。
#### `WaveWriter::FrameCount`（方法）

```cpp
SizeType FrameCount() const noexcept
```

已写入的帧数。

- 返回：完整帧数。
#### `WaveWriter::DataBytes`（方法）

```cpp
UInt32 DataBytes() const noexcept
```

当前 data 块的字节数。

- 返回：未计填充字节的原始数据长度。
#### `WaveWriter::ToBytes`（方法）

```cpp
Collections::List<Byte> ToBytes() const
```

生成完整的 WAVE 字节流。

- 返回：包含 RIFF 头、fmt 块、data 块与必要填充的字节序列。
- 说明：RIFF 长度包含末尾的 1 字节填充（若有），因为填充是 RIFF 块的一部分； 但 data 块的 LENGTH 不包含填充，这是 WAV 规范最容易写反的一处。
#### `WaveWriter::Save`（方法）

```cpp
bool Save(const String& path, String& error) const
```

把完整 WAVE 流写到文件。

- 参数 `path`：目标路径。
- 参数 `error`：失败原因；成功时清空。
- 返回：成功返回 true。
- 说明：写失败时不留下半截文件：内容先在内存完整生成，再一次性落盘。
#### `WaveWriter::Clear`（方法）

```cpp
void Clear() noexcept
```

清空已写入的样本，保留格式。
