#pragma once

// ============================================================================
//  ASL/ComponentModel/ChangeTracking.h
//  属性变更通知、脏属性跟踪、变更集与属性路径
//
//    PropertyChangeRecord —— 一次属性变化的文本快照（旧值可选）
//    ObservableModel        —— 通知源：订阅、挂起、计数
//    ChangeTracker           —— 脏属性跟踪：基线、接受、回滚
//    ChangeSet               —— 可序列化的变更集合（JSON / 批量通知）
//    PropertyPath            —— "A.B.C" 形式的属性路径工具
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 通知是**同步**的：RaisePropertyChanged 在调用线程上按注册顺序逐个调用
//    订阅者；单个订阅者抛出的异常会被吞掉，不影响后续订阅者和调用方。
//  * SuspendNotifications 期间的通知被**直接丢弃**，不排队、不补发；
//    挂起期间 ChangeCount 也不递增。ResumeNotifications 只恢复后续通知，
//    期间发生的属性变化不会在恢复时重放。挂起可嵌套，需要配对的 Resume。
//  * ChangeTracker 只保存文本快照，不持有目标对象的强引用，也不会写回目标；
//    RejectChanges 返回"应写回的原值"，由调用方按自己的属性访问器落地。
//  * ChangeSet::ApplyTo 只发通知，不修改任何真实属性——它用于把一份变更
//    记录回放到观察者（日志、审计、UI 刷新），而不是数据库式回写。
//  * PropertyPath 的段只接受 ASCII 标识符：首字符为字母或下划线，后续为
//    字母、数字或下划线；空段、连续点、首尾点、其他字符一律判为非法。
//
//  说明
//  --------------------------------------------------------------------------
//  本文件自成一体，不包含 ComponentModel.h。后者的旧版
//  PropertyChangeRecord / ObservableModel 与本文件同名且同属
//  ASL::ComponentModel，同一个翻译单元不要同时包含这两个头文件。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../String.h"

#include <utility>

namespace ASL::ComponentModel
{
    // 命名说明：ComponentModel.h 已有 ObservableObject / PropertyChangedEventArgs（INotifyPropertyChanged
    // 对应物）。本头的跟踪模型独立于那套通知契约，故用 ObservableModel / PropertyChangeRecord，
    // 避免 ASL.h 一次性包含整个模块时重定义。

    // 命名说明：ComponentModel.h 已有 ObservableModel / PropertyChangeRecord（INotifyPropertyChanged
    // 对应物）。本头的跟踪模型独立于那套通知契约，故用 ObservableModel / PropertyChangeRecord，
    // 避免 ASL.h 一次性包含整个模块时重定义。

    // ========================================================================
    //  PropertyChangeRecord
    // ========================================================================
    /// <summary>一次属性变更的文本快照，随通知传给每个订阅者。</summary>
    /// <remarks>
    /// 值一律以文本形式携带，便于日志与审计；不保存指向真实属性的指针，
    /// 因此通知对象可以在回调返回后继续保存，不会悬垂。
    /// </remarks>
    struct PropertyChangeRecord
    {
        /// <summary>发生变化的属性名；通常是简单名字，也可以是 PropertyPath 形式。</summary>
        String PropertyName;

        /// <summary>调用方是否显式提供了旧值。</summary>
        /// <remarks>
        /// RaisePropertyChanged 用"旧值参数是否为空串"判定本标志，因此无法区分
        /// "没有旧值"与"旧值本来就是空串"——需要精确表达后者时请自行约定占位文本。
        /// </remarks>
        bool HadOldValue = false;

        /// <summary>变更前的值快照；HadOldValue 为 false 时为空串。</summary>
        String OldValue;

        /// <summary>变更后的值快照；调用方未提供时为空串。</summary>
        String NewValue;
    };

    // ========================================================================
    //  ObservableModel
    // ========================================================================
    /// <summary>属性变更通知源：派生类在属性写入后调用 RaisePropertyChanged。</summary>
    /// <remarks>
    /// 订阅者按注册顺序同步接收通知，广播前对订阅表做一次快照，因此回调里
    /// 增删订阅不会影响本次广播。本类不做内部同步：跨线程共享同一个对象时，
    /// 订阅、挂起与触发都需由调用方加锁。
    /// </remarks>
    class ObservableModel
    {
    public:
        /// <summary>属性变更处理器的签名：第一个参数是通知源，第二个参数是变更快照。</summary>
        using PropertyChangedHandler = Delegate<void(ObservableModel&, const PropertyChangeRecord&)>;

        /// <summary>虚析构：允许通过基类指针销毁派生模型。</summary>
        virtual ~ObservableModel() = default;

        /// <summary>广播一次属性变更。</summary>
        /// <param name="propertyName">变化的属性名，原样放进事件参数，不做校验。</param>
        /// <param name="oldValue">变更前的文本快照；留空表示"未提供旧值"，此时 HadOldValue 为 false。</param>
        /// <param name="newValue">变更后的文本快照；留空表示调用方未提供。</param>
        /// <remarks>
        /// 通知被挂起时本调用完全不产生副作用（不广播、不计数、不缓存）。
        /// 未挂起时先递增 ChangeCount 再广播；即使没有任何订阅者，计数也会增加，
        /// 因此 ChangeCount 表示"已接受的通知次数"，而不是"回调执行次数"。
        /// 订阅者抛出的异常被吞掉，广播继续；本方法自身不抛异常，不分配除快照外的资源。
        /// </remarks>
        void RaisePropertyChanged(const String& propertyName,
                                  const String& oldValue = String(),
                                  const String& newValue = String())
        {
            if (suspendDepth != 0)
            {
                return;   // 挂起期间丢弃：不排队，Resume 后不补发
            }

            ++changeCount;
            if (handlers.IsEmpty())
            {
                return;
            }

            PropertyChangeRecord arguments;
            arguments.PropertyName = propertyName;
            arguments.HadOldValue = !oldValue.IsEmpty();
            arguments.OldValue = oldValue;
            arguments.NewValue = newValue;

            // 广播前快照：订阅者在回调里增删处理器不会让本次遍历失效。
            Collections::List<PropertyChangedHandler> snapshot = handlers;
            for (SizeType i = 0; i < snapshot.Count(); ++i)
            {
                if (!snapshot[i])
                {
                    continue;
                }
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
                try
                {
                    snapshot[i](*this, arguments);
                }
                catch (...)
                {
                    // 通知是"尽力而为"的：单个观察者失败不应阻断其余观察者。
                }
#else
                snapshot[i](*this, arguments);
#endif
            }
        }

        /// <summary>注册一个属性变更处理器。</summary>
        /// <param name="handler">要追加的处理器；空委托会被忽略，不占用订阅槽位。</param>
        /// <remarks>
        /// 同一可调用体可以重复注册，每次都单独计数、单独调用；本类不提供按处理器
        /// 反注册（C++ 的 lambda 没有通用标识），需要退订请在订阅侧自行管理开关。
        /// </remarks>
        void AddPropertyChangedHandler(const PropertyChangedHandler& handler)
        {
            if (!handler)
            {
                return;
            }
            handlers.PushBack(handler);
        }

        /// <summary>已接受的通知次数（仅在未挂起时递增）。</summary>
        /// <returns>自构造以来成功广播的 RaisePropertyChanged 调用次数。</returns>
        [[nodiscard]] UInt64 ChangeCount() const noexcept
        {
            return changeCount;
        }

        /// <summary>挂起通知；可嵌套调用。</summary>
        /// <remarks>
        /// 挂起期间 RaisePropertyChanged 的调用被**丢弃**，不会在 Resume 时补发；
        /// 这是"批量修改只关心最终状态"的取舍，需要逐条审计请改在挂起前自行收集。
        /// 每次调用都必须与一次 ResumeNotifications 配对。
        /// </remarks>
        void SuspendNotifications() noexcept
        {
            ++suspendDepth;
        }

        /// <summary>恢复通知；与 SuspendNotifications 按次数配对。</summary>
        /// <remarks>多余调用（没有对应的挂起）被忽略，不会把深度减成负数。</remarks>
        void ResumeNotifications() noexcept
        {
            if (suspendDepth != 0)
            {
                --suspendDepth;
            }
        }

        /// <summary>当前是否处于挂起状态。</summary>
        /// <returns>挂起深度大于 0 时为 true。</returns>
        [[nodiscard]] bool NotificationsSuspended() const noexcept
        {
            return suspendDepth != 0;
        }

    private:
        /// <summary>按注册顺序保存的订阅者；广播时复制一份做快照。</summary>
        Collections::List<PropertyChangedHandler> handlers;
        /// <summary>已接受（未被挂起丢弃）的通知计数。</summary>
        UInt64 changeCount = 0;
        /// <summary>挂起深度；0 表示通知正常派发。</summary>
        SizeType suspendDepth = 0;
    };

    // ========================================================================
    //  ChangeTracker
    // ========================================================================
    /// <summary>脏属性跟踪器：记录属性基线，支持接受与回滚。</summary>
    /// <remarks>
    /// 典型流程：属性首次出现时 Track 记录基线；setter 写入新值后调用
    /// MarkModified 置脏；保存成功调用 AcceptChanges 清脏；放弃修改调用
    /// RejectChanges 取回原值写回。所有值都是文本快照，原值与当前值互不干扰。
    /// <para>
    /// 回滚契约：RejectChanges 返回的是 Track 记录的**最早原值**，本类不会写回
    /// 目标对象；AcceptChanges 只清脏标记，不移动已记录的基线，因此"接受后再次
    /// 修改再回滚"仍然回到最初的基线。只有在从未 Track 过、仅 MarkModified 过的
    /// 属性上，AcceptChanges 才会把最近记录的值提升为原值（否则回滚无目标）。
    /// </para>
    /// </remarks>
    class ChangeTracker final
    {
    public:
        /// <summary>构造跟踪器并关联目标对象。</summary>
        /// <param name="target">被跟踪对象，可为 nullptr；只保存弱引用，不参与生命周期管理。</param>
        /// <remarks>
        /// 目标指针仅用于把跟踪器与对象关联（诊断/自查），本类的任何方法都不会
        /// 通过它读写属性，因此目标提前销毁也不会让跟踪器悬垂。
        /// </remarks>
        explicit ChangeTracker(ObservableModel* target = nullptr)
            : target(target)
        {}

        /// <summary>记录属性的原值基线。</summary>
        /// <param name="propertyName">属性名，原样作为键；空串也是合法键。</param>
        /// <param name="value">该属性的基线值（文本快照）。</param>
        /// <remarks>
        /// 同一属性重复 Track 时**只保留最早的旧值**：后续调用只更新"最近已知值"，
        /// 不会覆盖基线，也不会清除已置的脏标记。首次记录会把属性计为已跟踪。
        /// </remarks>
        void Track(const String& propertyName, const String& value)
        {
            TrackedProperty* record = properties.TryGetValue(propertyName);
            if (record == nullptr)
            {
                TrackedProperty created;
                created.HasOriginal = true;
                created.Original = value;
                created.LastKnownValue = value;
                (void)properties.Insert(propertyName, std::move(created));
                return;
            }

            if (!record->HasOriginal)
            {
                record->HasOriginal = true;
                record->Original = value;
            }
            record->LastKnownValue = value;
        }

        /// <summary>把属性标记为已修改，并记录它最近一次的值。</summary>
        /// <param name="propertyName">属性名；不存在时自动创建一条"无原值"的记录。</param>
        /// <param name="newValue">修改后的文本快照；原样保存，可为空串。</param>
        /// <remarks>
        /// 本调用不会创建原值基线：没有 Track 过的属性只能标记为脏，RejectChanges
        /// 时不会产生写回项（凭空写回空串会破坏真实数据）。重复调用只更新最近值。
        /// </remarks>
        void MarkModified(const String& propertyName, const String& newValue = String())
        {
            TrackedProperty* record = properties.TryGetValue(propertyName);
            if (record == nullptr)
            {
                TrackedProperty created;
                created.HasOriginal = false;
                created.Modified = true;
                created.LastKnownValue = newValue;
                (void)properties.Insert(propertyName, std::move(created));
                return;
            }

            record->Modified = true;
            record->LastKnownValue = newValue;
        }

        /// <summary>判断单个属性是否处于已修改状态。</summary>
        /// <param name="propertyName">属性名；未跟踪的属性返回 false。</param>
        /// <returns>该属性存在且被 MarkModified 置脏时为 true。</returns>
        [[nodiscard]] bool IsModified(const String& propertyName) const
        {
            const TrackedProperty* record = properties.TryGetValue(propertyName);
            return record != nullptr && record->Modified;
        }

        /// <summary>判断是否存在任何未接受的修改。</summary>
        /// <returns>至少一个属性被置脏时为 true。</returns>
        [[nodiscard]] bool HasChanges() const noexcept
        {
            for (auto it = properties.Begin(); it != properties.End(); ++it)
            {
                if (it->Second.Modified)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>列出所有已修改的属性名。</summary>
        /// <returns>按字典序升序排列的新列表；没有修改时为空列表。</returns>
        /// <remarks>只返回属性名，不返回值；需要原值请配合 TryGetOriginal 逐个读取。</remarks>
        [[nodiscard]] Collections::List<String> ModifiedProperties() const
        {
            Collections::List<String> names;
            for (auto it = properties.Begin(); it != properties.End(); ++it)
            {
                if (it->Second.Modified)
                {
                    names.PushBack(it->First);
                }
            }
            names.Sort();
            return names;
        }

        /// <summary>读取属性最早记录的原值。</summary>
        /// <param name="propertyName">属性名。</param>
        /// <param name="out">输出：原值快照；成功时才写入。</param>
        /// <returns>属性存在且有原值基线时为 true；未跟踪或只有脏标记时为 false。</returns>
        [[nodiscard]] bool TryGetOriginal(const String& propertyName, String& out) const
        {
            const TrackedProperty* record = properties.TryGetValue(propertyName);
            if (record == nullptr || !record->HasOriginal)
            {
                return false;
            }
            out = record->Original;
            return true;
        }

        /// <summary>接受当前状态：清空全部脏标记。</summary>
        /// <remarks>
        /// 对已经有原值的属性，基线保持不变——回滚目标始终是 Track 记录的最早值，
        /// MarkModified 不移动基线。对只有脏标记、从未 Track 的属性，把它最近一次
        /// MarkModified 的值提升为原值，使后续 RejectChanges 有明确的写回目标。
        /// 接受后 HasChanges 为 false，ModifiedProperties 为空。
        /// </remarks>
        void AcceptChanges()
        {
            for (auto it = properties.Begin(); it != properties.End(); ++it)
            {
                TrackedProperty& record = it->Second;
                if (record.Modified && !record.HasOriginal)
                {
                    record.HasOriginal = true;
                    record.Original = record.LastKnownValue;
                }
                record.Modified = false;
            }
        }

        /// <summary>回滚：交出需要写回的原值，并清空脏标记。</summary>
        /// <returns>
        /// 按属性名升序排列的 (属性名, 原值) 列表；只包含既有脏标记又有原值的属性。
        /// 返回空列表表示没有可写回的项。
        /// </returns>
        /// <remarks>
        /// 本方法**不修改目标对象**，也不修改已记录的基线：调用方应遍历返回值，用
        /// 自己的属性访问器把原值写回。只有脏标记、没有原值的属性会被静默跳过
        /// （没有可写回的目标值），但其脏标记同样被清除。
        /// </remarks>
        Collections::List<Pair<String, String>> RejectChanges()
        {
            Collections::List<Pair<String, String>> originals;
            for (auto it = properties.Begin(); it != properties.End(); ++it)
            {
                TrackedProperty& record = it->Second;
                if (!record.Modified)
                {
                    continue;
                }
                if (record.HasOriginal)
                {
                    originals.PushBack(Pair<String, String>(it->First, record.Original));
                }
                record.Modified = false;
            }
            originals.Sort([](const Pair<String, String>& left, const Pair<String, String>& right)
            {
                return left.First < right.First;
            });
            return originals;
        }

        /// <summary>已跟踪的属性总数（含干净属性与无原值的属性）。</summary>
        /// <returns>跟踪表中的记录条数。</returns>
        [[nodiscard]] SizeType TrackedCount() const noexcept
        {
            return properties.Count();
        }

    private:
        /// <summary>单个属性的跟踪记录。</summary>
        struct TrackedProperty
        {
            /// <summary>是否存在原值基线；只有 MarkModified 过的属性为 false。</summary>
            bool HasOriginal = false;
            /// <summary>最早记录的基线值，回滚时写回的就是它。</summary>
            String Original;
            /// <summary>最近一次 Track 或 MarkModified 记录的值，仅用于无基线时的提升。</summary>
            String LastKnownValue;
            /// <summary>是否已被标记为修改。</summary>
            bool Modified = false;
        };

        /// <summary>被跟踪对象的弱引用；仅作关联标识，所有值操作都走本类的文本快照。</summary>
        [[maybe_unused]] ObservableModel* target = nullptr;
        /// <summary>属性名到跟踪记录的映射，迭代顺序不稳定，输出前按需排序。</summary>
        Collections::Dictionary<String, TrackedProperty> properties;
    };

    // ========================================================================
    //  ChangeSetEntry
    // ========================================================================
    /// <summary>一条属性变更记录：属性名与新旧值快照。</summary>
    struct ChangeSetEntry
    {
        /// <summary>发生变化的属性名。</summary>
        String PropertyName;
        /// <summary>变更前的值；空串表示未提供。</summary>
        String OldValue;
        /// <summary>变更后的值；空串表示未提供。</summary>
        String NewValue;
    };

    // ========================================================================
    //  ChangeSet
    // ========================================================================
    /// <summary>有序的变更集合，可序列化为 JSON 或批量回放为通知。</summary>
    /// <remarks>
    /// 集合按属性的首次出现顺序保存条目；同一属性再次 Add 时原地覆盖新旧值，
    /// 不新增条目，也不改变它原来的位置。
    /// </remarks>
    class ChangeSet final
    {
    public:
        /// <summary>加入一条变更；同一属性后者覆盖前者。</summary>
        /// <param name="entry">要记录的变更条目，按值复制。</param>
        /// <remarks>覆盖只更新 OldValue 与 NewValue，位置保持首次加入时的顺序。</remarks>
        void Add(const ChangeSetEntry& entry)
        {
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                if (entries[i].PropertyName == entry.PropertyName)
                {
                    entries[i].OldValue = entry.OldValue;
                    entries[i].NewValue = entry.NewValue;
                    return;
                }
            }
            entries.PushBack(entry);
        }

        /// <summary>变更条目数量（按属性去重后）。</summary>
        /// <returns>当前集合中的条目数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries.Count();
        }

        /// <summary>取全部条目的副本。</summary>
        /// <returns>按首次加入顺序排列的新列表；修改返回值不影响集合本身。</returns>
        [[nodiscard]] Collections::List<ChangeSetEntry> Entries() const
        {
            return entries;
        }

        /// <summary>序列化为紧凑 JSON 数组。</summary>
        /// <returns>
        /// 形如 <c>[{"property":"A","old":"1","new":"2"}]</c> 的文本；空集合为 <c>[]</c>。
        /// 字符串按 JSON 规则转义：双引号、反斜杠、制表/回车/换行等控制字符都会被替换，
        /// 其余小于 0x20 的字符写成 <c>\u00XX</c>。
        /// </returns>
        /// <remarks>固定使用小写十六进制；不做换行与缩进，便于直接嵌入日志行。</remarks>
        [[nodiscard]] String ToJson() const
        {
            StringBuilder builder;
            builder.Append('[');
            const SizeType entriesCount = entries.Count();
            for (SizeType i = 0; i < entriesCount; ++i)
            {
                if (i != 0)
                {
                    builder.Append(',');
                }
                builder.Append("{\"property\":");
                AppendJsonString(builder, entries[i].PropertyName);
                builder.Append(",\"old\":");
                AppendJsonString(builder, entries[i].OldValue);
                builder.Append(",\"new\":");
                AppendJsonString(builder, entries[i].NewValue);
                builder.Append('}');
            }
            builder.Append(']');
            return builder.ToStringMove();
        }

        /// <summary>把集合中的条目依次回放为属性变更通知。</summary>
        /// <param name="target">接收通知的对象；本方法只调用 RaisePropertyChanged，不写属性。</param>
        /// <remarks>
        /// 每条记录用 OldValue 与 NewValue 原样触发通知，因此目标对象上的订阅者会收到
        /// 与原始变化一致的快照；目标处于挂起状态时，这些通知同样按挂起规则被丢弃。
        /// 本方法不校验条目与目标属性是否匹配，属性名按字符串透传。
        /// </remarks>
        void ApplyTo(ObservableModel& target) const
        {
            const SizeType entriesCount = entries.Count();
            for (SizeType i = 0; i < entriesCount; ++i)
            {
                target.RaisePropertyChanged(entries[i].PropertyName,
                                            entries[i].OldValue,
                                            entries[i].NewValue);
            }
        }

        /// <summary>清空集合，保留已分配的容量。</summary>
        void Clear() noexcept
        {
            entries.Clear();
        }

    private:
        /// <summary>按 JSON 字符串规则追加一个带引号的转义文本。</summary>
        /// <param name="builder">输出目标。</param>
        /// <param name="value">待转义的原文，按字节逐个处理。</param>
        static void AppendJsonString(StringBuilder& builder, const String& value)
        {
            static const char HexDigits[] = "0123456789abcdef";
            builder.Append('"');
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const char character = value[i];
                switch (character)
                {
                case '"':
                    builder.Append("\\\"");
                    break;
                case '\\':
                    builder.Append("\\\\");
                    break;
                case '\b':
                    builder.Append("\\b");
                    break;
                case '\f':
                    builder.Append("\\f");
                    break;
                case '\n':
                    builder.Append("\\n");
                    break;
                case '\r':
                    builder.Append("\\r");
                    break;
                case '\t':
                    builder.Append("\\t");
                    break;
                default:
                    if (static_cast<unsigned char>(character) < 0x20)
                    {
                        const unsigned char code = static_cast<unsigned char>(character);
                        builder.Append("\\u00");
                        builder.Append(HexDigits[(code >> 4) & 0x0F]);
                        builder.Append(HexDigits[code & 0x0F]);
                    }
                    else
                    {
                        builder.Append(character);
                    }
                    break;
                }
            }
            builder.Append('"');
        }

        /// <summary>集合条目；按属性名线性查找，条目数通常很小。</summary>
        Collections::List<ChangeSetEntry> entries;
    };

    // ========================================================================
    //  PropertyPath
    // ========================================================================
    /// <summary>点分属性路径工具：解析、父路径、叶子名与祖先判定。</summary>
    /// <remarks>
    /// 路径由点分隔的段组成，例如 <c>A.B.C</c>。每段必须以 ASCII 字母或下划线
    /// 开头，后续只能是字母、数字或下划线；空串、空段、首尾点以及包含其他字符
    /// 的路径都视为非法。所有方法都是静态且不抛异常，非法输入以 false 或空串报告。
    /// </remarks>
    class PropertyPath final
    {
    public:
        /// <summary>把路径拆成段。</summary>
        /// <param name="path">待解析路径，如 <c>A.B.C</c>。</param>
        /// <param name="segments">输出：成功时填入各段，失败时被清空。</param>
        /// <returns>路径非空且每段都合法时为 true。</returns>
        /// <remarks>
        /// 解析成功时 <paramref name="segments"/> 的内容整体替换（不追加）；
        /// 失败时它保持为空列表，调用方可以安全地复用同一个列表反复解析。
        /// </remarks>
        [[nodiscard]] static bool TryParse(const String& path, Collections::List<String>& segments)
        {
            segments.Clear();
            segments.Reserve(path.Length());
            if (path.IsEmpty())
            {
                return false;
            }

            Collections::List<String> parsed;
            SizeType start = 0;
            while (true)
            {
                const SizeType dot = path.IndexOf('.', start);
                const SizeType end = (dot == InvalidIndex) ? path.Length() : dot;
                if (end == start)
                {
                    return false;   // 空段：前导点、连续点或尾随点
                }
                if (!IsStartCharacter(path[start]))
                {
                    return false;
                }
                for (SizeType i = start + 1; i < end; ++i)
                {
                    if (!IsPartCharacter(path[i]))
                    {
                        return false;
                    }
                }
                parsed.PushBack(path.SubString(start, end - start));
                if (dot == InvalidIndex)
                {
                    break;
                }
                start = dot + 1;
            }

            segments = std::move(parsed);
            return true;
        }

        /// <summary>取父路径。</summary>
        /// <param name="path">属性路径。</param>
        /// <returns>
        /// 去掉最后一段后的路径，如 <c>A.B.C</c> 得到 <c>A.B</c>；
        /// 单段路径（没有父级）或非法路径返回空串。
        /// </returns>
        [[nodiscard]] static String Parent(const String& path)
        {
            Collections::List<String> segments;
            if (!TryParse(path, segments) || segments.Count() < 2)
            {
                return String();
            }

            StringBuilder builder;
            for (SizeType i = 0; i + 1 < segments.Count(); ++i)
            {
                if (i != 0)
                {
                    builder.Append('.');
                }
                builder.Append(segments[i]);
            }
            return builder.ToStringMove();
        }

        /// <summary>取最后一段（叶子名）。</summary>
        /// <param name="path">属性路径。</param>
        /// <returns>最后一段，如 <c>A.B.C</c> 得到 <c>C</c>；非法路径返回空串。</returns>
        [[nodiscard]] static String Leaf(const String& path)
        {
            Collections::List<String> segments;
            if (!TryParse(path, segments))
            {
                return String();
            }
            return segments[segments.Count() - 1];
        }

        /// <summary>判断路径是否位于另一路径之下。</summary>
        /// <param name="path">待判定的路径。</param>
        /// <param name="ancestor">候选祖先路径；空串表示根，任何合法路径都是它的后代。</param>
        /// <returns>
        /// path 合法、ancestor 为空或合法，且 path 的段数严格多于 ancestor、
        /// 前缀逐段相等时为 true；两者相同不算后代关系。
        /// </returns>
        /// <remarks>
        /// 按段比较而不是字符串前缀，因此 <c>A.BC</c> 不是 <c>A.B</c> 的后代。
        /// </remarks>
        [[nodiscard]] static bool IsDescendantOf(const String& path, const String& ancestor)
        {
            Collections::List<String> descendantSegments;
            if (!TryParse(path, descendantSegments))
            {
                return false;
            }
            if (ancestor.IsEmpty())
            {
                return true;
            }

            Collections::List<String> ancestorSegments;
            if (!TryParse(ancestor, ancestorSegments))
            {
                return false;
            }
            if (descendantSegments.Count() <= ancestorSegments.Count())
            {
                return false;
            }
            for (SizeType i = 0; i < ancestorSegments.Count(); ++i)
            {
                if (descendantSegments[i] != ancestorSegments[i])
                {
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>段首字符是否合法（ASCII 字母或下划线）。</summary>
        [[nodiscard]] static bool IsStartCharacter(char character) noexcept
        {
            return (character >= 'A' && character <= 'Z') ||
                   (character >= 'a' && character <= 'z') ||
                   character == '_';
        }

        /// <summary>段内字符是否合法（段首字符再加十进制数字）。</summary>
        [[nodiscard]] static bool IsPartCharacter(char character) noexcept
        {
            return IsStartCharacter(character) || (character >= '0' && character <= '9');
        }
    };
}  // namespace ASL::ComponentModel
