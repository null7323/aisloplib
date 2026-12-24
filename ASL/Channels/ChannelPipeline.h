#pragma once

// ============================================================================
//  ASL/Channels/ChannelPipeline.h
//  通道编排：扇出 / 扇入 / 批量 / 按 key 分流 / 同步流水线
//
//  用途
//  --------------------------------------------------------------------------
//  Channel.h 提供的是「单个队列」；本头提供把多个队列拼成数据流的能力：
//
//      ChannelPipe&lt;T&gt;              —— FanOut / FanIn / Pump 三种搬运方式
//      ChannelBatcher&lt;T&gt;           —— 按数量或时间间隔攒批
//      ChannelMultiplexer&lt;T, TKey&gt;  —— 按 key 把元素分流到不同通道
//      ChannelPipelineBuilder&lt;T&gt;   —— Source → Map → Where 的构建器
//
//  线程模型（重要）
//  --------------------------------------------------------------------------
//  1. 本文件**不创建线程**，所有函数都是调用方线程里同步执行的一段循环；
//  2. 每个函数只通过 Channel 的非阻塞 API（TryPeek / TryRead / TryWrite）
//     操作通道，因此与「其它线程正在异步读写同一通道」是安全的（Channel
//     内部有锁），但**分发顺序**（轮询游标、批内顺序）只对单写者成立；
//  3. ChannelPipelineBuilder 的 Step/Build 假设单线程调用：它把「一级处理」
//     拆成可手动推进的步骤，用于测试与单线程流水线；多线程场景请自行把每一
//     级接到各自的线程上，而不是并发调用同一 builder 的 Step。
//
//  背压语义
//  --------------------------------------------------------------------------
//  所有搬运函数都是「先探测、后提交」：先用 TryPeek 看队首，能写进目标才
//  用 TryRead 真正取走。因此目标满时元素**留在源通道里**，不丢数据，调用方
//  下次再来即可。TryWrite 返回 false 即视为「本轮到此为止」。
// ============================================================================

#include "Channel.h"

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"

#include <utility>

namespace ASL::Channels
{
    // ========================================================================
    //  ChannelPipe<T> —— 扇出 / 扇入 / 直连泵
    //
    //  三者都是「一次调用搬一批」，不是常驻循环：搬完当前可搬的元素就返回，
    //  由调用方决定下一次何时调用（定时器、Step、或工装线程的循环体）。
    //  这样既不需要线程，也不会在有界通道上无限阻塞。
    //
    //  约束：T 必须可默认构造。这不是本头引入的限制，而是 Channel::TryRead
    //  的签名决定的——它要求调用方先提供一个 T 作为输出槽位。
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ChannelPipe</c>：职责与用法见下列公开成员。</summary>
    class ChannelPipe final
    {
    public:
        /// <summary>
        /// 把源通道当前可读的元素按轮询顺序分发给 targets。
        /// </summary>
        /// <param name="source">源通道读端；本函数只消费它，不负责完成它。</param>
        /// <param name="targets">目标通道写端列表，按列表顺序轮询。</param>
        /// <returns>
        /// 与 targets 内容相同的写端列表（channel 的读写端是非拥有句柄，复制即
        /// 共享同一队列），便于调用方继续持有这些目标。
        /// </returns>
        /// <remarks>
        /// 1. 分发是严格轮询的：第 1 个元素给 targets[0]，第 2 个给 targets[1]，
        ///    依此类推，游标在调用内保持，不会每次都从头开始；
        /// 2. 某个目标已满时跳过它去试下一个；只有当**所有**目标都写不进时才停止，
        ///    此时未投递的元素仍留在 source 中（背压），不会丢失；
        /// 3. 空 targets 直接返回，源通道不被消费；
        /// 4. 单线程假设：并发调用同一组 target 时，轮询顺序无法保证交替。
        /// </remarks>
        static Collections::List<ChannelWriter<T>> FanOut(
            ChannelReader<T>& source,
            const Collections::List<ChannelWriter<T>>& targets)
        {
            Collections::List<ChannelWriter<T>> writers;
            writers.Reserve(targets.Count());
            for (const ChannelWriter<T>& target : targets)
            {
                writers.PushBack(target);
            }

            const SizeType targetCount = writers.Count();
            if (targetCount == 0)
            {
                return writers;
            }

            SizeType cursor = 0;
            T item{};
            while (source.TryPeek(item))
            {
                bool delivered = false;
                SizeType index = cursor;
                for (SizeType probe = 0; probe < targetCount; ++probe)
                {
                    if (writers[index].TryWrite(item))
                    {
                        T discarded{};
                        (void)source.TryRead(discarded);
                        cursor = (index + 1 == targetCount) ? 0 : index + 1;
                        delivered = true;
                        break;
                    }
                    index = (index + 1 == targetCount) ? 0 : index + 1;
                }
                if (!delivered)
                {
                    break;   // 所有目标已满：元素留在源里，交给下一次调用
                }
            }
            return writers;
        }

        /// <summary>
        /// 把多个源合并到一个目标：每轮对每个源最多取一个元素，按列表顺序轮询。
        /// </summary>
        /// <param name="sources">源通道读端指针列表；空指针项被跳过。</param>
        /// <param name="target">唯一的目标写端。</param>
        /// <param name="maxPerRound">本次调用最多转发的元素数（0 表示不做事）。</param>
        /// <returns>实际转发的元素数。</returns>
        /// <remarks>
        /// 1. 「一轮」= 顺序扫过全部源、每源至多一个元素；扫完还有源可读就再来一轮。
        ///    这样慢源不会被快源长期饿死，符合轮询合并的直觉；
        /// 2. maxPerRound 是**总预算**而不是每源预算：达到预算立即返回，剩余元素留在
        ///    各自源中；
        /// 3. 目标满时立刻返回当前计数，不消费源（背压，零丢失）；
        /// 4. 某一轮一个元素都没拿到即视为源已抽干，提前结束，避免空转。
        /// </remarks>
        static UInt64 FanIn(const Collections::List<ChannelReader<T>*>& sources,
                            ChannelWriter<T>& target, SizeType maxPerRound = 16)
        {
            const UInt64 budget = static_cast<UInt64>(maxPerRound);
            const SizeType sourceCount = sources.Count();
            if (budget == 0 || sourceCount == 0)
            {
                return 0;
            }

            UInt64 forwarded = 0;
            bool progressed = true;
            T item{};
            while (progressed && forwarded < budget)
            {
                progressed = false;
                for (SizeType index = 0; index < sourceCount && forwarded < budget; ++index)
                {
                    ChannelReader<T>* source = sources[index];
                    if (source == nullptr || !source->TryPeek(item))
                    {
                        continue;
                    }
                    if (!target.TryWrite(item))
                    {
                        return forwarded;   // 背压：不再消费源
                    }
                    T discarded{};
                    (void)source->TryRead(discarded);
                    ++forwarded;
                    progressed = true;
                }
            }
            return forwarded;
        }

        /// <summary>
        /// 把一个源直接接到一个目标（单级流水线的最简形式）。
        /// </summary>
        /// <param name="source">源通道读端。</param>
        /// <param name="target">目标通道写端。</param>
        /// <param name="maxItems">本次调用最多搬运的元素数。</param>
        /// <returns>实际搬运的元素数。</returns>
        /// <remarks>
        /// 目标写不进就停止本轮，元素留在 source（背压）；源读空也立即返回，
        /// 因此本函数永远不会阻塞。返回值小于 maxItems 表示「已搬空或目标满」，
        /// 调用方据此决定是继续泵还是让出。
        /// </remarks>
        static UInt64 Pump(ChannelReader<T>& source, ChannelWriter<T>& target, SizeType maxItems)
        {
            const UInt64 budget = static_cast<UInt64>(maxItems);
            UInt64 forwarded = 0;
            T item{};
            while (forwarded < budget && source.TryPeek(item))
            {
                if (!target.TryWrite(item))
                {
                    break;   // 背压：元素留在源里
                }
                T discarded{};
                (void)source.TryRead(discarded);
                ++forwarded;
            }
            return forwarded;
        }
    };

    // ========================================================================
    //  ChannelBatcher<T> —— 攒批器
    //
    //  典型用法是在消费端把「逐条到达」的元素合并成批处理（数据库批量写、
    //  网络包合并、UI 合并刷新）。它自己不持有 Channel，只持有待发缓冲：
    //  调用方决定何时把 batch 交给下游（通常就是写进另一个 Channel）。
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ChannelBatcher</c>：职责与用法见下列公开成员。</summary>
    class ChannelBatcher final
    {
    public:
        /// <summary>构造攒批器。</summary>
        /// <param name="batchSize">一批的元素个数；传 0 按 1 处理。</param>
        /// <param name="flushIntervalMs">
        /// 时间间隔上限（毫秒）；小于等于 0 表示只按数量攒批。计时基准是
        /// Add 传入的 nowMs，构造时并不读时钟，因此时间轴完全由调用方掌控。
        /// </param>
        explicit ChannelBatcher(SizeType batchSize, Int64 flushIntervalMs = 0)
            : batchLimit(batchSize == 0 ? 1 : batchSize)
            , flushIntervalMs(flushIntervalMs > 0 ? flushIntervalMs : 0)
            , lastFlushMs(0)
            , clockStarted(false)
            , emittedBatches(0)
        {}

        /// <summary>
        /// 追加一个元素，必要时输出一批。
        /// </summary>
        /// <param name="item">要追加的元素，按拷贝保存。</param>
        /// <param name="nowMs">当前时刻（毫秒，单调递增，由调用方提供）。</param>
        /// <param name="batch">
        /// 输出参数：本次输出时先清空再填入整批元素；不输出时保持原样不动。
        /// </param>
        /// <returns>本次调用是否输出了元素（true 表示 batch 已被重写）。</returns>
        /// <remarks>
        /// 1. 攒满 batchSize 立即输出（数量优先，不看时间）；
        /// 2. 未攒满但距上次输出（或首次 Add）已超过 flushIntervalMs 时也输出，
        ///    这批可能不足 batchSize——这是「不让元素久等」的兜底；
        /// 3. 首次 Add 只负责启动计时，不会因为 nowMs 很大就立刻输出；
        /// 4. nowMs 回退（非单调）不会输出，也不会把时间轴改小。
        /// </remarks>
        bool Add(const T& item, Int64 nowMs, Collections::List<T>& batch)
        {
            if (!clockStarted)
            {
                lastFlushMs = nowMs;
                clockStarted = true;
            }

            pending.PushBack(item);

            const bool sizeReached = pending.Count() >= batchLimit;
            const bool intervalReached =
                flushIntervalMs > 0 && (nowMs - lastFlushMs) >= flushIntervalMs;
            if (!sizeReached && !intervalReached)
            {
                return false;
            }

            batch.Clear();
            batch.AddRange(std::move(pending));   // 移动后 pending 为空，容量随之转移
            lastFlushMs = nowMs;
            ++emittedBatches;
            return true;
        }

        /// <summary>
        /// 强制取出全部待发元素（不足一批也输出），并清空内部缓冲。
        /// </summary>
        /// <returns>剩余元素组成的列表；没有剩余时返回空列表。</returns>
        /// <remarks>
        /// 1. 非空输出会累加 BatchCount，与 Add 的输出计数口径一致；
        /// 2. 同时重置时间轴：下一次 Add 重新开始计时，避免「刚刚 Flush 过又马上
        ///    触发一次间隔输出」；
        /// 3. 返回的列表是**独立副本**（内部缓冲已转移到返回值），调用方随意持有。
        /// </remarks>
        Collections::List<T> Flush()
        {
            Collections::List<T> result;
            if (!pending.IsEmpty())
            {
                result.AddRange(std::move(pending));
                ++emittedBatches;
            }
            clockStarted = false;
            return result;
        }

        /// <summary>当前尚未输出的元素个数。</summary>
        /// <returns>pending 的长度；不触发任何输出判断。</returns>
        [[nodiscard]] SizeType PendingCount() const noexcept
        {
            return pending.Count();
        }

        /// <summary>累计已输出的批次数（Add 的输出与 Flush 的非空输出都计入）。</summary>
        /// <returns>单调递增的批次数。</returns>
        [[nodiscard]] UInt64 BatchCount() const noexcept
        {
            return emittedBatches;
        }

    private:
        /// <summary>一批的容量上限；构造时已把 0 归一化为 1。</summary>
        SizeType batchLimit;
        /// <summary>时间间隔上限（毫秒）；0 表示关闭时间维度。</summary>
        Int64 flushIntervalMs;
        /// <summary>上次输出的时刻（或计时起点）。</summary>
        Int64 lastFlushMs;
        /// <summary>nowMs 计时是否已启动：首个 Add 负责启动。</summary>
        bool clockStarted;
        /// <summary>已输出的批次数。</summary>
        UInt64 emittedBatches;
        /// <summary>待发元素缓冲；输出时整体移动出去。</summary>
        Collections::List<T> pending;
    };

    // ========================================================================
    //  ChannelMultiplexer<T, TKey> —— 按 key 分流
    //
    //  与 FanOut 的区别：FanOut 是「轮询均摊」，这里是「按元素内容决定去向」。
    //  key 由调用方传入的 selector 计算，路由表在构造后可随时增删。
    // ========================================================================
    template <typename T, typename TKey>
    /// <summary>类型 <c>ChannelMultiplexer</c>：职责与用法见下列公开成员。</summary>
    class ChannelMultiplexer final
    {
    public:
        /// <summary>注册一个 key 的目标；key 已存在时覆盖原目标。</summary>
        /// <param name="key">路由键。</param>
        /// <param name="writer">该 key 对应的目标写端（按值保存，共享同一队列）。</param>
        /// <returns>无返回值。</returns>
        /// <remarks>
        /// 键类型需支持 ASL::Hash 与 ASL::EqualTo 的默认实现（整数、枚举、浮点、
        /// 指针、平凡可拷贝类型、std::string 等）；自定义类型请特化 ASL::Hash。
        /// </remarks>
        void AddRoute(const TKey& key, ChannelWriter<T> writer)
        {
            routes.InsertOrAssign(key, std::move(writer));
        }

        /// <summary>
        /// 用 selector 算出 key 并尝试写入对应目标。
        /// </summary>
        /// <param name="item">待分发元素。</param>
        /// <param name="selector">从元素提取 key 的同步函数；为空时视为无路由。</param>
        /// <returns>写入成功返回 true；无路由、selector 为空或目标已满返回 false。</returns>
        /// <remarks>
        /// 1. 只做一次 TryWrite，不重试、不轮询其它目标：分流是「定向往里塞」，
        ///    目标满就意味着这个 key 的消费端跟不上；
        /// 2. 失败一律计入 Dropped（元素被本组件丢弃），成功计入 Dispatched；
        /// 3. 调用方可以用 Dropped 的相对增长判断某个 key 是否需要加容量或加消费者。
        /// </remarks>
        bool Dispatch(const T& item, Delegate<TKey(const T&)> selector)
        {
            if (!selector)
            {
                ++droppedCount;
                return false;
            }

            const TKey key = selector(item);
            ChannelWriter<T>* route = routes.TryGetValue(key);
            if (route == nullptr || !route->TryWrite(item))
            {
                ++droppedCount;
                return false;
            }

            ++dispatchedCount;
            return true;
        }

        /// <summary>当前路由条目数。</summary>
        /// <returns>路由表大小；同一个 key 覆盖不会增加计数。</returns>
        [[nodiscard]] SizeType RouteCount() const noexcept
        {
            return routes.Count();
        }

        /// <summary>累计成功分发的元素数。</summary>
        /// <returns>单调递增的计数。</returns>
        [[nodiscard]] UInt64 Dispatched() const noexcept
        {
            return dispatchedCount;
        }

        /// <summary>累计被丢弃的元素数（无路由、selector 为空、目标满都计入）。</summary>
        /// <returns>单调递增的计数。</returns>
        [[nodiscard]] UInt64 Dropped() const noexcept
        {
            return droppedCount;
        }

    private:
        /// <summary>key 到目标写端的映射；写端是非拥有句柄，不延长通道寿命。</summary>
        Collections::Dictionary<TKey, ChannelWriter<T>> routes;
        /// <summary>成功分发计数。</summary>
        UInt64 dispatchedCount = 0;
        /// <summary>丢弃计数。</summary>
        UInt64 droppedCount = 0;
    };

    // ========================================================================
    //  ChannelPipelineBuilder<T> —— Source → Map → Where 链式构建
    //
    //  每一级都是一条独立的无界 Channel：Source 是无界输入，Map/Where 各追加
    //  一条无界中间通道。之所以用无界，是因为「同步 transform」这一级不需要
    //  额外的背压——真正需要背压的地方是末端消费者，它通过自己的有界通道
    //  自然向上游传递压力（本类不自动搬元素，压力不会凭空累积）。
    //
    //  数据不会自己流动：要么调用方自己从末端 reader 消费并用 Step 推进，
    //  要么把 Step 放进工装线程的循环里。Build 之后本对象仍然持有全部通道。
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ChannelPipelineBuilder</c>：职责与用法见下列公开成员。</summary>
    class ChannelPipelineBuilder final
    {
    private:
        /// <summary>一级的种类。</summary>
        enum class StageKind : UInt8
        {
            /// <summary>枚举值 <c>Map</c>。</summary>
            Map = 0,
            /// <summary>枚举值 <c>Where</c>。</summary>
            Where = 1
        };

        /// <summary>一级的处理单元：kind 决定用 transform 还是 predicate。</summary>
        struct Stage
        {
            /// <summary>该级是变换还是过滤。</summary>
            StageKind kind = StageKind::Map;
            /// <summary>变换函数（kind == Map 时使用，可为空表示原样透传）。</summary>
            Delegate<T(const T&)> transform;
            /// <summary>谓词（kind == Where 时使用，可为空表示全部保留）。</summary>
            Delegate<bool(const T&)> predicate;
        };

    public:
        /// <summary>构造 <c>ChannelPipelineBuilder</c>：按参数初始化实例。</summary>
        ChannelPipelineBuilder() = default;

        /// <summary>
        /// 析构：释放本对象持有的全部通道。
        /// </summary>
        /// <remarks>
        /// 通道归 builder 所有，Build() 返回的 reader 指针指向这些通道内部的
        /// 读端对象，因此 builder 析构（或再次调用 Source 重建）后该指针失效；
        /// 需要延长生命周期时请把元素读完再销毁 builder。
        /// </remarks>
        ~ChannelPipelineBuilder() = default;

        /// <summary>
        /// 起点：创建一个无界通道作为 source。
        /// </summary>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>
        /// 重复调用会丢弃当前整条流水线（包括已追加的各级与未读元素），
        /// 并从一条新的空 source 重新开始。
        /// </remarks>
        ChannelPipelineBuilder& Source()
        {
            channels.Clear();
            stages.Clear();
            completed.Clear();
            filteredCount = 0;
            AppendChannel();
            return *this;
        }

        /// <summary>
        /// 追加一级同步变换，输出写入一条新的中间通道。
        /// </summary>
        /// <param name="transform">元素变换函数；为空时该级原样透传（仍占一级）。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>
        /// 尚未调用 Source 时会自动补一条 source，因此 Source 可省略。
        /// 变换在 Step 中同步执行，抛异常会穿出 Step（本类不吞异常）。
        /// </remarks>
        ChannelPipelineBuilder& Map(Delegate<T(const T&)> transform)
        {
            if (channels.IsEmpty())
            {
                Source();
            }

            Stage stage;
            stage.kind = StageKind::Map;
            stage.transform = std::move(transform);
            stages.PushBack(std::move(stage));
            AppendChannel();
            return *this;
        }

        /// <summary>
        /// 追加一级过滤，被过滤掉的元素只计数、不进入下游。
        /// </summary>
        /// <param name="predicate">保留谓词，返回 true 表示放行；为空时全部放行。</param>
        /// <returns>自身引用，便于链式调用。</returns>
        /// <remarks>
        /// 未通过的元素在 Step 中被消费并累加到 FilteredCount，不会写入下一级。
        /// </remarks>
        ChannelPipelineBuilder& Where(Delegate<bool(const T&)> predicate)
        {
            if (channels.IsEmpty())
            {
                Source();
            }

            Stage stage;
            stage.kind = StageKind::Where;
            stage.predicate = std::move(predicate);
            stages.PushBack(std::move(stage));
            AppendChannel();
            return *this;
        }

        /// <summary>
        /// 结束构建：返回末端通道的读端指针，由调用方负责消费。
        /// </summary>
        /// <returns>
        /// 指向末端 ChannelReader 的非拥有指针，生命周期由本 builder 保证：
        /// builder 存活期间始终有效，builder 析构或再次 Source() 后失效。
        /// 多次 Build() 返回同一指针。
        /// </returns>
        /// <remarks>
        /// 尚未调用 Source 时会自动创建一条只有 source 的流水线（末端即 source）。
        /// </remarks>
        [[nodiscard]] ChannelReader<T>* Build()
        {
            if (channels.IsEmpty())
            {
                Source();
            }
            return &channels.Back()->Reader();
        }

        /// <summary>
        /// 源通道写端：用于向流水线投喂数据。
        /// </summary>
        /// <returns>source 的写端引用；builder 析构或 Source() 重建后失效。</returns>
        [[nodiscard]] ChannelWriter<T>& Input()
        {
            if (channels.IsEmpty())
            {
                Source();
            }
            return channels.Front()->Writer();
        }

        /// <summary>已追加的处理级数（Map + Where 的个数，source 不计入）。</summary>
        /// <returns>级数。</returns>
        [[nodiscard]] SizeType StageCount() const noexcept
        {
            return stages.Count();
        }

        /// <summary>累计被 Where 丢弃的元素数。</summary>
        /// <returns>单调递增的计数。</returns>
        [[nodiscard]] UInt64 FilteredCount() const noexcept
        {
            return filteredCount;
        }

        /// <summary>
        /// 手动推进一级：从末级往前，每级最多搬运一个元素。
        /// </summary>
        /// <returns>本次调用是否有推进（至少有一个元素被处理）。</returns>
        /// <remarks>
        /// 1. 顺序是从下游往上游：先把末级空间的占用往下游腾，上游才可能写得进，
        ///    因此一次 Step 之后下游不会因为「刚被上游塞满」而卡住；
        /// 2. 每一级都遵守背压：下一级写不进时不消费本级输入，元素留在原处；
        /// 3. Where 拒绝的元素被消费并计数，这同样算「有推进」；
        /// 4. 返回 false 表示整条链路上没有任何元素可动（已抽干或全部卡在下游），
        ///    调用方可以据此结束循环；
        /// 5. 单线程假设：多线程并发调用同一 builder 的 Step 会破坏级间顺序。
        /// </remarks>
        bool Step()
        {
            if (channels.IsEmpty())
            {
                return false;
            }

            PropagateCompletion();

            bool progressed = false;
            for (SizeType index = stages.Count(); index > 0; --index)
            {
                const SizeType stageIndex = index - 1;
                ChannelReader<T>& input = channels[stageIndex]->Reader();
                ChannelWriter<T>& output = channels[stageIndex + 1]->Writer();

                T item{};
                if (!input.TryPeek(item))
                {
                    continue;
                }

                const Stage& stage = stages[stageIndex];
                if (stage.kind == StageKind::Where)
                {
                    const bool keep = stage.predicate ? stage.predicate(item) : true;
                    if (!keep)
                    {
                        T discarded{};
                        (void)input.TryRead(discarded);
                        ++filteredCount;
                        progressed = true;
                    }
                    else if (output.TryWrite(item))
                    {
                        T discarded{};
                        (void)input.TryRead(discarded);
                        progressed = true;
                    }
                    continue;
                }

                if (stage.transform)
                {
                    T mapped = stage.transform(item);
                    if (!output.TryWrite(mapped))
                    {
                        continue;   // 背压：本级输入保持不动
                    }
                }
                else if (!output.TryWrite(item))
                {
                    continue;
                }

                T discarded{};
                (void)input.TryRead(discarded);
                progressed = true;
            }

            PropagateCompletion();
            return progressed;
        }

        /// <summary>
        /// 标记输入结束：完成 source 写端，并把完成状态随排空逐级向下游传播。
        /// </summary>
        /// <remarks>
        /// 1. 只完成「已经排空」的那一级：某一级还有未处理的元素时，它的下游不会
        ///    被提前完成，否则 TryWrite 会失败、尾巴数据被丢掉；
        /// 2. 返回后仍需继续 Step 把在途元素推完（或由消费线程消费），
        ///    完全排空后末端 reader 才会观察到关闭；
        /// 3. 重复调用无副作用。
        /// </remarks>
        void Complete()
        {
            if (channels.IsEmpty())
            {
                return;
            }
            if (!completed.Front())
            {
                channels.Front()->Writer().Complete();
                completed.Front() = true;
            }
            PropagateCompletion();
        }

    private:
        /// <summary>追加一条无界通道（source 或某一级的输出）。</summary>
        void AppendChannel()
        {
            channels.PushBack(Memory::UniquePointer<Channel<T>>(
                new Channel<T>(Channel<T>::CreateUnbounded())));
            completed.PushBack(false);
        }

        /// <summary>
        /// 把「已关闭且已排空」的级向下游传播一格。逐级单趟传播即可：
        /// 连续调用时本轮完成的下一级会在下一轮继续传播。
        /// </summary>
        void PropagateCompletion()
        {
            for (SizeType index = 0; index + 1 < channels.Count(); ++index)
            {
                if (!completed[index] || completed[index + 1])
                {
                    continue;
                }
                if (channels[index]->Reader().Count() != 0)
                {
                    continue;
                }
                channels[index + 1]->Writer().Complete();
                completed[index + 1] = true;
            }
        }

        /// <summary>全部通道：channels[0] 是 source，channels[i + 1] 是第 i 级的输出。</summary>
        Collections::List<Memory::UniquePointer<Channel<T>>> channels;
        /// <summary>各级处理单元；stages[i] 连接 channels[i] 与 channels[i + 1]。</summary>
        Collections::List<Stage> stages;
        /// <summary>与 channels 一一对应的「写端已关闭」标记。</summary>
        Collections::List<bool> completed;
        /// <summary>被 Where 丢弃的元素总数。</summary>
        UInt64 filteredCount = 0;
    };
}  // namespace ASL::Channels
