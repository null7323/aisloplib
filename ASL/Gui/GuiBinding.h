#pragma once

// ============================================================================
//  ASL/Gui/GuiBinding.h
//  GUI 数据绑定与辅助层（WPF 概念的软件渲染对应物）
//
//    * BindingMode / ObservableValue —— 可观察值与传播方向
//    * Binding / BindingGroup        —— 单条绑定与批量管理，带回环保护
//    * RelayCommand                  —— 带 CanExecute 闸口的命令
//    * DataTemplate / DataTemplateSelector —— 按字符串键创建元素并托管其生命周期
//    * FocusNavigator                —— 不侵入 UiElement 的 Tab 顺序焦点导航
//    * AccessibilityNode / AccessibilityTree —— 从元素树生成可访问性节点并命中测试
//
//  与 WPF 的对应关系：ObservableValue≈ObservableObject<T>、Binding≈Binding、
//  RelayCommand≈ICommand、DataTemplate≈DataTemplate、FocusNavigator≈KeyboardNavigation、
//  AccessibilityTree≈UIAutomation 树。差异：本层不依赖 CLR 反射与 RTTI，
//  类型识别一律走 UiElement::AsXxx() 虚函数，转换失败返回 nullptr 而非抛异常。
// ============================================================================

// 与 GuiControls.h 相同的双向包含守卫。ASL_GUI_BASE_H 由 Gui.h 在展开正文前
// 定义；若本头被反向包含进包含链，条件为假就跳过重复包含，避免 Gui.h 正文
// 二次展开。正文另由 ASL_GUI_BINDING_BODY 守护，使"本头作为主文件编译"时
// 即便被再次包含也不会重复定义类与枚举。
#ifndef ASL_GUI_BASE_H
    #include "Gui.h"
#endif

#ifndef ASL_GUI_BINDING_BODY
#define ASL_GUI_BINDING_BODY 1

namespace ASL::Gui
{
    // ========================================================================
    //  BindingMode —— 绑定传播方向
    // ========================================================================

    /// <summary>决定可观察值变化时绑定向哪个方向搬运数据。</summary>
    enum class BindingMode : UInt8
    {
        /// <summary>只在建立绑定时同步一次，之后两端变化均不再传播。</summary>
        OneTime,
        /// <summary>源变化时写入目标；目标变化不回写源。</summary>
        OneWay,
        /// <summary>目标变化时写入源；源变化不写入目标。</summary>
        OneWayToSource,
        /// <summary>任一端变化都写入另一端，由绑定内部的重入标志阻断回环。</summary>
        TwoWay
    };

    // ========================================================================
    //  ObservableValue —— 可观察值
    // ========================================================================

    /// <summary>
    /// 持有单个值并在值真正改变时通知订阅者。类型 <c>T</c> 必须支持
    /// <c>operator==</c> 用于同值判定；比较相等时 Set 不写值也不通知。
    /// </summary>
    template <typename T>
    class ObservableValue final
    {
    public:
        /// <summary>构造默认值。</summary>
        ObservableValue() = default;
        /// <summary>析构通知（绑定据此避免在对象销毁后退订）。</summary>
        virtual ~ObservableValue() { (void)Destroying.Invoke(); }
        /// <summary>析构通知，先于成员销毁触发。</summary>
        DelegateList<void()> Destroying;

        /// <summary>以初值构造。</summary>
        /// <param name="initial">初值，按值拷贝保存。</param>
        explicit ObservableValue(const T& initial)
            : value(initial)
        {}

        /// <summary>
        /// 赋值并（在值变化时）按注册顺序调用全部变更回调。同值赋值直接返回，
        /// 不调用回调；回调内再次修改本对象属于调用方契约，需自行避免无限递归。
        /// </summary>
        /// <param name="newValue">要写入的值。</param>
        void Set(const T& newValue)
        {
            if (value == newValue)
            {
                return;
            }
            value = newValue;
            for (SizeType index = 0; index < handlers.Count(); ++index)
            {
                if (handlers[index].Handler != nullptr)
                {
                    handlers[index].Handler(*this);
                }
            }
        }

        /// <summary>读取当前值，返回常量引用以避免不必要拷贝。</summary>
        /// <returns>当前保存的值。</returns>
        [[nodiscard]] const T& Get() const noexcept
        {
            return value;
        }

        /// <summary>追加一个变更回调；同一回调可注册多次，按注册顺序触发。</summary>
        /// <param name="handler">回调，接收被修改的 ObservableValue 引用。</param>
        void AddChangedHandler(const Delegate<void(ObservableValue<T>&)>& handler)
        {
            handlers.PushBack(ChangedHandler(nullptr, handler));
        }

        /// <summary>清空所有变更回调，断开全部订阅。</summary>
        void ClearChangedHandlers() noexcept
        {
            handlers.Clear();
        }

        /// <summary>
        /// 绑定专用注册：把回调与所有者指针一起保存，便于 Stop 时精确移除
        /// 归属该所有者的条目而不影响同一值上的其他绑定。
        /// </summary>
        /// <param name="owner">所有者标识，通常取 Binding 的 this。</param>
        /// <param name="handler">变更回调。</param>
        void AddOwnedHandler(const void* owner, const Delegate<void(ObservableValue<T>&)>& handler)
        {
            handlers.PushBack(ChangedHandler(owner, handler));
        }

        /// <summary>移除指定所有者注册的全部回调。</summary>
        /// <param name="owner">注册时传入的所有者标识。</param>
        void RemoveOwnedHandlers(const void* owner) noexcept
        {
            for (SizeType index = handlers.Count(); index > 0; --index)
            {
                if (handlers[index - 1].Owner == owner)
                {
                    handlers.RemoveAt(static_cast<Int32>(index - 1));
                }
            }
        }

        /// <summary>当前注册的变更回调数量。</summary>
        /// <returns>回调条目数。</returns>
        [[nodiscard]] SizeType HandlerCount() const noexcept
        {
            return handlers.Count();
        }

        /// <summary>构造 <c>ObservableValue</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ObservableValue&amp;</c>。</param>
        ObservableValue(const ObservableValue&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ObservableValue&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ObservableValue& operator=(const ObservableValue&) = delete;

    private:
        /// <summary>一条回调记录，Owner 为 nullptr 表示普通订阅。</summary>
        struct ChangedHandler
        {
            /// <summary>标识绑定所有者，供按所有者退订。</summary>
            const void* Owner;
            /// <summary>值变化时调用。</summary>
            Delegate<void(ObservableValue<T>&)> Handler;

            /// <summary>由所有者与回调构造记录。</summary>
            /// <param name="owner">所有者标识。</param>
            /// <param name="handler">变更回调。</param>
            ChangedHandler(const void* owner, const Delegate<void(ObservableValue<T>&)>& handler)
                : Owner(owner)
                , Handler(handler)
            {}
        };

        /// <summary>保存的值。</summary>
        T value{};
        /// <summary>按注册顺序保存的回调。</summary>
        Collections::List<ChangedHandler> handlers;
    };

    // ========================================================================
    //  IBinding —— 绑定的非模板接口，供 BindingGroup 统一持有
    // ========================================================================

    /// <summary>绑定的类型无关接口，只暴露同步、退订与统计三个操作。</summary>
    class IBinding
    {
    public:
        /// <summary>虚析构：BindingGroup 通过本接口释放具体绑定。</summary>
        virtual ~IBinding() = default;

        /// <summary>按绑定模式立即搬运一次数据。</summary>
        virtual void Sync() = 0;

        /// <summary>断开两端订阅，之后变化不再传播。</summary>
        virtual void Stop() = 0;

        /// <summary>统计本绑定向接收端发起的写入次数。</summary>
        /// <returns>累计写入次数。</returns>
        [[nodiscard]] virtual UInt64 UpdateCount() const noexcept = 0;
    };

    // ========================================================================
    //  Binding —— 单向/双向绑定
    // ========================================================================

    /// <summary>
    /// 在两个 ObservableValue 之间按 BindingMode 搬运数据。构造时订阅相关端，
    /// 默认立即 Sync 一次。转换回调为空时按同类型直接赋值处理，因此省略转换
    /// 要求 <c>TSource</c> 与 <c>TTarget</c> 可静态转换（典型情形是二者相同）。
    /// 传播期间置重入标志，任何由写入引发的回调都不会再次触发传播，从而打断
    /// 双向绑定回环。本类不可拷贝或移动，因为回调捕获了 this。
    /// </summary>
    template <typename TSource, typename TTarget>
    class Binding final : public IBinding
    {
    public:
        /// <summary>源到目标的转换回调签名。</summary>
        using ForwardConverter = Delegate<TTarget(const TSource&)>;
        /// <summary>目标到源的转换回调签名。</summary>
        using BackwardConverter = Delegate<TSource(const TTarget&)>;

        /// <summary>
        /// 建立绑定。传入的转换回调可以省略：为空时采用静态转换的恒等实现。
        /// </summary>
        /// <param name="source">源值（弱引用；析构早于绑定时会自动退订）。</param>
        /// <param name="target">目标值（弱引用；析构早于绑定时会自动退订）。</param>
        /// <param name="mode">传播方向。</param>
        /// <param name="forward">源到目标转换；为空时按静态转换处理。</param>
        /// <param name="backward">目标到源转换；为空时按静态转换处理。</param>
        /// <param name="immediate">为 true 时在构造末尾调用 Sync。</param>
        Binding(ObservableValue<TSource>& source,
                ObservableValue<TTarget>& target,
                BindingMode mode,
                const ForwardConverter& forward = nullptr,
                const BackwardConverter& backward = nullptr,
                bool immediate = true)
            : source(source)
            , target(target)
            , mode(mode)
            , forward(forward)
            , backward(backward)
        {
            if (this->forward == nullptr)
            {
                this->forward = [](const TSource& input) -> TTarget
                {
                    return static_cast<TTarget>(input);
                };
            }
            if (this->backward == nullptr)
            {
                this->backward = [](const TTarget& input) -> TSource
                {
                    return static_cast<TSource>(input);
                };
            }

            if (mode == BindingMode::OneWay || mode == BindingMode::TwoWay)
            {
                source.AddOwnedHandler(this, [this](ObservableValue<TSource>&)
                {
                    OnSourceChanged();
                });
                sourceDestroyToken = source.Destroying.Add(
                    [this] { sourceAlive = false; });
            }
            if (mode == BindingMode::OneWayToSource || mode == BindingMode::TwoWay)
            {
                target.AddOwnedHandler(this, [this](ObservableValue<TTarget>&)
                {
                    OnTargetChanged();
                });
                targetDestroyToken = target.Destroying.Add(
                    [this] { targetAlive = false; });
            }

            if (immediate)
            {
                Sync();
            }
        }

        /// <summary>析构时自动退订，避免悬垂回调写进已销毁的 ObservableValue。</summary>
        ~Binding() override
        {
            Stop();
        }

        /// <summary>构造 <c>Binding</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Binding&amp;</c>。</param>
        Binding(const Binding&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Binding&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Binding& operator=(const Binding&) = delete;
        /// <summary>构造 <c>Binding</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>Binding&amp;&amp;</c>。</param>
        Binding(Binding&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Binding&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Binding& operator=(Binding&&) = delete;

        /// <summary>
        /// 按模式搬运一次：OneTime/OneWay/TwoWay 写目标，OneWayToSource 写源。
        /// 写入同样经过重入保护，因此不会引发反向回调链。
        /// </summary>
        void Sync() override
        {
            if (stopped)
            {
                return;
            }
            if (mode == BindingMode::OneWayToSource)
            {
                PropagateBackward();
            }
            else
            {
                PropagateForward();
            }
        }

        /// <summary>
        /// 从两端移除本绑定的回调。可重复调用；Stop 后 Sync 不再产生写入。
        /// </summary>
        void Stop() override
        {
            if (stopped)
            {
                return;
            }
            stopped = true;
            if (sourceAlive)
            {
                source.RemoveOwnedHandlers(this);
                (void)source.Destroying.Remove(sourceDestroyToken);
            }
            if (targetAlive)
            {
                target.RemoveOwnedHandlers(this);
                (void)target.Destroying.Remove(targetDestroyToken);
            }
        }

        /// <summary>累计向接收端发起的写入次数；同值写入也计入。</summary>
        /// <returns>写入次数。</returns>
        [[nodiscard]] UInt64 UpdateCount() const noexcept override
        {
            return updateCount;
        }

        /// <summary>本绑定是否已退订。</summary>
        /// <returns>已调用 Stop 时返回 true。</returns>
        [[nodiscard]] bool IsStopped() const noexcept
        {
            return stopped;
        }

    private:
        /// <summary>源变化时被调用，受重入标志与模式共同约束。</summary>
        void OnSourceChanged()
        {
            if (stopped || propagating)
            {
                return;
            }
            PropagateForward();
        }

        /// <summary>目标变化时被调用，受重入标志与模式共同约束。</summary>
        void OnTargetChanged()
        {
            if (stopped || propagating)
            {
                return;
            }
            PropagateBackward();
        }

        /// <summary>把源值经正向转换写入目标。</summary>
        void PropagateForward()
        {
            propagating = true;
            TTarget converted = forward(source.Get());
            ++updateCount;
            target.Set(converted);
            propagating = false;
        }

        /// <summary>把目标值经反向转换写入源。</summary>
        void PropagateBackward()
        {
            propagating = true;
            TSource converted = backward(target.Get());
            ++updateCount;
            source.Set(converted);
            propagating = false;
        }

        /// <summary>源值（弱引用）。</summary>
        ObservableValue<TSource>& source;
        /// <summary>目标值（弱引用）。</summary>
        ObservableValue<TTarget>& target;
        /// <summary>传播方向。</summary>
        BindingMode mode;
        /// <summary>正向转换。</summary>
        ForwardConverter forward;
        /// <summary>反向转换。</summary>
        BackwardConverter backward;
        /// <summary>重入保护：为 true 时忽略所有变化回调。</summary>
        bool propagating = false;
        /// <summary>是否已退订。</summary>
        bool stopped = false;
        /// <summary>累计写入次数。</summary>
        UInt64 updateCount = 0;
        bool sourceAlive = true;
        bool targetAlive = true;
        DelegateList<void()>::Token sourceDestroyToken{};
        DelegateList<void()>::Token targetDestroyToken{};
    };

    // ========================================================================
    //  BindingGroup —— 批量绑定管理
    // ========================================================================

    /// <summary>把 ObservableValue 与控件属性连接，并管理双向同步与退订。</summary>
    template <typename T>
    class ControlBinding final : public IBinding
    {
    public:
        /// <summary>别名 <c>ReadTarget</c>：等价于声明中的目标类型。</summary>
        using ReadTarget = Delegate<T()>;
        /// <summary>别名 <c>WriteTarget</c>：等价于声明中的目标类型。</summary>
        using WriteTarget = Delegate<void(const T&)>;
        /// <summary>别名 <c>SubscribeTarget</c>：等价于声明中的目标类型。</summary>
        using SubscribeTarget = Delegate<UInt64(const Delegate<void()>&)>;
        /// <summary>别名 <c>UnsubscribeTarget</c>：等价于声明中的目标类型。</summary>
        using UnsubscribeTarget = Delegate<void(UInt64)>;

        /// <summary>构造 <c>ControlBinding</c>：按参数初始化实例。</summary>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="mode">输入参数 <c>mode</c>。</param>
        /// <param name="readTarget">输入参数 <c>readTarget</c>。</param>
        /// <param name="writeTarget">输入参数 <c>writeTarget</c>。</param>
        /// <param name="subscribeTarget">输入参数 <c>subscribeTarget</c>。</param>
        /// <param name="unsubscribeTarget">输入参数 <c>unsubscribeTarget</c>。</param>
        /// <param name="targetDestroying">输入参数 <c>targetDestroying</c>。</param>
        ControlBinding(ObservableValue<T>& source, BindingMode mode,
                       const ReadTarget& readTarget, const WriteTarget& writeTarget,
                       const SubscribeTarget& subscribeTarget = nullptr,
                       const UnsubscribeTarget& unsubscribeTarget = nullptr,
                       DelegateList<void()>* targetDestroying = nullptr)
            : source(source), mode(mode), readTarget(readTarget), writeTarget(writeTarget),
              unsubscribeTarget(unsubscribeTarget)
        {
            if (targetDestroying != nullptr)
            {
                targetDestroyToken = targetDestroying->Add([this] { targetAlive = false; });
                targetNotify = targetDestroying;
            }
            sourceDestroyToken = source.Destroying.Add([this] { sourceAlive = false; });
            try
            {
                if (mode == BindingMode::OneWay || mode == BindingMode::TwoWay)
                {
                    source.AddOwnedHandler(this, [this](ObservableValue<T>&) { OnSourceChanged(); });
                }
                if ((mode == BindingMode::OneWayToSource || mode == BindingMode::TwoWay) &&
                    subscribeTarget != nullptr)
                {
                    targetToken = subscribeTarget([this]() { OnTargetChanged(); });
                }
                Sync();
            }
            catch (...)
            {
                source.RemoveOwnedHandlers(this);
                if (targetToken != 0 && unsubscribeTarget != nullptr)
                {
                    unsubscribeTarget(targetToken);
                    targetToken = 0;
                }
                throw;
            }
        }
        /// <summary>函数 <c>~ControlBinding</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~ControlBinding() override { Stop(); }
        /// <summary>构造 <c>ControlBinding</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ControlBinding&amp;</c>。</param>
        ControlBinding(const ControlBinding&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ControlBinding&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ControlBinding& operator=(const ControlBinding&) = delete;

        /// <summary>函数 <c>Sync</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Sync() override
        {
            if (stopped || propagating) { return; }
            if (mode == BindingMode::OneWayToSource) { PropagateBackward(); }
            else { PropagateForward(); }
        }

        /// <summary>函数 <c>Stop</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Stop() override
        {
            if (stopped) { return; }
            stopped = true;
            if (sourceAlive)
            {
                source.RemoveOwnedHandlers(this);
                (void)source.Destroying.Remove(sourceDestroyToken);
            }
            if (targetAlive)
            {
                if (targetToken != 0 && unsubscribeTarget != nullptr)
                {
                    unsubscribeTarget(targetToken);
                    targetToken = 0;
                }
                if (targetNotify != nullptr)
                {
                    (void)targetNotify->Remove(targetDestroyToken);
                }
            }
        }

        /// <summary>函数 <c>UpdateCount</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UInt64 UpdateCount() const noexcept override { return updateCount; }

        // ---- 输入校验（对应 WPF ValidationRule / Validation.HasError） ----

        /// <summary>校验器签名：返回 false 并通过 message 输出失败原因。</summary>
        using Validator = Delegate<bool(const T&, String&)>;

        /// <summary>设置校验器；为空表示不校验。</summary>
        /// <param name="value">校验器。</param>
        void SetValidator(const Validator& value) { validator = value; }

        /// <summary>是否处于校验失败状态。</summary>
        [[nodiscard]] bool HasError() const noexcept { return hasError; }

        /// <summary>最近一次校验失败的消息；无错误时为空串。</summary>
        [[nodiscard]] const String& ErrorMessage() const noexcept { return errorMessage; }

        /// <summary>校验失败/恢复时触发（参数为本绑定）。</summary>
        Delegate<void(ControlBinding&)> ValidationErrorChanged;

        /// <summary>对当前目标值执行一次校验（不写回源）。</summary>
        /// <returns>通过返回 true。</returns>
        bool ValidateTarget()
        {
            if (validator == nullptr || readTarget == nullptr)
            {
                ClearError();
                return true;
            }
            String message;
            if (validator(readTarget(), message))
            {
                ClearError();
                return true;
            }
            SetError(message);
            return false;
        }

    private:
        void OnSourceChanged()
        {
            if (!stopped && !propagating && mode != BindingMode::OneWayToSource)
            {
                PropagateForward();
            }
        }

        void OnTargetChanged()
        {
            if (!stopped && !propagating && mode == BindingMode::TwoWay)
            {
                PropagateBackward();
            }
            else if (!stopped && !propagating && mode == BindingMode::OneWayToSource)
            {
                PropagateBackward();
            }
        }
        /// <summary>类型 <c>PropagationGuard</c>：职责与用法见下列公开成员。</summary>
        struct PropagationGuard
        {
            /// <summary>函数 <c>PropagationGuard</c>：按参数完成对应操作。</summary>
            /// <param name="value">输入参数 <c>value</c>。</param>
            /// <returns>操作结果。</returns>
            explicit PropagationGuard(bool& value) noexcept : flag(value) { flag = true; }
            /// <summary>函数 <c>~PropagationGuard</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            ~PropagationGuard() { flag = false; }
            /// <summary>字段 <c>flag</c>：保存所属类型的状态。</summary>
            bool& flag;
        };

        void PropagateForward()
        {
            PropagationGuard guard(propagating);
            ++updateCount;
            writeTarget(source.Get());
        }

        void PropagateBackward()
        {
            if (readTarget == nullptr) { return; }
            PropagationGuard guard(propagating);
            const T value = readTarget();
            if (validator != nullptr)
            {
                String message;
                if (!validator(value, message))
                {
                    SetError(message);
                    return;
                }
            }
            ClearError();
            ++updateCount;
            source.Set(value);
        }

        /// <summary>进入/更新错误态，仅在变化时通知。</summary>
        void SetError(const String& message)
        {
            const String normalized = message.IsEmpty() ? String("Invalid value") : message;
            if (hasError && errorMessage == normalized) { return; }
            hasError = true;
            errorMessage = normalized;
            if (ValidationErrorChanged != nullptr) { ValidationErrorChanged(*this); }
        }

        /// <summary>清除错误态，仅在确实有错误时通知。</summary>
        void ClearError()
        {
            if (!hasError && errorMessage.IsEmpty()) { return; }
            hasError = false;
            errorMessage.Clear();
            if (ValidationErrorChanged != nullptr) { ValidationErrorChanged(*this); }
        }

        ObservableValue<T>& source;
        BindingMode mode;
        ReadTarget readTarget;
        WriteTarget writeTarget;
        UnsubscribeTarget unsubscribeTarget;
        UInt64 targetToken = 0;
        UInt64 updateCount = 0;
        bool propagating = false;
        bool stopped = false;
        DelegateList<void()>* targetNotify = nullptr;
        DelegateList<void()>::Token sourceDestroyToken{};
        DelegateList<void()>::Token targetDestroyToken{};
        bool sourceAlive = true;
        bool targetAlive = true;
        Validator validator;
        bool hasError = false;
        String errorMessage;
    };

    class RelayCommand;

    /// <summary>
    /// 管理 ViewModel 与控件之间的一组绑定。析构或 Clear 会先退订所有事件，
    /// 因此源属性与控件必须比绑定组活得久；适合与视图同寿命使用。
    /// </summary>
    class BindingGroup final
    {
    public:
        /// <summary>构造空组。</summary>
        BindingGroup() = default;

        /// <summary>析构时退订并释放全部绑定。</summary>
        ~BindingGroup()
        {
            Stop();
        }

        /// <summary>函数 <c>BindingGroup</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const BindingGroup&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        BindingGroup(const BindingGroup&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const BindingGroup&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        BindingGroup& operator=(const BindingGroup&) = delete;
        /// <summary>函数 <c>BindingGroup</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>BindingGroup&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        BindingGroup(BindingGroup&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>BindingGroup&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        BindingGroup& operator=(BindingGroup&&) = delete;

        /// <summary>接管一条绑定的所有权。</summary>
        /// <param name="binding">绑定指针；为空时忽略。</param>
        void Add(IBinding* binding)
        {
            if (binding == nullptr)
            {
                return;
            }
            bindings.PushBack(Memory::UniquePointer<IBinding>(binding));
        }

        /// <summary>把字符串属性单向绑定到文本块。</summary>
        void BindText(ObservableValue<String>& source, TextBlock& target)
        {
            Add(new ControlBinding<String>(source, BindingMode::OneWay, nullptr,
                [&target](const String& value) { target.SetText(value); },
                nullptr, nullptr, &target.Destroying));
        }

        /// <summary>把字符串属性单向绑定到按钮文本。</summary>
        void BindText(ObservableValue<String>& source, Button& target)
        {
            Add(new ControlBinding<String>(source, BindingMode::OneWay, nullptr,
                [&target](const String& value) { target.SetText(value); },
                nullptr, nullptr, &target.Destroying));
        }

        /// <summary>把字符串属性绑定到 TextBox；默认 TwoWay，匹配 WPF 的文本编辑体验。</summary>
        void BindText(ObservableValue<String>& source, TextBox& target,
                      BindingMode mode = BindingMode::TwoWay)
        {
            Add(new ControlBinding<String>(source, mode,
                [&target]() { return target.Text; },
                [&target](const String& value) { target.SetText(value); },
                [&target](const Delegate<void()>& changed)
                {
                    return target.AddTextChangedHandler([changed](TextBox&) { changed(); });
                },
                [&target](UInt64 token) { (void)target.RemoveTextChangedHandler(token); },
                &target.Destroying));
        }

        /// <summary>把字符串属性双向绑定到 TextBox，并在写入源前校验；失败时不写回并给文本框标红。</summary>
        /// <param name="source">源属性。</param>
        /// <param name="target">文本框。</param>
        /// <param name="validator">校验器（返回 false 并填消息即失败）。</param>
        /// <param name="mode">绑定模式；默认 TwoWay。</param>
        void BindTextWithValidation(ObservableValue<String>& source, TextBox& target,
                                    const ControlBinding<String>::Validator& validator,
                                    BindingMode mode = BindingMode::TwoWay)
        {
            auto* binding = new ControlBinding<String>(source, mode,
                [&target]() { return target.Text; },
                [&target](const String& value) { target.SetText(value); },
                [&target](const Delegate<void()>& changed)
                {
                    return target.AddTextChangedHandler([changed](TextBox&) { changed(); });
                },
                [&target](UInt64 token) { (void)target.RemoveTextChangedHandler(token); });
            binding->SetValidator(validator);
            binding->ValidationErrorChanged = [&target](ControlBinding<String>& bound)
            {
                target.SetValidationError(bound.HasError(), bound.ErrorMessage());
            };
            Add(binding);
        }

        /// <summary>把布尔属性双向绑定到 CheckBox。</summary>
        void BindIsChecked(ObservableValue<bool>& source, CheckBox& target,
                           BindingMode mode = BindingMode::TwoWay)
        {
            Add(new ControlBinding<bool>(source, mode,
                [&target]() { return target.IsChecked; },
                [&target](const bool& value) { target.SetIsChecked(value); },
                [&target](const Delegate<void()>& changed)
                {
                    return target.AddCheckedHandler(
                        [changed](CheckBox&, bool) { changed(); });
                },
                [&target](UInt64 token) { (void)target.RemoveCheckedHandler(token); }));
        }

        /// <summary>将字符串值单向绑定到 TextBlock。</summary>
        void Bind(ObservableValue<String>& source, TextBlock& target) { BindText(source, target); }
        /// <summary>将字符串值单向绑定到 Button 文本。</summary>
        void Bind(ObservableValue<String>& source, Button& target) { BindText(source, target); }
        /// <summary>将字符串值绑定到 TextBox；默认双向传播。</summary>
        void Bind(ObservableValue<String>& source, TextBox& target,
                  BindingMode mode = BindingMode::TwoWay) { BindText(source, target, mode); }
        /// <summary>将布尔值绑定到 CheckBox；默认双向传播。</summary>
        void Bind(ObservableValue<bool>& source, CheckBox& target,
                  BindingMode mode = BindingMode::TwoWay) { BindIsChecked(source, target, mode); }

        /// <summary>把 RelayCommand 绑定到按钮的 Click 与 IsEnabled。</summary>
        void BindCommand(Button& target, RelayCommand& command);

        /// <summary>对所有绑定依次调用 Sync。</summary>
        void Sync()
        {
            for (SizeType index = 0; index < bindings.Count(); ++index)
            {
                if (bindings[index] != nullptr)
                {
                    bindings[index]->Sync();
                }
            }
        }

        /// <summary>对所有绑定依次调用 Stop，随后仍保留所有权直到 Clear 或析构。</summary>
        void Stop()
        {
            for (SizeType index = 0; index < bindings.Count(); ++index)
            {
                if (bindings[index] != nullptr)
                {
                    bindings[index]->Stop();
                }
            }
        }

        /// <summary>释放全部绑定（先 Stop），组内元素数归零。</summary>
        void Clear() noexcept
        {
            bindings.Clear();
        }

        /// <summary>组内绑定数量。</summary>
        /// <returns>当前拥有的绑定条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return bindings.Count();
        }

        /// <summary>汇总各绑定的写入次数。</summary>
        /// <returns>组内所有绑定 UpdateCount 之和。</returns>
        [[nodiscard]] UInt64 TotalUpdateCount() const noexcept
        {
            UInt64 total = 0;
            const SizeType bindingsCount = bindings.Count();
            for (SizeType index = 0; index < bindingsCount; ++index)
            {
                if (bindings[index] != nullptr)
                {
                    total += bindings[index]->UpdateCount();
                }
            }
            return total;
        }

    private:
        /// <summary>拥有的绑定集合。</summary>
        Collections::List<Memory::UniquePointer<IBinding>> bindings;
    };

    // ========================================================================
    //  RelayCommand —— 可执行命令
    // ========================================================================

    /// <summary>
    /// 把"能否执行"与"执行动作"打包成命令。CanExecute 为空时视为始终可执行；
    /// Execute 在不可执行时静默返回，不改变 ExecuteCount。
    /// </summary>
    class RelayCommand final
    {
    public:
        /// <summary>析构通知（命令绑定据此避免在销毁后退订）。</summary>
        DelegateList<void()> Destroying;
        /// <summary>函数 <c>~RelayCommand</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        virtual ~RelayCommand() { (void)Destroying.Invoke(); }

        /// <summary>构造命令。</summary>
        /// <param name="execute">执行动作；为空时 Execute 只增加计数而不做事。</param>
        /// <param name="canExecute">可执行判定；为空时恒为 true。</param>
        RelayCommand(Delegate<void()> execute, Delegate<bool()> canExecute = nullptr)
            : execute(execute)
            , canExecute(canExecute)
        {}

        /// <summary>
        /// 在 CanExecute 为 true 时调用动作并递增 ExecuteCount；否则立即返回。
        /// </summary>
        void Execute()
        {
            if (!CanExecute())
            {
                return;
            }
            InvokeCore();
        }

        /// <summary>
        /// 尝试执行：可执行则调用动作并返回 true，不可执行则不调用并返回 false。
        /// 与 Execute 相比省去一次 CanExecute 询问，适合需要知道结果的场合。
        /// </summary>
        /// <returns>是否实际执行了动作。</returns>
        bool TryExecute()
        {
            if (!CanExecute())
            {
                return false;
            }
            InvokeCore();
            return true;
        }

        /// <summary>查询当前是否可执行。</summary>
        /// <returns>判定回调返回 true 或判定回调为空时返回 true。</returns>
        [[nodiscard]] bool CanExecute() const noexcept
        {
            return canExecute == nullptr ? true : canExecute();
        }
        /// <summary>别名 <c>CanExecuteChangedToken</c>：等价于声明中的目标类型。</summary>
        using CanExecuteChangedToken = DelegateList<void(RelayCommand&)>::Token;

        /// <summary>订阅命令可执行状态变化；返回令牌可退订。</summary>
        CanExecuteChangedToken AddCanExecuteChangedHandler(
            const Delegate<void(RelayCommand&)>& handler)
        {
            return canExecuteHandlers.Add(handler);
        }

        /// <summary>按令牌移除可执行状态订阅。</summary>
        bool RemoveCanExecuteChangedHandler(CanExecuteChangedToken token)
        {
            return canExecuteHandlers.Remove(token);
        }

        /// <summary>兼容的可执行状态变化回调。</summary>
        Delegate<void(RelayCommand&)> CanExecuteChanged;

        /// <summary>累计实际执行的次数。</summary>
        [[nodiscard]] UInt32 ExecuteCount() const noexcept { return executeCount; }

        /// <summary>通知界面重新查询可执行状态。</summary>
        void RaiseCanExecuteChanged()
        {
            if (CanExecuteChanged != nullptr) { CanExecuteChanged(*this); }
            (void)canExecuteHandlers.Invoke(*this);
        }

    private:
        /// <summary>执行动作并计数，不重复检查可执行性。</summary>
        void InvokeCore()
        {
            ++executeCount;
            if (execute != nullptr)
            {
                execute();
            }
        }

        /// <summary>执行动作。</summary>
        Delegate<void()> execute;
        /// <summary>可执行判定。</summary>
        Delegate<bool()> canExecute;
        /// <summary>执行次数。</summary>
        UInt32 executeCount = 0;
        DelegateList<void(RelayCommand&)> canExecuteHandlers;
    };

    // ========================================================================
    //  DataTemplate —— 元素工厂
    // ========================================================================

    /// <summary>RelayCommand 到按钮的桥接，自动同步 IsEnabled 并管理退订。</summary>
    class CommandBinding final : public IBinding
    {
    public:
        /// <summary>构造 <c>CommandBinding</c>：按参数初始化实例。</summary>
        /// <param name="button">输入参数 <c>button</c>。</param>
        /// <param name="command">输入参数 <c>command</c>。</param>
        CommandBinding(Button& button, RelayCommand& command)
            : button(button), command(command), originalEnabled(button.IsEnabled)
        {
            try
            {
                clickToken = button.AddClickHandler([this](Button&) { this->command.Execute(); });
                commandToken = command.AddCanExecuteChangedHandler([this](RelayCommand&) { Sync(); });
                buttonDestroyToken = button.Destroying.Add([this] { buttonAlive = false; });
                commandDestroyToken = command.Destroying.Add([this] { commandAlive = false; });
                Sync();
            }
            catch (...)
            {
                (void)button.RemoveClickHandler(clickToken);
                (void)command.RemoveCanExecuteChangedHandler(commandToken);
                throw;
            }
        }

        /// <summary>函数 <c>~CommandBinding</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~CommandBinding() override { Stop(); }
        /// <summary>构造 <c>CommandBinding</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const CommandBinding&amp;</c>。</param>
        CommandBinding(const CommandBinding&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const CommandBinding&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        CommandBinding& operator=(const CommandBinding&) = delete;

        /// <summary>函数 <c>Sync</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Sync() override
        {
            if (!stopped) { button.IsEnabled = originalEnabled && command.CanExecute(); }
        }

        /// <summary>函数 <c>Stop</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Stop() override
        {
            if (stopped) { return; }
            stopped = true;
            if (buttonAlive)
            {
                (void)button.RemoveClickHandler(clickToken);
                (void)button.Destroying.Remove(buttonDestroyToken);
                button.IsEnabled = originalEnabled;
            }
            if (commandAlive)
            {
                (void)command.RemoveCanExecuteChangedHandler(commandToken);
                (void)command.Destroying.Remove(commandDestroyToken);
            }
        }

        /// <summary>函数 <c>UpdateCount</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UInt64 UpdateCount() const noexcept override { return updateCount; }

    private:
        Button& button;
        RelayCommand& command;
        bool originalEnabled;
        bool stopped = false;
        UInt64 updateCount = 0;
        Button::ClickToken clickToken = 0;
        RelayCommand::CanExecuteChangedToken commandToken = 0;
        bool buttonAlive = true;
        bool commandAlive = true;
        DelegateList<void()>::Token buttonDestroyToken{};
        DelegateList<void()>::Token commandDestroyToken{};
    };

    /// <summary>函数 <c>BindCommand</c>：按参数完成对应操作。</summary>
    /// <param name="target">输入参数 <c>target</c>。</param>
    /// <param name="command">输入参数 <c>command</c>。</param>
    /// <returns>操作结果。</returns>
    inline void BindingGroup::BindCommand(Button& target, RelayCommand& command)
    {
        Add(new CommandBinding(target, command));
    }

    /// <summary>
    /// 按项值创建 UiElement 的工厂。创建出的元素所有权交回调用方；本类只保存
    /// 工厂回调，不持有任何元素。
    /// </summary>
    template <typename TItem>
    class DataTemplate final
    {
    public:
        /// <summary>创建元素的回调签名。</summary>
        using CreateCallback = Delegate<UiElement*(const TItem&)>;

        /// <summary>构造空模板，CreateElement 恒返回 nullptr。</summary>
        DataTemplate() = default;

        /// <summary>以工厂回调构造模板。</summary>
        /// <param name="create">按项值返回新元素的回调。</param>
        explicit DataTemplate(const CreateCallback& create)
            : create(create)
        {}

        /// <summary>调用工厂创建元素。</summary>
        /// <param name="item">用于创建的数据项。</param>
        /// <returns>新建元素；工厂为空或返回空时得到 nullptr。</returns>
        [[nodiscard]] UiElement* CreateElement(const TItem& item) const
        {
            return create == nullptr ? nullptr : create(item);
        }

        /// <summary>工厂是否有效。</summary>
        /// <returns>已设置非空回调时返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return create != nullptr;
        }

    private:
        /// <summary>元素工厂回调。</summary>
        CreateCallback create;
    };

    // ========================================================================
    //  DataTemplateSelector —— 按键选择模板并托管未接管的元素
    // ========================================================================

    /// <summary>
    /// 以字符串键保存多个 DataTemplate，按 key 选出模板并创建元素。本类记录
    /// 每次 SelectAndCreate 产出的元素；调用方把元素交给真正的容器（例如
    /// Panel::AddChild）之前应先调用 Release 转移所有权，否则析构时会被释放。
    /// 本类不可拷贝，避免所有权记录被复制成双份。
    /// </summary>
    template <typename TItem>
    class DataTemplateSelector final
    {
    public:
        /// <summary>构造空选择器。</summary>
        DataTemplateSelector() = default;

        /// <summary>析构时释放所有仍被托管的元素。</summary>
        ~DataTemplateSelector()
        {
            ReleaseAll();
        }

        /// <summary>构造 <c>DataTemplateSelector</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const DataTemplateSelector&amp;</c>。</param>
        DataTemplateSelector(const DataTemplateSelector&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const DataTemplateSelector&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        DataTemplateSelector& operator=(const DataTemplateSelector&) = delete;
        /// <summary>构造 <c>DataTemplateSelector</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>DataTemplateSelector&amp;&amp;</c>。</param>
        DataTemplateSelector(DataTemplateSelector&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>DataTemplateSelector&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        DataTemplateSelector& operator=(DataTemplateSelector&&) = delete;

        /// <summary>登记模板；同键重复登记时后者覆盖前者。</summary>
        /// <param name="key">模板键。</param>
        /// <param name="templ">要保存的模板。</param>
        void Add(const String& key, DataTemplate<TItem> templ)
        {
            for (SizeType index = 0; index < templates.Count(); ++index)
            {
                if (templates[index].Key == key)
                {
                    templates[index].Template = templ;
                    return;
                }
            }
            templates.PushBack(TemplateEntry(key, templ));
        }

        /// <summary>设置键为空时使用的默认模板键。</summary>
        /// <param name="key">默认模板键。</param>
        void SetDefault(const String& key)
        {
            defaultKey = key;
        }

        /// <summary>
        /// 按键选模板并创建元素；创建结果加入托管列表。未找到键或工厂失败时
        /// 返回 nullptr，不写入托管列表。
        /// </summary>
        /// <param name="key">模板键；为空串时使用默认键。</param>
        /// <param name="item">传给模板的数据项。</param>
        /// <returns>新建元素所有权仍在托管列表中，需 Release 才能转交他人。</returns>
        [[nodiscard]] UiElement* SelectAndCreate(const String& key, const TItem& item) const
        {
            const String& resolvedKey = key.IsEmpty() ? defaultKey : key;
            const SizeType templatesCount = templates.Count();
            for (SizeType index = 0; index < templatesCount; ++index)
            {
                if (templates[index].Key != resolvedKey)
                {
                    continue;
                }
                UiElement* element = templates[index].Template.CreateElement(item);
                if (element != nullptr)
                {
                    owned.PushBack(Memory::UniquePointer<UiElement>(element));
                }
                return element;
            }
            return nullptr;
        }

        /// <summary>
        /// 把元素从托管列表摘出并交还裸指针，调用方随后可把它交给容器。
        /// </summary>
        /// <param name="element">SelectAndCreate 返回过的元素。</param>
        /// <returns>交还的元素；不属于本选择器时返回 nullptr。</returns>
        [[nodiscard]] UiElement* Release(UiElement* element)
        {
            for (SizeType index = 0; index < owned.Count(); ++index)
            {
                if (owned[index].Get() == element)
                {
                    UiElement* result = owned[index].Release();
                    owned.RemoveAt(static_cast<Int32>(index));
                    return result;
                }
            }
            return nullptr;
        }

        /// <summary>释放所有仍被托管的元素，清空记录。</summary>
        void ReleaseAll() noexcept
        {
            owned.Clear();
        }

        /// <summary>当前托管的元素数量。</summary>
        /// <returns>仍由本选择器负责释放的元素数。</returns>
        [[nodiscard]] SizeType OwnedCount() const noexcept
        {
            return owned.Count();
        }

    private:
        /// <summary>一个键值对模板条目。</summary>
        struct TemplateEntry
        {
            /// <summary>模板键。</summary>
            String Key;
            /// <summary>对应模板。</summary>
            DataTemplate<TItem> Template;

            /// <summary>由键和模板构造条目。</summary>
            /// <param name="key">模板键。</param>
            /// <param name="templ">对应模板。</param>
            TemplateEntry(const String& key, const DataTemplate<TItem>& templ)
                : Key(key)
                , Template(templ)
            {}
        };

        /// <summary>已登记的模板集合。</summary>
        Collections::List<TemplateEntry> templates;
        /// <summary>键为空时采用的默认模板键。</summary>
        String defaultKey;
        /// <summary>SelectAndCreate 创建但尚未被 Release 的元素。</summary>
        mutable Collections::List<Memory::UniquePointer<UiElement>> owned;
    };

    // ========================================================================
    //  FocusNavigator —— Tab 顺序焦点导航
    // ========================================================================

    /// <summary>
    /// 维护一组弱引用的 UiElement 并按 tabOrder 排序做循环焦点导航。本类不
    /// 接管元素所有权：注册进来的元素若已被销毁，其指针将成为悬垂指针，继续
    /// 导航属调用方契约错误，须在销毁元素前调用 Unregister 或 Clear。
    /// </summary>
    class FocusNavigator final
    {
    public:
        /// <summary>构造空导航器。</summary>
        FocusNavigator() = default;

        /// <summary>
        /// 注册或更新一个元素。同一元素重复注册会覆盖其 tabOrder 并保持顺序稳定；
        /// tabOrder 相同者按注册先后排列。空指针被忽略。
        /// </summary>
        /// <param name="element">要注册的元素，弱引用。</param>
        /// <param name="tabOrder">Tab 顺序，数值越小越靠前。</param>
        void Register(UiElement* element, Int32 tabOrder)
        {
            if (element == nullptr)
            {
                return;
            }
            for (SizeType index = 0; index < entries.Count(); ++index)
            {
                if (entries[index].Element == element)
                {
                    entries[index].TabOrder = tabOrder;
                    SortEntries();
                    return;
                }
            }
            Entry item;
            item.Element = element;
            item.TabOrder = tabOrder;
            item.Sequence = nextSequence++;
            entries.PushBack(item);
            SortEntries();
        }

        /// <summary>注销一个元素，不影响其余元素。</summary>
        /// <param name="element">此前注册过的元素。</param>
        void Unregister(UiElement* element) noexcept
        {
            for (SizeType index = entries.Count(); index > 0; --index)
            {
                if (entries[index - 1].Element == element)
                {
                    entries.RemoveAt(static_cast<Int32>(index - 1));
                }
            }
            if (static_cast<SizeType>(currentIndex) < entries.Count())
            {
                return;
            }
            currentIndex = entries.IsEmpty() ? -1 : 0;
        }

        /// <summary>
        /// 读取当前焦点元素；若当前位置不可导航或尚未开始导航则返回 nullptr。
        /// </summary>
        /// <returns>当前焦点元素指针。</returns>
        [[nodiscard]] UiElement* Current() const noexcept
        {
            if (currentIndex < 0 || static_cast<SizeType>(currentIndex) >= entries.Count())
            {
                return nullptr;
            }
            UiElement* element = entries[static_cast<SizeType>(currentIndex)].Element;
            return IsNavigable(element) ? element : nullptr;
        }

        /// <summary>按 Tab 顺序前进到下一个可导航元素，末尾回到开头。</summary>
        /// <returns>找到可导航元素并返回 true；全部不可导航时返回 false。</returns>
        bool MoveNext()
        {
            return Move(1);
        }

        /// <summary>按 Tab 顺序后退到上一个可导航元素，开头回到末尾。</summary>
        /// <returns>找到可导航元素并返回 true；全部不可导航时返回 false。</returns>
        bool MovePrevious()
        {
            return Move(-1);
        }

        /// <summary>清空所有注册并把当前位置复位。</summary>
        void Clear() noexcept
        {
            entries.Clear();
            currentIndex = -1;
        }

        /// <summary>已注册元素数量。</summary>
        /// <returns>注册条目数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries.Count();
        }

    private:
        /// <summary>一条注册记录，Sequence 保证同 tabOrder 时的注册先后。</summary>
        struct Entry
        {
            /// <summary>元素弱引用。</summary>
            UiElement* Element = nullptr;
            /// <summary>Tab 顺序。</summary>
            Int32 TabOrder = 0;
            /// <summary>注册序号。</summary>
            UInt64 Sequence = 0;
        };

        /// <summary>可见且命中测试开启的元素才参与导航。</summary>
        /// <param name="element">待测元素。</param>
        /// <returns>可导航时返回 true。</returns>
        static bool IsNavigable(const UiElement* element) noexcept
        {
            return element != nullptr &&
                   element->Visibility == UiVisibility::Visible &&
                   element->IsHitTestVisible;
        }

        /// <summary>按 tabOrder、Sequence 升序重排注册列表。</summary>
        void SortEntries() noexcept
        {
            entries.Sort([](const Entry& left, const Entry& right)
            {
                if (left.TabOrder != right.TabOrder)
                {
                    return left.TabOrder < right.TabOrder;
                }
                return left.Sequence < right.Sequence;
            });
        }

        /// <summary>沿 delta 方向环形查找下一个可导航元素。</summary>
        /// <param name="delta">前进为 1，后退为 -1。</param>
        /// <returns>找到并更新当前位置时返回 true。</returns>
        bool Move(Int32 delta) noexcept
        {
            const SizeType count = entries.Count();
            if (count == 0)
            {
                currentIndex = -1;
                return false;
            }
            const Int32 span = static_cast<Int32>(count);
            Int32 candidate = currentIndex;
            for (SizeType step = 0; step < count; ++step)
            {
                candidate += delta;
                if (candidate < 0)
                {
                    candidate = span - 1;
                }
                else if (candidate >= span)
                {
                    candidate = 0;
                }
                const UiElement* element = entries[static_cast<SizeType>(candidate)].Element;
                if (IsNavigable(element))
                {
                    currentIndex = candidate;
                    return true;
                }
            }
            return false;
        }

        /// <summary>按 tabOrder 排序的注册列表。</summary>
        Collections::List<Entry> entries;
        /// <summary>当前位置，-1 表示尚未开始导航。</summary>
        Int32 currentIndex = -1;
        /// <summary>单调递增的注册序号。</summary>
        UInt64 nextSequence = 0;
    };

    // ========================================================================
    //  AccessibilityNode / AccessibilityTree —— 无障碍树
    // ========================================================================

    /// <summary>无障碍节点扮演的语义角色。</summary>
    enum class UiRole : UInt8
    {
        /// <summary>未指定角色。</summary>
        None,
        /// <summary>按钮。</summary>
        Button,
        /// <summary>复选框（单选按钮也归入此类）。</summary>
        CheckBox,
        /// <summary>静态文本。</summary>
        Text,
        /// <summary>可编辑文本框。</summary>
        Edit,
        /// <summary>列表容器。</summary>
        List,
        /// <summary>列表项。</summary>
        ListItem,
        /// <summary>一般面板容器。</summary>
        Panel,
        /// <summary>菜单容器。</summary>
        Menu,
        /// <summary>菜单项。</summary>
        MenuItem
    };

    /// <summary>无障碍树中的一个节点，字段由 Build 填充，调用方也可手工构造。</summary>
    struct AccessibilityNode
    {
        /// <summary>对应元素（生命周期由控件树保证）。</summary>
        UiElement* Element = nullptr;
        /// <summary>语义角色。</summary>
        UiRole Role = UiRole::None;
        /// <summary>朗读名称，优先 AutomationName，其次控件的 Text。</summary>
        String Name;
        /// <summary>附加描述，取自 AutomationHelpText；Build 之后调用方也可补充。</summary>
        String Description;
        /// <summary>屏幕坐标矩形，取自 UiElement::GetFinalRect。</summary>
        UiRect Bounds;
        /// <summary>是否可获得键盘焦点。</summary>
        bool IsFocusable = false;
        /// <summary>是否处于选中态，取自复选框的 IsChecked。</summary>
        bool IsSelected = false;
        /// <summary>自身与祖先是否都启用。</summary>
        bool IsEnabled = true;
        /// <summary>是否为当前键盘焦点。</summary>
        bool IsFocused = false;
        /// <summary>矩形为空（零宽/零高）时视为离屏。</summary>
        bool IsOffscreen = false;
    };

    /// <summary>
    /// 从 UiElement 树导出无障碍节点。节点按前序排列：父节点紧随其子树之前，
    /// 因此 HitTest 取列表中最后一个命中点即视觉层叠上的最深节点。
    /// 库禁用 RTTI，角色识别一律通过 AsXxx 虚函数完成，必要时对 const 引用
    /// 去掉 const 调用这些非 const 查询函数，查询过程不修改元素状态。
    /// </summary>
    class AccessibilityTree final
    {
    public:
        /// <summary>递归生成节点列表，含根本身及其全部后代。</summary>
        /// <param name="root">元素树根，必须有效。</param>
        /// <param name="focused">当前键盘焦点（可为空，用于填充 IsFocused）。</param>
        /// <param name="namedOnly">true 时只收集名称非空的节点（接近 UIA 内容视图）。</param>
        /// <returns>前序排列的节点列表；Hidden/Collapsed 子树被跳过。</returns>
        static Collections::List<AccessibilityNode> Build(const UiElement& root,
                                                          const UiElement* focused = nullptr,
                                                          bool namedOnly = false)
        {
            Collections::List<AccessibilityNode> nodes;
            BuildRecursive(root, nodes, focused, true, namedOnly);
            return nodes;
        }

        /// <summary>按可访问性名称查找第一个元素。</summary>
        /// <param name="root">元素树根。</param>
        /// <param name="name">名称（精确匹配）。</param>
        /// <returns>元素；未找到返回 nullptr。</returns>
        static UiElement* FindByName(const UiElement& root, StringView name)
        {
            const Collections::List<AccessibilityNode> nodes = Build(root);
            for (SizeType index = 0; index < nodes.Count(); ++index)
            {
                if (nodes[index].Name.View() == name)
                {
                    return nodes[index].Element;
                }
            }
            return nullptr;
        }

        /// <summary>查找包含给定屏幕坐标的最深层节点。</summary>
        /// <param name="nodes">Build 产生的节点列表。</param>
        /// <param name="point">屏幕坐标点。</param>
        /// <returns>命中的节点指针；无节点命中时返回 nullptr。</returns>
        static const AccessibilityNode* HitTest(
            const Collections::List<AccessibilityNode>& nodes, const UiPoint& point)
        {
            const AccessibilityNode* best = nullptr;
            for (SizeType index = 0; index < nodes.Count(); ++index)
            {
                if (nodes[index].Bounds.Contains(point))
                {
                    best = &nodes[index];
                }
            }
            return best;
        }

        /// <summary>把节点列表序列化为便于日志输出的 XML 片段。</summary>
        /// <param name="nodes">Build 产生的节点列表。</param>
        /// <returns>每个节点一行的 XML 文本，特殊字符已转义。</returns>
        [[nodiscard]] static String ToText(const Collections::List<AccessibilityNode>& nodes)
        {
            String result;
            for (SizeType index = 0; index < nodes.Count(); ++index)
            {
                const AccessibilityNode& node = nodes[index];
                result += "<Node Role=\"";
                result += RoleName(node.Role);
                result += "\" Name=\"";
                AppendXmlEscaped(result, node.Name);
                result += "\" Description=\"";
                AppendXmlEscaped(result, node.Description);
                result += "\" X=\"";
                AppendDecimal(result, node.Bounds.X);
                result += "\" Y=\"";
                AppendDecimal(result, node.Bounds.Y);
                result += "\" Width=\"";
                AppendDecimal(result, node.Bounds.Width);
                result += "\" Height=\"";
                AppendDecimal(result, node.Bounds.Height);
                result += "\" Focusable=\"";
                result += node.IsFocusable ? "true" : "false";
                result += "\" Selected=\"";
                result += node.IsSelected ? "true" : "false";
                result += "\" />\n";
            }
            return result;
        }

    private:
        /// <summary>递归填充节点列表。</summary>
        /// <param name="element">当前元素。</param>
        /// <param name="nodes">输出列表。</param>
        /// <param name="focused">当前焦点元素。</param>
        /// <param name="ancestorsEnabled">祖先是否都启用。</param>
        /// <param name="namedOnly">是否只保留名称非空的节点。</param>
        static void BuildRecursive(const UiElement& element,
                                   Collections::List<AccessibilityNode>& nodes,
                                   const UiElement* focused, bool ancestorsEnabled,
                                   bool namedOnly)
        {
            if (element.Visibility != UiVisibility::Visible)
            {
                return;
            }
            AccessibilityNode node;
            node.Element = const_cast<UiElement*>(&element);
            node.Bounds = element.GetFinalRect();
            node.IsEnabled = ancestorsEnabled && element.IsEnabled;
            node.IsFocused = &element == focused;
            node.IsOffscreen = node.Bounds.Width <= 0 || node.Bounds.Height <= 0;
            node.Description = element.AutomationHelpText;
            node.Name = element.GetAutomationName();
            UiElement& mutableElement = const_cast<UiElement&>(element);

            if (mutableElement.AsButton() != nullptr)
            {
                node.Role = UiRole::Button;
                node.IsFocusable = true;
                const Button* button = static_cast<const Button*>(mutableElement.AsButton());
                if (node.Name.IsEmpty()) { node.Name = button->Text; }
            }
            else if (mutableElement.AsCheckBox() != nullptr)
            {
                node.Role = UiRole::CheckBox;
                node.IsFocusable = true;
                const CheckBox* checkBox =
                    static_cast<const CheckBox*>(mutableElement.AsCheckBox());
                if (node.Name.IsEmpty()) { node.Name = checkBox->Text; }
                node.IsSelected = checkBox->IsChecked;
            }
            else if (mutableElement.AsRadioButton() != nullptr)
            {
                // RadioButton 定义在 GuiControls.h，本头不依赖它，故只标记角色，
                // 不读取其 Text/IsChecked；需要朗读文本时由调用方补充 Name。
                node.Role = UiRole::CheckBox;
                node.IsFocusable = true;
            }
            else if (mutableElement.AsTextBox() != nullptr)
            {
                node.Role = UiRole::Edit;
                node.IsFocusable = true;
                const TextBox* textBox = static_cast<const TextBox*>(mutableElement.AsTextBox());
                if (node.Name.IsEmpty()) { node.Name = textBox->Text; }
            }
            else if (mutableElement.AsTextBlock() != nullptr)
            {
                node.Role = UiRole::Text;
                const TextBlock* textBlock = static_cast<const TextBlock*>(mutableElement.AsTextBlock());
                if (node.Name.IsEmpty()) { node.Name = textBlock->Text; }
            }
            else if (element.ChildCount() > 0)
            {
                node.Role = UiRole::Panel;
            }
            else
            {
                node.Role = UiRole::Text;
            }

            if (!namedOnly || !node.Name.IsEmpty())
            {
                nodes.PushBack(std::move(node));
            }
            const bool enabled = ancestorsEnabled && element.IsEnabled;
            for (SizeType index = 0; index < element.ChildCount(); ++index)
            {
                const UiElement* child = element.GetChildAt(index);
                if (child != nullptr)
                {
                    BuildRecursive(*child, nodes, focused, enabled, namedOnly);
                }
            }
        }

        /// <summary>把角色枚举转成稳定的英文标签。</summary>
        /// <param name="role">角色。</param>
        /// <returns>角色名文本。</returns>
        [[nodiscard]] static const char* RoleName(UiRole role) noexcept
        {
            switch (role)
            {
            case UiRole::Button:   return "Button";
            case UiRole::CheckBox: return "CheckBox";
            case UiRole::Text:     return "Text";
            case UiRole::Edit:     return "Edit";
            case UiRole::List:     return "List";
            case UiRole::ListItem: return "ListItem";
            case UiRole::Panel:    return "Panel";
            case UiRole::Menu:     return "Menu";
            case UiRole::MenuItem: return "MenuItem";
            case UiRole::None:
            default:               return "None";
            }
        }

        /// <summary>把 XML 特殊字符转义后追加到文本。</summary>
        /// <param name="output">目标字符串。</param>
        /// <param name="text">原文。</param>
        static void AppendXmlEscaped(String& output, const String& text)
        {
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                switch (text[index])
                {
                case '&':  output += "&amp;";  break;
                case '<':  output += "&lt;";   break;
                case '>':  output += "&gt;";   break;
                case '"': output += "&quot;";  break;
                case '\'': output += "&apos;"; break;
                default:   output += text[index]; break;
                }
            }
        }

        /// <summary>把十进制整数追加到文本，不依赖 String::Format。</summary>
        /// <param name="output">目标字符串。</param>
        /// <param name="value">要追加的整数。</param>
        static void AppendDecimal(String& output, Int32 value)
        {
            if (value == 0)
            {
                output += '0';
                return;
            }
            if (value < 0)
            {
                output += '-';
            }
            UInt64 magnitude = value < 0
                ? static_cast<UInt64>(-(static_cast<Int64>(value)))
                : static_cast<UInt64>(value);
            char digits[20];
            SizeType count = 0;
            while (magnitude > 0)
            {
                digits[count++] = static_cast<char>('0' + (magnitude % 10));
                magnitude /= 10;
            }
            while (count > 0)
            {
                output += digits[--count];
            }
        }
    };
}

#endif // ASL_GUI_BINDING_BODY
