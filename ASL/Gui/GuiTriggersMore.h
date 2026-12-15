#pragma once

// ============================================================================
//  ASL/Gui/GuiTriggersMore.h
//  多条件触发器与数据触发器（WPF MultiTrigger / DataTrigger 的手感）
//
//  与 GuiTemplates.h 的 Trigger 分工：
//    * Trigger          —— 单个 bool 条件 → Setter(active)，适合 IsMouseOver；
//    * MultiTrigger     —— 多个条件 AND 后才激活，适合「焦点 + 类名」组合；
//    * DataTrigger      —— 取值函数 + 类型化期望值，适合文本/颜色/数值状态。
//
//  三者共用 GuiStyleValue 做值比较，因此自定义控件也能用同一套写法。
// ============================================================================

#ifndef ASL_GUI_GUITRIGGERSMORE_H
#define ASL_GUI_GUITRIGGERSMORE_H

#include "GuiTemplates.h"

#include <functional>

namespace ASL::Gui
{
    /// <summary>可组合的样式条件。</summary>
    class GuiCondition final
    {
    public:
        /// <summary>条件判定函数。</summary>
        using Predicate = std::function<bool(const UiElement&)>;

        /// <summary>空条件（永不成立）。</summary>
        GuiCondition() = default;

        /// <summary>按判定函数构造。</summary>
        /// <param name="predicate">判定函数。</param>
        /// <param name="description">调试描述。</param>
        GuiCondition(Predicate predicate, String description = String())
            : predicateValue(std::move(predicate))
            , description(std::move(description))
        {}

        /// <summary>判定元素是否满足条件。</summary>
        /// <param name="element">目标元素。</param>
        /// <returns>满足返回 true。</returns>
        [[nodiscard]] bool Matches(const UiElement& element) const
        {
            return predicateValue != nullptr && predicateValue(element);
        }

        /// <summary>是否有有效判定函数。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return predicateValue != nullptr; }

        /// <summary>调试描述。</summary>
        [[nodiscard]] const String& Description() const noexcept { return description; }

        /// <summary>StyleKey 相等条件。</summary>
        [[nodiscard]] static GuiCondition StyleKeyEquals(String expected)
        {
            return GuiCondition(
                [expected](const UiElement& element) { return element.StyleKey == expected; },
                String("StyleKey=") + expected);
        }

        /// <summary>样式类条件。</summary>
        [[nodiscard]] static GuiCondition HasClass(String className)
        {
            return GuiCondition(
                [className](const UiElement& element)
                { return element.HasClass(className.View()); },
                String("Class=") + className);
        }

        /// <summary>元素名条件。</summary>
        [[nodiscard]] static GuiCondition NameEquals(String expected)
        {
            return GuiCondition(
                [expected](const UiElement& element) { return element.Name == expected; },
                String("Name=") + expected);
        }

        /// <summary>控件类型条件。</summary>
        [[nodiscard]] static GuiCondition TypeEquals(String expected)
        {
            return GuiCondition(
                [expected](const UiElement& element)
                {
                    const char* name = element.GetTypeName();
                    return name != nullptr && expected == String(name);
                },
                String("Type=") + expected);
        }

        /// <summary>鼠标悬停条件。</summary>
        [[nodiscard]] static GuiCondition MouseOver()
        {
            return GuiCondition(
                [](const UiElement& element) { return element.IsMouseOver; },
                String("IsMouseOver"));
        }

        /// <summary>键盘焦点条件。</summary>
        [[nodiscard]] static GuiCondition KeyboardFocused()
        {
            return GuiCondition(
                [](const UiElement& element) { return element.IsKeyboardFocused; },
                String("IsKeyboardFocused"));
        }

        /// <summary>布尔属性条件。</summary>
        /// <param name="selector">取值函数。</param>
        /// <param name="expected">期望值。</param>
        [[nodiscard]] static GuiCondition Boolean(
            std::function<bool(const UiElement&)> selector, bool expected)
        {
            return GuiCondition(
                [selector, expected](const UiElement& element)
                { return selector != nullptr && selector(element) == expected; },
                String("Boolean"));
        }

        /// <summary>颜色属性条件。</summary>
        [[nodiscard]] static GuiCondition Color(
            std::function<Drawing::Color(const UiElement&)> selector,
            Drawing::Color expected)
        {
            return GuiCondition(
                [selector, expected](const UiElement& element)
                { return selector != nullptr && selector(element) == expected; },
                String("Color"));
        }

        /// <summary>整数属性条件。</summary>
        [[nodiscard]] static GuiCondition Integer(
            std::function<Int32(const UiElement&)> selector, Int32 expected)
        {
            return GuiCondition(
                [selector, expected](const UiElement& element)
                { return selector != nullptr && selector(element) == expected; },
                String("Integer"));
        }

    private:
        Predicate predicateValue;
        String description;
    };

    /// <summary>类型化值比较（DataTrigger 的条件判定）。</summary>
    /// <param name="left">左值。</param>
    /// <param name="right">右值。</param>
    /// <returns>类型与对应字段都相等时返回 true。</returns>
    [[nodiscard]] inline bool SameStyleValue(const GuiStyleValue& left,
                                             const GuiStyleValue& right)
    {
        if (left.Type != right.Type) { return false; }
        switch (left.Type)
        {
        case GuiStyleValue::Kind::Empty: return true;
        case GuiStyleValue::Kind::Color: return left.ColorValue == right.ColorValue;
        case GuiStyleValue::Kind::Int: return left.IntValue == right.IntValue;
        case GuiStyleValue::Kind::Float: return left.FloatValue == right.FloatValue;
        case GuiStyleValue::Kind::Bool: return left.BoolValue == right.BoolValue;
        case GuiStyleValue::Kind::Text: return left.TextValue == right.TextValue;
        case GuiStyleValue::Kind::Thickness:
            return left.ThicknessValue.Left == right.ThicknessValue.Left &&
                   left.ThicknessValue.Top == right.ThicknessValue.Top &&
                   left.ThicknessValue.Right == right.ThicknessValue.Right &&
                   left.ThicknessValue.Bottom == right.ThicknessValue.Bottom;
        default: return false;
        }
    }

    /// <summary>多条件触发器：全部条件同时成立才激活。</summary>
    class MultiTrigger final
    {
    public:
        /// <summary>追加一个条件（AND）。</summary>
        /// <param name="condition">条件。</param>
        void Add(GuiCondition condition) { conditions.PushBack(std::move(condition)); }

        /// <summary>设置状态切换回调。</summary>
        /// <param name="setter">setter。</param>
        void SetSetter(Trigger::Setter setter) { setterValue = std::move(setter); }

        /// <summary>按当前状态求值（状态未变时不重复调用 setter）。</summary>
        /// <param name="element">目标元素。</param>
        void Update(UiElement& element)
        {
            bool now = !conditions.IsEmpty();
            for (SizeType i = 0; i < conditions.Count() && now; ++i)
            {
                now = conditions[i].Matches(element);
            }
            if (initialized && now == active) { return; }
            initialized = true;
            active = now;
            if (setterValue != nullptr) { setterValue(element, active); }
        }

        /// <summary>强制重新求值。</summary>
        /// <param name="element">目标元素。</param>
        void ForceUpdate(UiElement& element)
        {
            initialized = false;
            Update(element);
        }

        /// <summary>当前是否激活。</summary>
        [[nodiscard]] bool IsActive() const noexcept { return active; }
        /// <summary>条件数量。</summary>
        [[nodiscard]] SizeType ConditionCount() const noexcept { return conditions.Count(); }
        /// <summary>清空条件。</summary>
        void Clear() noexcept { conditions.Clear(); }

    private:
        Collections::List<GuiCondition> conditions;
        Trigger::Setter setterValue;
        bool active = false;
        bool initialized = false;
    };

    /// <summary>数据触发器：取值与期望值相等时激活。</summary>
    class DataTrigger final
    {
    public:
        /// <summary>取值函数。</summary>
        using Selector = std::function<GuiStyleValue(const UiElement&)>;

        /// <summary>默认构造。</summary>
        DataTrigger() = default;

        /// <summary>按取值函数与期望值构造。</summary>
        /// <param name="selector">取值函数。</param>
        /// <param name="expected">期望值。</param>
        DataTrigger(Selector selector, GuiStyleValue expected)
            : selectorValue(std::move(selector))
            , expectedValue(std::move(expected))
        {}

        /// <summary>替换取值函数。</summary>
        /// <param name="selector">取值函数。</param>
        void SetSelector(Selector selector) { selectorValue = std::move(selector); }

        /// <summary>替换期望值。</summary>
        /// <param name="value">期望值。</param>
        void SetExpected(const GuiStyleValue& value) { expectedValue = value; }

        /// <summary>设置状态切换回调。</summary>
        /// <param name="setter">setter。</param>
        void SetSetter(Trigger::Setter setter) { setterValue = std::move(setter); }

        /// <summary>按当前状态求值。</summary>
        /// <param name="element">目标元素。</param>
        void Update(UiElement& element)
        {
            if (selectorValue == nullptr || expectedValue.IsEmpty()) { return; }
            const bool now = SameStyleValue(selectorValue(element), expectedValue);
            if (initialized && now == active) { return; }
            initialized = true;
            active = now;
            if (setterValue != nullptr) { setterValue(element, active); }
        }

        /// <summary>强制重新求值。</summary>
        /// <param name="element">目标元素。</param>
        void ForceUpdate(UiElement& element)
        {
            initialized = false;
            Update(element);
        }

        /// <summary>当前是否激活。</summary>
        [[nodiscard]] bool IsActive() const noexcept { return active; }

    private:
        Selector selectorValue;
        GuiStyleValue expectedValue;
        Trigger::Setter setterValue;
        bool active = false;
        bool initialized = false;
    };

    /// <summary>多条件触发器集合。</summary>
    class MultiTriggerCollection
    {
    public:
        /// <summary>新增触发器并返回引用，便于继续 Add 条件。</summary>
        /// <returns>新增的触发器。</returns>
        MultiTrigger& Add()
        {
            triggers.PushBack(MultiTrigger());
            return triggers[triggers.Count() - 1];
        }

        /// <summary>求值全部触发器。</summary>
        /// <param name="element">目标元素。</param>
        void UpdateAll(UiElement& element)
        {
            for (SizeType i = 0; i < triggers.Count(); ++i) { triggers[i].Update(element); }
        }

        /// <summary>强制求值全部触发器。</summary>
        /// <param name="element">目标元素。</param>
        void ForceUpdateAll(UiElement& element)
        {
            for (SizeType i = 0; i < triggers.Count(); ++i) { triggers[i].ForceUpdate(element); }
        }

        /// <summary>触发器数量。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return triggers.Count(); }
        /// <summary>清空。</summary>
        void Clear() noexcept { triggers.Clear(); }

    private:
        Collections::List<MultiTrigger> triggers;
    };

    /// <summary>数据触发器集合。</summary>
    class DataTriggerCollection
    {
    public:
        /// <summary>新增触发器。</summary>
        /// <param name="selector">取值函数。</param>
        /// <param name="expected">期望值。</param>
        void Add(DataTrigger::Selector selector, GuiStyleValue expected)
        {
            triggers.PushBack(DataTrigger(std::move(selector), std::move(expected)));
        }

        /// <summary>求值全部触发器。</summary>
        /// <param name="element">目标元素。</param>
        void UpdateAll(UiElement& element)
        {
            for (SizeType i = 0; i < triggers.Count(); ++i) { triggers[i].Update(element); }
        }

        /// <summary>强制求值全部触发器。</summary>
        /// <param name="element">目标元素。</param>
        void ForceUpdateAll(UiElement& element)
        {
            for (SizeType i = 0; i < triggers.Count(); ++i) { triggers[i].ForceUpdate(element); }
        }

        /// <summary>触发器数量。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return triggers.Count(); }
        /// <summary>清空。</summary>
        void Clear() noexcept { triggers.Clear(); }

    private:
        Collections::List<DataTrigger> triggers;
    };

    /// <summary>带全部三类触发器的元素：渲染前自动求值。</summary>
    class AdvancedTriggeredElement : public TriggeredElement
    {
    public:
        /// <summary>渲染前依次求值普通、多条件与数据触发器。</summary>
        /// <param name="context">绘制上下文。</param>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            MultiTriggers.UpdateAll(*this);
            DataTriggers.UpdateAll(*this);
            TriggeredElement::RenderSelfAndChildren(context);
        }

        /// <summary>多条件触发器集合。</summary>
        MultiTriggerCollection MultiTriggers;
        /// <summary>数据触发器集合。</summary>
        DataTriggerCollection DataTriggers;
    };

}  // namespace ASL::Gui

#endif  // ASL_GUI_GUITRIGGERSMORE_H
