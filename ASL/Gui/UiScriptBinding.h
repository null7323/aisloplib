#pragma once

// ============================================================================
//  ASL/Gui/UiScriptBinding.h
//  把 TypedScript 脚本绑定成 UI 动作（脚本运行 → GUI）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  UiRuntime 的动作是 std::function<void()>，TypedScript 是独立的 AST 解释器；
//  两者之间缺一层"点按钮 → 跑脚本 → 把结果写回控件"的胶水。没有它，每个
//  演示程序都要自己写一遍编译、运行、取值、转字符串、找控件的流程。
//
//  规则
//  * Attach 时编译脚本；编译失败返回 false 并保留诊断信息；
//  * 点击动作触发时重新执行顶层语句（脚本可读全局状态，但每次运行会重置）；
//  * 执行后读取名为 resultVariable 的全局变量，写入 outputName 指定的控件；
//  * 值转文本：int/float 十进制、bool 用 true/false、void 写空串。
//
//  边界
//  --------------------------------------------------------------------------
//  控件不存在或脚本出错时不写控件，返回 false；stepLimit 默认 100 万步。
// ============================================================================

#include "../Scripting/TypedScript.h"
#include "UiRuntime.h"

namespace ASL::Gui
{
    /// <summary>脚本驱动的 UI 动作绑定。</summary>
    class UiScriptBinding final
    {
    public:
        /// <summary>构造 <c>UiScriptBinding</c>：按参数初始化实例。</summary>
        UiScriptBinding() = default;

        /// <summary>编译脚本并绑定到 actionName，结果写入 outputName 控件。</summary>
        /// <param name="runtime">已构建文档的运行时。</param>
        /// <param name="actionName">触发动作的控件 name。</param>
        /// <param name="source">TypedScript 源码。</param>
        /// <param name="outputName">接收结果的控件 name（可为空 = 不写控件）。</param>
        /// <param name="resultVariable">结果变量名，默认 result。</param>
        /// <param name="stepLimit">单次执行步数上限。</param>
        [[nodiscard]] bool Attach(UiRuntime& runtime, StringView actionName,
                                   StringView source, StringView outputName,
                                   StringView resultVariable = StringView("result"),
                                   SizeType stepLimit = 1000000)
        {
            diagnostic_ = Scripting::TsDiagnostic{};
            if (!Scripting::TypedScriptProgram::Compile(source, program_, diagnostic_))
            {
                return false;
            }
            outputName_ = String(outputName);
            resultVariable_ = String(resultVariable);
            stepLimit_ = stepLimit;
            runtime_ = &runtime;
            lastError_ = false;
            runtime.Bind(actionName, [this]() { (void)Execute(); });
            return true;
        }

        /// <summary>最后一次执行是否成功。</summary>
        [[nodiscard]] bool LastSucceeded() const noexcept { return !lastError_; }

        /// <summary>编译期诊断。</summary>
        [[nodiscard]] const Scripting::TsDiagnostic& Diagnostic() const noexcept
        {
            return diagnostic_;
        }

        /// <summary>手动执行一次（便于测试与无 UI 场景）。</summary>
        [[nodiscard]] bool Execute()
        {
            if (runtime_ == nullptr) { return false; }
            Scripting::TsDiagnostic runtimeDiagnostic;
            if (!program_.Run(runtimeDiagnostic, stepLimit_))
            {
                diagnostic_ = runtimeDiagnostic;
                lastError_ = true;
                return false;
            }
            Scripting::TsValue value;
            if (!program_.GetGlobal(resultVariable_, value))
            {
                lastError_ = false;
                return true;   // 脚本没定义结果变量：视为成功但不写控件
            }
            if (!outputName_.IsEmpty())
            {
                (void)runtime_->SetText(outputName_, Format(value));
            }
            lastError_ = false;
            return true;
        }

    private:
        /// <summary>把脚本值转成文本。</summary>
        [[nodiscard]] static String Format(const Scripting::TsValue& value)
        {
            switch (value.Type)
            {
            case Scripting::TsType::Int:
                return IntToString(value.Int);
            case Scripting::TsType::Float:
                return FloatToString(value.Float);
            case Scripting::TsType::Bool:
                return String(value.Bool ? "true" : "false");
            default:
                return String();
            }
        }

        /// <summary>整数转文本。</summary>
        [[nodiscard]] static String IntToString(Int64 value)
        {
            if (value == 0) { return String("0"); }
            const bool negative = value < 0;
            UInt64 magnitude = negative ? static_cast<UInt64>(-(value + 1)) + 1u
                                        : static_cast<UInt64>(value);
            char digits[24] = {};
            SizeType count = 0;
            while (magnitude > 0 && count < 24)
            {
                digits[count++] = static_cast<char>('0' + static_cast<int>(magnitude % 10u));
                magnitude /= 10u;
            }
            String output;
            if (negative) { output += String("-"); }
            for (SizeType i = count; i > 0; --i)
            {
                output += String(StringView(&digits[i - 1], 1));
            }
            return output;
        }

        /// <summary>浮点转文本（六位小数，去尾零）。</summary>
        [[nodiscard]] static String FloatToString(Float64 value)
        {
            const bool negative = value < 0;
            Float64 magnitude = negative ? -value : value;
            const Int64 integerPart = static_cast<Int64>(magnitude);
            Int64 fraction = static_cast<Int64>((magnitude - static_cast<Float64>(integerPart))
                                                * 1000000.0 + 0.5);
            if (fraction >= 1000000) { fraction -= 1000000; }
            String output = negative ? String("-") : String();
            output += IntToString(integerPart);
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

        /// <summary>已编译脚本。</summary>
        Scripting::TypedScriptProgram program_;
        /// <summary>编译/运行诊断。</summary>
        Scripting::TsDiagnostic diagnostic_;
        /// <summary>绑定的运行时。</summary>
        UiRuntime* runtime_ = nullptr;
        /// <summary>结果控件名。</summary>
        String outputName_;
        /// <summary>结果变量名。</summary>
        String resultVariable_ = String("result");
        /// <summary>步数上限。</summary>
        SizeType stepLimit_ = 1000000;
        /// <summary>最近一次是否出错。</summary>
        bool lastError_ = false;
    };
}  // namespace ASL::Gui
