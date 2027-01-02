#pragma once

// ============================================================================
//  ASL/IO/Stream.h
//  字节流抽象与内存流 / 文件流
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. Stream 是抽象基类，语义与 .NET 的 Stream 一致：
//     Read / Write 返回"实际处理的字节数"，0 表示到达末尾；
//     失败用 -1（Int64）返回，避免为了错误码再开一套接口。
//  2. Position / Length / Seek 只在 CanSeek 为真时有意义，
//     不支持的流会明确返回 false。
//  3. MemoryStream 直接架在 Collections::List<Byte> 上：
//     写入时按 2 倍增长，读取时可以取到内部 Span，零拷贝。
//  4. FileStream 使用 C 标准库的 FILE*：在 Windows 上经 _wfopen 打开，
//     所以中文路径同样安全。
//  5. SeekOrigin 与 .NET 一致（Begin / Current / End）；Seek(Int64, int) 保留
//     以兼容 C 库的 SEEK_* 宏，两个重载在所有派生流上都可见。
//  6. MemoryStream 补齐 Capacity / TryGetBuffer / WriteTo / GetBuffer 以及
//     writable / publiclyVisible / 关闭状态语义；Stream::Null() 对应 Stream.Null。
// ============================================================================

#include "../Collections/Span.h"
#include "../Collections/List.h"
#include "../Collections/ArraySegment.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "Path.h"

#include <cstdio>
#include <cstring>

namespace ASL::IO
{
    /// <summary>流操作结果的约定值</summary>
    inline constexpr Int64 StreamError = -1;
    /// <summary>
    /// 读取或定位到达末尾的返回值：<c>Read</c> 返回它表示"本轮没有可读字节"，
    /// <c>Seek</c> 不会返回它（末尾是合法位置 0）。
    /// </summary>
    inline constexpr Int64 StreamEnd = 0;

    /// <summary>对应 System.IO.SeekOrigin：定位基准点。</summary>
    enum class SeekOrigin : Int32
    {
        /// <summary>枚举值 <c>Begin</c>。</summary>
        Begin = 0,
        /// <summary>枚举值 <c>Current</c>。</summary>
        Current = 1,
        /// <summary>枚举值 <c>End</c>。</summary>
        End = 2
    };

    /// <summary>把 SeekOrigin 映射为 C 标准库的 SEEK_* 常量。</summary>
    /// <param name="origin">定位基准点。</param>
    /// <returns>SEEK_SET / SEEK_CUR / SEEK_END；未知值按 SEEK_SET 处理。</returns>
    [[nodiscard]] inline int ToNativeSeekOrigin(SeekOrigin origin) noexcept
    {
        switch (origin)
        {
        case SeekOrigin::Current:
            return SEEK_CUR;
        case SeekOrigin::End:
            return SEEK_END;
        default:
            return SEEK_SET;
        }
    }

    // ========================================================================
    //  Stream
    // ========================================================================
    /// <summary>类型 <c>Stream</c>：职责与用法见下列公开成员。</summary>
    class Stream
    {
    public:
        /// <summary>
        /// 虚析构：保证通过 <c>Stream&amp;</c> 删除派生流时能正确释放底层资源。
        /// 析构本身不负责刷新缓冲，需要落盘的调用方应先显式 <c>Flush</c>。
        /// </summary>
        virtual ~Stream() = default;

        /// <summary>对应 Stream.Null：一个丢弃写入、读取立即返回 0 的共享空流。</summary>
        /// <returns>进程内唯一的空流实例。</returns>
        /// <remarks>返回静态对象，禁止删除；多线程共享同一实例是安全的（无状态）。</remarks>
        [[nodiscard]] static Stream& Null() noexcept;

        /// <summary>
        /// 查询流是否支持读取。调用 <c>Read</c> 前应据此判断，否则只写流会返回 StreamError。
        /// </summary>
        /// <returns>可读时返回 true；只写流、已关闭的流返回 false。</returns>
        [[nodiscard]] virtual bool CanRead() const noexcept = 0;
        /// <summary>
        /// 查询流是否支持写入。对只读流（例如以只读方式打开的文件）返回 false，
        /// 此时 <c>Write</c> 应返回 StreamError 而非部分写入。
        /// </summary>
        /// <returns>可写时返回 true。</returns>
        [[nodiscard]] virtual bool CanWrite() const noexcept = 0;
        /// <summary>
        /// 查询流是否支持定位。为 false 时 <c>Position</c> / <c>Length</c> / <c>Seek</c>
        /// 的结果没有意义（通常返回 StreamError）。
        /// </summary>
        /// <returns>可定位时返回 true。</returns>
        [[nodiscard]] virtual bool CanSeek() const noexcept = 0;

        /// <summary>当前位置；不可定位时返回 -1</summary>
        /// <returns>从流起点算起的字节偏移；不可定位、已关闭或底层查询失败时返回 StreamError。</returns>
        /// <remarks>对 <c>MemoryStream</c> 这是本类维护的独立游标，与内部缓冲长度无关。</remarks>
        [[nodiscard]] virtual Int64 Position() const = 0;
        /// <summary>
        /// 直接把读写下标搬到指定绝对位置，语义等同 <c>Seek(position, SeekOrigin::Begin)</c>。
        /// </summary>
        /// <param name="position">目标绝对偏移，单位为字节，必须为非负值。</param>
        /// <returns>定位成功返回 true；位置为负、流不可定位或已关闭时返回 false。</returns>
        /// <remarks>
        /// 定位到末尾之后是允许的：<c>MemoryStream</c> 会立刻零填充扩展内部缓冲，
        /// <c>FileStream</c> 则等到真正写入时才延伸文件。两种实现都不会因为定位越界而截断已有数据。
        /// </remarks>
        [[nodiscard]] virtual bool SetPosition(Int64 position) = 0;

        /// <summary>总长度；不可知时返回 -1</summary>
        /// <returns>流的字节总长度；不可定位或已关闭时返回 StreamError。</returns>
        /// <remarks>与 <c>Position</c> 不同，本调用不应改变读写下标（实现内部会自行复位）。</remarks>
        [[nodiscard]] virtual Int64 Length() const = 0;

        /// <summary>读取最多 capacity 字节；返回实际读取数，0 表示末尾，-1 表示出错</summary>
        /// <param name="buffer">接收数据的目标缓冲，必须能容纳 <paramref name="capacity"/> 字节；不可为空（长度大于 0 时）。</param>
        /// <param name="capacity">本次最多读取的字节数；传 0 时直接返回 0，不触碰缓冲。</param>
        /// <returns>
        /// 大于 0 表示实际读到的字节数（可能小于 <paramref name="capacity"/>，属正常情况）；
        /// <c>StreamEnd</c> 表示已到达末尾；<c>StreamError</c> 表示流不可读、已关闭或底层读失败。
        /// </returns>
        /// <remarks>单次调用不保证读满，需要定长数据请用 <c>ReadExactly</c>。</remarks>
        [[nodiscard]] virtual Int64 Read(void* buffer, SizeType capacity) = 0;

        /// <summary>写入 length 字节；返回实际写入数或 -1</summary>
        /// <param name="buffer">待写数据；<paramref name="length"/> 为 0 时可为空指针。</param>
        /// <param name="length">要写入的字节数，0 表示空写（实现应视为成功）。</param>
        /// <returns>实际写入的字节数；流不可写、已关闭或底层写失败时返回 <c>StreamError</c>。</returns>
        /// <remarks>返回值小于 <paramref name="length"/> 时表示只写入了部分数据，调用方需自行续写。</remarks>
        [[nodiscard]] virtual Int64 Write(const void* buffer, SizeType length) = 0;

        /// <summary>
        /// 把用户态缓冲刷到底层设备。<c>MemoryStream</c> 无需落盘，只校验流仍打开。
        /// </summary>
        /// <returns>刷新成功返回 true；流已关闭或底层 <c>fflush</c> 失败时返回 false。</returns>
        /// <remarks>只保证到达操作系统，不保证到达磁盘介质（未调用 fsync 等同步接口）。</remarks>
        virtual bool Flush() = 0;

        /// <summary>相对于当前位置移动；返回新的绝对位置（-1 表示失败）</summary>
        /// <param name="offset">相对 <paramref name="origin"/> 的字节偏移，可为负；结果位置不得为负。</param>
        /// <param name="origin">定位基准：C 标准库的 <c>SEEK_SET</c> / <c>SEEK_CUR</c> / <c>SEEK_END</c>；其他值视为失败。</param>
        /// <returns>定位后的绝对偏移；参数非法、不可定位、已关闭或底层定位失败时返回 <c>StreamError</c>。</returns>
        /// <remarks>
        /// 保留 <c>int</c> 形参是为了直接接受 <c>SEEK_*</c> 宏；类型安全版本见
        /// <c>Seek(Int64, SeekOrigin)</c>。定位到末尾之后的语义与 <c>SetPosition</c> 一致。
        /// </remarks>
        virtual Int64 Seek(Int64 offset, int origin) = 0;

        // --------------------------------------------------------------------
        // 便捷操作（基于上面的原语实现）
        // --------------------------------------------------------------------
        /// <summary>
        /// 按可写视图读取，等价于 <c>Read(destination.Data(), destination.Count())</c>，
        /// 免去手工传长度的重载包装。
        /// </summary>
        /// <param name="destination">接收数据的可写视图；空视图会得到 0 且不读任何字节。</param>
        /// <returns>实际读取的字节数；末尾为 <c>StreamEnd</c>，出错为 <c>StreamError</c>。</returns>
        [[nodiscard]] Int64 Read(Collections::Span<Byte> destination)
        {
            return Read(destination.Data(), destination.Count());
        }

        /// <summary>按只读视图写入，等价于 <c>Write(source.Data(), source.Count())</c>。</summary>
        /// <param name="source">待写数据的只读视图；空视图会得到 0 且不写任何字节。</param>
        /// <returns>实际写入的字节数；出错为 <c>StreamError</c>。</returns>
        [[nodiscard]] Int64 Write(Collections::Span<const Byte> source)
        {
            return Write(source.Data(), source.Count());
        }

        /// <summary>读一个字节；末尾或出错返回 -1</summary>
        /// <returns>读到的字节值（0~255）；到达末尾或流不可读时返回 -1。</returns>
        /// <remarks>无法区分"末尾"与"出错"；需要区分时改用 <c>Read</c> 检查返回值。</remarks>
        [[nodiscard]] int ReadByte()
        {
            Byte value = 0;
            Int64 read = Read(&value, 1);
            return read == 1 ? static_cast<int>(value) : -1;
        }

        /// <summary>写入单个字节，是逐字节构造输出（如二进制头、分隔符）的便捷入口。</summary>
        /// <param name="value">要写入的字节；高位被忽略，只写 1 字节。</param>
        /// <returns>恰好写入 1 字节时返回 true；流不可写、已关闭或写失败时返回 false。</returns>
        bool WriteByte(Byte value)
        {
            return Write(&value, 1) == 1;
        }

        /// <summary>读满 length 字节；返回实际读取数（不足说明到达末尾或出错）</summary>
        /// <param name="buffer">接收缓冲，必须能容纳 <paramref name="length"/> 字节。</param>
        /// <param name="length">期望读取的字节数；0 时立即返回 0。</param>
        /// <returns>实际读到的字节数，等于 <paramref name="length"/> 表示读满；否则说明中途到达末尾或出错。</returns>
        /// <remarks>
        /// 内部循环直到读满或某次 <c>Read</c> 返回非正值，因此能应对"单次只返回一部分"的流；
        /// 不抛异常，调用方需自行比较返回值与期望值。
        /// </remarks>
        Int64 ReadExactly(void* buffer, SizeType length)
        {
            Byte* cursor = static_cast<Byte*>(buffer);
            SizeType remaining = length;
            while (remaining > 0)
            {
                Int64 read = Read(cursor, remaining);
                if (read <= 0)
                {
                    break;
                }
                cursor += read;
                remaining -= static_cast<SizeType>(read);
            }
            return static_cast<Int64>(length - remaining);
        }

        /// <summary>读到末尾，结果追加到 output</summary>
        /// <param name="output">接收数据的容器；内容以追加方式写入，调用前已有的数据不会被清空。</param>
        /// <param name="chunkSize">每轮尝试读取的字节数，默认 64 KiB；大于 64 KiB 时按 64 KiB 处理（受内部栈缓冲限制）。</param>
        /// <returns>本次追加的字节总数；中途读取出错时返回 <c>StreamError</c>（此前已追加的数据保留）。</returns>
        /// <remarks>
        /// 从当前位置读到末尾，结束后位置停在末尾；
        /// 使用 64 KiB 的栈上缓冲，因此不要在深递归或线程栈很小的环境下传入超大 chunk。
        /// </remarks>
        Int64 ReadToEnd(Collections::List<Byte>& output, SizeType chunkSize = 64 * 1024)
        {
            Byte buffer[64 * 1024];
            SizeType step = (chunkSize < sizeof(buffer)) ? chunkSize : sizeof(buffer);
            Int64 total = 0;
            while (true)
            {
                Int64 read = Read(buffer, step);
                if (read < 0)
                {
                    return StreamError;
                }
                if (read == 0)
                {
                    return total;
                }
                output.PushRange(buffer, static_cast<SizeType>(read));
                total += read;
            }
        }

        /// <summary>把本流剩余内容拷贝到 destination</summary>
        /// <param name="destination">目标流；其当前位置开始写入，调用方负责保证目标可写。</param>
        /// <param name="bufferSize">中转缓冲字节数，默认 64 KiB；必须大于 0，传 0 会立即返回 0 且不拷贝任何数据。</param>
        /// <returns>成功拷贝的字节总数；源读失败或目标写入不足（写回的字节数与读到的不同）时返回 <c>StreamError</c>。</returns>
        /// <remarks>
        /// 1. 从源流当前位置一直拷到末尾，源与目标的位置都会前移；
        /// 2. 目标只写入了部分数据时不会重试，直接以失败返回，已写入的部分留在目标流中；
        /// 3. 不检查源与目标是否为同一个流，自拷贝会一直读到末尾而无法满足写入，实际等于把内容重复追加。
        /// </remarks>
        Int64 CopyTo(Stream& destination, SizeType bufferSize = 64 * 1024)
        {
            Collections::List<Byte> buffer;
            buffer.ResizeUninitialized(bufferSize);
            Int64 total = 0;
            while (true)
            {
                Int64 read = Read(buffer.Data(), buffer.Count());
                if (read < 0)
                {
                    return StreamError;
                }
                if (read == 0)
                {
                    return total;
                }
                if (destination.Write(buffer.Data(), static_cast<SizeType>(read)) != read)
                {
                    return StreamError;
                }
                total += read;
            }
        }

        /// <summary>用类型安全的 SeekOrigin 定位（转发到 Seek(Int64, int)）。</summary>
        /// <param name="offset">相对偏移。</param>
        /// <param name="origin">定位基准点。</param>
        /// <returns>新的绝对位置；失败返回 StreamError。</returns>
        [[nodiscard]] Int64 Seek(Int64 offset, SeekOrigin origin)
        {
            return Seek(offset, ToNativeSeekOrigin(origin));
        }

        /// <summary>对应 Stream.CanTimeout：流是否支持读写超时（默认不支持）。</summary>
        /// <returns>支持时返回 true。</returns>
        [[nodiscard]] virtual bool CanTimeout() const noexcept
        {
            return false;
        }

        /// <summary>对应 Stream.ReadTimeout：不支持超时时返回 -1。</summary>
        /// <returns>读超时（毫秒）或 -1。</returns>
        [[nodiscard]] virtual Int32 ReadTimeout() const
        {
            return -1;
        }

        /// <summary>对应 Stream.WriteTimeout：不支持超时时返回 -1。</summary>
        /// <returns>写超时（毫秒）或 -1。</returns>
        [[nodiscard]] virtual Int32 WriteTimeout() const
        {
            return -1;
        }

        /// <summary>对应 Stream.Close：关闭流（默认无额外动作，派生类可覆盖）。</summary>
        virtual void Close()
        {}

        /// <summary>对应 Stream.Dispose：转发到 Close。</summary>
        void Dispose()
        {
            Close();
        }

        /// <summary>对应 Stream.ReadExactly(Span&lt;byte&gt;)：读满整个视图，不足时抛 EndOfStreamException。</summary>
        /// <param name="destination">目标可写视图。</param>
        void ReadExactly(Collections::Span<Byte> destination)
        {
            if (ReadExactly(destination.Data(), destination.Count()) !=
                static_cast<Int64>(destination.Count()))
            {
                Runtime::ThrowHelpers::ThrowEndOfStream();
            }
        }

        /// <summary>对应 Stream.ReadAtLeast：至少读满 minimumBytes，返回实际读取的字节数。</summary>
        /// <param name="destination">目标可写视图。</param>
        /// <param name="minimumBytes">最少读取字节数。</param>
        /// <param name="throwOnEndOfStream">提前到达末尾时是否抛 EndOfStreamException。</param>
        /// <returns>实际读取的字节数。</returns>
        [[nodiscard]] SizeType ReadAtLeast(Collections::Span<Byte> destination,
                                           SizeType minimumBytes,
                                           bool throwOnEndOfStream = true)
        {
            if (minimumBytes > destination.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("minimumBytes");
            }
            Byte* cursor = destination.Data();
            SizeType total = 0;
            while (total < minimumBytes)
            {
                const Int64 read = Read(cursor + total, destination.Count() - total);
                if (read <= 0)
                {
                    break;
                }
                total += static_cast<SizeType>(read);
            }
            if (total < minimumBytes && throwOnEndOfStream)
            {
                Runtime::ThrowHelpers::ThrowEndOfStream();
            }
            return total;
        }
    };

    // ========================================================================
    //  NullStream —— 对应 .NET 的 Stream.Null
    // ========================================================================
    /// <summary>类型 <c>NullStream</c>：职责与用法见下列公开成员。</summary>
    class NullStream final : public Stream
    {
    public:
        /// <summary>别名 <c>Stream::Seek</c>：等价于声明中的目标类型。</summary>
        using Stream::Seek;

        /// <summary>恒定返回 true：空流可读，但任何读取都会立即得到末尾。</summary>
        /// <returns>总是 true。</returns>
        /// <remarks>这是 <c>Stream::Null()</c> 与 .NET 一致的语义：可读可写，只是没有内容。</remarks>
        [[nodiscard]] bool CanRead() const noexcept override { return true; }
        /// <summary>恒定返回 true：写入的数据被丢弃，并报告为全部写入成功。</summary>
        /// <returns>总是 true。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override { return true; }
        /// <summary>恒定返回 true：支持定位，但位置永远停在 0。</summary>
        /// <returns>总是 true。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override { return true; }
        /// <summary>恒定返回 0：空流没有内容，读写下标也不会前进。</summary>
        /// <returns>总是 0。</returns>
        [[nodiscard]] Int64 Position() const override { return 0; }
        /// <summary>
        /// 接受任何非负位置，但由于流无状态，位置不会被记住，后续 <c>Position</c> 仍返回 0。
        /// </summary>
        /// <param name="position">目标位置，仅用于合法性判断。</param>
        /// <returns>位置非负时返回 true；为负时返回 false。</returns>
        [[nodiscard]] bool SetPosition(Int64 position) override { return position >= 0; }
        /// <summary>恒定返回 0：空流长度为零，与写入多少数据无关。</summary>
        /// <returns>总是 0。</returns>
        [[nodiscard]] Int64 Length() const override { return 0; }
        /// <summary>丢弃读取请求，恒按"已到达末尾"返回，不会触碰目标缓冲。</summary>
        /// <param name="buffer">被忽略，可为 nullptr。</param>
        /// <param name="capacity">被忽略，任何值都返回末尾。</param>
        /// <returns>总是 <c>StreamEnd</c>。</returns>
        [[nodiscard]] Int64 Read(void* buffer, SizeType capacity) override
        {
            (void)buffer;
            (void)capacity;
            return StreamEnd;
        }
        /// <summary>丢弃写入内容，但按"全部写入成功"报告，便于把日志/诊断输出重定向到空流。</summary>
        /// <param name="buffer">被忽略，可为 nullptr。</param>
        /// <param name="length">被忽略，原值作为写入字节数返回。</param>
        /// <returns>总是等于 <paramref name="length"/>（把 SizeType 转成 Int64）。</returns>
        [[nodiscard]] Int64 Write(const void* buffer, SizeType length) override
        {
            (void)buffer;
            return static_cast<Int64>(length);
        }
        /// <summary>空流没有缓冲需要刷新，恒报告成功。</summary>
        /// <returns>总是 true。</returns>
        bool Flush() override { return true; }
        /// <summary>忽略偏移与基准，恒返回位置 0；负偏移也不会失败，这是与 .NET Stream.Null 一致的宽容行为。</summary>
        /// <param name="offset">被忽略。</param>
        /// <param name="origin">被忽略。</param>
        /// <returns>总是 0。</returns>
        [[nodiscard]] Int64 Seek(Int64 offset, int origin) override
        {
            (void)offset;
            (void)origin;
            return 0;
        }
    };

    /// <summary>
    /// 返回进程内唯一的空流（函数内静态对象，C++11 起初始化线程安全）。
    /// 用于把"不需要输出"的分支统一成写入空流，省去到处判空。
    /// </summary>
    /// <returns>生命期与进程相同的 <c>NullStream</c> 引用；不要 delete，也不要保存指针后跨线程写入。</returns>
    inline Stream& Stream::Null() noexcept
    {
        static NullStream instance;
        return instance;
    }

    // ========================================================================
    //  MemoryStream
    // ========================================================================
    /// <summary>类型 <c>MemoryStream</c>：职责与用法见下列公开成员。</summary>
    class MemoryStream final : public Stream
    {
    private:
        /// <summary>内部字节容器：长度即 <c>Length()</c>，容量即 <c>Capacity()</c>，两者相互独立。</summary>
        Collections::List<Byte> buffer;
        /// <summary>当前读写下标，单位为字节；允许指向 <c>buffer</c> 末尾之后（此时读取立即返回末尾）。</summary>
        SizeType position;
        /// <summary>是否允许写入（对应 MemoryStream(byte[], writable)）。</summary>
        bool writable = true;
        /// <summary>是否允许 GetBuffer 暴露内部数组（对应 publiclyVisible）。</summary>
        bool publiclyVisible = true;
        /// <summary>流是否已关闭。</summary>
        bool isOpen = true;

        /// <summary>校验流仍可读（关闭后抛 ObjectDisposedException）。</summary>
        void EnsureReadable() const
        {
            if (!isOpen)
            {
                Runtime::ThrowHelpers::ThrowObjectDisposed("MemoryStream");
            }
        }

        /// <summary>校验流仍可写（关闭或只读时抛异常）。</summary>
        void EnsureWritable() const
        {
            EnsureReadable();
            if (!writable)
            {
                Runtime::ThrowHelpers::ThrowNotSupported("MemoryStream is not writable");
            }
        }

    public:
        /// <summary>别名 <c>Stream::ReadExactly</c>：等价于声明中的目标类型。</summary>
        using Stream::ReadExactly;
        /// <summary>别名 <c>Stream::Seek</c>：等价于声明中的目标类型。</summary>
        using Stream::Seek;

        /// <summary>
        /// 构造一个空的可读写内存流，长度为 0，未预分配容量。
        /// 适合"先往流里写，再取回字节"这种最常见的用法。
        /// </summary>
        MemoryStream() noexcept
            : position(0)
        {}

        /// <summary>
        /// 构造空流并预留 <paramref name="capacity"/> 字节容量，避免后续写入时反复扩容。
        /// </summary>
        /// <param name="capacity">预分配的字节数；只影响容量，<c>Length()</c> 仍为 0，读取会立即得到末尾。</param>
        /// <remarks>容量只是性能提示，写入超过它也只会触发扩容，不会失败。</remarks>
        explicit MemoryStream(SizeType capacity)
            : position(0)
        {
            buffer.Reserve(capacity);
        }

        /// <summary>用一段已有数据初始化（拷贝进内部缓冲，位置停在 0）</summary>
        /// <param name="data">初始字节指针；<paramref name="length"/> 大于 0 时不可为 nullptr。</param>
        /// <param name="length">初始字节数，成为新流的 <c>Length()</c>。</param>
        /// <remarks>数据被拷贝，调用方随后可自由释放原缓冲；流默认可写且内部缓冲可暴露。</remarks>
        MemoryStream(const void* data, SizeType length)
            : position(0)
        {
            buffer.ResizeUninitialized(length);
            if (length > 0)
            {
                std::memcpy(buffer.Data(), data, length);
            }
        }

        /// <summary>用只读视图初始化，并指定写入权限与内部缓冲可见性。</summary>
        /// <param name="initial">初始字节（拷贝进内部缓冲）。</param>
        /// <param name="allowWrite">是否允许写入；false 时 Write 抛 NotSupportedException。</param>
        /// <param name="exposeBuffer">是否允许 GetBuffer / TryGetBuffer 暴露内部缓冲。</param>
        /// <remarks>
        /// 典型的"解包只读数据"用法是 <c>allowWrite = false</c>：既能保证原始字节不被改写，
        /// 又保留定位与读取能力。
        /// </remarks>
        MemoryStream(Collections::Span<const Byte> initial,
                     bool allowWrite = true, bool exposeBuffer = true)
            : position(0)
            , writable(allowWrite)
            , publiclyVisible(exposeBuffer)
        {
            buffer.ResizeUninitialized(initial.Count());
            if (initial.Count() > 0)
            {
                std::memcpy(buffer.Data(), initial.Data(), initial.Count());
            }
        }

        /// <summary>用一段数据初始化，并指定写入权限与内部缓冲可见性。</summary>
        /// <param name="data">初始字节指针；<paramref name="length"/> 大于 0 时不可为 nullptr。</param>
        /// <param name="length">初始字节数。</param>
        /// <param name="allowWrite">是否允许写入；false 时 <c>Write</c> / <c>SetLength</c> 会抛异常。</param>
        /// <param name="exposeBuffer">是否允许 <c>GetBuffer</c> / <c>TryGetBuffer</c> 暴露内部缓冲。</param>
        /// <remarks>转发到视图重载，数据同样被拷贝一份，不与调用方共享存储。</remarks>
        MemoryStream(const void* data, SizeType length,
                     bool allowWrite, bool exposeBuffer)
            : MemoryStream(Collections::Span<const Byte>(
                               static_cast<const Byte*>(data), length),
                           allowWrite, exposeBuffer)
        {}

        /// <summary>流未关闭时恒为 true；内存流只要打开就允许读取，与是否可写无关。</summary>
        /// <returns>打开状态下返回 true，<c>Close</c> 之后返回 false。</returns>
        [[nodiscard]] bool CanRead() const noexcept override
        {
            return isOpen;
        }

        /// <summary>同时要求流处于打开状态且构造时允许写入。</summary>
        /// <returns>打开且 <c>writable</c> 为真时返回 true。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override
        {
            return isOpen && writable;
        }

        /// <summary>流未关闭时恒为 true：内存流永远支持定位，包括只读内存流。</summary>
        /// <returns>打开状态下返回 true。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override
        {
            return isOpen;
        }

        /// <summary>取得当前读写下标。</summary>
        /// <returns>从数据起点算起的字节偏移，可能大于 <c>Length()</c>（定位到末尾之后的情形）。</returns>
        /// <exception cref="Runtime::ObjectDisposedException">流已关闭。</exception>
        [[nodiscard]] Int64 Position() const override
        {
            EnsureReadable();
            return static_cast<Int64>(position);
        }

        /// <summary>
        /// 把读写下标移到绝对位置；若越过当前长度，缓冲会被零填充扩展到该位置。
        /// </summary>
        /// <param name="newPosition">目标绝对偏移，单位字节；负值视为非法。</param>
        /// <returns>定位成功返回 true；<paramref name="newPosition"/> 为负时返回 false。</returns>
        /// <exception cref="Runtime::ObjectDisposedException">流已关闭。</exception>
        /// <remarks>
        /// 与 <c>FileStream</c> 不同，这里不要求目标可写；但越过末尾时仍会把缓冲零填充扩展，
        /// 也就是说只读流（<c>allowWrite = false</c>）同样会因为定位而变长——只读只约束
        /// <c>Write</c> / <c>SetLength</c> / <c>Clear</c>。
        /// </remarks>
        [[nodiscard]] bool SetPosition(Int64 newPosition) override
        {
            EnsureReadable();
            if (newPosition < 0)
            {
                return false;
            }
            position = static_cast<SizeType>(newPosition);
            if (position > buffer.Count())
            {
                buffer.Resize(position);   // 定位到末尾之后按 0 扩展
            }
            return true;
        }

        /// <summary>取得当前数据长度（不是容量）。</summary>
        /// <returns>已写入的字节数，即内部容器的 <c>Count()</c>。</returns>
        /// <exception cref="Runtime::ObjectDisposedException">流已关闭。</exception>
        [[nodiscard]] Int64 Length() const override
        {
            EnsureReadable();
            return static_cast<Int64>(buffer.Count());
        }

        /// <summary>
        /// 从当前位置读取最多 <paramref name="capacity"/> 字节，读多少由剩余数据决定。
        /// </summary>
        /// <param name="destination">目标缓冲，必须能容纳 <paramref name="capacity"/> 字节；长度为 0 时可为 nullptr。</param>
        /// <param name="capacity">最多读取的字节数。</param>
        /// <returns>实际读取的字节数（不会超过剩余数据量）；位置已到末尾或 <paramref name="capacity"/> 为 0 时返回 <c>StreamEnd</c>。</returns>
        /// <exception cref="Runtime::ObjectDisposedException">流已关闭。</exception>
        [[nodiscard]] Int64 Read(void* destination, SizeType capacity) override
        {
            EnsureReadable();
            if (position >= buffer.Count())
            {
                return StreamEnd;
            }
            SizeType available = buffer.Count() - position;
            SizeType count = (capacity < available) ? capacity : available;
            std::memcpy(destination, buffer.Data() + position, count);
            position += count;
            return static_cast<Int64>(count);
        }

        /// <summary>
        /// 在当前位置写入数据；越过末尾时缓冲以 0 补齐，因此支持"打洞"式写入。
        /// </summary>
        /// <param name="source">待写数据；<paramref name="length"/> 为 0 时可为 nullptr。</param>
        /// <param name="length">要写入的字节数，写入后位置前移相同字节数。</param>
        /// <returns>总是返回 <paramref name="length"/>（转换为 Int64）：内存写入不会只写一部分。</returns>
        /// <exception cref="Runtime::NotSupportedException">流以 `allowWrite = false` 构造。</exception>
        /// <exception cref="Runtime::ObjectDisposedException">流已关闭。</exception>
        [[nodiscard]] Int64 Write(const void* source, SizeType length) override
        {
            EnsureWritable();
            SizeType required = position + length;
            if (required > buffer.Count())
            {
                if (position == buffer.Count())
                {
                    // 末尾追加：新尾巴会被下面的 memcpy 整段覆盖，不必先清零
                    buffer.ResizeUninitialized(required);
                }
                else
                {
                    buffer.Resize(required);   // 定位到末尾之后写：中间的空洞必须是 0
                }
            }
            if (length > 0)
            {
                std::memcpy(buffer.Data() + position, source, length);
            }
            position = required;
            return static_cast<Int64>(length);
        }

        /// <summary>内存流没有底层缓冲，刷新只做打开状态校验。</summary>
        /// <returns>流打开时返回 true。</returns>
        /// <exception cref="Runtime::ObjectDisposedException">流已关闭。</exception>
        bool Flush() override
        {
            EnsureReadable();
            return true;
        }

        /// <summary>
        /// 按 C 标准库的基准点定位，与 <c>FileStream::Seek</c> 行为对齐（包括非法基准的处理差异）。
        /// </summary>
        /// <param name="offset">相对 <paramref name="origin"/> 的偏移，可为负。</param>
        /// <param name="origin">基准点，必须是 <c>SEEK_SET</c> / <c>SEEK_CUR</c> / <c>SEEK_END</c>。</param>
        /// <returns>定位后的绝对偏移；基准非法或计算结果为负时返回 <c>StreamError</c>。</returns>
        /// <exception cref="Runtime::ObjectDisposedException">流已关闭。</exception>
        /// <remarks>
        /// 定位越过末尾会把缓冲零填充扩展到新位置（即使只是想读到末尾之后再看长度）。
        /// 类型安全版本见 <c>Seek(Int64, SeekOrigin)</c>。
        /// </remarks>
        [[nodiscard]] Int64 Seek(Int64 offset, int origin) override
        {
            EnsureReadable();
            Int64 base = 0;
            switch (origin)
            {
            case SEEK_SET:
                base = 0;
                break;
            case SEEK_CUR:
                base = static_cast<Int64>(position);
                break;
            case SEEK_END:
                base = static_cast<Int64>(buffer.Count());
                break;
            default:
                return StreamError;
            }
            Int64 target = base + offset;
            if (target < 0)
            {
                return StreamError;
            }
            position = static_cast<SizeType>(target);
            if (position > buffer.Count())
            {
                buffer.Resize(position);
            }
            return static_cast<Int64>(position);
        }

        // --------------------------------------------------------------------
        // 访问内部缓冲
        // --------------------------------------------------------------------
        /// <summary>对应 MemoryStream.GetBuffer：返回内部缓冲的只读引用。</summary>
        /// <remarks>publiclyVisible=false 时抛 UnauthorizedAccessException。</remarks>
        /// <returns>内部字节列表。</returns>
        [[nodiscard]] const Collections::List<Byte>& GetBuffer() const
        {
            EnsureReadable();
            if (!publiclyVisible)
            {
                Runtime::ThrowHelper::Throw<Runtime::UnauthorizedAccessException>(
                    String("MemoryStream's internal buffer is not publicly visible"));
            }
            return buffer;
        }

        /// <summary>对应 MemoryStream.GetBuffer 的可写形态：返回内部缓冲引用。</summary>
        /// <remarks>publiclyVisible=false 时抛 UnauthorizedAccessException。</remarks>
        /// <returns>内部字节列表。</returns>
        [[nodiscard]] Collections::List<Byte>& GetBuffer()
        {
            EnsureReadable();
            if (!publiclyVisible)
            {
                Runtime::ThrowHelper::Throw<Runtime::UnauthorizedAccessException>(
                    String("MemoryStream's internal buffer is not publicly visible"));
            }
            return buffer;
        }

        /// <summary>
        /// 以只读视图暴露整个缓冲（长度 = <c>Length()</c>），零拷贝，适合把内存流内容
        /// 直接交给解析函数或哈希计算。
        /// </summary>
        /// <returns>指向内部缓冲的常量视图；流关闭后依然可用，但视图随缓冲重新分配而失效。</returns>
        /// <remarks>
        /// 与 <c>GetBuffer</c> 不同，本方法不检查 <c>publiclyVisible</c>，也不抛异常；
        /// 视图不反映 <c>Position</c>，始终覆盖全部数据。
        /// </remarks>
        [[nodiscard]] Collections::Span<const Byte> AsSpan() const noexcept
        {
            return Collections::Span<const Byte>(buffer.Data(), buffer.Count());
        }

        /// <summary>返回内部数据的完整副本（长度 = <c>Length()</c>），流本身不被改动</summary>
        /// <returns>一份独立的字节容器；修改它不会影响流，流的 <c>Position</c> 也保持原值。</returns>
        /// <remarks>
        /// 每次调用都会整份拷贝，O(n) 且额外占一份内存；只需读取请用 <c>AsSpan()</c>，
        /// 确需"搬走并清空"请再显式调用 <c>Clear()</c>。
        /// </remarks>
        [[nodiscard]] Collections::List<Byte> ToArray() const
        {
            return buffer;
        }

        /// <summary>
        /// 把流的长度改成指定值：变长时以 0 填充尾部，变短时截断，
        /// 若当前读写下标超出新长度则一并回退到新末尾。
        /// </summary>
        /// <param name="length">目标长度（字节）；小于当前长度的部分是丢弃，不会保留在容量之外。</param>
        /// <exception cref="Runtime::NotSupportedException">流以 <c>allowWrite = false</c> 构造。</exception>
        /// <exception cref="Runtime::ObjectDisposedException">流已关闭。</exception>
        void SetLength(SizeType length)
        {
            EnsureWritable();
            buffer.Resize(length);
            if (position > length)
            {
                position = length;
            }
        }

        /// <summary>清空全部数据并把读写下标复位到 0，用于复用同一个流反复写。</summary>
        /// <remarks>容量（<c>Capacity()</c>）不会被释放，因此复用比新建更省分配。</remarks>
        /// <exception cref="Runtime::NotSupportedException">流以 <c>allowWrite = false</c> 构造。</exception>
        /// <exception cref="Runtime::ObjectDisposedException">流已关闭。</exception>
        void Clear()
        {
            EnsureWritable();
            buffer.Clear();
            position = 0;
        }

        /// <summary>对应 MemoryStream.Capacity：内部缓冲当前容量。</summary>
        /// <returns>已分配的字节容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return buffer.Capacity();
        }

        /// <summary>对应 MemoryStream.Capacity 的写入口；新容量不能小于当前长度。</summary>
        /// <param name="value">期望的最小容量。</param>
        void SetCapacity(SizeType value)
        {
            EnsureWritable();
            if (value < buffer.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("value");
            }
            buffer.SetCapacity(value);
        }

        /// <summary>对应 MemoryStream.TryGetBuffer：仅在缓冲可暴露时返回内部区间。</summary>
        /// <param name="segment">输出的数组区间；失败时置为空区间。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool TryGetBuffer(Collections::ArraySegment<Byte>& segment) noexcept
        {
            if (!isOpen || !publiclyVisible)
            {
                segment = Collections::ArraySegment<Byte>::Empty();
                return false;
            }
            segment = Collections::ArraySegment<Byte>(buffer.Data(), buffer.Count());
            return true;
        }

        /// <summary>对应 MemoryStream.WriteTo：把整个缓冲写入目标流，不受当前 Position 影响。</summary>
        /// <param name="destination">目标流。</param>
        void WriteTo(Stream& destination)
        {
            EnsureReadable();
            if (buffer.Count() > 0 &&
                destination.Write(buffer.Data(), buffer.Count()) !=
                    static_cast<Int64>(buffer.Count()))
            {
                Runtime::ThrowHelpers::ThrowIOException("MemoryStream.WriteTo failed");
            }
        }

        /// <summary>流是否仍处于打开状态。</summary>
        /// <returns>打开时返回 true。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return isOpen;
        }

        /// <summary>对应 MemoryStream.Close：关闭后读写与定位操作抛 ObjectDisposedException。</summary>
        void Close() override
        {
            isOpen = false;
        }
    };

    // ========================================================================
    //  FileStream
    // ========================================================================
    /// <summary>类型 <c>FileStream</c>：职责与用法见下列公开成员。</summary>
    class FileStream final : public Stream
    {
    private:
        /// <summary>底层 C 文件句柄；nullptr 表示文件未打开或已关闭。</summary>
        std::FILE* stream;
        /// <summary>当前模式是否允许读，由打开时 mode 字符串中的 'r' 或 '+' 推出。</summary>
        bool readable;
        /// <summary>当前模式是否允许写，由打开时 mode 字符串中的 'w' / 'a' / '+' 推出。</summary>
        bool writable;

    public:
        /// <summary>别名 <c>Stream::Seek</c>：等价于声明中的目标类型。</summary>
        using Stream::Seek;

        /// <summary>
        /// 构造一个未打开的流：句柄为空，读写均不可用。
        /// 适合先声明成员、稍后按配置调用 <c>Open</c> 的场景。
        /// </summary>
        FileStream() noexcept
            : stream(nullptr)
            , readable(false)
            , writable(false)
        {}

        /// <summary>mode 与 fopen 一致："rb" / "wb" / "ab" / "r+b" ...</summary>
        /// <param name="path">文件路径，可含中文；Windows 上经宽字符 API 打开，因此不受 ANSI 代码页限制。</param>
        /// <param name="mode">fopen 风格的模式串，需包含 'b' 以避免文本模式换行转换；不可为 nullptr。</param>
        /// <remarks>
        /// 打开失败不抛异常，构造出的对象处于"未打开"状态，需用 <c>IsOpen</c> 检查；
        /// 读写权限由模式串字符推断，因此 "r+b" 这类模式会同时具备读与写。
        /// </remarks>
        FileStream(const String& path, const char* mode)
            : stream(nullptr)
            , readable(false)
            , writable(false)
        {
            Open(path, mode);
        }

        /// <summary>
        /// 析构时自动关闭文件，确保句柄不会泄漏；关闭动作等价于调用 <c>Close</c>。
        /// </summary>
        ~FileStream() override
        {
            Close();
        }

        /// <summary>构造 <c>FileStream</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const FileStream&amp;</c>。</param>
        FileStream(const FileStream&) = delete;
        /// <summary>禁止拷贝赋值：文件句柄是独占资源，复制语义会造成双重关闭。</summary>
        FileStream& operator=(const FileStream&) = delete;

        /// <summary>
        /// 以指定模式打开文件，是 <c>FileStream</c> 唯一的初始化入口。
        /// </summary>
        /// <param name="path">文件路径；相对路径按进程当前工作目录解析。</param>
        /// <param name="mode">fopen 模式串（"rb" / "wb" / "ab" / "r+b" 等）；"wb" 会截断已有文件。</param>
        /// <returns>打开成功返回 true；路径非法、权限不足、目录不存在或模式串无效时返回 false。</returns>
        /// <remarks>
        /// 1. 打开前会先关闭当前句柄，因此对已打开的对象重复调用是安全的；
        /// 2. 失败时对象保持未打开状态（<c>IsOpen</c> 为 false），不会留下半初始化句柄；
        /// 3. 权限标志由模式串推断，推理结果写回 <c>readable</c> / <c>writable</c>。
        /// </remarks>
        bool Open(const String& path, const char* mode)
        {
            Close();
#if defined(_WIN32)
            std::wstring widePath = Implementation::ToNativePath(path);
            std::wstring wideMode(mode, mode + std::strlen(mode));
            if (::_wfopen_s(&stream, widePath.c_str(), wideMode.c_str()) != 0)
            {
                stream = nullptr;
                return false;
            }
#else
            stream = std::fopen(Implementation::ToNativePath(path).c_str(), mode);
            if (stream == nullptr)
            {
                return false;
            }
#endif
            readable = std::strchr(mode, 'r') != nullptr || std::strchr(mode, '+') != nullptr;
            writable = std::strchr(mode, 'w') != nullptr || std::strchr(mode, 'a') != nullptr ||
                       std::strchr(mode, '+') != nullptr;
            return true;
        }

        /// <summary>
        /// 关闭文件并清空读写标志；未打开时调用是空操作，因此可以安全重复调用。
        /// </summary>
        /// <remarks>
        /// 不检查 <c>fclose</c> 的返回值，也不负责刷新——需要确保数据落盘的调用方应先 <c>Flush</c>。
        /// 关闭后所有读写与定位操作都会以 <c>StreamError</c> 失败。
        /// </remarks>
        void Close() noexcept override
        {
            if (stream != nullptr)
            {
                std::fclose(stream);
                stream = nullptr;
            }
            readable = false;
            writable = false;
        }

        /// <summary>判断文件当前是否处于打开状态。</summary>
        /// <returns>句柄非空时返回 true；默认构造或已关闭时返回 false。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return stream != nullptr;
        }

        /// <summary>
        /// 暴露底层 <c>FILE*</c>，用于调用本类未包装的 C 库功能（如 <c>fileno</c>、<c>setvbuf</c>）。
        /// </summary>
        /// <returns>当前句柄；未打开时为 nullptr。调用方不得对其调用 <c>fclose</c>，否则会与析构重复关闭。</returns>
        [[nodiscard]] std::FILE* Native() const noexcept
        {
            return stream;
        }

        /// <summary>文件已打开且模式串包含 'r' 或 '+' 时允许读取。</summary>
        /// <returns>可读返回 true；未打开或仅写模式返回 false。</returns>
        [[nodiscard]] bool CanRead() const noexcept override
        {
            return stream != nullptr && readable;
        }

        /// <summary>文件已打开且模式串包含 'w' / 'a' / '+' 时允许写入。</summary>
        /// <returns>可写返回 true；未打开或只读模式返回 false。</returns>
        [[nodiscard]] bool CanWrite() const noexcept override
        {
            return stream != nullptr && writable;
        }

        /// <summary>文件已打开即可定位：普通文件恒为可定位，管道/设备文件则由底层实现决定成败。</summary>
        /// <returns>句柄非空时返回 true。</returns>
        [[nodiscard]] bool CanSeek() const noexcept override
        {
            return stream != nullptr;
        }

        /// <summary>取得当前文件位置。</summary>
        /// <returns>从文件起点算起的字节偏移；未打开或 <c>ftell</c> 失败时返回 <c>StreamError</c>。</returns>
        /// <remarks>对文本模式打开的文件，偏移是"不透明值"，只能用于回退到同一位置，不宜做算术。</remarks>
        [[nodiscard]] Int64 Position() const override
        {
            if (stream == nullptr)
            {
                return StreamError;
            }
            long position = std::ftell(stream);
            return position < 0 ? StreamError : static_cast<Int64>(position);
        }

        /// <summary>把文件位置设到绝对偏移，等价于 <c>Seek(position, SEEK_SET)</c>。</summary>
        /// <param name="position">目标绝对偏移；必须非负，且受底层 <c>long</c> 宽度限制。</param>
        /// <returns>定位成功返回 true；偏移为负、未打开或 <c>fseek</c> 失败时返回 false。</returns>
        /// <remarks>允许定位到文件末尾之后，后续写入会在该处扩展文件，形成稀疏空洞。</remarks>
        [[nodiscard]] bool SetPosition(Int64 position) override
        {
            return Seek(position, SEEK_SET) >= 0;
        }

        /// <summary>取得文件总长度。</summary>
        /// <returns>文件字节数；未打开或任意一步定位失败时返回 <c>StreamError</c>。</returns>
        /// <remarks>
        /// 实现会"记下当前位置 → 定位到末尾 → 取长度 → 复位"，因此不是线程安全的，
        /// 也不适合与其他线程共用一个 <c>FILE*</c> 的场景。
        /// </remarks>
        [[nodiscard]] Int64 Length() const override
        {
            if (stream == nullptr)
            {
                return StreamError;
            }
            long current = std::ftell(stream);
            if (current < 0)
            {
                return StreamError;
            }
            if (std::fseek(stream, 0, SEEK_END) != 0)
            {
                return StreamError;
            }
            long length = std::ftell(stream);
            std::fseek(stream, current, SEEK_SET);
            return length < 0 ? StreamError : static_cast<Int64>(length);
        }

        /// <summary>从文件当前位置读取最多 <paramref name="capacity"/> 字节。</summary>
        /// <param name="buffer">接收缓冲，必须能容纳 <paramref name="capacity"/> 字节；容量为 0 时可为 nullptr。</param>
        /// <param name="capacity">最多读取的字节数。</param>
        /// <returns>实际读取的字节数；文件末尾返回 <c>StreamEnd</c>；流不可读或 <c>ferror</c> 置位时返回 <c>StreamError</c>。</returns>
        /// <remarks>返回值小于 <paramref name="capacity"/> 时既可能是到达末尾，也可能是短读，需要定长请用 <c>ReadExactly</c>。</remarks>
        [[nodiscard]] Int64 Read(void* buffer, SizeType capacity) override
        {
            if (!CanRead())
            {
                return StreamError;
            }
            SizeType read = std::fread(buffer, 1, capacity, stream);
            if (read == 0 && std::ferror(stream) != 0)
            {
                return StreamError;
            }
            return static_cast<Int64>(read);
        }

        /// <summary>从文件当前位置写入 <paramref name="length"/> 字节。</summary>
        /// <param name="buffer">待写数据；<paramref name="length"/> 为 0 时可为 nullptr。</param>
        /// <param name="length">要写入的字节数。</param>
        /// <returns>实际写入的字节数（可能因磁盘满等原因小于 <paramref name="length"/>）；流不可写或已关闭时返回 <c>StreamError</c>。</returns>
        /// <remarks>
        /// 部分写入不会再试；错误状态留在 <c>FILE*</c> 上，可用 <c>Native()</c> 配合 <c>ferror</c> 排查。
        /// 追加模式（"a"）下写入始终发生在文件末尾，与当前位置无关。
        /// </remarks>
        [[nodiscard]] Int64 Write(const void* buffer, SizeType length) override
        {
            if (!CanWrite())
            {
                return StreamError;
            }
            SizeType written = std::fwrite(buffer, 1, length, stream);
            return static_cast<Int64>(written);
        }

        /// <summary>把 C 库缓冲刷到操作系统。</summary>
        /// <returns>流已打开且 <c>fflush</c> 返回 0 时为 true；未打开或刷新失败时为 false。</returns>
        /// <remarks>只保证到达内核，不保证落盘；需要持久化请自行配合 <c>fsync</c> / <c>FlushFileBuffers</c>。</remarks>
        bool Flush() override
        {
            return stream != nullptr && std::fflush(stream) == 0;
        }

        /// <summary>按 C 标准库基准点定位文件位置。</summary>
        /// <param name="offset">相对 <paramref name="origin"/> 的偏移，可为负；结果位置不得为负。</param>
        /// <param name="origin">基准点，取 <c>SEEK_SET</c> / <c>SEEK_CUR</c> / <c>SEEK_END</c>。</param>
        /// <returns>定位后的绝对偏移（由 <c>Position</c> 读出）；未打开、偏移超出 <c>long</c> 表示范围或 <c>fseek</c> 失败时返回 <c>StreamError</c>。</returns>
        /// <remarks>
        /// 内部把 Int64 偏移窄化为 <c>long</c>：在 Windows（LLP64）上 <c>long</c> 为 32 位，
        /// 因此大于约 2 GiB 的偏移无法可靠定位，超大文件请改用分段读取。
        /// </remarks>
        [[nodiscard]] Int64 Seek(Int64 offset, int origin) override
        {
            if (stream == nullptr)
            {
                return StreamError;
            }
            if (std::fseek(stream, static_cast<long>(offset), origin) != 0)
            {
                return StreamError;
            }
            return Position();
        }
    };
}  // namespace ASL::IO
