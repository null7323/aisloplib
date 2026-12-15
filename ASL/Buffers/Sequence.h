#pragma once

// ============================================================================
//  ASL/Buffers/Sequence.h
//  多段只读序列 —— ReadOnlySequence<T> / SequenceReader<T>
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Buffers.ReadOnlySequence<T>        → Buffers::ReadOnlySequence<T>
//    System.Buffers.SequencePosition           → Buffers::SequencePosition
//    System.Buffers.ReadOnlySequenceSegment<T> → Buffers::ReadOnlySequenceSegment<T>
//    System.Buffers.SequenceReader<T>          → Buffers::SequenceReader<T>
//    System.Buffers.BuffersExtensions          → Buffers::BuffersExtensions
//
//  为什么要多段
//  --------------------------------------------------------------------------
//  IO::Pipelines 里那个 ReadOnlySequence 是"一段连续内存"的简化版：够用，
//  但网络/解压/环形缓冲拿到的数据天然被切成很多块，拼成连续内存就要拷贝。
//  这里实现真正的分段版本：逻辑上是一整串，物理上是链在一起的内存块，
//  遍历时按段走，永远不拷贝。
//
//  几个刻意的取舍
//  --------------------------------------------------------------------------
//  * **不拥有内存**：ReadOnlySequence 只是"段指针 + 偏移"的视图（8 字节一份
//    位置信息），寿命由调用方保证——与 .NET 一致。需要自己管内存时用下面的
//    SequenceBuilder / SequenceSegment，那里有所有权。
//  * **不做运行索引（RunningIndex）**：.NET 的段里存"本段起始的全局偏移"，
//    于是 Length() 是 O(1)。代价是用户必须维护它，改一段就要重排后面所有段。
//    这里改成遍历求和：段数通常是个位数（典型的 Pipe 一次就 2~4 段），
//    走一遍比维护索引更不容易错。Length()/GetPosition() 因此是 O(段数)。
//  * **单段可以退化成裸 Span**：只包一段内存时不必造一个段对象，
//    ReadOnlySequence(Span) 直接记"数据指针 + 偏移"，省一次分配。
//    为此内部有一个 spanBacked 标志位——它是整个类唯一的状态位。
//  * **SequenceReader 的游标是增量前进的**：Advance 只沿着段链走，
//    不重新从头数；只有 Rewind（往回退）才付出 O(段数) 的重定位代价。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../Memory/Allocator.h"
#include "../Memory/Pointer.h"
#include "MemoryExtensions.h"

#include <cstring>
#include <type_traits>
#include <utility>

namespace ASL::Buffers
{
    // ========================================================================
    //  主机字节序（编译期判定，用于多字节整数读取）
    // ========================================================================
    namespace Implementation
    {
        /// <summary>编译期判断主机是否小端，用于决定多字节整数读取时要不要翻转字节序。</summary>
        /// <returns>小端返回 true。GCC/Clang 上按 <c>__BYTE_ORDER__</c> 判定，其它编译器（含 MSVC）一律返回 true。</returns>
        /// <remarks><c>constexpr</c>，无运行时开销；在非小端且未定义字节序宏的平台上会给出错误结论，属已知取舍。</remarks>
        [[nodiscard]] constexpr bool HostIsLittleEndian() noexcept
        {
#if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__)
            return __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__;
#else
            // MSVC / 其它编译器：Windows 与主流平台都是小端
            return true;
#endif
        }
    }  // namespace Implementation

    // ========================================================================
    //  SequencePosition —— 序列里的一个位置
    //
    //  对 = (段对象, 段内偏移)。单段（裸 Span）序列里两个位置共享同一个
    //  数据指针，偏移就是字节/元素下标。比较只需比较这两个字段。
    // ========================================================================
    /// <summary>类型 <c>SequencePosition</c>：职责与用法见下列公开成员。</summary>
    class SequencePosition
    {
    private:
        /// <summary>段对象地址；裸内存单段时是内存首地址，空序列时为 nullptr。</summary>
        const void* object = nullptr;
        /// <summary>段内偏移，单位是元素个数（不是字节）。</summary>
        SizeType index = 0;

    public:
        /// <summary>构造空位置：<c>object</c> 为 nullptr、偏移为 0。</summary>
        /// <remarks>空序列的起点与终点都是这个值，因此默认构造的两个位置互相相等。</remarks>
        constexpr SequencePosition() noexcept = default;

        /// <summary>用“段指针 + 段内偏移”构造位置。</summary>
        /// <param name="segmentOrMemory">
        /// 段对象地址（多段/段对象模式）或内存首地址（裸内存单段模式）；不参与类型检查，由使用方保证一致。
        /// </param>
        /// <param name="offset">段内偏移，单位是元素个数；必须不大于该段可见长度，否则取不到有效数据。</param>
        constexpr SequencePosition(const void* segmentOrMemory, SizeType offset) noexcept
            : object(segmentOrMemory)
            , index(offset)
        {}

        /// <summary>段对象（或裸内存的首地址）；空序列为 nullptr</summary>
        /// <returns>不透明指针，需由使用方按构造时的语义转回具体类型。</returns>
        [[nodiscard]] constexpr const void* GetObject() const noexcept
        {
            return object;
        }

        /// <summary>段内偏移（元素个数，不是字节）</summary>
        /// <returns>偏移值；与 <c>GetObject()</c> 一起才能唯一确定位置。</returns>
        [[nodiscard]] constexpr SizeType GetInteger() const noexcept
        {
            return index;
        }

        /// <summary>判断两个位置是否完全相同（段指针与偏移都相等）。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>两个字段同时相等时为 true；不同序列里偏移相同的两个位置并不相等。</returns>
        /// <remarks>只支持相等比较，没有大小关系——与 .NET 的 <c>SequencePosition</c> 一致，不能用来排序。</remarks>
        [[nodiscard]] friend constexpr bool operator==(const SequencePosition& left,
                                                       const SequencePosition& right) noexcept
        {
            return left.object == right.object && left.index == right.index;
        }

        /// <summary>判断两个位置是否不同。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>任一字段不同则为 true，等价于 <c>!(left == right)</c>。</returns>
        [[nodiscard]] friend constexpr bool operator!=(const SequencePosition& left,
                                                       const SequencePosition& right) noexcept
        {
            return !(left == right);
        }
    };

    // ========================================================================
    //  ReadOnlySequenceSegment<T> —— 链上的一段（用户可派生）
    //
    //  与 .NET 同形：Memory 是这一段可见的视图，Next 是下一段。
    //  故意做成"受保护的 setter + 公开的 getter"，派生类在构造时填好即可，
    //  序列本身不会改动段。
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ReadOnlySequenceSegment</c>：职责与用法见下列公开成员。</summary>
    class ReadOnlySequenceSegment
    {
    protected:
        /// <summary>构造空段：内存视图为空、下一段为 nullptr。</summary>
        /// <remarks>受保护：只能由派生类构造，序列本身不会创建段对象（段的生命周期完全归调用方）。</remarks>
        ReadOnlySequenceSegment() noexcept = default;

        /// <summary>析构段；派生类负责在此释放自己持有的缓冲区。</summary>
        /// <remarks>
        /// 非虚且受保护，因此不要通过 <c>ReadOnlySequenceSegment*</c> 去 delete 派生对象（行为未定义）。
        /// 需要自动管理内存时用 <c>SequenceSegment</c>。
        /// </remarks>
        ~ReadOnlySequenceSegment() = default;

        /// <summary>设置本段对外可见的内存区间，派生类在构造阶段调用一次即可。</summary>
        /// <param name="value">
        /// 本段的只读视图；必须指向寿命长于段对象的内存（序列不持有它）。
        /// 允许为空（零长度段），但空段会让遍历停滞，通常不应出现。
        /// </param>
        void SetMemory(Collections::Span<const T> value) noexcept
        {
            memory = value;
        }

        /// <summary>接上下一段，把本段与后续段串成链。</summary>
        /// <param name="value">下一段，可为 nullptr 表示本段是链尾；只存裸指针，不获得所有权。</param>
        /// <remarks>序列构造后不应再改链：改了会让已建立的 <c>ReadOnlySequence</c> 视图失去一致性。</remarks>
        void SetNext(ReadOnlySequenceSegment* value) noexcept
        {
            nextSegment = value;
        }

    public:
        /// <summary>构造 <c>ReadOnlySequenceSegment</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ReadOnlySequenceSegment&amp;</c>。</param>
        ReadOnlySequenceSegment(const ReadOnlySequenceSegment&) = delete;
        /// <summary>禁用拷贝赋值：段是链上的节点，复制会破坏“一段一份地址”的定位假设。</summary>
        ReadOnlySequenceSegment& operator=(const ReadOnlySequenceSegment&) = delete;

        /// <summary>读取本段的内存视图。</summary>
        /// <returns>构造时通过 <c>SetMemory</c> 设定的只读区间（<c>Span</c> 是轻量视图，不拷贝）。</returns>
        [[nodiscard]] Collections::Span<const T> Memory() const noexcept
        {
            return memory;
        }

        /// <summary>读取链上的下一段。</summary>
        /// <returns>下一段的裸指针；链尾返回 nullptr。</returns>
        [[nodiscard]] ReadOnlySequenceSegment* Next() const noexcept
        {
            return nextSegment;
        }

    private:
        /// <summary>本段可见的内存视图，由派生类通过 <c>SetMemory</c> 设置。</summary>
        Collections::Span<const T> memory;
        /// <summary>下一段的裸指针（不拥有），末尾为 nullptr。</summary>
        ReadOnlySequenceSegment* nextSegment = nullptr;
    };

    // ========================================================================
    //  ReadOnlySequence<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ReadOnlySequence</c>：职责与用法见下列公开成员。</summary>
    class ReadOnlySequence
    {
    public:
        /// <summary>别名 <c>ElementType</c>：等价于声明中的目标类型。</summary>
        using ElementType = T;
        /// <summary>别名 <c>SegmentType</c>：等价于声明中的目标类型。</summary>
        using SegmentType = ReadOnlySequenceSegment<T>;

    private:
        /// <summary>起点位置（含），指向首段与段内偏移。</summary>
        SequencePosition firstPosition;
        SequencePosition lastPosition;   // 不含（半开区间 [first, last)）
        /// <summary>是否为“裸内存单段”模式：此时位置里的指针是元素地址而非段对象地址。</summary>
        bool spanBacked = false;

        /// <summary>取首段对象。</summary>
        /// <returns>首段指针；空序列返回 nullptr。</returns>
        /// <remarks>
        /// 只在非 <c>spanBacked</c> 模式下有意义：裸内存模式里位置存的是 <c>const T*</c>，
        /// 强转成段类型会得到无效指针，因此调用前必须先确认 <c>!IsSpanBacked()</c>。
        /// </remarks>
        [[nodiscard]] SegmentType* FirstSegment() const noexcept
        {
            return static_cast<SegmentType*>(const_cast<void*>(firstPosition.GetObject()));
        }

        /// <summary>取末段对象（尾位置所在段）。</summary>
        /// <returns>末段指针；空序列返回 nullptr。</returns>
        /// <remarks>同样只适用于段对象模式；末段可能等于首段（单段序列）。</remarks>
        [[nodiscard]] SegmentType* LastSegment() const noexcept
        {
            return static_cast<SegmentType*>(const_cast<void*>(lastPosition.GetObject()));
        }

        /// <summary>内部统一构造：直接写入首尾位置与模式标志，不做任何校验。</summary>
        /// <param name="start">起点位置（含），需与 <paramref name="rawMemory"/> 的模式一致。</param>
        /// <param name="end">终点位置（不含），必须在同一条段链上且不早于起点。</param>
        /// <param name="rawMemory">true 表示位置里存的是元素地址（裸内存），false 表示存的是段对象地址。</param>
        /// <remarks>供 <c>Slice</c> 等成员复用以保留模式；传错参数会得到自相矛盾的视图。</remarks>
        ReadOnlySequence(SequencePosition start, SequencePosition end, bool rawMemory) noexcept
            : firstPosition(start)
            , lastPosition(end)
            , spanBacked(rawMemory)
        {}

    public:
        /// <summary>构造空序列（首尾位置相同，长度为 0，段对象模式）。</summary>
        /// <remarks>对空序列调用 <c>FirstSpan</c>/<c>Length</c> 都得到空/0，不会解引用空指针。</remarks>
        ReadOnlySequence() noexcept = default;

        /// <summary>单段构造：不造段对象，直接记一段裸内存（不拷贝、不拥有）</summary>
        /// <param name="memory">
        /// 外部提供的只读视图；序列只记录其地址与长度，调用方必须保证内存在本序列使用期间有效。
        /// 允许为空视图（得到空序列）。
        /// </param>
        /// <remarks>
        /// 最省一次分配的构造方式，适合“手里已经是一整块内存”的场景（如 <c>Span</c> 切片）。
        /// 注意此模式下不能调用 <c>FirstSegment</c>，遍历与拷贝会走裸内存分支。
        /// </remarks>
        explicit ReadOnlySequence(Collections::Span<const T> memory) noexcept
            : firstPosition(memory.Data(), 0)
            , lastPosition(memory.Data(), memory.Count())
            , spanBacked(true)
        {}

        /// <summary>单段构造：给定一个段对象，覆盖它的全部可见区域</summary>
        /// <param name="segment">已配置好 <c>Memory</c> 的段对象；序列不持有它，必须比序列活得久。</param>
        /// <remarks>区间是 <c>[0, segment.Memory().Count())</c>；只覆盖一段，<c>Next</c> 链会被忽略。</remarks>
        explicit ReadOnlySequence(SegmentType& segment) noexcept
            : firstPosition(&segment, 0)
            , lastPosition(&segment, segment.Memory().Count())
        {}

        /// <summary>分段构造：首位置 / 尾位置（尾位置不含）</summary>
        /// <param name="start">起点位置（含），必须是链上某段的有效偏移。</param>
        /// <param name="end">终点位置（不含），必须在同一条链上且不早于起点；等于起点即空序列。</param>
        /// <remarks>
        /// 构造不做任何校验：位置来自别的链、或起点在终点之后，都会得到未定义行为（长度下溢或读到越界段）。
        /// 位置通常由 <c>GetPosition</c>/<c>Start</c>/<c>End</c> 取得。
        /// </remarks>
        ReadOnlySequence(SequencePosition start, SequencePosition end) noexcept
            : firstPosition(start)
            , lastPosition(end)
        {}

        // --------------------------------------------------------------------
        //  基本查询
        // --------------------------------------------------------------------
        /// <summary>序列是否为空。</summary>
        /// <returns>首尾位置完全相同（含指针与偏移）时为 true。</returns>
        /// <remarks>O(1)；切片得到的零长度序列也返回 true，无需先看 <c>Length</c>。</remarks>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return firstPosition == lastPosition;
        }

        /// <summary>是否只有一段（含"裸内存"单段）</summary>
        /// <returns>首尾位置指向同一个对象（同一段或同一块内存）时为 true。</returns>
        /// <remarks>空序列也返回 true（两者都是 nullptr）；判断“需要跨段遍历”应结合 <c>IsEmpty</c>。</remarks>
        [[nodiscard]] bool IsSingleSegment() const noexcept
        {
            return firstPosition.GetObject() == lastPosition.GetObject();
        }

        /// <summary>是否是"裸内存"单段（没有段对象）</summary>
        /// <returns>由 <c>Span</c> 直接构造时为 true；由段对象或分段构造时为 false（含空序列）。</returns>
        /// <remarks>决定 <c>FirstSpan</c>/<c>TryGet</c> 走哪条分支，也决定位置里的指针含义，诊断时值得先看它。</remarks>
        [[nodiscard]] bool IsSpanBacked() const noexcept
        {
            return spanBacked;
        }

        /// <summary>读取起点位置（含）。</summary>
        /// <returns>位置副本，可直接传给 <c>Slice</c>/<c>GetOffset</c>/<c>TryGet</c>。</returns>
        [[nodiscard]] SequencePosition Start() const noexcept
        {
            return firstPosition;
        }

        /// <summary>尾位置（不含），对应 .NET 的 End</summary>
        /// <returns>终点位置副本；它指向最后一个有效元素之后，因此不能直接用来取值。</returns>
        [[nodiscard]] SequencePosition End() const noexcept
        {
            return lastPosition;
        }

        /// <summary>起点位置的别名。</summary>
        /// <returns>与 <c>Start()</c> 完全相同，命名对齐 .NET 的 <c>ReadOnlySequence.First</c>。</returns>
        [[nodiscard]] SequencePosition First() const noexcept
        {
            return firstPosition;
        }

        /// <summary>尾位置的别名。</summary>
        /// <returns>与 <c>End()</c> 完全相同，命名对齐 .NET 的 <c>ReadOnlySequence.Last</c>。</returns>
        [[nodiscard]] SequencePosition Last() const noexcept
        {
            return lastPosition;
        }

        // --------------------------------------------------------------------
        //  长度（O(段数)）
        // --------------------------------------------------------------------
        /// <summary>序列的总元素个数。</summary>
        /// <returns>元素总数；空序列为 0，单段为 <c>last.index - first.index</c>。</returns>
        /// <remarks>
        /// 与 .NET 不同：没有维护“段起始的全局偏移”，因此这里要沿链遍历求和，复杂度 O(段数) 而不是 O(1)，
        /// 结果也不缓存。循环里反复取长度时请自己保存一份。
        /// </remarks>
        [[nodiscard]] SizeType Length() const noexcept
        {
            if (firstPosition.GetObject() == nullptr)
            {
                return 0;
            }
            if (IsSingleSegment())
            {
                return lastPosition.GetInteger() - firstPosition.GetInteger();
            }

            SegmentType* segment = FirstSegment();
            // 首段：从 first.index 到段尾
            SizeType total = segment->Memory().Count() - firstPosition.GetInteger();
            // 中间段：整段
            for (SegmentType* current = segment->Next(); current != nullptr && current != LastSegment();
                 current = current->Next())
            {
                total += current->Memory().Count();
            }
            // 末段：只算到 last.index
            total += lastPosition.GetInteger();
            return total;
        }

        // --------------------------------------------------------------------
        //  段视图
        // --------------------------------------------------------------------
        /// <summary>第一段可见区间（不含后续段）。</summary>
        /// <returns>
        /// 起点到首段末尾的只读视图：单段时就是整段可见区间，多段时到该段末尾为止。
        /// 空序列返回空 <c>Span</c>。
        /// </returns>
        /// <remarks>
        /// 常用于“先把能连续处理的部分处理掉”。裸内存模式下一次返回整条序列。
        /// 视图指向原始内存，序列失效后不可再用。
        /// </remarks>
        [[nodiscard]] Collections::Span<const T> FirstSpan() const noexcept
        {
            if (IsEmpty())
            {
                return Collections::Span<const T>();
            }
            if (spanBacked)
            {
                return Collections::Span<const T>(static_cast<const T*>(firstPosition.GetObject()) +
                                                       firstPosition.GetInteger(),
                                                   Length());
            }
            SegmentType* segment = FirstSegment();
            const SizeType from = firstPosition.GetInteger();
            const SizeType to = IsSingleSegment() ? lastPosition.GetInteger() : segment->Memory().Count();
            return segment->Memory().SubSpan(from, to - from);
        }

        /// <summary>最后一段可见区间。</summary>
        /// <returns>
        /// 多段时返回末段从 0 到 <c>last.index</c> 的部分；单段时返回起点到终点的可见区间；
        /// 裸内存模式下与 <c>FirstSpan</c> 相同；空序列返回空 <c>Span</c>。
        /// </returns>
        /// <remarks>适合从尾部取数据（如解析尾部魔数）；同样指向原始内存，不拷贝。</remarks>
        [[nodiscard]] Collections::Span<const T> LastSpan() const noexcept
        {
            if (IsEmpty())
            {
                return Collections::Span<const T>();
            }
            if (spanBacked)
            {
                return FirstSpan();
            }
            SegmentType* segment = LastSegment();
            if (IsSingleSegment())
            {
                return segment->Memory().SubSpan(firstPosition.GetInteger(),
                                                 lastPosition.GetInteger() - firstPosition.GetInteger());
            }
            return segment->Memory().SubSpan(0, lastPosition.GetInteger());
        }

        // --------------------------------------------------------------------
        //  定位
        // --------------------------------------------------------------------

        /// <summary>全局偏移 → 位置；offset 超出长度时返回尾位置</summary>
        /// <param name="offset">从序列起点算起的元素偏移（不是字节）；0 表示起点，传大于等于 <c>Length()</c> 的值会被夹到末尾。</param>
        /// <returns>
        /// 对应位置。裸内存或单段时 O(1)；多段时沿链走一遍，O(段数)。
        /// </returns>
        /// <remarks>不抛异常：越界只会夹到 <c>End()</c>，因此“取第 n 个元素”前要自行确认 n 小于长度。</remarks>
        [[nodiscard]] SequencePosition GetPosition(SizeType offset) const noexcept
        {
            if (offset == 0 || IsEmpty())
            {
                return firstPosition;
            }
            if (spanBacked)
            {
                const SizeType total = lastPosition.GetInteger() - firstPosition.GetInteger();
                const SizeType actual = offset < total ? offset : total;
                return SequencePosition(firstPosition.GetObject(), firstPosition.GetInteger() + actual);
            }
            if (IsSingleSegment())
            {
                const SizeType total = lastPosition.GetInteger() - firstPosition.GetInteger();
                const SizeType actual = offset < total ? offset : total;
                return SequencePosition(firstPosition.GetObject(), firstPosition.GetInteger() + actual);
            }

            SizeType remaining = offset;
            SegmentType* segment = FirstSegment();
            SizeType index = firstPosition.GetInteger();
            while (segment != nullptr)
            {
                const SizeType available = segment->Memory().Count() - index;
                if (remaining < available)
                {
                    return SequencePosition(segment, index + remaining);
                }
                if (segment == LastSegment())
                {
                    return lastPosition;
                }
                remaining -= available;
                segment = segment->Next();
                index = 0;
            }
            return lastPosition;
        }

        /// <summary>位置 → 全局偏移；位置不属于本序列时返回 InvalidIndex</summary>
        /// <param name="position">要换算的位置，通常来自 <c>Start</c>/<c>End</c>/<c>GetPosition</c> 或遍历中的 <c>TryGet</c>。</param>
        /// <returns>从起点算起的元素偏移；位置不在本序列的链上时返回 <c>InvalidIndex</c>。</returns>
        /// <remarks>
        /// 段对象模式下沿链累加，O(段数)；裸内存模式直接相减，<b>不校验归属</b>，
        /// 传入别处的位置会得到负数回绕而成的巨大值（与 .NET 抛 <c>ArgumentOutOfRangeException</c> 不同）。
        /// 偏移 0 对应的位置就是 <c>Start()</c>。
        /// </remarks>
        [[nodiscard]] SizeType GetOffset(SequencePosition position) const noexcept
        {
            if (spanBacked)
            {
                return position.GetInteger() - firstPosition.GetInteger();
            }
            if (position.GetObject() == firstPosition.GetObject())
            {
                return position.GetInteger() - firstPosition.GetInteger();
            }

            SizeType total = FirstSegment()->Memory().Count() - firstPosition.GetInteger();
            for (SegmentType* segment = FirstSegment()->Next(); segment != nullptr; segment = segment->Next())
            {
                if (segment == position.GetObject())
                {
                    return total + position.GetInteger();
                }
                total += segment->Memory().Count();
            }
            return InvalidIndex;
        }

        // --------------------------------------------------------------------
        //  切片
        // --------------------------------------------------------------------
        /// <summary>按全局偏移切出子序列。</summary>
        /// <param name="start">起始元素偏移，从 0 开始；大于总长度时返回空序列（不抛异常）。</param>
        /// <param name="length">期望长度，单位元素；超过剩余长度时自动截断到末尾。</param>
        /// <returns>新的 <c>ReadOnlySequence</c> 视图，共享原内存、不拷贝，并沿用原来的模式（裸内存/段对象）。</returns>
        /// <remarks>内部两次 <c>GetPosition</c>，O(段数)；切出的视图寿命不超过原序列。</remarks>
        [[nodiscard]] ReadOnlySequence Slice(SizeType start, SizeType length) const noexcept
        {
            const SizeType total = Length();
            if (start > total)
            {
                return ReadOnlySequence();
            }
            const SizeType available = total - start;
            const SizeType count = length > available ? available : length;
            return ReadOnlySequence(GetPosition(start), GetPosition(start + count), spanBacked);
        }

        /// <summary>从指定偏移切到序列末尾。</summary>
        /// <param name="start">起始元素偏移，从 0 开始；大于等于总长度时得到空序列。</param>
        /// <returns>等价于 <c>Slice(start, Length())</c>，共享原内存、不拷贝。</returns>
        [[nodiscard]] ReadOnlySequence Slice(SizeType start) const noexcept
        {
            return Slice(start, Length());
        }

        /// <summary>从给定位置切到序列末尾。</summary>
        /// <param name="startPosition">起点位置，应来自本序列（<c>Start</c>/<c>GetPosition</c>/<c>TryGet</c> 产出）。</param>
        /// <returns>以该位置为起点、到原尾位置结束的视图。</returns>
        /// <remarks>不校验位置归属与顺序：传外部位置会得到非法视图。典型用途是“已读部分之后剩下的部分”。</remarks>
        [[nodiscard]] ReadOnlySequence Slice(SequencePosition startPosition) const noexcept
        {
            return ReadOnlySequence(startPosition, lastPosition, spanBacked);
        }

        /// <summary>从给定位置起切出指定长度。</summary>
        /// <param name="startPosition">起点位置；不属于本序列时返回空序列（由 <c>GetOffset</c> 判定）。</param>
        /// <param name="length">期望长度，单位元素；超出到末尾的部分会被截断。</param>
        /// <returns>子序列视图，共享内存不拷贝。</returns>
        /// <remarks>比偏移版本多一次归属检查，代价是额外的 O(段数) 定位。</remarks>
        [[nodiscard]] ReadOnlySequence Slice(SequencePosition startPosition, SizeType length) const noexcept
        {
            const SizeType offset = GetOffset(startPosition);
            if (offset == InvalidIndex)
            {
                return ReadOnlySequence();
            }
            const SizeType total = Length();
            const SizeType available = total > offset ? total - offset : 0;
            const SizeType count = length > available ? available : length;
            return ReadOnlySequence(startPosition, GetPosition(offset + count), spanBacked);
        }

        /// <summary>按两端位置切出子区间（半开区间，尾位置不含）。</summary>
        /// <param name="startPosition">起点位置（含）。</param>
        /// <param name="endPosition">终点位置（不含），必须在同一条链上且不早于起点。</param>
        /// <returns>直接以两端位置构造的视图，不复制数据。</returns>
        /// <remarks>
        /// 最省的切片形式（不做任何检查、不定长）：可以一次跨多段；
        /// 位置顺序颠倒或来自别的序列时行为未定义。需要容错时用带长度的重载。
        /// </remarks>
        [[nodiscard]] ReadOnlySequence Slice(SequencePosition startPosition,
                                            SequencePosition endPosition) const noexcept
        {
            return ReadOnlySequence(startPosition, endPosition, spanBacked);
        }

        // --------------------------------------------------------------------
        //  逐段遍历：取 [position, 段尾) 这一段，并把 position 推到下一段开头
        // --------------------------------------------------------------------

        /// <summary>段走完（或位置越界）返回 false</summary>
        /// <param name="position">
        /// 输入输出参数：传入当前位置，成功后推进到下一段的开头（最后一段则推进到尾位置）。
        /// 初始值应为 <c>Start()</c>；传 nullptr 位置表示已结束。
        /// </param>
        /// <param name="span">输出参数：本次可取到的连续区间，即 <c>[position, 段尾)</c>；失败时不修改。</param>
        /// <returns>还有数据可取返回 true，已到末尾（或位置越界）返回 false。</returns>
        /// <remarks>
        /// 这是“逐段处理”的迭代协议，配合 <c>while (seq.TryGet(pos, span))</c> 使用。
        /// 返回的 <c>Span</c> 直接指向原始内存，不能在序列失效后使用；位置必须是本序列产出的，否则行为未定义。
        /// </remarks>
        bool TryGet(SequencePosition& position, Collections::Span<const T>& span) const noexcept
        {
            if (position.GetObject() == nullptr || position == lastPosition)
            {
                return false;
            }
            if (spanBacked)
            {
                const SizeType from = position.GetInteger();
                if (from >= lastPosition.GetInteger())
                {
                    return false;
                }
                span = Collections::Span<const T>(static_cast<const T*>(firstPosition.GetObject()) + from,
                                                 lastPosition.GetInteger() - from);
                position = lastPosition;
                return true;
            }

            SegmentType* segment = static_cast<SegmentType*>(const_cast<void*>(position.GetObject()));
            const SizeType from = position.GetInteger();
            if (segment == LastSegment())
            {
                if (from >= lastPosition.GetInteger())
                {
                    return false;
                }
                span = segment->Memory().SubSpan(from, lastPosition.GetInteger() - from);
                position = lastPosition;
                return true;
            }
            if (from >= segment->Memory().Count())
            {
                return false;
            }
            span = segment->Memory().SubSpan(from);
            SegmentType* next = segment->Next();
            position = next != nullptr ? SequencePosition(next, 0) : lastPosition;
            return true;
        }

        // --------------------------------------------------------------------
        //  在序列里找元素
        // --------------------------------------------------------------------
        /// <summary>在整条序列里查找元素首次出现的位置。</summary>
        /// <param name="value">要查找的元素值，按 <c>operator==</c> 比较（要求 T 可比较）。</param>
        /// <returns>首次出现的全局元素偏移；不存在时返回 <c>InvalidIndex</c>。</returns>
        /// <remarks>逐段调用 <c>MemoryExtensions::IndexOf</c>，O(总长度)；跨段匹配无需拼接，但长序列上仍是线性扫描。</remarks>
        [[nodiscard]] SizeType IndexOf(T value) const noexcept
        {
            SizeType offset = 0;
            SequencePosition position = firstPosition;
            Collections::Span<const T> span;
            while (TryGet(position, span))
            {
                const SizeType found = MemoryExtensions::IndexOf(span, value);
                if (found != InvalidIndex)
                {
                    return offset + found;
                }
                offset += span.Count();
            }
            return InvalidIndex;
        }

        // --------------------------------------------------------------------
        //  拷贝出来（跨段自动接起来）
        // --------------------------------------------------------------------

        /// <summary>拷到目标视图；返回实际拷贝的元素数</summary>
        /// <param name="destination">目标连续缓冲区；只写入，不读取其原有内容。</param>
        /// <returns>实际写入的元素个数：目标装得下就返回总长度，装不下就返回目标容量（只拷前一段）。</returns>
        /// <remarks>
        /// 跨段自动接续，用 <c>memcpy</c> 按元素批量搬运，O(拷贝量)。
        /// 不检查 T 是否平凡可拷贝（模板未加约束），放非平凡类型属误用。
        /// </remarks>
        SizeType CopyTo(Collections::Span<T> destination) const noexcept
        {
            SizeType copied = 0;
            SequencePosition position = firstPosition;
            Collections::Span<const T> span;
            while (copied < destination.Count() && TryGet(position, span))
            {
                SizeType take = destination.Count() - copied;
                if (take > span.Count())
                {
                    take = span.Count();
                }
                if (take == 0)
                {
                    continue;
                }
                std::memcpy(destination.Data() + copied, span.Data(), take * sizeof(T));
                copied += take;
            }
            return copied;
        }
    };

    // ========================================================================
    //  BuffersExtensions —— 对序列的整体操作
    // ========================================================================
    /// <summary>类型 <c>BuffersExtensions</c>：职责与用法见下列公开成员。</summary>
    struct BuffersExtensions
    {
        /// <summary>位置相对于序列起点的偏移</summary>
        /// <param name="sequence">作为参照的序列，决定偏移 0 的位置。</param>
        /// <param name="position">待换算的位置，应来自同一个序列；不属于该序列时返回 <c>InvalidIndex</c>。</param>
        /// <returns>元素偏移量，等价于 <c>sequence.GetOffset(position)</c>。</returns>
        /// <remarks>对应 .NET 的 <c>BuffersExtensions.PositionOf</c>；复杂度随序列为 O(1) 或 O(段数)。</remarks>
        template <typename T>
        [[nodiscard]] static SizeType PositionOf(const ReadOnlySequence<T>& sequence,
                                             SequencePosition position) noexcept
        {
            return sequence.GetOffset(position);
        }

        template <typename T>
        /// <summary>铺平成连续数组（这里用 List，等价于 .NET 的 T[]）</summary>
        /// <param name="sequence">源序列；空序列得到空列表，不报错。</param>
        /// <returns>含全部元素的新 <c>List</c>，按原顺序排列；一次性预留总长度，因此不会反复扩容。</returns>
        /// <remarks>O(n) 拷贝，是唯一真正分配内存的入口；能就地处理时优先用 <c>TryGet</c> 避免铺平。</remarks>
        [[nodiscard]] static Collections::List<T> ToArray(const ReadOnlySequence<T>& sequence)
        {
            Collections::List<T> result;
            result.Reserve(sequence.Length());
            SequencePosition position = sequence.Start();
            Collections::Span<const T> span;
            while (sequence.TryGet(position, span))
            {
                result.AddRange(span.Data(), span.Count());
            }
            return result;
        }

        template <typename T>
        /// <summary>拷到目标视图；返回实际拷贝的元素数</summary>
        /// <param name="sequence">源序列，可跨多段。</param>
        /// <param name="destination">目标连续缓冲区；容量不足时只拷能放下的部分。</param>
        /// <returns>实际写入的元素个数，语义与 <c>ReadOnlySequence::CopyTo</c> 完全一致。</returns>
        static SizeType CopyTo(const ReadOnlySequence<T>& sequence, Collections::Span<T> destination) noexcept
        {
            return sequence.CopyTo(destination);
        }

        /// <summary>序列里的全部元素是否等于一段连续内存</summary>
        /// <param name="sequence">参与比较的序列，可跨多段。</param>
        /// <param name="other">右侧的连续内存；长度不同时立即判不等，无需逐元素比较。</param>
        /// <returns>长度相同且每个元素都相等时为 true；空序列与空 <c>Span</c> 比较也返回 true。</returns>
        /// <remarks>先比较长度再逐元素 !=，O(n)；要求 T 支持 <c>operator!=</c>。不提供忽略大小写或自定义比较器。</remarks>
        template <typename T>
        [[nodiscard]] static bool SequenceEqual(const ReadOnlySequence<T>& sequence,
                                                Collections::Span<const T> other) noexcept
        {
            if (sequence.Length() != other.Count())
            {
                return false;
            }
            SizeType index = 0;
            SequencePosition position = sequence.Start();
            Collections::Span<const T> span;
            while (sequence.TryGet(position, span))
            {
                for (SizeType i = 0; i < span.Count(); ++i)
                {
                    if (span[i] != other[index + i])
                    {
                        return false;
                    }
                }
                index += span.Count();
            }
            return true;
        }
    };

    // ========================================================================
    //  SequenceReader<T> —— 只前进的游标
    //
    //  用法与 .NET 的 SequenceReader 一致：
    //      while (reader.TryReadBigEndian(length)) { ... }
    //      reader.TryReadTo(field, ':');   // 读到分隔符
    //
    //  游标状态：
    //      current          当前段剩下的部分（永远不超过末段的可见边界）
    //      currentSegment   当前段对象；裸内存单段时为 nullptr
    //      endSegment/endIndex  序列的终点，用来截断最后一段
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>SequenceReader</c>：职责与用法见下列公开成员。</summary>
    class SequenceReader
    {
    public:
        /// <summary>别名 <c>ElementType</c>：等价于声明中的目标类型。</summary>
        using ElementType = T;
        /// <summary>别名 <c>SegmentType</c>：等价于声明中的目标类型。</summary>
        using SegmentType = ReadOnlySequenceSegment<T>;
        /// <summary>别名 <c>SequenceType</c>：等价于声明中的目标类型。</summary>
        using SequenceType = ReadOnlySequence<T>;

    private:
        SequenceType source;                          // 完整序列（Position/Slice 用）
        Collections::Span<const T> current;           // 当前段未消费部分
        const SegmentType* currentSegment = nullptr;  // 裸内存单段时为 nullptr
        /// <summary>序列末段对象，用于把最后一段截断到 <c>endIndex</c>；裸内存单段时保持 nullptr。</summary>
        const SegmentType* endSegment = nullptr;
        /// <summary>末段中有效元素的个数上限（末段的可见长度），与 <c>endSegment</c> 配合截断。</summary>
        SizeType endIndex = 0;
        /// <summary>已消费的元素总数（等价于当前全局偏移），由 <c>Advance</c>/<c>Seek</c> 维护。</summary>
        SizeType consumed = 0;
        /// <summary>尚未消费的元素总数；与 <c>consumed</c> 之和恒等于序列总长度。</summary>
        SizeType remaining = 0;

        /// <summary>把游标重新定位到全局偏移 position</summary>
        /// <param name="position">目标全局偏移（元素个数）；大于总长度时游标落到末尾（剩余 0），不抛异常。</param>
        /// <remarks>
        /// 每次重定位都从序列头部重新走一遍段链，O(段数)——只有构造与 <c>Rewind</c> 会调用它。
        /// 定位后 <c>current</c> 指向该偏移所在的段，末段会按 <c>endIndex</c> 截断。
        /// </remarks>
        void Seek(SizeType position) noexcept
        {
            consumed = position;
            const SizeType total = source.Length();
            remaining = position < total ? total - position : 0;
            current = Collections::Span<const T>();
            currentSegment = nullptr;

            if (remaining == 0)
            {
                return;
            }

            // 裸内存单段：坐标是"相对 FirstSpan 起点"的偏移
            if (source.IsSpanBacked())
            {
                current = source.FirstSpan().SubSpan(position, remaining);
                return;
            }

            endSegment = static_cast<const SegmentType*>(source.End().GetObject());
            endIndex = source.End().GetInteger();

            // 段对象的单段：注意首位置可能不在段开头（切片后会这样）
            if (source.IsSingleSegment())
            {
                currentSegment = static_cast<const SegmentType*>(source.Start().GetObject());
                const SizeType from = source.Start().GetInteger() + position;
                current = currentSegment->Memory().SubSpan(from, remaining);
                return;
            }

            // 多段：走一遍定位（只在 Rewind / 构造时发生）
            const SequencePosition place = source.GetPosition(position);
            currentSegment = static_cast<const SegmentType*>(place.GetObject());
            const SizeType from = place.GetInteger();
            const SizeType visible = currentSegment == endSegment ? endIndex : currentSegment->Memory().Count();
            current = currentSegment->Memory().SubSpan(from, visible - from);
        }

        /// <summary>前进到下一段；已经是最后一段时返回 false</summary>
        /// <returns>成功切到下一段返回 true；已停在末段、段链断裂或裸内存模式（<c>currentSegment</c> 为 nullptr）返回 false。</returns>
        /// <remarks>只改段游标与 <c>current</c>，不动 <c>consumed</c>/<c>remaining</c>；末段会按 <c>endIndex</c> 截断。</remarks>
        bool MoveToNextSegment() noexcept
        {
            if (currentSegment == nullptr || currentSegment == endSegment)
            {
                return false;
            }
            const SegmentType* next = currentSegment->Next();
            if (next == nullptr)
            {
                return false;
            }
            currentSegment = next;
            const SizeType visible = next == endSegment ? endIndex : next->Memory().Count();
            current = next->Memory().SubSpan(0, visible);
            return true;
        }

        /// <summary>在一段连续内存里查找元素首次出现的位置。</summary>
        /// <param name="span">待搜索的区间，通常是一段未读数据。</param>
        /// <param name="value">要查找的元素值。</param>
        /// <returns>段内下标（从 0 开始）；不存在时返回 <c>InvalidIndex</c>。</returns>
        /// <remarks>
        /// 元素类型宽度为 1 时用 <c>memchr</c> 走优化路径（按无符号字节比较），否则逐元素 <c>==</c>。
        /// 只搜这一段，不跨段——需要跨段请用 <c>FindInRemaining</c>。
        /// </remarks>
        [[nodiscard]] static SizeType FindInSpan(Collections::Span<const T> span, T value) noexcept
        {
            if constexpr (sizeof(T) == 1)
            {
                const void* found =
                    std::memchr(span.Data(), static_cast<int>(static_cast<unsigned char>(value)), span.Count());
                if (found == nullptr)
                {
                    return InvalidIndex;
                }
                return static_cast<SizeType>(static_cast<const T*>(found) - span.Data());
            }
            else
            {
                for (SizeType i = 0; i < span.Count(); ++i)
                {
                    if (span[i] == value)
                    {
                        return i;
                    }
                }
                return InvalidIndex;
            }
        }

        /// <summary>不移动游标地读出 count 个元素到 destination（跨段自动接起来）</summary>
        /// <param name="destination">目标缓冲区，容量至少为 <paramref name="count"/> 个元素；不检查边界。</param>
        /// <param name="count">要读取的元素个数，单位元素；通常应不大于 <c>Remaining()</c>。</param>
        /// <remarks>
        /// 不修改游标，适合“先看再决定怎么读”。剩余不足时只写入能取到的部分且不报错，
        /// 因此调用前应先比较 <c>Remaining()</c>；跨段用 <c>memcpy</c> 拼接，O(count)。
        /// </remarks>
        void PeekElements(T* destination, SizeType count) const noexcept
        {
            SizeType copied = 0;
            Collections::Span<const T> span = current;
            const SegmentType* segment = currentSegment;
            while (copied < count && !span.IsEmpty())
            {
                SizeType take = count - copied;
                if (take > span.Count())
                {
                    take = span.Count();
                }
                std::memcpy(destination + copied, span.Data(), take * sizeof(T));
                copied += take;
                if (copied >= count)
                {
                    break;
                }
                if (segment == nullptr || segment == endSegment)
                {
                    break;
                }
                segment = segment->Next();
                if (segment == nullptr)
                {
                    break;
                }
                const SizeType visible = segment == endSegment ? endIndex : segment->Memory().Count();
                span = segment->Memory().SubSpan(0, visible);
            }
        }

        /// <summary>从当前位置起在整条剩余部分里找元素；找不到返回 InvalidIndex</summary>
        /// <param name="value">要查找的元素值。</param>
        /// <returns>相对当前位置的元素偏移（0 表示下一个待读元素即是）；不存在时返回 <c>InvalidIndex</c>。</returns>
        /// <remarks>
        /// 会跨段搜索，O(剩余长度)；只读不改游标，因此可用于“探路”。
        /// 返回的是相对偏移，需自行 <c>Advance</c> 才会真正消费。
        /// </remarks>
        [[nodiscard]] SizeType FindInRemaining(T value) const noexcept
        {
            SizeType offset = 0;
            SequencePosition position = Position();
            Collections::Span<const T> span;
            while (source.TryGet(position, span))
            {
                const SizeType found = FindInSpan(span, value);
                if (found != InvalidIndex)
                {
                    return offset + found;
                }
                offset += span.Count();
            }
            return InvalidIndex;
        }

        /// <summary>按指定字节序读出一个多字节整数，并把游标前进对应字节数。</summary>
        /// <param name="bigEndian">true 表示按大端（网络序）解释；false 表示小端。与主机字节序不同时会翻转字节。</param>
        /// <param name="value">输出参数：读出的整数；失败时不修改。</param>
        /// <returns>剩余字节足够时返回 true 并前进 <c>sizeof(U)</c>；不足 <c>sizeof(U)</c> 时返回 false 且游标不动。</returns>
        /// <remarks>
        /// 要求元素类型宽度为 1（<c>Byte</c>/<c>char</c>），否则编译期 <c>static_assert</c> 失败——
        /// 这是为网络/二进制协议准备的，不适合直接从宽元素序列里取整数。
        /// </remarks>
        template <typename U>
        bool TryReadScalar(bool bigEndian, U& value) noexcept
        {
            static_assert(sizeof(T) == 1, "多字节整数读取要求元素类型为单字节（Byte / char）");
            constexpr SizeType Width = sizeof(U);
            if (remaining < Width)
            {
                return false;
            }
            Byte bytes[Width];
            PeekElements(reinterpret_cast<T*>(bytes), Width);
            if (bigEndian == Implementation::HostIsLittleEndian())
            {
                for (SizeType left = 0, right = Width - 1; left < right; ++left, --right)
                {
                    const Byte temporary = bytes[left];
                    bytes[left] = bytes[right];
                    bytes[right] = temporary;
                }
            }
            std::memcpy(&value, bytes, Width);
            Advance(Width);
            return true;
        }

    public:
        /// <summary>构造空游标：序列为空、已消费 0、剩余 0。</summary>
        /// <remarks>之后可用拷贝赋值换成别的序列；默认状态本身没有可读数据（<c>End()</c> 为 true）。</remarks>
        SequenceReader() noexcept = default;

        /// <summary>在序列起点构造游标（持有序列视图的副本，不拷贝数据）。</summary>
        /// <param name="sequence">要读取的序列，按值传入后内部保存；其底层内存必须在本对象存活期间有效。</param>
        /// <remarks>构造时执行一次 <c>Seek(0)</c>，多段序列的代价是 O(段数)；之后前进是增量式的 O(1) 均摊。</remarks>
        explicit SequenceReader(SequenceType sequence)
            : source(std::move(sequence))
        {
            Seek(0);
        }

        // --------------------------------------------------------------------
        //  状态
        // --------------------------------------------------------------------
        /// <summary>取内部保存的完整序列视图。</summary>
        /// <returns>构造时传入的序列（未消费过的原始范围）的常量引用，可用于重新切片。</returns>
        [[nodiscard]] const SequenceType& Sequence() const noexcept
        {
            return source;
        }

        /// <summary>序列总长度（已读 + 未读）。</summary>
        /// <returns><c>Consumed() + Remaining()</c>，不会因前进/回退而变化。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return consumed + remaining;
        }

        /// <summary>已消费（读过）的元素个数。</summary>
        /// <returns>当前全局偏移，即下一个待读元素的位置；初始为 0。</returns>
        [[nodiscard]] SizeType Consumed() const noexcept
        {
            return consumed;
        }

        /// <summary>尚未消费的元素个数。</summary>
        /// <returns>剩余元素数；读完后为 0。<c>Remaining() == 0</c> 与 <c>End()</c> 等价。</returns>
        [[nodiscard]] SizeType Remaining() const noexcept
        {
            return remaining;
        }

        /// <summary>是否已读到末尾。</summary>
        /// <returns>剩余元素为 0 时 true；注意此时仍可能位于末段的零长度视图上。</returns>
        [[nodiscard]] bool End() const noexcept
        {
            return remaining == 0;
        }

        /// <summary>当前段里还没读的部分。</summary>
        /// <returns>当前段的剩余视图；读完后为空的 <c>Span</c>。正常序列在 <c>Remaining()</c> 不为 0 时不会为空。</returns>
        /// <remarks>这是最热的访问路径之一，O(1)；需要跨段处理时改用 <c>TryReadTo</c> 系列，或循环取下一段。</remarks>
        [[nodiscard]] Collections::Span<const T> CurrentSpan() const noexcept
        {
            return current;
        }

        /// <summary>当前段里还没读的部分（同 CurrentSpan，语义化别名）</summary>
        /// <returns>与 <c>CurrentSpan()</c> 完全相同，命名上与 .NET 的 <c>UnreadSpan</c> 对齐。</returns>
        [[nodiscard]] Collections::Span<const T> UnreadSpan() const noexcept
        {
            return current;
        }

        /// <summary>当前位置在**原始序列**里的坐标</summary>
        /// <returns>可直接喂给 <c>ReadOnlySequence::Slice</c>/<c>GetOffset</c> 的位置；已读完时等于序列终点。</returns>
        /// <remarks>内部等价于 <c>source.GetPosition(consumed)</c>，多段时为 O(段数)，不要在循环里频繁取。</remarks>
        [[nodiscard]] SequencePosition Position() const noexcept
        {
            return source.GetPosition(consumed);
        }

        /// <summary>已经读过的部分</summary>
        /// <returns>从序列起点到当前位置的视图，不拷贝；尚未读任何元素时为空序列。</returns>
        [[nodiscard]] SequenceType ConsumedSequence() const noexcept
        {
            return source.Slice(0, consumed);
        }

        /// <summary>还没读的部分</summary>
        /// <returns>从当前位置到序列末尾的视图，不拷贝；读完后为空序列。</returns>
        /// <remarks>两者互补：<c>ConsumedSequence().Length() + RemainingSequence().Length()</c> 等于总长度。</remarks>
        [[nodiscard]] SequenceType RemainingSequence() const noexcept
        {
            return source.Slice(consumed, remaining);
        }

        // --------------------------------------------------------------------
        //  前进 / 后退
        // --------------------------------------------------------------------
        /// <summary>向前消费 count 个元素。</summary>
        /// <param name="count">要前进的元素个数；0 表示原地不动（返回 true）。</param>
        /// <returns>成功返回 true；<paramref name="count"/> 大于剩余量时返回 false 且游标完全不变。</returns>
        /// <remarks>
        /// 增量前进：只沿段链走，跨段时自动切到下一段，均摊 O(段数)，不重新从头数。
        /// 吃掉最后一段后 <c>current</c> 会变成空视图，<c>End()</c> 随之为 true。
        /// </remarks>
        bool Advance(SizeType count) noexcept
        {
            if (count > remaining)
            {
                return false;
            }
            remaining -= count;
            consumed += count;
            while (count > 0)
            {
                const SizeType available = current.Count();
                if (count < available)
                {
                    current = current.SubSpan(count);
                    break;
                }
                count -= available;
                if (!MoveToNextSegment())
                {
                    current = Collections::Span<const T>();
                    break;
                }
            }
            return true;
        }

        /// <summary>一次消费掉全部剩余数据（跳到末尾）。</summary>
        /// <returns>恒为 true，保持与其它 <c>Try*</c> 接口一致的调用形态。</returns>
        /// <remarks>O(1)：直接把 <c>remaining</c> 加进 <c>consumed</c> 并清空当前段，不遍历段链。</remarks>
        bool AdvanceToEnd() noexcept
        {
            consumed += remaining;
            remaining = 0;
            current = Collections::Span<const T>();
            currentSegment = endSegment;
            return true;
        }

        /// <summary>回退；只有回退到已读范围内才成功（代价 O(段数)）</summary>
        /// <param name="count">要回退的元素个数；必须不大于 <c>Consumed()</c>。</param>
        /// <returns>回退成功返回 true；超过已读范围返回 false 且游标不动。</returns>
        /// <remarks>
        /// 与前进不同，回退无法沿链倒走（段是单向的），因此调用 <c>Seek</c> 从序列头部重新定位，
        /// 代价 O(段数)。需要反复前后跳的场景应自己记录位置，而不是依赖 <c>Rewind</c>。
        /// </remarks>
        bool Rewind(SizeType count) noexcept
        {
            if (count > consumed)
            {
                return false;
            }
            Seek(consumed - count);
            return true;
        }

        /// <summary>一直前进到（但不越过）某个元素；找到时返回 true</summary>
        /// <param name="value">要找的目标元素值。</param>
        /// <param name="advancePastDelimiter">true 表示把目标元素本身也消费掉；false 表示停在它前面。</param>
        /// <returns>找到并完成前进返回 true；整条剩余数据里都没有该元素时返回 false 且游标不动。</returns>
        /// <remarks>
        /// 会跨段搜索，O(剩余长度)；典型用法是跳到下一个分隔符。
        /// 未找到时不会消费任何数据，便于上层处理“分隔符缺失”的分支。
        /// </remarks>
        bool TryAdvanceTo(T value, bool advancePastDelimiter = true) noexcept
        {
            const SizeType offset = FindInRemaining(value);
            if (offset == InvalidIndex)
            {
                return false;
            }
            return Advance(offset + (advancePastDelimiter ? 1 : 0));
        }

        // --------------------------------------------------------------------
        //  读
        // --------------------------------------------------------------------
        /// <summary>查看下一个元素但不消费。</summary>
        /// <param name="value">输出参数：读到的元素；失败时不修改。</param>
        /// <returns>当前段里有可读元素时 true；当前段为空（包括已读完）时 false。</returns>
        /// <remarks>只看当前段，不会为了取一个元素而跨段；O(1)。适合在分支里“先看一眼再决定怎么读”。</remarks>
        bool TryPeek(T& value) const noexcept
        {
            if (current.IsEmpty())
            {
                return false;
            }
            value = current[0];
            return true;
        }

        /// <summary>读取并消费下一个元素。</summary>
        /// <param name="value">输出参数：读到的元素；失败时不修改。</param>
        /// <returns>读到并前进 1 个元素时为 true；当前段为空时 false。</returns>
        /// <remarks>与 <c>TryPeek</c> 的区别是成功后游标前进；逐字节解析时最常用的入口，均摊 O(1)。</remarks>
        bool TryRead(T& value) noexcept
        {
            if (current.IsEmpty())
            {
                return false;
            }
            value = current[0];
            Advance(1);
            return true;
        }

        /// <summary>读出 count 个元素（作为序列，不拷贝）</summary>
        /// <param name="count">要读取的元素个数；0 会得到空序列且游标不动。</param>
        /// <param name="value">输出参数：该区间的只读视图，可能与原序列同段也可能跨段，不复制数据。</param>
        /// <returns>剩余量足够时返回 true 并前进 <paramref name="count"/>；不足时返回 false 且不消费。</returns>
        /// <remarks>适合“先框出一个头部再慢慢解析”的协议场景；视图寿命依赖底层内存。</remarks>
        bool TryReadExact(SizeType count, SequenceType& value) noexcept
        {
            if (count > remaining)
            {
                return false;
            }
            const SizeType start = consumed;
            Advance(count);
            value = source.Slice(start, count);
            return true;
        }

        /// <summary>读到分隔符为止（分隔符本身可选是否吃掉）；要求分隔符在当前段内</summary>
        /// <param name="value">输出参数：分隔符之前的内容，是指向当前段的视图（不拷贝，可能为空）。</param>
        /// <param name="delimiter">目标分隔符，单元素。</param>
        /// <param name="advancePastDelimiter">true 表示连分隔符一起消费；false 表示停在分隔符前面，下次还会读到它。</param>
        /// <returns>当前段里找到分隔符返回 true；否则返回 false 且游标不动（即使后续段里存在也不会跨段继续找）。</returns>
        /// <remarks>只搜当前段，比跨段版本便宜；适合“一行通常不会跨段”的协议解析。</remarks>
        bool TryReadTo(Collections::Span<const T>& value, T delimiter, bool advancePastDelimiter = true) noexcept
        {
            const SizeType index = FindInSpan(current, delimiter);
            if (index == InvalidIndex)
            {
                return false;
            }
            value = current.SubSpan(0, index);
            Advance(index + (advancePastDelimiter ? 1 : 0));
            return true;
        }

        /// <summary>同上，但允许跨段（结果是序列而不是 Span）</summary>
        /// <param name="value">输出参数：从当前位置到分隔符之间的序列视图，可跨多段，不拷贝。</param>
        /// <param name="delimiter">目标分隔符，单元素。</param>
        /// <param name="advancePastDelimiter">true 连分隔符一起消费；false 停在分隔符之前。</param>
        /// <returns>整条剩余数据里找到分隔符返回 true；否则返回 false 且游标不动。</returns>
        /// <remarks>跨段搜索，O(剩余长度)；结果类型是序列，因此需要自己遍历或铺平后才能当作连续内存用。</remarks>
        bool TryReadTo(SequenceType& value, T delimiter, bool advancePastDelimiter = true) noexcept
        {
            const SizeType index = FindInRemaining(delimiter);
            if (index == InvalidIndex)
            {
                return false;
            }
            const SizeType start = consumed;
            Advance(index + (advancePastDelimiter ? 1 : 0));
            value = source.Slice(start, index);
            return true;
        }

        /// <summary>读到"元素串"分隔符为止（例如 "\r\n"）；要求分隔符在当前段内</summary>
        /// <param name="value">输出参数：分隔符之前的内容，指向当前段的视图（不拷贝）。</param>
        /// <param name="delimiter">多元素分隔符（如回车换行两个字节）；为空时特殊处理：直接把当前段剩余部分交出并返回 true，不消费任何数据。</param>
        /// <param name="advancePastDelimiter">true 连整个分隔符一起消费；false 停在分隔符起点之前。</param>
        /// <returns>当前段内找到完整分隔符返回 true；当前段短于分隔符或未匹配返回 false，游标不动。</returns>
        /// <remarks>
        /// 朴素匹配，最坏 O(段长 × 分隔符长)；不跨段，分隔符被段边界切开时匹配不到。
        /// 典型用途是按 CRLF 切分文本行。
        /// </remarks>
        bool TryReadTo(Collections::Span<const T>& value, Collections::Span<const T> delimiter,
                       bool advancePastDelimiter = true) noexcept
        {
            if (delimiter.IsEmpty())
            {
                value = current;
                return true;
            }
            const SizeType limit = current.Count();
            const SizeType patternLength = delimiter.Count();
            if (limit < patternLength)
            {
                return false;
            }
            for (SizeType i = 0; i + patternLength <= limit; ++i)
            {
                bool matched = true;
                for (SizeType j = 0; j < patternLength; ++j)
                {
                    if (current[i + j] != delimiter[j])
                    {
                        matched = false;
                        break;
                    }
                }
                if (matched)
                {
                    value = current.SubSpan(0, i);
                    Advance(i + (advancePastDelimiter ? patternLength : 0));
                    return true;
                }
            }
            return false;
        }

        // --------------------------------------------------------------------
        //  多字节整数（大端 / 小端）
        // --------------------------------------------------------------------
        /// <summary>按大端（网络序）读取 16 位有符号整数，成功则前进 2 字节。</summary>
        /// <param name="value">输出参数：读出的值；剩余不足 2 字节时保持不变。</param>
        /// <returns>成功返回 true；剩余数据不足 2 个字节返回 false 且游标不动。</returns>
        bool TryReadBigEndian(Int16& value) noexcept
        {
            return TryReadScalar(true, value);
        }
        /// <summary>按大端读取 16 位无符号整数，成功则前进 2 字节。</summary>
        /// <param name="value">输出参数：读出的值；剩余不足 2 字节时保持不变。</param>
        /// <returns>成功返回 true；不足 2 字节返回 false 且游标不动。</returns>
        bool TryReadBigEndian(UInt16& value) noexcept
        {
            return TryReadScalar(true, value);
        }
        /// <summary>按大端读取 32 位有符号整数，成功则前进 4 字节。</summary>
        /// <param name="value">输出参数：读出的值；剩余不足 4 字节时保持不变。</param>
        /// <returns>成功返回 true；不足 4 字节返回 false 且游标不动。</returns>
        bool TryReadBigEndian(Int32& value) noexcept
        {
            return TryReadScalar(true, value);
        }
        /// <summary>按大端读取 32 位无符号整数，成功则前进 4 字节。</summary>
        /// <param name="value">输出参数：读出的值；剩余不足 4 字节时保持不变。</param>
        /// <returns>成功返回 true；不足 4 字节返回 false 且游标不动。</returns>
        bool TryReadBigEndian(UInt32& value) noexcept
        {
            return TryReadScalar(true, value);
        }
        /// <summary>按大端读取 64 位有符号整数，成功则前进 8 字节。</summary>
        /// <param name="value">输出参数：读出的值；剩余不足 8 字节时保持不变。</param>
        /// <returns>成功返回 true；不足 8 字节返回 false 且游标不动。</returns>
        bool TryReadBigEndian(Int64& value) noexcept
        {
            return TryReadScalar(true, value);
        }
        /// <summary>按大端读取 64 位无符号整数，成功则前进 8 字节。</summary>
        /// <param name="value">输出参数：读出的值；剩余不足 8 字节时保持不变。</param>
        /// <returns>成功返回 true；不足 8 字节返回 false 且游标不动。</returns>
        bool TryReadBigEndian(UInt64& value) noexcept
        {
            return TryReadScalar(true, value);
        }

        /// <summary>按小端读取 16 位有符号整数，成功则前进 2 字节。</summary>
        /// <param name="value">输出参数：读出的值；剩余不足 2 字节时保持不变。</param>
        /// <returns>成功返回 true；不足 2 字节返回 false 且游标不动。</returns>
        bool TryReadLittleEndian(Int16& value) noexcept
        {
            return TryReadScalar(false, value);
        }
        /// <summary>按小端读取 16 位无符号整数，成功则前进 2 字节。</summary>
        /// <param name="value">输出参数：读出的值；剩余不足 2 字节时保持不变。</param>
        /// <returns>成功返回 true；不足 2 字节返回 false 且游标不动。</returns>
        bool TryReadLittleEndian(UInt16& value) noexcept
        {
            return TryReadScalar(false, value);
        }
        /// <summary>按小端读取 32 位有符号整数，成功则前进 4 字节。</summary>
        /// <param name="value">输出参数：读出的值；剩余不足 4 字节时保持不变。</param>
        /// <returns>成功返回 true；不足 4 字节返回 false 且游标不动。</returns>
        bool TryReadLittleEndian(Int32& value) noexcept
        {
            return TryReadScalar(false, value);
        }
        /// <summary>按小端读取 32 位无符号整数，成功则前进 4 字节。</summary>
        /// <param name="value">输出参数：读出的值；剩余不足 4 字节时保持不变。</param>
        /// <returns>成功返回 true；不足 4 字节返回 false 且游标不动。</returns>
        bool TryReadLittleEndian(UInt32& value) noexcept
        {
            return TryReadScalar(false, value);
        }
        /// <summary>按小端读取 64 位有符号整数，成功则前进 8 字节。</summary>
        /// <param name="value">输出参数：读出的值；剩余不足 8 字节时保持不变。</param>
        /// <returns>成功返回 true；不足 8 字节返回 false 且游标不动。</returns>
        bool TryReadLittleEndian(Int64& value) noexcept
        {
            return TryReadScalar(false, value);
        }
        /// <summary>按小端读取 64 位无符号整数，成功则前进 8 字节。</summary>
        /// <param name="value">输出参数：读出的值；剩余不足 8 字节时保持不变。</param>
        /// <returns>成功返回 true；不足 8 字节返回 false 且游标不动。</returns>
        bool TryReadLittleEndian(UInt64& value) noexcept
        {
            return TryReadScalar(false, value);
        }
    };

    // ========================================================================
    //  SequenceSegment<T, Allocator> —— 自带存储的段（便于手工拼序列）
    // ========================================================================
    template <typename T, typename Allocator = Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>SequenceSegment</c>：职责与用法见下列公开成员。</summary>
    class SequenceSegment final : public ReadOnlySequenceSegment<T>
    {
        static_assert(std::is_trivially_copyable<T>::value, "SequenceSegment 只用于平凡可拷贝的元素类型");

    private:
        /// <summary>段自带的连续缓冲区（拥有内存），容量在构造时固定，不再扩容。</summary>
        Memory::ArrayOwner<T, Allocator> storage;
        /// <summary>已写入的元素个数，同时是 <c>Memory()</c> 的可见长度。</summary>
        SizeType used = 0;
        Memory::SharedPointer<SequenceSegment> nextOwner;   // 持住下一段，保证链不断

    public:
        /// <summary>分配一个可容纳 capacity 个元素的段。</summary>
        /// <param name="capacity">缓冲区容量（元素个数）；0 表示不预分配，后续 <c>Append</c> 一律失败。</param>
        /// <remarks>
        /// 段一创建就占满 <c>capacity * sizeof(T)</c> 内存，即使只写了一点；分段太细会浪费、太粗会拉长单段拷贝。
        /// </remarks>
        explicit SequenceSegment(SizeType capacity)
            : storage(capacity)
            , used(0)
        {}

        /// <summary>缓冲区总容量（元素个数）。</summary>
        /// <returns>构造时给定的 capacity，不会随 <c>Append</c> 改变。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return storage.Count();
        }

        /// <summary>已写入的元素个数。</summary>
        /// <returns>当前有效长度；<c>Memory()</c> 也只暴露这么多元素。</returns>
        [[nodiscard]] SizeType Used() const noexcept
        {
            return used;
        }

        /// <summary>追加一段数据；放不下返回 false</summary>
        /// <param name="data">要追加的元素，允许为空（空追加直接返回 true）。</param>
        /// <returns>容量足够并写入成功返回 true；剩余空间不足时返回 false，且既有内容不变（不做部分写入）。</returns>
        /// <remarks>
        /// 只追加不覆盖，用 <c>memcpy</c> 搬 <c>data.Count()</c> 个元素；追加后同步更新 <c>Memory()</c> 视图。
        /// 需要继续追加更多数据时应换新段并用 <c>ChainTo</c> 串起来。
        /// </remarks>
        bool Append(Collections::Span<const T> data)
        {
            if (used + data.Count() > storage.Count())
            {
                return false;
            }
            if (!data.IsEmpty())
            {
                std::memcpy(storage.Data() + used, data.Data(), data.Count() * sizeof(T));
                used += data.Count();
            }
            this->SetMemory(Collections::Span<const T>(storage.Data(), used));
            return true;
        }

        /// <summary>把下一段接上并持有它</summary>
        /// <param name="next">下一段的共享指针；传入后所有权移交给本段，传空表示把链在此截断。</param>
        /// <remarks>
        /// 用 <c>SharedPointer</c> 保持强引用，因此释放头段即可递归释放整条链，无需手工 delete。
        /// 重复调用会替换原来的下一段（原链若无他人引用则被释放）。
        /// </remarks>
        void ChainTo(Memory::SharedPointer<SequenceSegment> next)
        {
            nextOwner = std::move(next);
            this->SetNext(nextOwner ? static_cast<ReadOnlySequenceSegment<T>*>(nextOwner.Get()) : nullptr);
        }
    };

    // ========================================================================
    //  SequenceBuilder<T, Allocator> —— 往多段序列里灌数据
    //
    //  Build() 给出的视图不拥有内存；builder 活着，视图就有效。
    // ========================================================================
    template <typename T, typename Allocator = Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>SequenceBuilder</c>：职责与用法见下列公开成员。</summary>
    class SequenceBuilder
    {
        static_assert(std::is_trivially_copyable<T>::value, "SequenceBuilder 只用于平凡可拷贝的元素类型");

    public:
        /// <summary>别名 <c>Segment</c>：等价于声明中的目标类型。</summary>
        using Segment = SequenceSegment<T, Allocator>;

    private:
        /// <summary>每段的固定容量（元素个数），构造时确定，最小值 1。</summary>
        SizeType segmentCapacity;
        /// <summary>首段的强引用，同时保证整条链存活；未写入任何数据时为 nullptr。</summary>
        Memory::SharedPointer<Segment> head;
        /// <summary>末段的强引用，追加时总是往这里写；与 <c>head</c> 在首段时相同。</summary>
        Memory::SharedPointer<Segment> tail;
        /// <summary>累计写入的元素总数，等于所有段 <c>Used()</c> 之和。</summary>
        SizeType total = 0;

        /// <summary>惰性创建首段：只在第一次写入时分配，避免空 builder 白占内存。</summary>
        /// <remarks>不改 <c>total</c>；若 <c>tail</c> 已存在则什么也不做。</remarks>
        void EnsureTail()
        {
            if (!tail)
            {
                head = tail = Memory::MakeShared<Segment>(segmentCapacity);
            }
        }

    public:
        /// <summary>构造分段的写入器。</summary>
        /// <param name="capacity">每段的元素容量，默认 256；传 0 会被提升为 1，保证每次至少能写一个元素。</param>
        /// <remarks>
        /// 容量决定“段数 = 总长度 / capacity”，也就决定后续遍历的开销；默认值适合几十到几百字节的报文。
        /// 构造本身不分配内存（首段在第一次 <c>Append</c> 时才创建）。
        /// </remarks>
        explicit SequenceBuilder(SizeType capacity = 256)
            : segmentCapacity(capacity == 0 ? 1 : capacity)
        {}

        /// <summary>追加一段数据，必要时自动开新段。</summary>
        /// <param name="data">要写入的元素，可为空（空追加不分配任何段）；不要求连续内存与已有段相邻。</param>
        /// <remarks>
        /// 循环填满当前段：写满就新建一段并用 <c>ChainTo</c> 接上，再继续写剩余部分。
        /// 总代价 O(数据量 + 新建段数)，数据会被拷进段内存储（本类拥有内存）。
        /// </remarks>
        void Append(Collections::Span<const T> data)
        {
            while (!data.IsEmpty())
            {
                EnsureTail();
                const SizeType room = tail->Capacity() - tail->Used();
                if (room == 0)
                {
                    Memory::SharedPointer<Segment> next = Memory::MakeShared<Segment>(segmentCapacity);
                    tail->ChainTo(next);
                    tail = std::move(next);
                    continue;
                }
                const SizeType take = data.Count() < room ? data.Count() : room;
                tail->Append(data.First(take));
                total += take;
                data = data.SubSpan(take);
            }
        }

        /// <summary>追加单个元素。</summary>
        /// <param name="value">要写入的值，按值传入后立即拷贝进段存储。</param>
        /// <remarks>单元素便捷入口，内部包成 1 个元素的 <c>Span</c>；逐字节拼接时比批量追加多一层循环开销。</remarks>
        void Append(T value)
        {
            Append(Collections::Span<const T>(&value, 1));
        }

        /// <summary>追加一段裸数组。</summary>
        /// <param name="data">源数组首地址；为 nullptr 且 <paramref name="count"/> 为 0 时是空追加。</param>
        /// <param name="count">元素个数（不是字节数）。</param>
        void Append(const T* data, SizeType count)
        {
            Append(Collections::Span<const T>(data, count));
        }

        /// <summary>已写入的元素总数。</summary>
        /// <returns>累计值（含所有段），O(1)；与 <c>Build().Length()</c> 一致。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return total;
        }

        /// <summary>当前段数。</summary>
        /// <returns>沿链遍历计数，O(段数)；空 builder 为 0。用于评估分片粒度与后续遍历成本。</returns>
        [[nodiscard]] SizeType SegmentCount() const noexcept
        {
            SizeType count = 0;
            for (const Segment* segment = head.Get(); segment != nullptr;
                 segment = static_cast<const Segment*>(segment->Next()))
            {
                ++count;
            }
            return count;
        }

        /// <summary>当前内容对应的序列视图（不拷贝）</summary>
        /// <returns>从首段第 0 个到末段已写末尾的只读序列；空 builder 返回空序列。</returns>
        /// <remarks>
        /// 视图不拥有内存：本 builder 一旦析构或被继续追加导致新开段，之前取到的视图语义就可能变化，
        /// 因此应在“写完再取”，且保证 builder 活得比视图久。
        /// </remarks>
        [[nodiscard]] ReadOnlySequence<T> Build() const noexcept
        {
            if (!head)
            {
                return ReadOnlySequence<T>();
            }
            return ReadOnlySequence<T>(SequencePosition(head.Get(), 0),
                                       SequencePosition(tail.Get(), total == 0 ? 0 : tail->Used()));
        }
    };
}  // namespace ASL::Buffers
