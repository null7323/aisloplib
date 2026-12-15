#pragma once

// ============================================================================
//  ASL/Gui/WebAppHost.h
//  类 Electron 的轻量应用宿主：标记 + 脚本 + 原生控件树 + HTML 快照
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  本项目已有三块零件：UiMarkup（声明界面）、UiRuntime（布局与命中）、
//  ScriptEngine（JS/TS 编译执行）。但它们各用各的，写一个"点按钮改文字"的
//  演示仍要手工串编译、注册宿主函数、绑动作、取控件。本类把这条链固定下来：
//  Load 解析界面并布局，RegisterHostApi 暴露 ui.* 桥，BindAction 编译事件
//  片段，ClickAt 派发，Snapshot 导出 HTML。
//
//  与 Electron 的差别（明确边界）
//  --------------------------------------------------------------------------
//  * 没有 Chromium：界面是本项目的控件树，不是 HTML/CSS 引擎；
//  * 脚本是 JS 子集（字节码 VM），不是 V8；
//  * 进程模型是单进程、无线程隔离；IPC 退化为直接函数调用。
//  因此它是"同构的轻量外壳"，适合工具类应用，不适合承载任意网页。
//
//  规则
//  --------------------------------------------------------------------------
//  * 宿主 API 全部是全局函数，命名 ui 前缀：uiSetText / uiGetText /
//    uiSetNumber / uiGetNumber / uiSetChecked / uiChecked / uiValue / uiLog；
//  * BindAction 的片段在每次点击时重新执行（无跨点击脚本状态，状态放控件）；
//  * 编译失败不改动已绑定的动作，LastError 给出诊断摘要。
// ============================================================================

#include "../Scripting/NativeInterop.h"
#include "../Scripting/ScriptEngine.h"
#include "UiHtmlGenerator.h"
#include "UiRuntime.h"

namespace ASL::Gui
{
    /// <summary>轻量应用宿主。</summary>
    class WebAppHost final
    {
    public:
        /// <summary>构造并注册 ui.* 宿主函数。</summary>
        WebAppHost()
        {
            RegisterHostApi();
        }

        /// <summary>加载标记并完成首次布局。</summary>
        [[nodiscard]] bool Load(StringView markupSource, Float32 width, Float32 height)
        {
            CodeDom::UiMarkupDocument document;
            CodeDom::UiMarkupDiagnostic diagnostic;
            if (!CodeDom::UiMarkup::Build(markupSource, document, diagnostic))
            {
                lastError_ = String("markup: line ");
                lastError_ += IntegerToString(diagnostic.Line);
                return false;
            }
            if (!runtime_.SetDocument(std::move(document)))
            {
                lastError_ = String("markup: invalid document");
                return false;
            }
            width_ = width;
            height_ = height;
            runtime_.Layout(width_, height_);
            return true;
        }

        /// <summary>执行一段主脚本（通常用于初始化控件）。</summary>
        [[nodiscard]] bool RunMainScript(StringView source,
                                          Scripting::ScriptLanguage language =
                                              Scripting::ScriptLanguage::JavaScript)
        {
            const Scripting::ScriptModule module = engine_.Compile(language, source);
            Scripting::ScriptResult result;
            if (!engine_.Execute(module, result))
            {
                lastError_ = result.Error;
                return false;
            }
            log_ += result.Output;
            return true;
        }

        /// <summary>把事件片段绑定到控件 name。</summary>
        [[nodiscard]] bool BindAction(StringView controlName, StringView script)
        {
            if (runtime_.Find(controlName) == nullptr)
            {
                lastError_ = String("no such control: ") + String(controlName);
                return false;
            }
            const Scripting::ScriptModule module = engine_.Compile(
                Scripting::ScriptLanguage::JavaScript, script);
            if (module.Success == false)
            {
                lastError_ = String("script compile failed");
                return false;
            }
            const SizeType index = actions_.size();
            actions_.push_back(module);
            runtime_.Bind(controlName, [this, index]() { ExecuteAction(index); });
            return true;
        }

        /// <summary>把脚本闭包绑定成控件事件处理器。</summary>
        /// <remarks>
        /// 源码的最后表达式可以是箭头函数（推荐）：
        /// <c>() =&gt; { uiSetNumber("count", uiGetNumber("count") + 1); }</c>；
        /// 也可以定义 <c>function handler()</c> 或 <c>let handler = ...</c>，
        /// 宿主按 handler / onClick / 最后表达式 的顺序取函数值。
        /// 与 BindAction 的区别：处理器是**闭包**，可在多次点击间持有捕获状态，
        /// 且宿主与脚本之间是真正的函数值互操作，而不是每次重跑一段源码。
        /// </remarks>
        [[nodiscard]] bool BindHandler(StringView controlName, StringView scriptSource)
        {
            if (runtime_.Find(controlName) == nullptr)
            {
                lastError_ = String("no such control: ") + String(controlName);
                return false;
            }
            // 清掉上一次绑定可能留下的同名全局，否则回退查找会捡到旧闭包，
            // 表现为"新脚本没产出函数却绑定成功"。
            engine_.SetGlobal(StringView("handler"), Scripting::ScriptValue::Undefined());
            engine_.SetGlobal(StringView("onClick"), Scripting::ScriptValue::Undefined());
            auto module = std::make_shared<Scripting::ScriptModule>(
                engine_.Compile(Scripting::ScriptLanguage::JavaScript, scriptSource));
            if (module->Success == false)
            {
                lastError_ = String("script compile failed");
                return false;
            }
            Scripting::ScriptResult result;
            if (!engine_.Execute(*module, result))
            {
                lastError_ = result.Error;
                return false;
            }
            log_ += result.Output;
            Scripting::ScriptValue function = result.Value;
            if (function.Type() != Scripting::ScriptType::Function)
            {
                function = engine_.GetGlobal(StringView("handler"));
            }
            if (function.Type() != Scripting::ScriptType::Function)
            {
                function = engine_.GetGlobal(StringView("onClick"));
            }
            Scripting::ScriptCallable callable(module, function);
            if (!callable.IsValid())
            {
                lastError_ = String("script did not yield a function");
                return false;
            }
            handlers_.push_back(callable);
            const SizeType index = handlers_.size() - 1;
            runtime_.Bind(controlName, [this, index]() { InvokeHandler(index); });
            return true;
        }

        /// <summary>在坐标处点击并派发动作。</summary>
        [[nodiscard]] bool ClickAt(Float32 x, Float32 y)
        {
            return runtime_.ClickAt(x, y);
        }

        /// <summary>导出 HTML 快照（用于评审 / 回归）。</summary>
        [[nodiscard]] String Snapshot(StringView title = StringView("ASL App"))
        {
            return UiHtmlGenerator::Generate(runtime_, width_, height_, title);
        }

        /// <summary>控件树运行时。</summary>
        [[nodiscard]] UiRuntime& Runtime() noexcept { return runtime_; }

        /// <summary>最近一次错误。</summary>
        [[nodiscard]] const String& LastError() const noexcept { return lastError_; }

        /// <summary>脚本 print 的累积输出。</summary>
        [[nodiscard]] const String& Log() const noexcept { return log_; }

    private:
        /// <summary>执行第 index 个动作片段。</summary>
        void ExecuteAction(SizeType index)
        {
            if (index >= actions_.size()) { return; }
            Scripting::ScriptResult result;
            if (!engine_.Execute(actions_[index], result))
            {
                lastError_ = result.Error;
                return;
            }
            log_ += result.Output;
            // 动作改了控件文本/尺寸后要重排，否则下一次 HitTest 仍用旧边界
            // （表现为"点第二次没反应"）。等价于浏览器的 reflow。
            runtime_.Layout(width_, height_);
        }

        /// <summary>调用第 index 个脚本闭包处理器。</summary>
        void InvokeHandler(SizeType index)
        {
            if (index >= handlers_.size()) { return; }
            Scripting::ScriptResult result;
            if (!handlers_[index].Call(engine_, result))
            {
                lastError_ = result.Error;
                return;
            }
            log_ += result.Output;
            runtime_.Layout(width_, height_);
        }

        /// <summary>注册 ui.* 宿主函数。</summary>
        void RegisterHostApi()
        {
            engine_.RegisterFunction(StringView("uiSetText"),
                [this](Scripting::ScriptRuntime&, const Scripting::ScriptValue* args,
                       SizeType count) -> Scripting::ScriptValue
                {
                    if (count >= 2)
                    {
                        (void)runtime_.SetText(ToString(args[0]), ToString(args[1]));
                    }
                    return Scripting::ScriptValue::Undefined();
                });
            engine_.RegisterFunction(StringView("uiGetText"),
                [this](Scripting::ScriptRuntime&, const Scripting::ScriptValue* args,
                       SizeType count) -> Scripting::ScriptValue
                {
                    const String text = (count >= 1) ? ReadText(ToString(args[0])) : String();
                    return Scripting::ScriptValue::Text(text);
                });
            engine_.RegisterFunction(StringView("uiSetNumber"),
                [this](Scripting::ScriptRuntime&, const Scripting::ScriptValue* args,
                       SizeType count) -> Scripting::ScriptValue
                {
                    if (count >= 2)
                    {
                        (void)runtime_.SetText(ToString(args[0]),
                            FormatNumber(Scripting::ScriptRuntime::ToNumber(args[1])));
                    }
                    return Scripting::ScriptValue::Undefined();
                });
            engine_.RegisterFunction(StringView("uiGetNumber"),
                [this](Scripting::ScriptRuntime&, const Scripting::ScriptValue* args,
                       SizeType count) -> Scripting::ScriptValue
                {
                    // 先把控件文本读出来再解析；直接解析 args[0] 会拿到控件名。
                    const Float64 value = (count >= 1)
                        ? ParseNumber(ReadText(ToString(args[0]))) : 0.0;
                    return Scripting::ScriptValue::Number(value);
                });
            engine_.RegisterFunction(StringView("uiSetChecked"),
                [this](Scripting::ScriptRuntime&, const Scripting::ScriptValue* args,
                       SizeType count) -> Scripting::ScriptValue
                {
                    if (count >= 2)
                    {
                        (void)runtime_.SetChecked(ToString(args[0]),
                            Scripting::ScriptRuntime::ToNumber(args[1]) != 0.0);
                    }
                    return Scripting::ScriptValue::Undefined();
                });
            engine_.RegisterFunction(StringView("uiChecked"),
                [this](Scripting::ScriptRuntime&, const Scripting::ScriptValue* args,
                       SizeType count) -> Scripting::ScriptValue
                {
                    const bool value = (count >= 1) && runtime_.IsChecked(ToString(args[0]));
                    return Scripting::ScriptValue::Boolean(value);
                });
            engine_.RegisterFunction(StringView("uiValue"),
                [this](Scripting::ScriptRuntime&, const Scripting::ScriptValue* args,
                       SizeType count) -> Scripting::ScriptValue
                {
                    const Float64 value = (count >= 1)
                        ? static_cast<Float64>(runtime_.GetValue(ToString(args[0]))) : 0.0;
                    return Scripting::ScriptValue::Number(value);
                });
            engine_.RegisterFunction(StringView("uiLog"),
                [this](Scripting::ScriptRuntime&, const Scripting::ScriptValue* args,
                       SizeType count) -> Scripting::ScriptValue
                {
                    if (count >= 1) { log_ += ToString(args[0]); }
                    return Scripting::ScriptValue::Undefined();
                });
        }

        /// <summary>脚本值转字符串。</summary>
        [[nodiscard]] static String ToString(const Scripting::ScriptValue& value)
        {
            if (value.IsString()) { return value.AsString(); }
            return FormatNumber(Scripting::ScriptRuntime::ToNumber(value));
        }

        /// <summary>读取控件文本。</summary>
        [[nodiscard]] String ReadText(const String& name) const
        {
            Graphics::Ui::UiElement* element = runtime_.Find(name.View());
            if (auto* block = dynamic_cast<Graphics::Ui::TextBlock*>(element))
            {
                return block->Text();
            }
            if (auto* button = dynamic_cast<Graphics::Ui::Button*>(element))
            {
                return button->Text();
            }
            if (auto* box = dynamic_cast<Graphics::Ui::TextBox*>(element))
            {
                return box->Text();
            }
            return String();
        }

        /// <summary>文本转数值（非法按 0）。</summary>
        [[nodiscard]] static Float64 ParseNumber(const String& text)
        {
            const std::string raw(text.Data(), text.Length());
            return std::strtod(raw.c_str(), nullptr);
        }

        /// <summary>数值格式化（整数不带小数点）。</summary>
        [[nodiscard]] static String FormatNumber(Float64 value)
        {
            const bool negative = value < 0;
            Float64 magnitude = negative ? -value : value;
            const Int64 integerPart = static_cast<Int64>(magnitude);
            Int64 fraction = static_cast<Int64>((magnitude - static_cast<Float64>(integerPart))
                                                * 1000000.0 + 0.5);
            if (fraction >= 1000000) { fraction -= 1000000; }
            String output = negative ? String("-") : String();
            output += IntegerToString(integerPart);
            if (fraction != 0)
            {
                char digits[6] = {};
                for (SizeType i = 0; i < 6; ++i)
                {
                    digits[5 - i] = static_cast<char>('0' + static_cast<int>(fraction % 10));
                    fraction /= 10;
                }
                SizeType length = 6;
                while (length > 0 && digits[length - 1] == '0') { --length; }
                output += String(".");
                output += String(StringView(digits, length));
            }
            return output;
        }

        /// <summary>整数转文本。</summary>
        [[nodiscard]] static String IntegerToString(Int64 value)
        {
            if (value == 0) { return String("0"); }
            char digits[24] = {};
            SizeType count = 0;
            while (value > 0 && count < 24)
            {
                digits[count++] = static_cast<char>('0' + static_cast<int>(value % 10));
                value /= 10;
            }
            String output;
            for (SizeType i = count; i > 0; --i)
            {
                output += String(StringView(&digits[i - 1], 1));
            }
            return output;
        }

        /// <summary>控件运行时。</summary>
        UiRuntime runtime_;
        /// <summary>脚本引擎（含 ui.* 宿主函数）。</summary>
        Scripting::ScriptEngine engine_;
        /// <summary>已编译的事件片段。</summary>
        std::vector<Scripting::ScriptModule> actions_;
        /// <summary>已绑定的脚本闭包处理器。</summary>
        std::vector<Scripting::ScriptCallable> handlers_;
        /// <summary>画布宽。</summary>
        Float32 width_ = 320.0f;
        /// <summary>画布高。</summary>
        Float32 height_ = 200.0f;
        /// <summary>最近错误。</summary>
        String lastError_;
        /// <summary>脚本输出累积。</summary>
        String log_;
    };
}  // namespace ASL::Gui
