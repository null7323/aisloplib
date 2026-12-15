#pragma once

/// <summary>
/// ScopedBuffer —— 带小缓冲优化（SBO, Small Buffer Optimization）的字节缓冲。
/// </summary>
/// <remarks>
/// 为什么需要 SBO：绝大多数短生命周期缓冲（序列化一段 header、拼一个 key、
/// 暂存一次网络包的前若干字节）都远小于一页。若每次都走 operator new，
/// 分配/释放的开销和堆碎片会主导耗时。把 InlineCapacity 个字节直接嵌在对象里，
/// 小数据零堆分配；只有超过阈值才切到堆，兼顾常见路径的极致成本与大数据能力。
///
/// 为什么移动内联数据必须逐字节搬移：内联字节的物理地址属于源对象自身，
/// 不是可转移的堆资源。若只把指针"偷"给目标，源对象析构或在栈上失效后，
/// 目标持有的指针立即悬垂。因此内联状态的移动必须 memcpy 一份到目标的内联数组；
/// 只有堆状态的 vector 才能真正移动（O(1) 接管缓冲区）。
///
/// 容量策略：内联时容量恒为 InlineCapacity；堆时容量由 std::vector 管理，
/// 扩容按 max(required, 当前容量 * 2, GrowthFloor) 几何增长，保证 Append 摊还 O(1)，
/// 且 std::vector::reserve 使容量单调不减。缩容（Resize 变小 / Clear）只改 size、
/// 保留容量，方便下一轮复用而不重新分配。
///
/// 选择 std::vector&lt;Byte&gt; 而非 std::unique_ptr&lt;Byte[]&gt; 作为堆存储：vector 自带
/// 容量信息和增长后的空间管理，省去手写容量字段与重新分配时的字节搬迁；
/// 移动 vector 是 noexcept 的 O(1) 操作，正适合本类的移动语义。
///
/// IsInline() 的判定严格按约定：Data() 指针是否落在内联数组的地址区间内。
/// 这样即使外部强制转成堆，判定也只取决于真实的数据来源，不依赖额外布尔标志。
///
/// 边界：InlineCapacity == 0 时 std::array&lt;Byte,0&gt; 不提供可用存储，
/// 构造起就强制走堆，IsInline() 恒为 false。空缓冲的 Data() 必须非 null，
/// 以便调用方安全地做 0 字节写入；堆状态且尚未分配时返回一个共享哨兵字节地址。
/// </remarks>
#include "../Core/Types.h"

#include <array>
#include <cstring>
#include <utility>
#include <vector>

namespace ASL::Buffers
{
    namespace Implementation
    {
        /// <summary>
        /// 堆状态但尚未分配（size == 0 且 vector 为空）时 Data() 返回的地址。
        /// 必须非 null：标准库的 memcpy 即使 n == 0 也要求传入有效指针，
        /// 返回该哨兵可让"可写 0 字节"的约定在 ASan 下也不越界。
        /// </summary>
        inline Byte ScopedBufferEmptyByte = 0;

        /// <summary>
        /// 把 length 个字节从 source 搬到 destination；源指针落在本缓冲内部时
        /// 区间可能重叠，用 memmove 而非 memcpy，避免未定义行为。
        /// </summary>
        inline void ScopedBufferCopyBytes(Byte* destination, const Byte* source, SizeType length, bool overlapping) noexcept
        {
            if (overlapping)
            {
                std::memmove(destination, source, length);
            }
            else
            {
                std::memcpy(destination, source, length);
            }
        }
    }

    /// <summary>带小缓冲优化的字节缓冲；InlineCapacity 为内联字节数，默认 256。</summary>
    template <SizeType InlineCapacity = 256>
    class ScopedBuffer final
    {
    public:
        /// <summary>内联容量（对外暴露，便于编译期判断 SBO 阈值）。</summary>
        static constexpr SizeType InlineSize = InlineCapacity;

    private:
        /// <summary>首次进入堆或从内联切到堆时的最小堆容量；InlineCapacity==0 时取 16。</summary>
        static constexpr SizeType GrowthFloor = InlineCapacity > 0 ? InlineCapacity : SizeType(16);

        /// <summary>内联存储：小数据直接放在对象内部，零堆分配。</summary>
        std::array<Byte, InlineCapacity> inlineStorage{};
        /// <summary>堆存储：size 恒等于逻辑 size_；容量由 vector 自行管理。</summary>
        std::vector<Byte> heapStorage;
        /// <summary>逻辑字节数（堆状态下与 heapStorage.size() 一致）。</summary>
        SizeType size_ = 0;
        /// <summary>当前是否使用堆存储；InlineCapacity==0 时构造起即为 true。</summary>
        bool usingHeap_ = false;

    public:
        /// <summary>构造空缓冲；InlineCapacity==0 时立刻处于堆状态。</summary>
        ScopedBuffer() noexcept
            : usingHeap_(InlineCapacity == 0)
        {
        }

        /// <summary>构造 size 个字节并用 fill 填充；size 为 0 时不分配。</summary>
        explicit ScopedBuffer(SizeType size, Byte fill = 0)
            : usingHeap_(InlineCapacity == 0)
        {
            Resize(size, fill);
        }

        /// <summary>从 data 拷贝 length 个字节；null 指针会被安全忽略。</summary>
        ScopedBuffer(const Byte* data, SizeType length)
            : usingHeap_(InlineCapacity == 0)
        {
            Assign(data, length);
        }

        /// <summary>
        /// 拷贝构造：小数据仍留在内联数组，大数据/已转堆的数据拷贝 vector。
        /// 保留源对象的存储状态，使 ForceHeap 后拷贝也能维持指针稳定语义。
        /// </summary>
        ScopedBuffer(const ScopedBuffer& other)
            : size_(other.size_)
            , usingHeap_(other.usingHeap_)
        {
            if (usingHeap_)
            {
                heapStorage = other.heapStorage;
            }
            else
            {
                inlineStorage = other.inlineStorage;
            }
        }

        /// <summary>
        /// 移动构造：堆数据 O(1) 接管 vector；内联数据逐字节搬到目标的内联数组。
        /// 源对象被重置为合法空缓冲（InlineCapacity&gt;0 时退回内联，立即可继续 Append）。
        /// </summary>
        ScopedBuffer(ScopedBuffer&& other) noexcept
            : size_(other.size_)
            , usingHeap_(other.usingHeap_)
        {
            if (usingHeap_)
            {
                heapStorage = std::move(other.heapStorage);
                other.size_ = 0;
                // InlineCapacity==0 不能退回内联；空堆状态由哨兵字节保证 Data() 非 null。
                if constexpr (InlineCapacity > 0)
                {
                    other.usingHeap_ = false;
                }
            }
            else
            {
                // 内联字节属于源对象，必须复制，偷指针会悬垂。
                inlineStorage = other.inlineStorage;
                other.size_ = 0;
            }
        }

        /// <summary>拷贝赋值：先复用当前容量，不够才切堆（见 Assign）。</summary>
        ScopedBuffer& operator=(const ScopedBuffer& other)
        {
            if (this == &other)
            {
                return *this;
            }
            Assign(other.Data(), other.Size());
            return *this;
        }

        /// <summary>移动赋值：堆状态接管源 vector 并释放自身旧堆；内联状态逐字节复制。</summary>
        ScopedBuffer& operator=(ScopedBuffer&& other) noexcept
        {
            if (this == &other)
            {
                return *this;
            }

            if (other.usingHeap_)
            {
                heapStorage = std::move(other.heapStorage);  // 同时释放自身旧堆内存
                usingHeap_ = true;
                size_ = other.size_;
                other.size_ = 0;
                if constexpr (InlineCapacity > 0)
                {
                    other.usingHeap_ = false;
                }
            }
            else
            {
                inlineStorage = other.inlineStorage;  // 逐字节搬移
                usingHeap_ = false;
                size_ = other.size_;
                std::vector<Byte> released;
                heapStorage.swap(released);           // swap 为 noexcept，释放旧堆内存
                other.size_ = 0;
            }
            return *this;
        }

        /// <summary>析构；vector 负责释放堆存储，内联存储随对象消失。</summary>
        ~ScopedBuffer() = default;

        /// <summary>返回可写数据指针；空缓冲保证非 null（内联数组首地址或哨兵）。</summary>
        [[nodiscard]] Byte* Data() noexcept
        {
            if (usingHeap_)
            {
                return heapStorage.empty() ? &Implementation::ScopedBufferEmptyByte : heapStorage.data();
            }
            return inlineStorage.data();
        }

        /// <summary>返回只读数据指针；空缓冲保证非 null。</summary>
        [[nodiscard]] const Byte* Data() const noexcept
        {
            if (usingHeap_)
            {
                return heapStorage.empty() ? &Implementation::ScopedBufferEmptyByte : heapStorage.data();
            }
            return inlineStorage.data();
        }

        /// <summary>当前逻辑字节数。</summary>
        [[nodiscard]] SizeType Size() const noexcept
        {
            return size_;
        }

        /// <summary>当前容量：内联时为 InlineCapacity，堆时为 vector::capacity()。</summary>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return usingHeap_ ? heapStorage.capacity() : InlineCapacity;
        }

        /// <summary>是否没有有效字节。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return size_ == 0;
        }

        /// <summary>
        /// 是否使用内联存储：判定依据是 Data() 指针是否落在内联数组地址区间内。
        /// InlineCapacity==0 时该区间为空，恒为 false。
        /// 地址先转 NativeUnsignedInteger 整数域再比较/相减，避免对 void* 做指针算术。
        /// </summary>
        [[nodiscard]] bool IsInline() const noexcept
        {
            if constexpr (InlineCapacity == 0)
            {
                return false;
            }
            else
            {
                const auto address = reinterpret_cast<NativeUnsignedInteger>(Data());
                const auto begin = reinterpret_cast<NativeUnsignedInteger>(inlineStorage.data());
                return address >= begin && (address - begin) < InlineCapacity;
            }
        }

        /// <summary>是否使用堆存储（IsInline 的取反）。</summary>
        [[nodiscard]] bool IsHeap() const noexcept { return !IsInline(); }

        /// <summary>
        /// 调整为 newSize 字节。缩小时只改 size、保留容量；扩容时新增字节用 fill 填充。
        /// </summary>
        void Resize(SizeType newSize, Byte fill = 0)
        {
            if (newSize <= size_)
            {
                size_ = newSize;
                if (usingHeap_)
                {
                    heapStorage.resize(newSize);
                }
                return;
            }

            EnsureCapacity(newSize);

            if (usingHeap_)
            {
                heapStorage.resize(newSize, fill);
            }
            else
            {
                for (SizeType index = size_; index < newSize; ++index)
                {
                    inlineStorage[index] = fill;
                }
            }
            size_ = newSize;
        }

        /// <summary>只扩不缩；不超过当前容量时不做任何动作。</summary>
        void Reserve(SizeType capacity)
        {
            if (capacity <= Capacity())
            {
                return;
            }
            EnsureCapacity(capacity);
        }

        /// <summary>清空逻辑内容但保留容量。</summary>
        void Clear() noexcept { Resize(0); }

        /// <summary>
        /// 追加 length 个字节。data 为 null 但 length&gt;0 时安全忽略（不抛异常、不改变内容）；
        /// 源区间与本缓冲重叠时用 memmove，保证自追加也正确。
        /// </summary>
        void Append(const Byte* data, SizeType length)
        {
            if (length == 0 || data == nullptr)
            {
                return;
            }

            const SizeType offset = SourceOffset(data);
            const bool overlapping = offset != InvalidIndex;
            const SizeType oldSize = size_;
            const SizeType newSize = oldSize + length;

            EnsureCapacity(newSize);

            const Byte* source = overlapping ? (Data() + offset) : data;
            if (usingHeap_)
            {
                heapStorage.resize(newSize);
                Implementation::ScopedBufferCopyBytes(heapStorage.data() + oldSize, source, length, overlapping);
            }
            else
            {
                Implementation::ScopedBufferCopyBytes(inlineStorage.data() + oldSize, source, length, overlapping);
            }
            size_ = newSize;
        }

        /// <summary>追加单个字节。</summary>
        void AppendByte(Byte value)
        {
            Append(&value, 1);
        }

        /// <summary>
        /// 用 data/length 替换内容。先复用当前容量，不够才切堆；
        /// null 指针会被安全忽略（注释同 Append）。
        /// </summary>
        void Assign(const Byte* data, SizeType length)
        {
            if (length == 0)
            {
                size_ = 0;
                if (usingHeap_)
                {
                    heapStorage.clear();
                }
                return;
            }
            if (data == nullptr)
            {
                return;
            }

            const SizeType offset = SourceOffset(data);
            const bool overlapping = offset != InvalidIndex;

            EnsureCapacity(length);

            const Byte* source = overlapping ? (Data() + offset) : data;
            if (usingHeap_)
            {
                heapStorage.resize(length);
                Implementation::ScopedBufferCopyBytes(heapStorage.data(), source, length, overlapping);
            }
            else
            {
                Implementation::ScopedBufferCopyBytes(inlineStorage.data(), source, length, overlapping);
            }
            size_ = length;
        }

        /// <summary>
        /// 放弃内联、强制转堆，用于测试或需要指针在后续扩容中保持稳定的场景。
        /// 内容逐字节搬到 vector，转堆后 IsHeap() 必为 true（空缓冲由哨兵字节保证）。
        /// </summary>
        void ForceHeap()
        {
            if (usingHeap_)
            {
                return;
            }
            heapStorage.resize(size_);
            if (size_ > 0)
            {
                std::memcpy(heapStorage.data(), inlineStorage.data(), size_);
            }
            usingHeap_ = true;
        }

    private:
        /// <summary>按几何策略保证容量至少为 required；必要时把内联数据搬到堆。</summary>
        void EnsureCapacity(SizeType required)
        {
            const SizeType current = Capacity();
            if (required <= current)
            {
                return;
            }

            SizeType newCapacity = current > 0 ? current * 2 : GrowthFloor;
            if (newCapacity < required)
            {
                newCapacity = required;
            }
            if (newCapacity < GrowthFloor)
            {
                newCapacity = GrowthFloor;
            }

            heapStorage.reserve(newCapacity);

            if (!usingHeap_)
            {
                heapStorage.resize(size_);
                if (size_ > 0)
                {
                    std::memcpy(heapStorage.data(), inlineStorage.data(), size_);
                }
                usingHeap_ = true;
            }
        }

        /// <summary>
        /// 若 source 指向本缓冲当前有效区间内，返回其相对偏移；否则返回 InvalidIndex。
        /// 用于在扩容/切堆可能使指针失效前记录偏移，扩容后据此重新定位源指针。
        /// const 指针直接转整数，用 NativeUnsignedInteger 规避 const void* 丢失限定符。
        /// </summary>
        [[nodiscard]] SizeType SourceOffset(const Byte* source) const noexcept
        {
            if (source == nullptr || size_ == 0)
            {
                return InvalidIndex;
            }
            const auto sourceAddress = reinterpret_cast<NativeUnsignedInteger>(source);
            const auto baseAddress = reinterpret_cast<NativeUnsignedInteger>(Data());
            if (sourceAddress >= baseAddress && (sourceAddress - baseAddress) < size_)
            {
                return static_cast<SizeType>(sourceAddress - baseAddress);
            }
            return InvalidIndex;
        }
    };
}  // namespace ASL::Buffers
