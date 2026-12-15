#pragma once

#include "Gui.h"
#include "../Core/Delegate.h"
#include "../Collections/Dictionary.h"
#include "../String.h"

namespace ASL::Gui
{
    /// <summary>可观察对象：WPF INotifyPropertyChanged 的 C++ 对应物。</summary>
    /// <remarks>
    /// 视图模型继承本类（或直接使用 PropertyBag），在属性变更后调用
    /// NotifyPropertyChanged；XAML 中的 {Binding X} 会自动重新读取并更新控件。
    /// </remarks>
    class ObservableObject
    {
    public:
        /// <summary>属性变更回调签名。</summary>
        using Handler = Delegate<void(const ObservableObject&, StringView)>;
        /// <summary>订阅令牌。</summary>
        using Token = DelegateList<void(const ObservableObject&, StringView)>::Token;

        /// <summary>构造 <c>ObservableObject</c>：按参数初始化实例。</summary>
        ObservableObject() = default;
        /// <summary>构造 <c>ObservableObject</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ObservableObject&amp;</c>。</param>
        ObservableObject(const ObservableObject&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ObservableObject&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ObservableObject& operator=(const ObservableObject&) = delete;
        /// <summary>析构通知：订阅者据此避免在对象销毁后回调/退订。</summary>
        virtual ~ObservableObject() { (void)Destroying.Invoke(); }

        /// <summary>析构通知（先于成员销毁触发）。</summary>
        DelegateList<void()> Destroying;

        /// <summary>订阅属性变更。</summary>
        /// <param name="handler">回调。</param>
        /// <returns>令牌。</returns>
        Token AddPropertyChangedHandler(Handler handler)
        {
            return handlers.Add(std::move(handler));
        }

        /// <summary>取消订阅。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>成功移除返回 true。</returns>
        bool RemovePropertyChangedHandler(Token token) { return handlers.Remove(token); }

        /// <summary>读取属性值（字符串形式，供 XAML setter 解析）。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="output">输出值。</param>
        /// <returns>属性存在返回 true。</returns>
        [[nodiscard]] virtual bool TryGetProperty(StringView name, String& output) const
        {
            (void)name;
            (void)output;
            return false;
        }

        /// <summary>写回属性（双向绑定用）。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="value">新值。</param>
        /// <returns>属性存在且写入成功返回 true。</returns>
        [[nodiscard]] virtual bool TrySetProperty(StringView name, StringView value)
        {
            (void)name;
            (void)value;
            return false;
        }

        /// <summary>读取命令（供 {Binding Command} 绑定到按钮）。</summary>
        /// <param name="name">命令名。</param>
        /// <param name="output">输出命令。</param>
        /// <returns>命令存在返回 true。</returns>
        [[nodiscard]] virtual bool TryGetCommand(StringView name, GuiCommand& output) const
        {
            (void)name;
            (void)output;
            return false;
        }

        /// <summary>通知属性已变更（path 为空表示「全部属性」）。</summary>
        /// <param name="name">属性名；空表示全部。</param>
        void NotifyPropertyChanged(StringView name)
        {
            (void)handlers.Invoke(*this, name);
        }

    private:
        DelegateList<void(const ObservableObject&, StringView)> handlers;
    };

    /// <summary>字符串属性包：不需要为演示模型写一堆 getter 时的便捷实现。</summary>
    class PropertyBag final : public ObservableObject
    {
    public:
        /// <summary>设置（或覆盖）一个字符串属性并通知。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="value">属性值。</param>
        /// <returns>总是返回 true。</returns>
        bool Set(String name, String value)
        {
            values.InsertOrAssign(name, std::move(value));
            NotifyPropertyChanged(StringView());
            return true;
        }

        /// <summary>设置一个属性并指定变更名（性能更好，绑定只刷新相关控件）。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="value">属性值。</param>
        /// <param name="changedName">通知的属性名。</param>
        /// <returns>总是返回 true。</returns>
        bool Set(String name, String value, String changedName)
        {
            values.InsertOrAssign(name, std::move(value));
            NotifyPropertyChanged(StringView(changedName));
            return true;
        }

        /// <summary>移除属性。</summary>
        /// <param name="name">属性名。</param>
        /// <returns>原本存在返回 true。</returns>
        bool Remove(const String& name)
        {
            const bool existed = values.Contains(name);
            values.Remove(name);
            if (existed) { NotifyPropertyChanged(StringView(name)); }
            return existed;
        }

        /// <summary>读取属性。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="output">输出值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool TryGetProperty(StringView name, String& output) const override
        {
            const String key(name);
            const String* found = values.TryGetValue(key);
            if (found == nullptr) { return false; }
            output = *found;
            return true;
        }

        /// <summary>写回属性（双向绑定）。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="value">新值。</param>
        /// <returns>属性存在返回 true。</returns>
        [[nodiscard]] bool TrySetProperty(StringView name, StringView value) override
        {
            const String key(name);
            if (!values.Contains(key)) { return false; }
            values.InsertOrAssign(key, String(value));
            NotifyPropertyChanged(name);
            return true;
        }

        /// <summary>注册命令（可绑定函数）。</summary>
        /// <param name="name">命令名。</param>
        /// <param name="command">命令。</param>
        bool SetCommand(String name, GuiCommand command)
        {
            commands.InsertOrAssign(name, std::move(command));
            NotifyPropertyChanged(StringView(name));
            return true;
        }

        /// <summary>读取命令。</summary>
        /// <param name="name">命令名。</param>
        /// <param name="output">输出。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool TryGetCommand(StringView name, GuiCommand& output) const override
        {
            const String key(name);
            const GuiCommand* found = commands.TryGetValue(key);
            if (found == nullptr) { return false; }
            output = *found;
            return true;
        }

        /// <summary>属性数量。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return values.Count(); }

    private:
        Collections::Dictionary<String, String> values;
        Collections::Dictionary<String, GuiCommand> commands;
    };
}  // namespace ASL::Gui
