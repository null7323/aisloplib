#pragma once

// ============================================================================
//  ASL/Runtime/Runtime.h
//  Runtime 模块汇总头
//
//    * Exceptions.h          —— Exception 家族 + ThrowHelper
//    * Object.h              —— Object 基类（ToString / Equals / GetHashCode）
//    * Environment.h         —— 进程 / 操作系统环境
//    * Console.h             —— 标准输出、颜色、读行
//    * Math.h                —— 数学函数门面（含银行家舍入）
//    * Convert.h             —— BitConverter / Convert / Buffer
//    * Guid.h                —— GUID（RFC 4122 v4）
//    * Random.h              —— 非密码学伪随机数（xoshiro256**）
//    * Nullable.h            —— Nullable<T> 别名与可空字符串
//    * GarbageCollector.h    —— 内存信息 + GC 兼容层（明确说明无托管堆）
//    * Simd.h                —— SIMD 能力探测、Vector128/Vector256、批量算法
//    * InteropServices.h     —— NativeMemory / MemoryMarshal / Marshal
//    * CompilerServices.h    —— Unsafe / RuntimeHelpers / StrongBox
//    * Lazy.h                —— 延迟求值（三种线程安全模式）
//    * WeakReference.h       —— 弱引用（观察 SharedPointer 托管对象）
//    * OperatingSystem.h     —— 平台判定（OSPlatform / IsWindows …）
//    * RuntimeInformation.h  —— 框架/系统描述、进程与 OS 架构、RID
//    * TimeZoneInfo.h        —— 时区（UTC / 本地 / 固定偏移）
// ============================================================================

#include "Exceptions.h"
#include "Object.h"
#include "Environment.h"
#include "Console.h"
#include "Math.h"
#include "Convert.h"
#include "Guid.h"
#include "Random.h"
#include "Nullable.h"
#include "GarbageCollector.h"
#include "Simd.h"
#include "InteropServices.h"
#include "CompilerServices.h"
#include "Lazy.h"
#include "WeakReference.h"
#include "OperatingSystem.h"
#include "RuntimeInformation.h"
#include "TimeZoneInfo.h"
#include "SnowflakeId.h"
#include "AtomicSnowflakeId.h"
#include "Serialization/Serialization.h"

// ---- 合并自 Runtime/DottedVersion.h ----
// ============================================================================
//  ASL/Runtime/DottedVersion.h
//  点分数字版本解析与比较（缺失段视为 0，支持任意段数）
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Runtime
{
    /// <summary>点分数字版本（如 1.2.10）的解析与比较。</summary>
    class DottedVersion final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DottedVersion() = delete;

        /// <summary>解析为无符号整数段列表。</summary>
        /// <param name="text">版本文本，每段为非空十进制数字。</param>
        /// <param name="parts">输出段列表（先清空）。</param>
        /// <returns>格式合法且每段不超过 UInt32 最大值返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text,
                                         Collections::List<UInt32>& parts)
        {
            parts.Clear();
            parts.Reserve(text.Length());
            if (text.IsEmpty()) { return false; }
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '.') { ++end; }
                if (end == start) { return false; }
                UInt64 value = 0;
                for (SizeType index = start; index < end; ++index)
                {
                    const char ch = text[index];
                    if (ch < '0' || ch > '9') { return false; }
                    value = value * 10u + static_cast<UInt64>(ch - '0');
                    if (value > 0xFFFFFFFFull) { return false; }
                }
                parts.PushBack(static_cast<UInt32>(value));
                if (end >= text.Length()) { break; }
                start = end + 1;
            }
            return !parts.IsEmpty();
        }

        /// <summary>解析并比较两个版本号。</summary>
        /// <param name="left">左版本文本。</param>
        /// <param name="right">右版本文本。</param>
        /// <param name="result">输出：-1/0/1 表示小于/等于/大于。</param>
        /// <returns>两侧均合法返回 true；否则 result 置 0 并返回 false。</returns>
        [[nodiscard]] static bool TryCompare(StringView left, StringView right,
                                              int& result)
        {
            result = 0;
            Collections::List<UInt32> a;
            Collections::List<UInt32> b;
            if (!Parse(left, a) || !Parse(right, b)) { return false; }
            const SizeType count = a.Count() > b.Count() ? a.Count() : b.Count();
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt32 x = index < a.Count() ? a[index] : 0u;
                const UInt32 y = index < b.Count() ? b[index] : 0u;
                if (x < y)
                {
                    result = -1;
                    return true;
                }
                if (x > y)
                {
                    result = 1;
                    return true;
                }
            }
            return true;
        }

        /// <summary>比较两个版本号（任一非法时返回 0）。</summary>
        /// <param name="left">左版本文本。</param>
        /// <param name="right">右版本文本。</param>
        /// <returns>-1/0/1；非法输入返回 0。</returns>
        [[nodiscard]] static int Compare(StringView left, StringView right)
        {
            int result = 0;
            if (!TryCompare(left, right, result)) { return 0; }
            return result;
        }
    };
}  // namespace ASL::Runtime

// ---- 合并自 Runtime/GuidText.h ----
// ============================================================================
//  ASL/Runtime/GuidText.h
//  GUID/UUID 文本解析与格式化：十六进制查表、可选连字符与花括号
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志关联、会话键与跨平台标识符常以 36 字符标准 GUID 或 32 字符紧凑
//  形式交换。逐字符字符判断与字符串拼接会产生临时对象；本文件用半字节
//  表一次把文本还原为 16 字节，并以固定布局写出大小写/连字符可选文本，
//  任何格式错误均不污染输出。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Runtime
{
    /// <summary>16 字节 GUID 与文本互转工具。</summary>
    class GuidText final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        GuidText() = delete;

        /// <summary>解析 GUID 文本为 16 字节。</summary>
        /// <param name="text">32 位十六进制文本，可带标准连字符与首尾花括号。</param>
        /// <param name="output">长度至少 16 的字节数组，失败不修改。</param>
        /// <returns>合法返回 true；长度、连字符或十六进制非法返回 false。</returns>
        [[nodiscard]] static bool Parse(StringView text,
                                          UInt8* output) noexcept
        {
            if (output == nullptr) { return false; }
            SizeType start = 0;
            SizeType end = text.Length();
            if (end >= 2 && text[0] == '{' && text[end - 1] == '}')
            {
                ++start;
                --end;
            }
            const SizeType hexLength = end - start;
            if (hexLength == 32)
            {
                return ParseDigits(text, start, end, false, output);
            }
            if (hexLength == 36)
            {
                return ParseDigits(text, start, end, true, output);
            }
            return false;
        }

        /// <summary>判断文本是否为合法 GUID。</summary>
        /// <param name="text">GUID 文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            UInt8 bytes[16] = {};
            return Parse(text, bytes);
        }

        /// <summary>把 16 字节格式化为 GUID 文本。</summary>
        /// <param name="bytes">16 字节 GUID。</param>
        /// <param name="uppercase">是否输出大写十六进制。</param>
        /// <param name="withHyphens">是否按 8-4-4-4-12 插入连字符。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数（36 或 32）；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Format(const UInt8* bytes,
                                               bool uppercase,
                                               bool withHyphens,
                                               String& output)
        {
            output.Clear();
            if (bytes == nullptr) { return 0; }
            const char* digits = uppercase
                               ? "0123456789ABCDEF" : "0123456789abcdef";
            output.Reserve(withHyphens ? 36 : 32);
            for (SizeType i = 0; i < 16; ++i)
            {
                if (withHyphens && (i == 4 || i == 6 || i == 8 || i == 10))
                {
                    output.PushBack('-');
                }
                output.PushBack(digits[bytes[i] >> 4]);
                output.PushBack(digits[bytes[i] & 0x0Fu]);
            }
            return output.Length();
        }

    private:
        [[nodiscard]] static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }

        [[nodiscard]] static bool ParseDigits(StringView text, SizeType start,
                                                SizeType end, bool hyphens,
                                                UInt8* output) noexcept
        {
            UInt8 decoded[16] = {};
            SizeType digitIndex = 0;
            for (SizeType i = start; i < end; ++i)
            {
                const SizeType relative = i - start;
                if (hyphens && (relative == 8 || relative == 13 ||
                                relative == 18 || relative == 23))
                {
                    if (text[i] != '-') { return false; }
                    continue;
                }
                const int high = HexValue(text[i]);
                if (high < 0 || ++i >= end) { return false; }
                const int low = HexValue(text[i]);
                if (low < 0 || (digitIndex / 2) >= 16) { return false; }
                decoded[digitIndex / 2] =
                    static_cast<UInt8>((high << 4) | low);
                digitIndex += 2;
            }
            if (digitIndex != 32) { return false; }
            for (SizeType i = 0; i < 16; ++i) { output[i] = decoded[i]; }
            return true;
        }
    };
}  // namespace ASL::Runtime

// ---- 合并自 Runtime/IdDecode.h ----
// ============================================================================
//  ASL/Runtime/IdDecode.h
//  Snowflake 风格 ID 位域打包与拆解：固定 41/10/12 位布局
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  分布式 ID 生成与日志追踪常把毫秒时间戳、工作节点号与序号打包到 63 位
//  整数中。手写移位掩码在排查 ID 时容易错位；本文件固定 41 位时间戳、
//  10 位工作节点、12 位序号，提供打包、拆解、仅替换序号与合法性判定，
//  全部纯位运算且越界字段返回 false。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Runtime
{
    /// <summary>Snowflake 风格 63 位 ID 的打包与拆解工具。</summary>
    class IdDecode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IdDecode() = delete;

        /// <summary>按 41/10/12 位布局打包 ID。</summary>
        /// <param name="timestamp">毫秒时间戳（41 位）。</param>
        /// <param name="worker">工作节点号（10 位）。</param>
        /// <param name="sequence">同毫秒序号（12 位）。</param>
        /// <param name="id">成功时写入 63 位 ID。</param>
        /// <returns>字段均不越界返回 true；否则返回 false 且不改输出。</returns>
        [[nodiscard]] static bool Pack(UInt64 timestamp, UInt32 worker,
                                         UInt32 sequence, UInt64& id) noexcept
        {
            if (timestamp > 0x1FFFFFFFFFFull || worker > 0x3FFu ||
                sequence > 0xFFFu)
            {
                return false;
            }
            id = (timestamp << 22) | (static_cast<UInt64>(worker) << 12) |
                 static_cast<UInt64>(sequence);
            return true;
        }

        /// <summary>拆解 ID 的时间戳、工作节点与序号。</summary>
        /// <param name="id">63 位 ID。</param>
        /// <param name="timestamp">成功时写入时间戳。</param>
        /// <param name="worker">成功时写入工作节点号。</param>
        /// <param name="sequence">成功时写入序号。</param>
        static void Decode(UInt64 id, UInt64& timestamp, UInt32& worker,
                             UInt32& sequence) noexcept
        {
            timestamp = (id >> 22) & 0x1FFFFFFFFFFull;
            worker = static_cast<UInt32>((id >> 12) & 0x3FFu);
            sequence = static_cast<UInt32>(id & 0xFFFu);
        }

        /// <summary>提取 ID 中的毫秒时间戳。</summary>
        /// <param name="id">63 位 ID。</param>
        /// <returns>41 位时间戳。</returns>
        [[nodiscard]] static UInt64 Timestamp(UInt64 id) noexcept
        {
            return (id >> 22) & 0x1FFFFFFFFFFull;
        }

        /// <summary>替换 ID 中的序号字段（保留时间戳与节点）。</summary>
        /// <param name="id">原始 ID。</param>
        /// <param name="sequence">新序号（12 位）。</param>
        /// <param name="result">成功时写入新 ID。</param>
        /// <returns>序号合法返回 true。</returns>
        [[nodiscard]] static bool WithSequence(UInt64 id, UInt32 sequence,
                                                 UInt64& result) noexcept
        {
            if (sequence > 0xFFFu) { return false; }
            result = (id & ~0xFFFull) | static_cast<UInt64>(sequence);
            return true;
        }

        /// <summary>判断 ID 是否携带非零时间戳且不含符号位。</summary>
        /// <param name="id">待检查 ID。</param>
        /// <returns>时间戳非零且最高位为 0 返回 true。</returns>
        [[nodiscard]] static bool IsValid(UInt64 id) noexcept
        {
            return id <= 0x7FFFFFFFFFFFFFFFull && Timestamp(id) != 0;
        }
    };
}  // namespace ASL::Runtime

// ---- 合并自 Runtime/LockFreeRing.h ----
// ============================================================================
//  ASL/Runtime/LockFreeRing.h
//  单生产者单消费者无锁环形队列：acquire/release 游标与定长 UInt64 存储
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  运行时事件线程与工作线程之间常用单生产者单消费者队列传递任务 ID。
//  互斥锁在高吞吐下引入上下文切换；本文件用两个原子游标配合 acquire/
//  release 内存序实现无锁 SPSC 环形缓冲，容量固定、失败显式返回 false，
//  边界等待由调用方决定，不在库内自旋阻塞。
// ============================================================================

#include "../Core/Types.h"

#include <atomic>
#include "RuntimeBitsPerfKernels.h"

namespace ASL::Runtime
{
    /// <summary>单生产者单消费者 UInt64 无锁环形队列。</summary>
    class LockFreeRing final
    {
    public:
        /// <summary>构造未绑定的空队列。</summary>
        LockFreeRing() noexcept = default;

        /// <summary>绑定外部数组并重置游标（须在无并发访问时调用）。</summary>
        /// <param name="storage">UInt64 数组。</param>
        /// <param name="capacity">容量，必须大于 0。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt64* storage, SizeType capacity) noexcept
        {
            if (storage == nullptr || capacity == 0) { return false; }
            storage_ = storage;
            capacity_ = capacity;
            head_.store(0, std::memory_order_relaxed);
            tail_.store(0, std::memory_order_relaxed);
            return true;
        }

        /// <summary>当前已入队但未出队的数量（并发下为近似值）。</summary>
        /// <returns>约为 tail-head 的元素数。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            const SizeType head = head_.load(std::memory_order_acquire);
            const SizeType tail = tail_.load(std::memory_order_acquire);
            return tail >= head ? tail - head : 0;
        }

        /// <summary>队列容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>只读快照判断是否为空（并发下为近似值）。</summary>
        /// <returns>快照为空返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return Size() == 0; }

        /// <summary>只读快照判断是否已满（并发下为近似值）。</summary>
        /// <returns>快照已满或未绑定返回 true。</returns>
        [[nodiscard]] bool IsFull() const noexcept
        {
            return storage_ == nullptr || Size() >= capacity_;
        }

        /// <summary>生产者尝试入队一个值。</summary>
        /// <param name="value">待入队值。</param>
        /// <returns>未满返回 true；已满或未绑定返回 false。</returns>
        [[nodiscard]] bool TryPush(UInt64 value) noexcept
        {
            if (storage_ == nullptr) { return false; }
            const SizeType head = head_.load(std::memory_order_relaxed);
            const SizeType tail = tail_.load(std::memory_order_acquire);
            if (tail - head >= capacity_) { return false; }
            storage_[tail % capacity_] = value;
            tail_.store(tail + 1, std::memory_order_release);
            return true;
        }

        /// <summary>消费者尝试出队一个值。</summary>
        /// <param name="value">成功时写入出队值。</param>
        /// <returns>非空返回 true；空队列或未绑定返回 false。</returns>
        [[nodiscard]] bool TryPop(UInt64& value) noexcept
        {
            if (storage_ == nullptr) { return false; }
            const SizeType head = head_.load(std::memory_order_acquire);
            const SizeType tail = tail_.load(std::memory_order_relaxed);
            if (head >= tail) { return false; }
            value = storage_[head % capacity_];
            head_.store(head + 1, std::memory_order_release);
            return true;
        }

        /// <summary>无并发访问时重置游标。</summary>
        void Reset() noexcept
        {
            head_.store(0, std::memory_order_relaxed);
            tail_.store(0, std::memory_order_relaxed);
        }

    private:
        UInt64* storage_ = nullptr;
        SizeType capacity_ = 0;
        std::atomic<SizeType> head_{ 0 };
        std::atomic<SizeType> tail_{ 0 };
    };
}  // namespace ASL::Runtime

// ---- 合并自 Runtime/IdHashFast.h（已移除 Fast 后缀）----
namespace ASL::Runtime
{
    /// <summary>顺序 ID 的打散与桶分配。</summary>
    /// <remarks>
    /// 自增 ID 的低位规律性强，直接取模会严重偏斜；
    /// 先做一次乘法混合再取模，可让连续 ID 均匀落到各个桶。
    /// </remarks>
    class IdHash final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IdHash() = delete;
        /// <summary>混合单个 ID。</summary>
        /// <param name="id">输入 ID。</param>
        /// <returns>混合后的值。</returns>
        [[nodiscard]] static UInt64 Hash(UInt64 id) noexcept
        {
            UInt64 value = id * 0x9E3779B97F4A7C15ull;
            value ^= value >> 29;
            value *= 0xBF58476D1CE4E5B9ull;
            value ^= value >> 32;
            return value;
        }
        /// <summary>映射到桶下标。</summary>
        /// <param name="id">输入 ID。</param>
        /// <param name="bucketCount">桶数。</param>
        /// <returns>桶下标；桶数为 0 返回 0。</returns>
        [[nodiscard]] static SizeType Bucket(UInt64 id, SizeType bucketCount) noexcept
        {
            if (bucketCount == 0) { return 0; }
            if ((bucketCount & (bucketCount - 1)) == 0)
            {
                return static_cast<SizeType>(Hash(id) & static_cast<UInt64>(bucketCount - 1));
            }
            return static_cast<SizeType>(Hash(id) % static_cast<UInt64>(bucketCount));
        }
        /// <summary>生成连续的伪随机序列（同一种子可复现）。</summary>
        /// <param name="seed">种子。</param>
        /// <param name="count">个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>写入个数。</returns>
        static SizeType Sequence(UInt64 seed, SizeType count, UInt64* output) noexcept
        {
            if (output == nullptr) { return 0; }
            UInt64 state = seed;
            for (SizeType i = 0; i < count; ++i)
            {
                state += 0x9E3779B97F4A7C15ull;
                output[i] = Hash(state);
            }
            return count;
        }
        /// <summary>把 64 位 ID 折成 32 位（保持低位分布）。</summary>
        /// <param name="id">输入 ID。</param>
        /// <returns>32 位值。</returns>
        [[nodiscard]] static UInt32 Fold(UInt64 id) noexcept
        {
            const UInt64 mixed = Hash(id);
            return static_cast<UInt32>(mixed ^ (mixed >> 32));
        }
    };
}
