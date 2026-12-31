#pragma once

// ============================================================================
//  ASL/Scripting/ScriptEngine.h
//  门面：运行时把脚本源码编译为字节码并执行
//
//  典型用法
//  --------------------------------------------------------------------------
//      ASL::Scripting::ScriptEngine engine;
//      engine.RegisterFunction("hostAdd", [](auto& rt, const auto* args, auto n) {
//          return ASL::Scripting::ScriptValue::Number(
//              ASL::Scripting::ScriptRuntime::ToNumber(args[0]) +
//              ASL::Scripting::ScriptRuntime::ToNumber(args[1]));
//      });
//      auto module = engine.Compile(ASL::Scripting::ScriptLanguage::TypeScript,
//                                   "function fib(n: number): number { ... }");
//      ASL::Scripting::ScriptResult result;
//      engine.Execute(module, result);       // 编译产物可缓存复用
//
//  编译（源码 → 字节码）与执行（字节码 → 值）分离，因此同一份模块可以在
//  不同宿主变量下重复运行，也可以在运行时才决定要加载哪段脚本。
// ============================================================================

#include "../String.h"
#include "../Core/Delegate.h"
#include "BytecodeVerifier.h"
#include "JavaScriptCompiler.h"
#include "LuaCompiler.h"
#include "PythonCompiler.h"
#include "BrainfuckInterpreter.h"
#include "VirtualMachine.h"
#include "ScriptJit.h"

#include <string>
#include <utility>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>脚本语言前端。</summary>
    enum class ScriptLanguage : UInt8
    {
        /// <summary>JavaScript 子集。</summary>
        JavaScript = 0,
        /// <summary>TypeScript 子集（类型注解擦除 + 可选静态类型检查）。</summary>
        TypeScript = 1,
        /// <summary>Lua 子集。</summary>
        Lua = 2,
        /// <summary>Brainfuck（解释执行；Run 直接产出输出文本）。</summary>
        Brainfuck = 3,
        /// <summary>Python 3 子集（缩进块 + 共用字节码后端）。</summary>
        Python = 4,
    };

    /// <summary>一次执行的结果。</summary>
    struct ScriptResult final
    {
        /// <summary>编译与执行是否全部成功。</summary>
        bool Success = false;
        /// <summary>脚本最后一个表达式 / return 的值。</summary>
        ScriptValue Value;
        /// <summary>失败原因（编译失败为诊断摘要，运行失败为 VM 错误）。</summary>
        String Error;
        /// <summary>脚本 print 产生的输出。</summary>
        String Output;
        /// <summary>编译诊断。</summary>
        Collections::List<ScriptDiagnostic> Diagnostics;
    };

    /// <summary>脚本引擎：持有运行时状态、宿主函数与编译选项。</summary>
    class ScriptEngine final
    {
    private:
        ScriptRuntime runtime;
        bool typeChecking = true;
        ScriptHotPathOptions hotPathOptions;
        ScriptHotPathReport hotPathReport;
        ScriptExecutionMode executionMode = ScriptExecutionMode::General;
        ScriptJitCache jitCache;

    public:
        /// <summary>构造引擎并安装内建函数。</summary>
        ScriptEngine() = default;

        /// <summary>取运行时状态（用于构造数组 / 对象等复合值）。</summary>
        /// <returns>运行时引用。</returns>
        [[nodiscard]] ScriptRuntime& Runtime() noexcept { return runtime; }

        /// <summary>取运行时状态（只读）。</summary>
        /// <returns>运行时常量引用。</returns>
        [[nodiscard]] const ScriptRuntime& Runtime() const noexcept { return runtime; }

        /// <summary>设置宿主全局变量。</summary>
        /// <param name="name">变量名。</param>
        /// <param name="value">值。</param>
        void SetGlobal(const StringView& name, const ScriptValue& value)
        {
            // 不再中转 std::string：运行时的键查找用 string_view 透明比较，
            // 只有真正新增条目时才需要构造一次键。
            runtime.SetGlobal(name.ToStdView(), value);
        }

        /// <summary>读取全局变量。</summary>
        /// <param name="name">变量名。</param>
        /// <returns>变量值。</returns>
        [[nodiscard]] ScriptValue GetGlobal(const StringView& name) const
        {
            return runtime.GetGlobal(name.ToStdView());
        }

        /// <summary>枚举全部全局名（内建 + 脚本 + 宿主注册）。</summary>
        /// <returns>名字列表（创建顺序）。</returns>
        [[nodiscard]] std::vector<String> GlobalNames() const
        {
            return runtime.GlobalNames();
        }

        /// <summary>是否存在指定全局。</summary>
        /// <param name="name">名字。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool HasGlobal(const StringView& name) const
        {
            return runtime.HasGlobal(name.ToStdView());
        }

        /// <summary>删除指定全局（内建函数同样可删）。</summary>
        /// <param name="name">名字。</param>
        /// <returns>删除成功返回 true。</returns>
        bool RemoveGlobal(const StringView& name)
        {
            return runtime.RemoveGlobal(name.ToStdView());
        }

        /// <summary>注册宿主函数，脚本可直接调用。</summary>
        /// <param name="name">脚本可见的名字。</param>
        /// <param name="function">C++ 回调。</param>
        void RegisterFunction(const StringView& name, HostFunction function)
        {
            runtime.RegisterHost(StdString(name), std::move(function));
        }

        /// <summary>注册零类型擦除的原生函数（避免 Delegate 的间接调用）。</summary>
        /// <param name="name">脚本可见的名字。</param>
        /// <param name="callback">函数指针。</param>
        /// <param name="context">宿主上下文，可为 nullptr。</param>
        void RegisterNative(const StringView& name, NativeCallback callback,
                            void* context = nullptr)
        {
            runtime.RegisterNative(StdString(name), callback, context);
        }

        /// <summary>开关 TypeScript 静态类型检查。</summary>
        /// <param name="enabled">是否启用。</param>
        void SetTypeChecking(bool enabled) noexcept { typeChecking = enabled; }

        /// <summary>设置脚本执行模式（一般 / 优化）。</summary>
        /// <param name="mode">执行模式，默认 <c>General</c>。</param>
        /// <remarks>
        /// <c>General</c> 只做静态优化与解释执行，无运行期插装、不申请可执行页；
        /// <c>Optimized</c> 启用回边插装、热点循环 x86-64 机器码 JIT、数值类型守卫
        /// 与守卫失败回退。两种模式对受支持脚本产生完全相同的结果。
        /// </remarks>
        void SetExecutionMode(ScriptExecutionMode mode) noexcept { executionMode = mode; }

        /// <summary>读取当前脚本执行模式。</summary>
        /// <returns>执行模式。</returns>
        [[nodiscard]] ScriptExecutionMode ExecutionMode() const noexcept
        {
            return executionMode;
        }

        /// <summary>设置优化模式下触发循环 JIT 的回边命中阈值。</summary>
        /// <param name="threshold">阈值，默认 256；0 按 1 处理。</param>
        void SetJitHotThreshold(UInt32 threshold) noexcept
        {
            jitCache.SetHotThreshold(threshold);
        }

        /// <summary>读取循环 JIT 热点阈值。</summary>
        /// <returns>阈值。</returns>
        [[nodiscard]] UInt32 JitHotThreshold() const noexcept
        {
            return jitCache.HotThreshold();
        }

        /// <summary>设置入口类型守卫连续失败多少次后禁用该循环的 JIT。</summary>
        /// <param name="count">上限，默认 4。</param>
        void SetJitMaxDeopts(UInt32 count) noexcept
        {
            jitCache.SetMaxDeopts(count);
        }

        /// <summary>读取优化模式的 JIT / 插装统计。</summary>
        /// <returns>统计引用。</returns>
        [[nodiscard]] const ScriptJitStatistics& JitStatistics() const noexcept
        {
            return jitCache.Statistics();
        }

        /// <summary>清空 JIT 代码缓存与统计（下次执行重新插装、重新编译）。</summary>
        void ResetJitCache() noexcept
        {
            jitCache.Clear();
        }

        /// <summary>
        /// 启用或关闭脚本堆垃圾回收（标记-清除 + 空闲槽复用 + 压缩）。
        /// </summary>
        /// <param name="enabled">启用为 true；默认关闭（池只追加，行为与旧版一致）。</param>
        /// <param name="threshold">自动回收阈值（累计分配次数，0 表示只允许显式回收）。</param>
        /// <remarks>
        /// 启用后，数组 / 对象 / 函数 / 闭包环境里不可达的槽会被回收复用，池容量随之压缩。
        /// 宿主持有的句柄（回调、绑定对象等）必须先 <see cref="PinValue"/>，否则槽位被复用后
        /// 宿主会读到不相干的对象。
        /// </remarks>
        void SetGarbageCollectorEnabled(bool enabled, UInt64 threshold = 65536) noexcept
        {
            runtime.SetGarbageCollectorEnabled(enabled);
            runtime.SetGcThreshold(enabled ? threshold : 0);
        }

        /// <summary>垃圾回收是否启用。</summary>
        /// <returns>启用时返回 true。</returns>
        [[nodiscard]] bool GarbageCollectorEnabled() const noexcept
        {
            return runtime.GarbageCollectorEnabled();
        }

        /// <summary>立即执行一轮标记-清除（未启用 GC 时返回 false）。</summary>
        /// <returns>执行了回收返回 true。</returns>
        bool CollectGarbage() { return runtime.CollectGarbage(); }

        /// <summary>把值固定为 GC 根（宿主持有句柄时必须调用）。</summary>
        /// <param name="value">要固定的值。</param>
        void PinValue(const ScriptValue& value) { runtime.PinValue(value); }

        /// <summary>取消固定。</summary>
        /// <param name="value">要取消固定的值。</param>
        void UnpinValue(const ScriptValue& value) { runtime.UnpinValue(value); }

        /// <summary>垃圾回收统计。</summary>
        /// <returns>统计引用。</returns>
        [[nodiscard]] const ScriptRuntime::ScriptGcStatistics& GcStatistics() const noexcept
        {
            return runtime.GcStatistics();
        }

        /// <summary>设置单次执行的最大指令数。</summary>
        /// <param name="limit">步数上限。</param>
        void SetMaxSteps(SizeType limit) noexcept { runtime.SetMaxSteps(limit); }

        /// <summary>开关执行期热点采样（基本块命中 / 回边）。</summary>
        /// <param name="enabled">是否启用。</param>
        /// <param name="threshold">判定"热块"的执行次数阈值。</param>
        /// <remarks>
        /// 默认关闭，关闭时 VM 主循环只有一次布尔判断，不分配任何采样表。
        /// 打开后每次 Execute 会给出按基本块聚合的执行次数与回边次数，
        /// 是后续局部 JIT / 预解码的输入，而不改变执行语义。
        /// </remarks>
        void SetHotPathProfiling(bool enabled, UInt32 threshold = 1024) noexcept
        {
            hotPathOptions.Enabled = enabled;
            hotPathOptions.Threshold = threshold;
        }

        /// <summary>最近一次执行的热点报告（未启用采样时为空）。</summary>
        /// <returns>热点报告。</returns>
        [[nodiscard]] const ScriptHotPathReport& HotPathReport() const noexcept
        {
            return hotPathReport;
        }

        /// <summary>取脚本输出。</summary>
        /// <returns>print 累积的文本。</returns>
        [[nodiscard]] const String& Output() const noexcept { return runtime.Output(); }

        /// <summary>清空脚本输出。</summary>
        void ClearOutput() { runtime.ClearOutput(); }

        /// <summary>把源码编译为可缓存的字节码模块。</summary>
        /// <param name="language">语言前端。</param>
        /// <param name="source">源码文本。</param>
        /// <returns>编译产物；Success 表示无诊断错误。</returns>
        [[nodiscard]] ScriptModule Compile(ScriptLanguage language,
                                            const StringView& source) const
        {
            const std::string text(source.Data() == nullptr
                                       ? std::string()
                                       : std::string(source.Data(), source.Length()));
            switch (language)
            {
            case ScriptLanguage::TypeScript:
                return JavaScriptCompiler::Compile(text, true, typeChecking);
            case ScriptLanguage::Lua:
                return LuaCompiler::Compile(text);
            case ScriptLanguage::Python:
                return PythonCompiler::Compile(text);
            case ScriptLanguage::Brainfuck:
            {
                // Brainfuck 不走字节码后端：Compile 显式拒绝，Run 会直接解释
                ScriptModule module;
                ScriptDiagnostic diagnostic;
                diagnostic.Line = 1;
                diagnostic.Column = 1;
                diagnostic.Message = String("Brainfuck 不生成字节码，请用 RunBrainfuck");
                module.Diagnostics.PushBack(diagnostic);
                return module;
            }
            case ScriptLanguage::JavaScript:
            default:
                return JavaScriptCompiler::Compile(text, false, false);
            }
        }

        /// <summary>执行已编译的模块。</summary>
        /// <param name="module">编译产物。</param>
        /// <param name="result">执行结果。</param>
        /// <returns>是否成功。</returns>
        bool Execute(const ScriptModule& module, ScriptResult& result)
        {
            result = ScriptResult{};
            hotPathReport = ScriptHotPathReport{};
            result.Diagnostics = module.Diagnostics;
            if (!module.Success)
            {
                result.Error = MakeScriptString(CompileErrorMessage(module));
                result.Output = runtime.Output();
                return false;
            }
            std::string error;
            if (!BytecodeVerifier::Verify(module, error))
            {
                result.Error = MakeScriptString(error);
                result.Output = runtime.Output();
                return false;
            }
            runtime.BindNames(&module.Names.Names());
            if (!VirtualMachine::Execute(runtime, module, result.Value, error, module.LuaSemantics,
                                         hotPathOptions.Enabled ? &hotPathOptions : nullptr,
                                         &hotPathReport,
                                         executionMode == ScriptExecutionMode::Optimized
                                             ? &jitCache : nullptr))
            {
                result.Error = MakeScriptString(error);
                result.Output = runtime.Output();
                return false;
            }
            result.Success = true;
            result.Output = runtime.Output();
            return true;
        }

        /// <summary>
        /// 调用脚本函数（宿主 → 脚本）。典型用途：把 GUI 事件、定时器、
        /// 网络回调送回脚本闭包。
        /// </summary>
        /// <param name="module">该函数所属的编译产物（闭包自带函数体时可传空模块）。</param>
        /// <param name="function">函数值（由脚本返回或存入宿主变量）。</param>
        /// <param name="arguments">实参数组。</param>
        /// <param name="result">执行结果（Value 为返回值）。</param>
        /// <returns>是否成功。</returns>
        /// <remarks>
        /// 允许在脚本执行期间嵌套调用（VM 会保存并恢复外层栈与调用帧），
        /// 因此窗口消息循环里直接派发点击是安全的。
        /// </remarks>
        bool Invoke(const ScriptModule& module, const ScriptValue& function,
                    const std::vector<ScriptValue>& arguments, ScriptResult& result)
        {
            result = ScriptResult{};
            std::string error;
            const ScriptValue* data = arguments.empty() ? nullptr : arguments.data();
            if (!VirtualMachine::Invoke(runtime, module, function, data, arguments.size(),
                                       result.Value, error, module.LuaSemantics,
                                       executionMode == ScriptExecutionMode::Optimized
                                           ? &jitCache : nullptr))
            {
                result.Error = MakeScriptString(error);
                result.Output = runtime.Output();
                return false;
            }
            result.Success = true;
            result.Output = runtime.Output();
            return true;
        }

        /// <summary>调用脚本函数（无参便捷重载）。</summary>
        /// <param name="module">编译产物。</param>
        /// <param name="function">函数值。</param>
        /// <param name="result">执行结果。</param>
        /// <returns>是否成功。</returns>
        bool Invoke(const ScriptModule& module, const ScriptValue& function, ScriptResult& result)
        {
            return Invoke(module, function, std::vector<ScriptValue>(), result);
        }

        /// <summary>按全局名调用脚本函数（宿主事件 → 脚本入口的常用形式）。</summary>
        /// <param name="module">该函数所属的编译产物。</param>
        /// <param name="name">全局函数名。</param>
        /// <param name="arguments">实参数组。</param>
        /// <param name="result">执行结果（Value 为返回值）。</param>
        /// <returns>名字存在且可调用并执行成功时 true。</returns>
        bool InvokeByName(const ScriptModule& module, const StringView& name,
                          const std::vector<ScriptValue>& arguments, ScriptResult& result)
        {
            const ScriptValue function = GetGlobal(name);
            if (function.Type() != ScriptType::Function &&
                function.Type() != ScriptType::Native)
            {
                result = ScriptResult{};
                result.Error = MakeScriptString("global is not callable: " + StdString(name));
                result.Output = runtime.Output();
                return false;
            }
            return Invoke(module, function, arguments, result);
        }

        /// <summary>按全局名调用无参脚本函数。</summary>
        /// <param name="module">编译产物。</param>
        /// <param name="name">全局函数名。</param>
        /// <param name="result">执行结果。</param>
        /// <returns>是否成功。</returns>
        bool InvokeByName(const ScriptModule& module, const StringView& name,
                          ScriptResult& result)
        {
            return InvokeByName(module, name, std::vector<ScriptValue>(), result);
        }

        /// <summary>编译并立即执行（便捷入口）。</summary>
        /// <param name="language">语言前端。</param>
        /// <param name="source">源码文本。</param>
        /// <param name="result">执行结果。</param>
        /// <returns>是否成功。</returns>
        bool Run(ScriptLanguage language, const StringView& source, ScriptResult& result)
        {
            if (language == ScriptLanguage::Brainfuck)
            {
                return RunBrainfuck(source, StringView(), result);
            }
            const ScriptModule module = Compile(language, source);
            return Execute(module, result);
        }

        /// <summary>直接解释一段 Brainfuck（附加语言入口，非字节码 VM 路径）。</summary>
        /// <param name="program">程序文本。</param>
        /// <param name="input">输入文本（',' 读取）。</param>
        /// <param name="result">执行结果；Output 为程序输出。</param>
        /// <returns>成功返回 true。</returns>
        bool RunBrainfuck(const StringView& program, const StringView& input,
                          ScriptResult& result)
        {
            result = ScriptResult();
            const BrainfuckResult run = BrainfuckInterpreter::Run(program, input);
            result.Success = run.Success;
            result.Output = run.Output;
            result.Value = ScriptValue::Text(run.Output);
            if (!run.Success) { result.Error = String("brainfuck execution failed"); }
            return run.Success;
        }

    private:
        /// <summary>把 StringView 转为 std::string。</summary>
        /// <param name="text">文本视图。</param>
        /// <returns>字符串。</returns>
        [[nodiscard]] static std::string StdString(const StringView& text)
        {
            return text.Data() == nullptr
                       ? std::string()
                       : std::string(text.Data(), text.Length());
        }

        /// <summary>汇总编译诊断为首条错误消息。</summary>
        /// <param name="module">编译产物。</param>
        /// <returns>错误文本。</returns>
        [[nodiscard]] static std::string CompileErrorMessage(const ScriptModule& module)
        {
            if (module.Diagnostics.IsEmpty()) { return "compile failed"; }
            const ScriptDiagnostic& first = module.Diagnostics.Front();
            return "compile error at " + std::to_string(first.Line) + ":" +
                   std::to_string(first.Column) + ": " + first.Message.ToStdString();
        }
    };
}  // namespace ASL::Scripting
