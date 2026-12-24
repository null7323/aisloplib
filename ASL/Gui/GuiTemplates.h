#pragma once

// ============================================================================
//  ASL/Gui/GuiTemplates.h
//  控件模板 / 触发器 / 资源字典（WPF 的「外观与行为分离」三件套）
//
//  为什么需要
//  --------------------------------------------------------------------------
//  控件自己写死绘制逻辑时，想换一套外观只能改控件类。WPF 的做法是把可视树
//  （ControlTemplate）与状态规则（Trigger）抽出来，控件只暴露属性。这里用
//  同样的分工，但保持本库的风格：模板是**工厂函数**而不是 XAML 解析，
//  触发器是**条件 + setter**而不是属性路径反射。
//
//  与既有 StyleSheet 的关系
//  --------------------------------------------------------------------------
//  StyleSheet（GuiThemes.h）按 StyleKey 批量套属性，适合「全局换肤」；
//  Trigger 适合「某个状态下的局部补偿」（悬停、禁用、选中）。两者可以叠加：
//  先套样式，再按状态跑触发器。
// ============================================================================

#include "Gui.h"

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../String.h"

#include <functional>

namespace ASL::Gui
{
    /// <summary>资源字典：按名字查字符串与颜色，支持合并与回退。</summary>
    /// <remarks>
    /// 只存字符串与颜色两种值——界面里真正需要按名字引用的也就是文案与配色。
    /// 查找顺序是「自身 → 合并进来的字典（先合并的优先）」。
    /// </remarks>
    class ResourceDictionary
    {
    public:
        /// <summary>资源变化订阅令牌。</summary>
        using ResourceToken = DelegateList<void(ResourceDictionary&, const String&)>::Token;

        /// <summary>添加或覆盖字符串资源。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        void AddString(const String& key, const String& value)
        {
            strings.Remove(key);
            strings.Insert(key, value);
            NotifyChanged(key);
        }

        /// <summary>添加或覆盖颜色资源。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">颜色。</param>
        void AddColor(const String& key, const Drawing::Color& value)
        {
            colors.Remove(key);
            colors.Insert(key, value);
            NotifyChanged(key);
        }

        /// <summary>合并另一个字典（默认不覆盖已有的键）。</summary>
        /// <param name="other">源字典（生命周期须长于本字典）。</param>
        /// <param name="overwrite">true 时用源字典覆盖同名键。</param>
        void Merge(const ResourceDictionary& other, bool overwrite = false)
        {
            merged.PushBack(&other);
            if (!overwrite) { return; }
            const Collections::List<String> otherKeys = other.strings.Keys();
            const Collections::List<String> otherValues = other.strings.Values();
            for (SizeType i = 0; i < otherKeys.Count(); ++i)
            {
                strings.Remove(otherKeys[i]);
                strings.Insert(otherKeys[i], otherValues[i]);
            }
            const Collections::List<String> colorKeys = other.colors.Keys();
            const Collections::List<Drawing::Color> colorValues = other.colors.Values();
            for (SizeType i = 0; i < colorKeys.Count(); ++i)
            {
                colors.Remove(colorKeys[i]);
                colors.Insert(colorKeys[i], colorValues[i]);
            }
        }

        /// <summary>查字符串。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">命中时写入。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] bool TryGetString(const String& key, String& value) const
        {
            const String* found = strings.TryGetValue(key);
            if (found != nullptr)
            {
                value = *found;
                return true;
            }
            const SizeType mergedCount = merged.Count();
            for (SizeType i = 0; i < mergedCount; ++i)
            {
                if (merged[i]->TryGetString(key, value)) { return true; }
            }
            return false;
        }

        /// <summary>查颜色。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">命中时写入。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] bool TryGetColor(const String& key, Drawing::Color& value) const
        {
            const Drawing::Color* found = colors.TryGetValue(key);
            if (found != nullptr)
            {
                value = *found;
                return true;
            }
            const SizeType mergedCount = merged.Count();
            for (SizeType i = 0; i < mergedCount; ++i)
            {
                if (merged[i]->TryGetColor(key, value)) { return true; }
            }
            return false;
        }

        /// <summary>查字符串，缺失时返回回退值。</summary>
        /// <param name="key">键。</param>
        /// <param name="fallback">回退值。</param>
        /// <returns>资源值或回退值。</returns>
        [[nodiscard]] String LookupString(const String& key, const String& fallback) const
        {
            String value;
            return TryGetString(key, value) ? value : fallback;
        }

        /// <summary>查颜色，缺失时返回回退值。</summary>
        /// <param name="key">键。</param>
        /// <param name="fallback">回退值。</param>
        /// <returns>资源颜色或回退值。</returns>
        [[nodiscard]] Drawing::Color LookupColor(const String& key,
                                                 const Drawing::Color& fallback) const
        {
            Drawing::Color value;
            return TryGetColor(key, value) ? value : fallback;
        }

        /// <summary>自身条目数（不含合并进来的字典）。</summary>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return strings.Count() + colors.Count();
        }

        /// <summary>清空自身条目（不动合并关系）。</summary>
        void Clear()
        {
            strings.Clear();
            colors.Clear();
            NotifyChanged(String());
        }

        // ---- 动态资源 --------------------------------------------------------

        /// <summary>订阅资源变化（键为空表示 Clear）。</summary>
        /// <param name="handler">回调。</param>
        /// <returns>可移除的令牌。</returns>
        ResourceToken AddChangedHandler(
            const Delegate<void(ResourceDictionary&, const String&)>& handler)
        {
            return changedHandlers.Add(handler);
        }

        /// <summary>移除资源变化订阅。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveChangedHandler(ResourceToken token)
        {
            return changedHandlers.Remove(token);
        }

        /// <summary>把颜色资源绑定到控件属性；资源变化时自动重写该属性。</summary>
        /// <param name="element">目标控件（生命周期须长于绑定）。</param>
        /// <param name="key">资源键。</param>
        /// <param name="property">已注册的样式属性名。</param>
        /// <param name="fallback">资源缺失时使用的颜色。</param>
        /// <returns>绑定编号（>0），用于 Unbind。</returns>
        Int32 BindColor(UiElement& element, const String& key, const String& property,
                        const Drawing::Color& fallback = Drawing::Color())
        {
            return AddBinding(element, key, property,
                              GuiStyleValue::FromColor(fallback), true);
        }

        /// <summary>把字符串资源绑定到控件属性。</summary>
        /// <param name="element">目标控件。</param>
        /// <param name="key">资源键。</param>
        /// <param name="property">已注册的样式属性名。</param>
        /// <param name="fallback">资源缺失时使用的文本。</param>
        /// <returns>绑定编号（>0）。</returns>
        Int32 BindString(UiElement& element, const String& key, const String& property,
                         const String& fallback = String())
        {
            return AddBinding(element, key, property,
                              GuiStyleValue::FromText(fallback), true);
        }

        /// <summary>解除一个动态绑定。</summary>
        /// <param name="id">绑定编号。</param>
        /// <returns>存在并返回 true。</returns>
        bool Unbind(Int32 id)
        {
            for (SizeType i = 0; i < bindings.Count(); ++i)
            {
                if (bindings[i].Id == id)
                {
                    bindings.RemoveAt(i);
                    EnsureBindingHandler();
                    return true;
                }
            }
            return false;
        }

        /// <summary>解除全部动态绑定。</summary>
        void UnbindAll()
        {
            bindings.Clear();
            EnsureBindingHandler();
        }

        /// <summary>当前动态绑定数量。</summary>
        [[nodiscard]] Int32 BindingCount() const noexcept
        {
            return static_cast<Int32>(bindings.Count());
        }

        /// <summary>手动重新应用某个资源键的全部绑定（主题切换后可调用）。</summary>
        /// <param name="key">资源键；空串表示全部。</param>
        /// <returns>应用成功的绑定数量。</returns>
        Int32 Refresh(const String& key)
        {
            Int32 applied = 0;
            for (SizeType i = 0; i < bindings.Count(); ++i)
            {
                if (key.IsEmpty() || bindings[i].Key == key)
                {
                    if (ApplyBinding(bindings[i])) { ++applied; }
                }
            }
            return applied;
        }

        /// <summary>把主题的调色板写成标准资源键（Theme.*），自动通知绑定。</summary>
        /// <param name="theme">主题。</param>
        void ApplyTheme(const GuiTheme& theme)
        {
            AddColor(String("Theme.Window"), theme.Palette.Window);
            AddColor(String("Theme.Surface"), theme.Palette.Surface);
            AddColor(String("Theme.SurfaceAlt"), theme.Palette.SurfaceAlt);
            AddColor(String("Theme.SurfaceHover"), theme.Palette.SurfaceHover);
            AddColor(String("Theme.TextPrimary"), theme.Palette.TextPrimary);
            AddColor(String("Theme.TextSecondary"), theme.Palette.TextSecondary);
            AddColor(String("Theme.Accent"), theme.Palette.Accent);
            AddColor(String("Theme.AccentHover"), theme.Palette.AccentHover);
            AddColor(String("Theme.AccentPressed"), theme.Palette.AccentPressed);
            AddColor(String("Theme.Border"), theme.Palette.Border);
            AddColor(String("Theme.Shadow"), theme.Palette.Shadow);
        }

        /// <summary>绑定主题控制器：主题变化时自动刷新本字典的标准键。</summary>
        /// <param name="controller">主题控制器。</param>
        /// <returns>可移除的令牌（同时必须在控制器上保留引用）。</returns>
        ResourceToken BindTheme(ThemeController& controller)
        {
            ApplyTheme(controller.Current());
            return controller.AddThemeChangedHandler(
                [this](ThemeController& changed) { ApplyTheme(changed.Current()); });
        }

    private:
        /// <summary>一条动态资源绑定。</summary>
        struct DynamicBinding
        {
            /// <summary>字段 <c>Id</c>：保存所属类型的状态。</summary>
            Int32 Id = 0;
            /// <summary>字段 <c>Key</c>：保存所属类型的状态。</summary>
            String Key;
            /// <summary>字段 <c>Property</c>：保存所属类型的状态。</summary>
            String Property;
            /// <summary>字段 <c>Target</c>：保存所属类型的状态。</summary>
            UiElement* Target = nullptr;
            /// <summary>字段 <c>Fallback</c>：保存所属类型的状态。</summary>
            GuiStyleValue Fallback;
        };

        /// <summary>资源变化时重新应用对应绑定。</summary>
        /// <param name="source">字典。</param>
        /// <param name="key">变化键。</param>
        void OnResourceChanged(ResourceDictionary& source, const String& key)
        {
            (void)source;
            Refresh(key);
        }

        /// <summary>确保绑定用的变化订阅按绑定数量挂载或卸载。</summary>
        void EnsureBindingHandler()
        {
            if (bindings.IsEmpty() && bindingHandlerActive)
            {
                changedHandlers.Remove(bindingToken);
                bindingHandlerActive = false;
            }
            else if (!bindings.IsEmpty() && !bindingHandlerActive)
            {
                bindingToken = changedHandlers.Add(
                    [this](ResourceDictionary& source, const String& key)
                    { OnResourceChanged(source, key); });
                bindingHandlerActive = true;
            }
        }

        /// <summary>新增一条动态绑定。</summary>
        /// <param name="element">目标控件。</param>
        /// <param name="key">资源键。</param>
        /// <param name="property">样式属性名。</param>
        /// <param name="fallback">回退值。</param>
        /// <param name="hasFallback">是否有回退值。</param>
        /// <returns>绑定编号。</returns>
        Int32 AddBinding(UiElement& element, const String& key, const String& property,
                         const GuiStyleValue& fallback, bool hasFallback)
        {
            DynamicBinding binding;
            binding.Id = ++nextBindingId;
            binding.Key = key;
            binding.Property = property;
            binding.Target = &element;
            if (hasFallback) { binding.Fallback = fallback; }
            bindings.PushBack(binding);
            EnsureBindingHandler();
            ApplyBinding(bindings[bindings.Count() - 1]);
            return binding.Id;
        }

        /// <summary>把当前资源值写到绑定的控件属性上。</summary>
        /// <param name="binding">绑定。</param>
        /// <returns>成功写入返回 true。</returns>
        bool ApplyBinding(const DynamicBinding& binding) const
        {
            if (binding.Target == nullptr) { return false; }
            Drawing::Color color;
            if (TryGetColor(binding.Key, color))
            {
                return GuiStylePropertyRegistry::Apply(
                    binding.Property, *binding.Target, GuiStyleValue::FromColor(color));
            }
            String text;
            if (TryGetString(binding.Key, text))
            {
                return GuiStylePropertyRegistry::Apply(
                    binding.Property, *binding.Target, GuiStyleValue::FromText(text));
            }
            if (!binding.Fallback.IsEmpty())
            {
                return GuiStylePropertyRegistry::Apply(
                    binding.Property, *binding.Target, binding.Fallback);
            }
            return false;
        }

        /// <summary>通知所有外部订阅者资源已变化。</summary>
        /// <param name="key">变化键。</param>
        void NotifyChanged(const String& key)
        {
            (void)changedHandlers.Invoke(*this, key);
        }

        /// <summary>外部订阅者。</summary>
        DelegateList<void(ResourceDictionary&, const String&)> changedHandlers;
        /// <summary>动态绑定列表。</summary>
        Collections::List<DynamicBinding> bindings;
        /// <summary>内部订阅令牌与状态。</summary>
        ResourceToken bindingToken;
        bool bindingHandlerActive = false;
        Int32 nextBindingId = 0;

    private:
        Collections::Dictionary<String, String> strings;
        Collections::Dictionary<String, Drawing::Color> colors;
        Collections::List<const ResourceDictionary*> merged;
    };

    /// <summary>控件模板：按宿主构造一棵可视树。</summary>
    /// <remarks>
    /// 工厂返回的元素归模板宿主所有；再次应用模板时旧树会被销毁。
    /// 控件自身仍然负责测量/排列/命中，模板只决定「长什么样」。
    /// </remarks>
    class ControlTemplate
    {
    public:
        /// <summary>工厂签名：参数是被套模板的控件。</summary>
        using Factory = std::function<UiElement*(UiElement& owner)>;

        /// <summary>构造空模板。</summary>
        ControlTemplate() = default;

        /// <summary>用工厂构造。</summary>
        /// <param name="factory">工厂回调。</param>
        explicit ControlTemplate(Factory factory)
            : create(std::move(factory))
        {}

        /// <summary>模板是否可用。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return create != nullptr; }

        /// <summary>实例化一棵新树。</summary>
        /// <param name="owner">宿主控件。</param>
        /// <returns>根元素；工厂为空或返回空时得到 nullptr。</returns>
        [[nodiscard]] UiElement* Instantiate(UiElement& owner) const
        {
            return create == nullptr ? nullptr : create(owner);
        }

    private:
        Factory create;
    };

    /// <summary>带模板的控件：模板树作为唯一子元素参与测量/排列/命中。</summary>
    class TemplatedControl : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "TemplatedControl"; }

        /// <summary>销毁时先清空模板树。</summary>
        ~TemplatedControl() override { ClearTemplateChildren(); }

        /// <summary>设置模板并立即应用。</summary>
        /// <param name="value">模板；nullptr 表示清空。</param>
        void SetTemplate(const ControlTemplate* value)
        {
            templateValue = value;
            ApplyTemplate();
        }

        /// <summary>当前模板。</summary>
        [[nodiscard]] const ControlTemplate* Template() const noexcept { return templateValue; }

        /// <summary>应用模板（重建可视树）。</summary>
        void ApplyTemplate()
        {
            ClearTemplateChildren();
            templateRoot = nullptr;
            if (templateValue != nullptr && templateValue->IsValid())
            {
                UiElement* root = templateValue->Instantiate(*this);
                if (root != nullptr)
                {
                    templateRoot = root;
                    AddChild(root);
                    OnTemplateApplied(*root);
                }
            }
            InvalidateMeasure();
        }

        /// <summary>模板根（未应用模板时为空）。</summary>
        [[nodiscard]] UiElement* TemplateRoot() const noexcept { return templateRoot; }

        /// <summary>测量：把可用空间交给模板根。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            if (templateRoot == nullptr) { return UiSize(0, 0); }
            templateRoot->Measure(available);
            return templateRoot->GetDesiredSize();
        }

        /// <summary>排列：模板根铺满自身矩形。</summary>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            (void)finalRect;
            if (templateRoot != nullptr)
            {
                templateRoot->Arrange(UiRect(finalRect.X, finalRect.Y, finalRect.Width,
                                             finalRect.Height));
            }
        }

    protected:
        /// <summary>逐个释放模板树（RemoveChildAt 会把所有权交还调用方）。</summary>
        void ClearTemplateChildren()
        {
            while (ChildCount() > 0)
            {
                UiElement* released = RemoveChildAt(0);
                delete released;
            }
        }

        /// <summary>模板应用后的回调（子类可在这里绑定状态或查找具名部件）。</summary>
        /// <param name="root">模板根。</param>
        virtual void OnTemplateApplied(UiElement& root) { (void)root; }

    private:
        const ControlTemplate* templateValue = nullptr;
        UiElement* templateRoot = nullptr;
    };

    /// <summary>触发器：条件成立时应用 setter，条件撤销时还原。</summary>
    class Trigger
    {
    public:
        /// <summary>条件判定：返回 true 表示处于该状态。</summary>
        using Condition = std::function<bool(const UiElement&)>;
        /// <summary>状态 setter：active 为 true 时设置，为 false 时还原。</summary>
        using Setter = std::function<void(UiElement&, bool active)>;

        /// <summary>构造空触发器。</summary>
        Trigger() = default;

        /// <summary>按条件与 setter 构造。</summary>
        /// <param name="condition">条件。</param>
        /// <param name="setter">状态 setter。</param>
        Trigger(Condition condition, Setter setter)
            : conditionValue(std::move(condition))
            , setterValue(std::move(setter))
        {}

        /// <summary>生效时应用，失效时还原；状态未变化时不做多余工作。</summary>
        /// <param name="element">目标控件。</param>
        void Update(UiElement& element)
        {
            if (conditionValue == nullptr || setterValue == nullptr) { return; }
            const bool active = conditionValue(element);
            if (active == lastActive && initialized) { return; }
            initialized = true;
            lastActive = active;
            setterValue(element, active);
        }

        /// <summary>强制重新求值。</summary>
        /// <param name="element">目标控件。</param>
        void ForceUpdate(UiElement& element)
        {
            initialized = false;
            Update(element);
        }

        /// <summary>当前是否处于激活状态。</summary>
        [[nodiscard]] bool IsActive() const noexcept { return lastActive; }

    private:
        Condition conditionValue;
        Setter setterValue;
        bool lastActive = false;
        bool initialized = false;
    };

    /// <summary>一组触发器，按登记顺序依次求值。</summary>
    class TriggerCollection
    {
    public:
        /// <summary>追加一条触发器。</summary>
        /// <param name="condition">条件。</param>
        /// <param name="setter">setter。</param>
        void Add(Trigger::Condition condition, Trigger::Setter setter)
        {
            triggers.PushBack(Trigger(std::move(condition), std::move(setter)));
        }

        /// <summary>让全部触发器按当前状态求值。</summary>
        /// <param name="element">目标控件。</param>
        void UpdateAll(UiElement& element)
        {
            for (SizeType i = 0; i < triggers.Count(); ++i) { triggers[i].Update(element); }
        }

        /// <summary>强制全部重新求值。</summary>
        /// <param name="element">目标控件。</param>
        void ForceUpdateAll(UiElement& element)
        {
            for (SizeType i = 0; i < triggers.Count(); ++i) { triggers[i].ForceUpdate(element); }
        }

        /// <summary>触发器数量。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return triggers.Count(); }

        /// <summary>清空。</summary>
        void Clear() noexcept { triggers.Clear(); }

    private:
        Collections::List<Trigger> triggers;
    };

    /// <summary>一个具名视觉状态：进入时 setter(active=true)，离开时 false。</summary>
    class VisualState final
    {
    public:
        /// <summary>状态名。</summary>
        String Name;
        /// <summary>状态 setter（按添加顺序执行）。</summary>
        Collections::List<Trigger::Setter> Setters;

        /// <summary>构造 <c>VisualState</c>：按参数初始化实例。</summary>
        VisualState() = default;
        /// <summary>以名称构造。</summary>
        explicit VisualState(String name)
            : Name(std::move(name))
        {}

        /// <summary>追加一条 setter。</summary>
        void Add(Trigger::Setter setter) { Setters.PushBack(std::move(setter)); }
    };

    /// <summary>
    /// 视觉状态组（WPF VisualStateGroup 的简化版）：同一时刻只有一个状态生效，
    /// 切换时先对旧状态执行 setter(false)，再对新状态执行 setter(true)。
    /// 不含过渡动画，调用方可在外层用 GuiAnimation 驱动颜色/数值变化。
    /// </summary>
    class VisualStateGroup final
    {
    public:
        /// <summary>组名（如 CommonStates）。</summary>
        String Name;

        /// <summary>添加一个空状态；同名状态不会重复创建。</summary>
        /// <param name="name">状态名。</param>
        void AddState(String name)
        {
            if (FindState(name.View()) >= 0) { return; }
            states.PushBack(VisualState(std::move(name)));
        }

        /// <summary>给指定状态追加 setter；状态不存在时先创建。</summary>
        /// <param name="name">状态名。</param>
        /// <param name="setter">setter。</param>
        void AddSetter(StringView name, Trigger::Setter setter)
        {
            Int32 index = FindState(name);
            if (index < 0)
            {
                states.PushBack(VisualState(String(name)));
                index = static_cast<Int32>(states.Count()) - 1;
            }
            states[static_cast<SizeType>(index)].Add(std::move(setter));
        }

        /// <summary>切换到指定状态：先退出旧状态，再进入新状态。</summary>
        /// <param name="target">目标元素。</param>
        /// <param name="name">状态名。</param>
        /// <returns>状态确实变化返回 true；未知状态或同状态返回 false。</returns>
        bool SetState(UiElement& target, StringView name)
        {
            const Int32 next = FindState(name);
            if (next < 0 || next == currentIndex) { return false; }
            ApplyState(target, currentIndex, false);
            currentIndex = next;
            currentName = states[static_cast<SizeType>(next)].Name;
            ApplyState(target, currentIndex, true);
            return true;
        }

        /// <summary>退出当前状态（对它的 setter 执行 active=false）。</summary>
        /// <param name="target">目标元素。</param>
        void Reset(UiElement& target)
        {
            ApplyState(target, currentIndex, false);
            currentIndex = -1;
            currentName = String();
        }

        /// <summary>当前状态名；未进入任何状态时为空。</summary>
        [[nodiscard]] const String& CurrentState() const noexcept { return currentName; }

        /// <summary>状态数量。</summary>
        [[nodiscard]] SizeType StateCount() const noexcept { return states.Count(); }

        /// <summary>查找状态下标；未找到返回 -1。</summary>
        [[nodiscard]] Int32 FindState(StringView name) const
        {
            const SizeType statesCount = states.Count();
            for (SizeType index = 0; index < statesCount; ++index)
            {
                if (states[index].Name.View() == name)
                {
                    return static_cast<Int32>(index);
                }
            }
            return -1;
        }

    private:
        /// <summary>对指定状态的全部 setter 执行 active。</summary>
        void ApplyState(UiElement& target, Int32 index, bool active) const
        {
            if (index < 0 || index >= static_cast<Int32>(states.Count())) { return; }
            const VisualState& state = states[static_cast<SizeType>(index)];
            for (SizeType i = 0; i < state.Setters.Count(); ++i)
            {
                if (state.Setters[i] != nullptr)
                {
                    state.Setters[i](target, active);
                }
            }
        }

        Collections::List<VisualState> states;
        String currentName;
        Int32 currentIndex = -1;
    };

    /// <summary>把触发器集合挂在控件上的便捷基类（每帧渲染前求值）。</summary>
    class TriggeredElement : public UiElement
    {
    public:
        /// <summary>渲染前先跑一遍触发器，再走正常绘制。</summary>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            Triggers.UpdateAll(*this);
            UiElement::RenderSelfAndChildren(context);
        }

        /// <summary>该元素的触发器集合。</summary>
        TriggerCollection Triggers;
    };
}  // namespace ASL::Gui
