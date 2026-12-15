#pragma once

// ============================================================================
//  ASL/Diagnostics/Metrics.h
//  指标 API（对应 System.Diagnostics.Metrics）
//
//  设计要点（与 .NET 的 Meter / Instrument 一致）
//  --------------------------------------------------------------------------
//  * Meter 是"指标来源的名字"：创建 Instrument 时绑定到一个 Meter，
//    上报时带上 Meter 名称，便于后端按来源过滤；
//  * 同步仪表（Counter / UpDownCounter / Histogram）调用即上报；
//    异步仪表（ObservableGauge）由监听方按采集周期拉取；
//  * MeterListener::Start() 之后，所有测量都会送到 MeasurementCallback；
//  * 没有监听者时，Add / Record 只做一次原子加与一次空表检查，几乎零开销。
//
//  为什么句柄与内核分离
//  --------------------------------------------------------------------------
//  Instrument 内部有原子计数器，因此既不可拷贝也不可移动；而 .NET 里
//  CreateCounter 返回的是引用。为了让 C++ 侧能用值语义保存句柄，这里把
//  "内核"（含原子状态）由引用计数句柄共享，Counter<T> 只是一个轻量句柄：
//  拷贝句柄不会复制计数器，也不会出现悬垂。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../String.h"

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <utility>

namespace ASL::Diagnostics::Metrics
{
    // ========================================================================
    //  标签
    // ========================================================================
    /// <summary>类型 <c>MetricTag</c>：职责与用法见下列公开成员。</summary>
    struct MetricTag
    {
        /// <summary>标签键，例如 "http.method"；与 Value 一起构成一个维度。</summary>
        String Key;
        /// <summary>标签值，与 Key 成对；取值基数由调用方控制，本库不为其建索引。</summary>
        String Value;

        /// <summary>默认构造空键空值的标签。</summary>
        MetricTag() = default;

        /// <summary>构造一个键值标签。</summary>
        /// <param name="key">标签键，空串合法但没有区分意义；非空约定由调用方保证。</param>
        /// <param name="value">标签值，可为空串。</param>
        MetricTag(const String& key, const String& value)
            : Key(key)
            , Value(value)
        {}
    };

    /// <summary>别名 <c>MetricTags</c>：等价于声明中的目标类型。</summary>
    using MetricTags = Collections::List<MetricTag>;

    // ========================================================================
    //  测量值
    // ========================================================================
    /// <summary>类型 <c>Measurement</c>：职责与用法见下列公开成员。</summary>
    struct Measurement
    {
        /// <summary>测量值；用 double 兼容整型增量与浮点采样。</summary>
        double Value;
        /// <summary>随测量转发的标签列表；不参与本库内部的聚合。</summary>
        MetricTags Tags;

        /// <summary>默认构造值为 0、无标签的测量。</summary>
        Measurement() noexcept
            : Value(0.0)
        {}

        /// <summary>构造一次带标签的测量。</summary>
        /// <param name="value">测量值；NaN / Inf 不做校验，原样上报给监听者。</param>
        /// <param name="tags">标签列表，按值移动保存。</param>
        Measurement(double value, MetricTags tags)
            : Value(value)
            , Tags(std::move(tags))
        {}
    };

    /// <summary>类型 <c>InstrumentKind</c>：职责与用法见下列公开成员。</summary>
    enum class InstrumentKind : UInt8
    {
        /// <summary>枚举值 <c>Counter</c>。</summary>
        Counter = 0,
        /// <summary>枚举值 <c>UpDownCounter</c>。</summary>
        UpDownCounter = 1,
        /// <summary>枚举值 <c>Histogram</c>。</summary>
        Histogram = 2,
        /// <summary>枚举值 <c>ObservableGauge</c>。</summary>
        ObservableGauge = 3
    };

    class MeterListener;

    // ========================================================================
    //  Instrument（内核基类）
    // ========================================================================
    /// <summary>仪表内核：保存元数据与启用标志，并把测量广播给监听者。</summary>
    /// <remarks>
    /// 聚合是进程生命周期内的累计量：Counter / UpDownCounter 为原子和，Histogram 为次数与总和；没有滑动时间窗口，也没有分桶。
    /// 标签只随单次测量转发，内核不按标签建时间序列，因此标签基数再高也不会在库内膨胀，基数控制由监听者负责。
    /// 计数用原子量以 relaxed 次序读写，Add / Record 可与读取并发；但 Histogram 的 Count 与 Sum 分开读取，并发下不构成同一快照。
    /// 本类不可拷贝或移动，由 SharedPointer 句柄共享；SetEnabled 对所有共享句柄立即生效。
    /// </remarks>
    class Instrument
    {
    protected:
        /// <summary>仪表名，创建时固定，供 Name() 读取。</summary>
        String instrumentName;
        /// <summary>单位字符串，可为空；仅作元数据，不参与计算。</summary>
        String instrumentUnit;
        /// <summary>描述文本，可为空。</summary>
        String instrumentDescription;
        /// <summary>所属 Meter 名称，供后端按来源过滤。</summary>
        String meterName;
        /// <summary>仪表类别，决定累加、记录还是拉取语义。</summary>
        InstrumentKind instrumentKind;

    private:
        /// <summary>共享的启用标志；所有句柄看到同一状态，原子读写。</summary>
        Memory::SharedPointer<std::atomic<bool>> enabledState;

    protected:
        /// <summary>函数 <c>Instrument</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="unit">输入参数 <c>unit</c>。</param>
        /// <param name="description">输入参数 <c>description</c>。</param>
        /// <param name="ownerName">输入参数 <c>ownerName</c>。</param>
        /// <param name="kind">输入参数 <c>kind</c>。</param>
        /// <returns>操作结果。</returns>
        Instrument(const String& name, const String& unit, const String& description,
                   const String& ownerName, InstrumentKind kind)
            : instrumentName(name)
            , instrumentUnit(unit)
            , instrumentDescription(description)
            , meterName(ownerName)
            , instrumentKind(kind)
            , enabledState(Memory::MakeShared<std::atomic<bool>>(true))
        {}

    public:
        /// <summary>虚析构，允许通过内核基类指针释放派生内核。</summary>
        virtual ~Instrument() = default;

        /// <summary>函数 <c>Instrument</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Instrument&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Instrument(const Instrument&) = delete;
        /// <summary>禁止赋值；内核含原子状态且由多个句柄共享。</summary>
        Instrument& operator=(const Instrument&) = delete;

        /// <summary>读取仪表名。</summary>
        /// <returns>创建时传入名称的常量引用，生命周期随内核。</returns>
        [[nodiscard]] const String& Name() const noexcept { return instrumentName; }
        /// <summary>读取单位字符串。</summary>
        /// <returns>创建时传入的单位；空串表示未指定。</returns>
        [[nodiscard]] const String& Unit() const noexcept { return instrumentUnit; }
        /// <summary>读取描述文本。</summary>
        /// <returns>创建时传入的描述；空串表示未指定。</returns>
        [[nodiscard]] const String& Description() const noexcept { return instrumentDescription; }
        /// <summary>读取所属 Meter 名称。</summary>
        /// <returns>Meter 的名称，供监听者按来源过滤。</returns>
        [[nodiscard]] const String& MeterName() const noexcept { return meterName; }
        /// <summary>读取仪表类别。</summary>
        /// <returns>创建时固定的 InstrumentKind，决定累加、记录或拉取语义。</returns>
        [[nodiscard]] InstrumentKind Kind() const noexcept { return instrumentKind; }

        /// <summary>判断仪表是否启用；未启用时 Add / Record / Publish 直接返回。</summary>
        /// <returns>启用标志的当前值；新建仪表默认 true。</returns>
        [[nodiscard]] bool IsEnabled() const noexcept
        {
            return enabledState->load(std::memory_order_relaxed);
        }

        /// <summary>设置启用标志，作用于所有共享该内核的句柄。</summary>
        /// <param name="value">true 开启上报，false 关闭；关闭期间测量被丢弃，累计量不变。</param>
        void SetEnabled(bool value) noexcept
        {
            enabledState->store(value, std::memory_order_relaxed);
        }

        /// <summary>把一次测量送给所有监听者（定义放在 MeterListener 之后）</summary>
        /// <param name="value">本次测量的数值，由 Add 的增量或 Record 的采样值转换而来。</param>
        /// <param name="tags">本次测量的标签，原样转发；监听者异常不会影响调用方。</param>
        void Publish(double value, const MetricTags& tags);

        /// <summary>异步仪表的拉取入口；同步仪表什么都不做</summary>
        virtual void Pull()
        {
        }
    };

    namespace Implementation
    {
        template <typename TCollection>
        /// <summary>标签列表 → 上报用的 vector 无关结构，这里直接复用 MetricTags</summary>
        /// <param name="source">任意可范围遍历的标签集合，逐项拷贝；空集合得到空标签表。</param>
        /// <returns>包含 source 全部标签的新 MetricTags。</returns>
        inline MetricTags BuildTags(const TCollection& source)
        {
            MetricTags tags;
            for (const MetricTag& tag : source)
            {
                tags.PushBack(tag);
            }
            return tags;
        }

        /// <summary>把 initializer_list 形式的标签拷贝成 MetricTags。</summary>
        /// <param name="source">花括号标签列表；传入空列表得到空标签表。</param>
        /// <returns>包含 source 全部标签的新 MetricTags。</returns>
        inline MetricTags BuildTags(std::initializer_list<MetricTag> source)
        {
            MetricTags tags;
            for (const MetricTag& tag : source)
            {
                tags.PushBack(tag);
            }
            return tags;
        }

        template <typename T>
        /// <summary>类型 <c>CounterCore</c>：职责与用法见下列公开成员。</summary>
        class CounterCore final : public Instrument
        {
        private:
            /// <summary>累计总量，从创建起只增；没有滑动时间窗口。</summary>
            std::atomic<Int64> total;

        public:
            /// <summary>构造 <c>CounterCore</c>：按参数初始化实例。</summary>
            /// <param name="name">输入参数 <c>name</c>。</param>
            /// <param name="unit">输入参数 <c>unit</c>。</param>
            /// <param name="description">输入参数 <c>description</c>。</param>
            /// <param name="ownerName">输入参数 <c>ownerName</c>。</param>
            CounterCore(const String& name, const String& unit, const String& description,
                        const String& ownerName)
                : Instrument(name, unit, description, ownerName, InstrumentKind::Counter)
                , total(0)
            {}

            /// <summary>原子累加一次增量并上报，仪表禁用时直接返回。</summary>
            /// <param name="delta">增量，转为 Int64 后累加；Counter 应为非负，UpDownCounter 可正可负。</param>
            /// <param name="tags">随测量转发给监听者；内核不按标签分组。</param>
            void Add(T delta, const MetricTags& tags)
            {
                if (!IsEnabled())
                {
                    return;
                }
                total.fetch_add(static_cast<Int64>(delta), std::memory_order_relaxed);
                Publish(static_cast<double>(delta), tags);
            }

            /// <summary>读取累计总量。</summary>
            /// <returns>从创建起的累计和，无滑动窗口；relaxed 读取，并发写入下为某一瞬间值。</returns>
            [[nodiscard]] Int64 Total() const noexcept
            {
                return total.load(std::memory_order_relaxed);
            }
        };

        template <typename T>
        /// <summary>类型 <c>UpDownCounterCore</c>：职责与用法见下列公开成员。</summary>
        class UpDownCounterCore final : public Instrument
        {
        private:
            /// <summary>当前净值，可增可减，原子累加；无时间窗口。</summary>
            std::atomic<Int64> current;

        public:
            /// <summary>构造 <c>UpDownCounterCore</c>：按参数初始化实例。</summary>
            /// <param name="name">输入参数 <c>name</c>。</param>
            /// <param name="unit">输入参数 <c>unit</c>。</param>
            /// <param name="description">输入参数 <c>description</c>。</param>
            /// <param name="ownerName">输入参数 <c>ownerName</c>。</param>
            UpDownCounterCore(const String& name, const String& unit, const String& description,
                              const String& ownerName)
                : Instrument(name, unit, description, ownerName, InstrumentKind::UpDownCounter)
                , current(0)
            {}

            /// <summary>原子累加一次增量并上报，仪表禁用时直接返回。</summary>
            /// <param name="delta">增量，转为 Int64 后累加；Counter 应为非负，UpDownCounter 可正可负。</param>
            /// <param name="tags">随测量转发给监听者；内核不按标签分组。</param>
            void Add(T delta, const MetricTags& tags)
            {
                if (!IsEnabled())
                {
                    return;
                }
                current.fetch_add(static_cast<Int64>(delta), std::memory_order_relaxed);
                Publish(static_cast<double>(delta), tags);
            }

            /// <summary>读取当前净值。</summary>
            /// <returns>最后一次原子更新的净值，无滑动窗口；并发写入下不是全局一致快照。</returns>
            [[nodiscard]] Int64 Current() const noexcept
            {
                return current.load(std::memory_order_relaxed);
            }
        };

        template <typename T>
        /// <summary>类型 <c>HistogramCore</c>：职责与用法见下列公开成员。</summary>
        class HistogramCore final : public Instrument
        {
        private:
            /// <summary>记录次数，原子递增。</summary>
            std::atomic<Int64> count;
            /// <summary>所有采样值之和，CAS 循环累加；无分桶、无时间窗口。</summary>
            std::atomic<double> sum;

        public:
            /// <summary>构造 <c>HistogramCore</c>：按参数初始化实例。</summary>
            /// <param name="name">输入参数 <c>name</c>。</param>
            /// <param name="unit">输入参数 <c>unit</c>。</param>
            /// <param name="description">输入参数 <c>description</c>。</param>
            /// <param name="ownerName">输入参数 <c>ownerName</c>。</param>
            HistogramCore(const String& name, const String& unit, const String& description,
                          const String& ownerName)
                : Instrument(name, unit, description, ownerName, InstrumentKind::Histogram)
                , count(0)
                , sum(0.0)
            {}

            /// <summary>记录一次采样：次数加一、总和以 CAS 累加，然后上报，禁用时直接返回。</summary>
            /// <param name="value">采样值，转为 double 累加；NaN / Inf 不校验，会污染总和。</param>
            /// <param name="tags">随测量转发给监听者；内核不按标签分桶。</param>
            void Record(T value, const MetricTags& tags)
            {
                if (!IsEnabled())
                {
                    return;
                }
                count.fetch_add(1, std::memory_order_relaxed);
                double currentSum = sum.load(std::memory_order_relaxed);
                while (!sum.compare_exchange_weak(currentSum, currentSum + static_cast<double>(value),
                                                  std::memory_order_relaxed))
                {
                }
                Publish(static_cast<double>(value), tags);
            }

            /// <summary>读取累计记录次数。</summary>
            /// <returns>从创建起的记录次数；与 Sum 分开读取，并发下二者不保证是同一快照。</returns>
            [[nodiscard]] Int64 Count() const noexcept
            {
                return count.load(std::memory_order_relaxed);
            }

            /// <summary>读取采样值总和。</summary>
            /// <returns>所有采样值之和，无分桶与滑动窗口；若曾记录 NaN 则结果为 NaN。</returns>
            [[nodiscard]] double Sum() const noexcept
            {
                return sum.load(std::memory_order_relaxed);
            }
        };

        template <typename T>
        /// <summary>类型 <c>ObservableGaugeCore</c>：职责与用法见下列公开成员。</summary>
        class ObservableGaugeCore final : public Instrument
        {
        private:
            Delegate<T()> provider;

        public:
            /// <summary>构造 <c>ObservableGaugeCore</c>：按参数初始化实例。</summary>
            /// <param name="name">输入参数 <c>name</c>。</param>
            /// <param name="unit">输入参数 <c>unit</c>。</param>
            /// <param name="description">输入参数 <c>description</c>。</param>
            /// <param name="ownerName">输入参数 <c>ownerName</c>。</param>
            /// <param name="valueProvider">输入参数 <c>valueProvider</c>。</param>
            ObservableGaugeCore(const String& name, const String& unit, const String& description,
                                const String& ownerName, Delegate<T()> valueProvider)
                : Instrument(name, unit, description, ownerName, InstrumentKind::ObservableGauge)
                , provider(std::move(valueProvider))
            {}

            /// <summary>在取值函数有效且仪表启用时拉取一次当前值并上报（标签为空）。</summary>
            void Observe()
            {
                if (provider && IsEnabled())
                {
                    Publish(static_cast<double>(provider()), MetricTags());
                }
            }

            /// <summary>监听方拉取入口，直接委托 Observe()。</summary>
            void Pull() override
            {
                Observe();
            }
        };
    }  // namespace Implementation

    // ========================================================================
    //  句柄：Counter<T> / UpDownCounter<T> / Histogram<T> / ObservableGauge<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>Counter</c>：职责与用法见下列公开成员。</summary>
    class Counter
    {
    private:
        /// <summary>共享内核句柄；拷贝只增加引用计数，不复制聚合状态。</summary>
        Memory::SharedPointer<Implementation::CounterCore<T>> core;

    public:
        /// <summary>由内核指针构造计数句柄。</summary>
        /// <param name="instrumentCore">非空内核指针；为空时 Add / Total 会解引用空指针。</param>
        explicit Counter(Memory::SharedPointer<Implementation::CounterCore<T>> instrumentCore)
            : core(std::move(instrumentCore))
        {}

        /// <summary>以空标签累加一次增量，等价于 Add(delta, MetricTags())。</summary>
        /// <param name="delta">增量，转为 Int64 参与聚合；Counter 语义上应为非负，UpDownCounter 可为负。</param>
        void Add(T delta)
        {
            MetricTags empty;
            core->Add(delta, empty);
        }

        /// <summary>累加增量并把标签随测量一起上报给监听者；内核不按标签分桶或聚合。</summary>
        /// <param name="delta">增量，转为 Int64；Counter 应为非负，UpDownCounter 可为负。</param>
        /// <param name="tags">随测量转发的标签列表；句柄不持有它，高基数标签不会在库内累积状态。</param>
        void Add(T delta, const MetricTags& tags)
        {
            core->Add(delta, tags);
        }

        /// <summary>用初始化列表提供标签的 Add 重载，先构造 MetricTags 再委托给标签版本。</summary>
        /// <param name="delta">增量，转为 Int64；Counter 应为非负，UpDownCounter 可为负。</param>
        /// <param name="tags">临时标签列表，拷贝后转发；适合字面量写法。</param>
        void Add(T delta, std::initializer_list<MetricTag> tags)
        {
            core->Add(delta, Implementation::BuildTags(tags));
        }

        /// <summary>读取内核累计总量。</summary>
        /// <returns>从创建起的累计和，无滑动窗口；并发写入下是读取瞬间的近似值。</returns>
        [[nodiscard]] Int64 Total() const noexcept { return core->Total(); }
        /// <summary>读取仪表名称，用于区分同一 Meter 下的不同指标。</summary>
        /// <returns>创建时传入名称的常量引用，生命周期随共享内核。</returns>
        [[nodiscard]] const String& Name() const noexcept { return core->Name(); }
        /// <summary>读取单位字符串。</summary>
        /// <returns>创建时传入的单位，空串表示未指定。</returns>
        [[nodiscard]] const String& Unit() const noexcept { return core->Unit(); }
        /// <summary>读取描述文本。</summary>
        /// <returns>创建时传入的描述，空串表示未指定。</returns>
        [[nodiscard]] const String& Description() const noexcept { return core->Description(); }
        /// <summary>读取内核启用状态。</summary>
        /// <returns>当前标志；新建仪表默认 true，可由任一共享句柄关闭。</returns>
        [[nodiscard]] bool IsEnabled() const noexcept { return core->IsEnabled(); }
        /// <summary>设置启用状态，委托给共享内核。</summary>
        /// <param name="value">true 开启上报，false 关闭；对所有共享句柄同时生效。</param>
        void SetEnabled(bool value) noexcept { core->SetEnabled(value); }
        /// <summary>读取内核仪表对象，以获取 Kind、Unit、MeterName 等元数据。</summary>
        /// <returns>共享内核的常量引用；本句柄析构后仍可由其他持有者保有。</returns>
        [[nodiscard]] const Instrument& Info() const noexcept { return *core; }
    };

    template <typename T>
    /// <summary>类型 <c>UpDownCounter</c>：职责与用法见下列公开成员。</summary>
    class UpDownCounter
    {
    private:
        /// <summary>共享内核句柄；拷贝只增加引用计数，不复制聚合状态。</summary>
        Memory::SharedPointer<Implementation::UpDownCounterCore<T>> core;

    public:
        /// <summary>由内核指针构造可增减计数句柄。</summary>
        /// <param name="instrumentCore">非空内核指针；为空时 Add / Current 会解引用空指针。</param>
        explicit UpDownCounter(Memory::SharedPointer<Implementation::UpDownCounterCore<T>> instrumentCore)
            : core(std::move(instrumentCore))
        {}

        /// <summary>以空标签累加一次增量，等价于 Add(delta, MetricTags())。</summary>
        /// <param name="delta">增量，转为 Int64 参与聚合；Counter 语义上应为非负，UpDownCounter 可为负。</param>
        void Add(T delta)
        {
            MetricTags empty;
            core->Add(delta, empty);
        }

        /// <summary>累加增量并把标签随测量一起上报给监听者；内核不按标签分桶或聚合。</summary>
        /// <param name="delta">增量，转为 Int64；Counter 应为非负，UpDownCounter 可为负。</param>
        /// <param name="tags">随测量转发的标签列表；句柄不持有它，高基数标签不会在库内累积状态。</param>
        void Add(T delta, const MetricTags& tags)
        {
            core->Add(delta, tags);
        }

        /// <summary>用初始化列表提供标签的 Add 重载，先构造 MetricTags 再委托给标签版本。</summary>
        /// <param name="delta">增量，转为 Int64；Counter 应为非负，UpDownCounter 可为负。</param>
        /// <param name="tags">临时标签列表，拷贝后转发；适合字面量写法。</param>
        void Add(T delta, std::initializer_list<MetricTag> tags)
        {
            core->Add(delta, Implementation::BuildTags(tags));
        }

        /// <summary>读取内核当前净值。</summary>
        /// <returns>可增可减的累计净值，无时间窗口；并发写入下是读取瞬间的近似值。</returns>
        [[nodiscard]] Int64 Current() const noexcept { return core->Current(); }
        /// <summary>读取仪表名称，用于区分同一 Meter 下的不同指标。</summary>
        /// <returns>创建时传入名称的常量引用，生命周期随共享内核。</returns>
        [[nodiscard]] const String& Name() const noexcept { return core->Name(); }
        /// <summary>读取内核仪表对象，以获取 Kind、Unit、MeterName 等元数据。</summary>
        /// <returns>共享内核的常量引用；本句柄析构后仍可由其他持有者保有。</returns>
        [[nodiscard]] const Instrument& Info() const noexcept { return *core; }
    };

    template <typename T>
    /// <summary>类型 <c>Histogram</c>：职责与用法见下列公开成员。</summary>
    class Histogram
    {
    private:
        /// <summary>共享内核句柄；拷贝只增加引用计数，不复制聚合状态。</summary>
        Memory::SharedPointer<Implementation::HistogramCore<T>> core;

    public:
        /// <summary>由内核指针构造直方图句柄。</summary>
        /// <param name="instrumentCore">非空内核指针；为空时 Record / Count / Sum 会解引用空指针。</param>
        explicit Histogram(Memory::SharedPointer<Implementation::HistogramCore<T>> instrumentCore)
            : core(std::move(instrumentCore))
        {}

        /// <summary>以空标签记录一次采样。</summary>
        /// <param name="value">采样值，转为 double 累加；仪表禁用时该值被丢弃。</param>
        void Record(T value)
        {
            MetricTags empty;
            core->Record(value, empty);
        }

        /// <summary>记录一次采样并把标签随测量转发给监听者。</summary>
        /// <param name="value">采样值，转为 double；NaN / Inf 不校验。</param>
        /// <param name="tags">标签列表，按引用传入不持有；内核不按它分桶。</param>
        void Record(T value, const MetricTags& tags)
        {
            core->Record(value, tags);
        }

        /// <summary>用初始化列表提供标签的 Record 重载。</summary>
        /// <param name="value">采样值，转为 double 累加。</param>
        /// <param name="tags">临时标签列表，拷贝后转发给监听者。</param>
        void Record(T value, std::initializer_list<MetricTag> tags)
        {
            core->Record(value, Implementation::BuildTags(tags));
        }

        /// <summary>读取累计记录次数。</summary>
        /// <returns>从创建起的记录次数；并发下与 Sum 不构成同一快照。</returns>
        [[nodiscard]] Int64 Count() const noexcept { return core->Count(); }
        /// <summary>读取采样值总和。</summary>
        /// <returns>所有采样值之和，无分桶与滑动窗口；曾记录 NaN 时结果为 NaN。</returns>
        [[nodiscard]] double Sum() const noexcept { return core->Sum(); }
        /// <summary>读取仪表名称，用于区分同一 Meter 下的不同指标。</summary>
        /// <returns>创建时传入名称的常量引用，生命周期随共享内核。</returns>
        [[nodiscard]] const String& Name() const noexcept { return core->Name(); }
        /// <summary>读取内核仪表对象，以获取 Kind、Unit、MeterName 等元数据。</summary>
        /// <returns>共享内核的常量引用；本句柄析构后仍可由其他持有者保有。</returns>
        [[nodiscard]] const Instrument& Info() const noexcept { return *core; }
    };

    template <typename T>
    /// <summary>类型 <c>ObservableGauge</c>：职责与用法见下列公开成员。</summary>
    class ObservableGauge
    {
    private:
        /// <summary>共享内核句柄；拷贝只增加引用计数，不复制聚合状态。</summary>
        Memory::SharedPointer<Implementation::ObservableGaugeCore<T>> core;

    public:
        /// <summary>构造 <c>ObservableGauge</c>：按参数初始化实例。</summary>
        /// <param name="instrumentCore">输入参数 <c>instrumentCore</c>。</param>
        explicit ObservableGauge(
            Memory::SharedPointer<Implementation::ObservableGaugeCore<T>> instrumentCore)
            : core(std::move(instrumentCore))
        {}

        /// <summary>手动触发一次异步仪表拉取；仅取值函数有效且启用时才上报。</summary>
        void Observe()
        {
            core->Observe();
        }

        /// <summary>读取仪表名称，用于区分同一 Meter 下的不同指标。</summary>
        /// <returns>创建时传入名称的常量引用，生命周期随共享内核。</returns>
        [[nodiscard]] const String& Name() const noexcept { return core->Name(); }
        /// <summary>读取内核仪表对象，以获取 Kind、Unit、MeterName 等元数据。</summary>
        /// <returns>共享内核的常量引用；本句柄析构后仍可由其他持有者保有。</returns>
        [[nodiscard]] const Instrument& Info() const noexcept { return *core; }
    };

    // ========================================================================
    //  Meter
    // ========================================================================
    /// <summary>类型 <c>Meter</c>：职责与用法见下列公开成员。</summary>
    class Meter
    {
    private:
        /// <summary>指标来源名称，写入每个仪表供后端按来源过滤。</summary>
        String meterName;
        /// <summary>来源版本字符串，默认 "1.0.0"。</summary>
        String meterVersion;
        /// <summary>保护 instruments 列表；计数与拉取先在锁内取快照再释放锁。</summary>
        mutable std::mutex mutex;
        /// <summary>本 Meter 创建的全部仪表内核，持共享引用防止悬垂。</summary>
        Collections::List<Memory::SharedPointer<Instrument>> instruments;

    public:
        /// <summary>创建指标来源；名称与版本创建后不可更改。</summary>
        /// <param name="name">来源名称，建议全局唯一（如模块或程序集名）。</param>
        /// <param name="version">版本字符串，默认 "1.0.0"。</param>
        explicit Meter(const String& name, const String& version = String("1.0.0"))
            : meterName(name)
            , meterVersion(version)
        {}

        /// <summary>构造 <c>Meter</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Meter&amp;</c>。</param>
        Meter(const Meter&) = delete;
        /// <summary>禁止赋值；Meter 持有互斥量且是仪表的归属身份。</summary>
        Meter& operator=(const Meter&) = delete;

        /// <summary>读取来源名称。</summary>
        /// <returns>构造时传入的名称常量引用。</returns>
        [[nodiscard]] const String& Name() const noexcept { return meterName; }
        /// <summary>读取来源版本。</summary>
        /// <returns>构造时传入的版本字符串；默认 "1.0.0"。</returns>
        [[nodiscard]] const String& Version() const noexcept { return meterVersion; }

        /// <summary>读取已登记仪表数量。</summary>
        /// <returns>持锁读取的仪表数；与仪表创建并发时是某一瞬间的近似值。</returns>
        [[nodiscard]] SizeType InstrumentCount() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return instruments.Count();
        }

        template <typename T = Int64>
        /// <summary>函数 <c>CreateCounter</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="unit">输入参数 <c>unit</c>。</param>
        /// <param name="description">输入参数 <c>description</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Counter<T> CreateCounter(const String& name, const String& unit = String(),
                                               const String& description = String())
        {
            auto core = Memory::MakeShared<Implementation::CounterCore<T>>(name, unit, description,
                                                                        meterName);
            Track(core);
            return Counter<T>(core);
        }

        template <typename T = Int64>
        /// <summary>函数 <c>CreateUpDownCounter</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="unit">输入参数 <c>unit</c>。</param>
        /// <param name="description">输入参数 <c>description</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UpDownCounter<T> CreateUpDownCounter(const String& name,
                                                           const String& unit = String(),
                                                           const String& description = String())
        {
            auto core = Memory::MakeShared<Implementation::UpDownCounterCore<T>>(name, unit, description,
                                                                              meterName);
            Track(core);
            return UpDownCounter<T>(core);
        }

        template <typename T = double>
        /// <summary>函数 <c>CreateHistogram</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="unit">输入参数 <c>unit</c>。</param>
        /// <param name="description">输入参数 <c>description</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Histogram<T> CreateHistogram(const String& name, const String& unit = String(),
                                                   const String& description = String())
        {
            auto core = Memory::MakeShared<Implementation::HistogramCore<T>>(name, unit, description,
                                                                          meterName);
            Track(core);
            return Histogram<T>(core);
        }

        template <typename T = double>
        /// <summary>函数 <c>CreateObservableGauge</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="provider">输入参数 <c>provider</c>。</param>
        /// <param name="unit">输入参数 <c>unit</c>。</param>
        /// <param name="description">输入参数 <c>description</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ObservableGauge<T> CreateObservableGauge(const String& name,
                                                               Delegate<T()> provider,
                                                               const String& unit = String(),
                                                               const String& description = String())
        {
            auto core = Memory::MakeShared<Implementation::ObservableGaugeCore<T>>(
                name, unit, description, meterName, std::move(provider));
            Track(core);
            return ObservableGauge<T>(core);
        }

        /// <summary>让所有异步仪表各拉取一次（同步仪表忽略）</summary>
        /// <remarks>先在锁内复制仪表列表再逐个拉取，避免持锁回调；取值函数抛出的异常不会被本函数捕获。</remarks>
        void ObserveAll()
        {
            Collections::List<Memory::SharedPointer<Instrument>> snapshot;
            {
                std::lock_guard<std::mutex> lock(mutex);
                snapshot = instruments;
            }
            for (const Memory::SharedPointer<Instrument>& instrument : snapshot)
            {
                instrument->Pull();
            }
        }

    private:
        /// <summary>把新仪表登记到 Meter，使其参与 ObserveAll。</summary>
        /// <param name="instrument">新建的仪表内核，按共享指针保存；Meter 存活期间一直持有。</param>
        void Track(Memory::SharedPointer<Instrument> instrument)
        {
            std::lock_guard<std::mutex> lock(mutex);
            instruments.PushBack(std::move(instrument));
        }
    };

    // ========================================================================
    //  MeterListener
    // ========================================================================
    /// <summary>类型 <c>MeterListener</c>：职责与用法见下列公开成员。</summary>
    class MeterListener
    {
    public:
        /// <summary>每次测量的回调：仪表、值、标签</summary>
        Delegate<void(Instrument&, double, const MetricTags&)> MeasurementCallback;

    private:
        /// <summary>是否已注册到全局监听表；普通 bool 非原子，Start / Dispose 应串行调用。</summary>
        bool started;

        /// <summary>保护全局监听表的静态互斥量。</summary>
        static std::mutex& RegistryMutex()
        {
            static std::mutex registryMutex;
            return registryMutex;
        }

        /// <summary>全局监听表：只保存裸指针，监听器自己管理自己的生命周期</summary>
        static Collections::List<MeterListener*>& Registry()
        {
            static Collections::List<MeterListener*> registry;
            return registry;
        }

        /// <summary>在锁内拷贝当前注册的监听指针，避免广播时持锁。</summary>
        /// <returns>注册表快照；拷贝之后的 Start / Dispose 不影响它。</returns>
        static Collections::List<MeterListener*> Snapshot()
        {
            std::lock_guard<std::mutex> lock(RegistryMutex());
            return Registry();
        }

    public:
        /// <summary>构造未启动的监听器；须调用 Start 才会收到测量。</summary>
        MeterListener()
            : started(false)
        {}

        /// <summary>析构时自动从全局表注销。</summary>
        ~MeterListener()
        {
            Dispose();
        }

        /// <summary>构造 <c>MeterListener</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const MeterListener&amp;</c>。</param>
        MeterListener(const MeterListener&) = delete;
        /// <summary>禁止赋值；全局表按地址登记监听器，拷贝语义无意义。</summary>
        MeterListener& operator=(const MeterListener&) = delete;

        /// <summary>注册到全局监听表；重复调用无副作用</summary>
        void Start()
        {
            if (started)
            {
                return;
            }
            started = true;
            std::lock_guard<std::mutex> lock(RegistryMutex());
            Registry().PushBack(this);
        }

        /// <summary>从全局监听表注销；未启动或重复调用无副作用。</summary>
        void Dispose()
        {
            if (!started)
            {
                return;
            }
            started = false;
            std::lock_guard<std::mutex> lock(RegistryMutex());
            auto& registry = Registry();
            for (SizeType i = 0; i < registry.Count(); ++i)
            {
                if (registry[i] == this)
                {
                    registry.Erase(registry.Begin() + i);
                    return;
                }
            }
        }

        /// <summary>查询监听器是否已注册。</summary>
        /// <returns>true 表示已调用 Start 且未 Dispose；普通 bool 读取，非线程安全。</returns>
        [[nodiscard]] bool IsStarted() const noexcept
        {
            return started;
        }

        /// <summary>广播一次测量（内部使用；也可用于手动注入测试数据）</summary>
        /// <param name="instrument">产生测量的仪表，传给回调以便按 Kind / MeterName 区分。</param>
        /// <param name="value">测量数值，原样传给回调。</param>
        /// <param name="tags">标签列表，按引用转发；回调不应长期持有它。</param>
        static void PublishToAll(Instrument& instrument, double value, const MetricTags& tags)
        {
            Collections::List<MeterListener*> listeners = Snapshot();
            for (MeterListener* listener : listeners)
            {
                if (listener == nullptr || !listener->MeasurementCallback)
                {
                    continue;
                }
                try
                {
                    listener->MeasurementCallback(instrument, value, tags);
                }
                catch (...)
                {
                    // 监听者抛出的异常不能影响业务线程
                }
            }
        }
    };

    /// <summary>函数 <c>Publish</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <param name="tags">输入参数 <c>tags</c>。</param>
    /// <returns>操作结果。</returns>
    inline void Instrument::Publish(double value, const MetricTags& tags)
    {
        if (!IsEnabled())
        {
            return;
        }
        MeterListener::PublishToAll(*this, value, tags);
    }
}  // namespace ASL::Diagnostics::Metrics
