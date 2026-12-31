#pragma once

// ============================================================================
//  ASL/Scripting/VirtualMachine.h
//  栈式字节码虚拟机
//
//  约定
//  --------------------------------------------------------------------------
//    * 赋值类指令（SetGlobal / SetLocal / SetField / SetIndex）保留被赋的值，
//      使 `a = b = 1` 这类表达式成立；语句级由编译器补一条 Pop；
//    * 调用约定：栈上依次为 callee, arg0..argN-1；返回时把栈截回 callee 之前，
//      再压入返回值；
//    * 每条指令消耗一步预算，超上限直接失败，脚本死循环不会挂住宿主；
//    * 所有栈访问都做边界检查，畸形字节码返回错误而不是 UB。
//
//  性能设计（都有基准数据支撑，见 docs 与工作日志）
//  --------------------------------------------------------------------------
//  1. 局部变量不单独分配：调用帧在操作数栈上划出一段窗口
//     [LocalBase, LocalBase + LocalCount)，形参本身就是窗口的前几格。
//     这样每次函数调用只做一次 resize，而不是 new 一个 vector ——
//     递归调用（fib 之类）不再产生 O(调用次数) 次堆分配。
//  2. 执行状态（栈、帧、模块、运行时、错误缓冲）全部收进 VirtualMachine
//     的成员，指令循环里不再逐条传递 8 个参数；同时避免每步构造闭包对象。
//  3. 出栈一律用移动语义：ScriptValue 含 ASL::String，拷贝会走引用计数 /
//     堆缓冲判定，热路径上是实打实的开销。
//  4. 每条指令只做一次 Tick，预算检查不会因为优化而放宽。
// ============================================================================

#include "Bytecode.h"
#include "HotPath.h"
#include "ScriptJit.h"

#include <cmath>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>栈式字节码虚拟机（对外只有静态 Execute，内部状态为实例私有）。</summary>
    class VirtualMachine final
    {
    public:
        /// <summary>执行编译产物。</summary>
        /// <param name="runtime">运行时状态。</param>
        /// <param name="module">编译产物。</param>
        /// <param name="result">脚本最后一个表达式的值。</param>
        /// <param name="error">失败原因。</param>
        /// <param name="jitCache">优化模式的循环 JIT 缓存；nullptr 表示一般脚本模式。</param>
        /// <returns>是否执行成功。</returns>
        static bool Execute(ScriptRuntime& runtime, const ScriptModule& module,
                            ScriptValue& result, std::string& error, bool luaMode = false,
                            const ScriptHotPathOptions* hotPath = nullptr,
                            ScriptHotPathReport* hotPathReport = nullptr,
                            ScriptJitCache* jitCache = nullptr)
        {
            VirtualMachine machine(runtime, module, luaMode, hotPath, hotPathReport, jitCache);
            const bool ok = machine.Run(result, error);
            // 无论成功失败都汇总一次，宿主总能拿到已执行部分的分布。
            machine.FinalizeProfile();
            return ok;
        }

    private:
        /// <summary>无效 chunk 下标。</summary>
        static constexpr UInt32 InvalidChunkIndex = 0xFFFFFFFFu;

        /// <summary>调用帧。</summary>
        struct Frame final
        {
            /// <summary>当前字节码块。</summary>
            const ScriptChunk* Chunk = nullptr;
            /// <summary>指令数组首地址（PushFrame 时缓存，热循环免一次间接寻址）。</summary>
            const Instruction* Code = nullptr;
            /// <summary>指令条数。</summary>
            SizeType CodeSize = 0;
            /// <summary>常量池首地址。</summary>
            const ScriptValue* Constants = nullptr;
            /// <summary>常量个数。</summary>
            SizeType ConstantCount = 0;
            /// <summary>指令指针。</summary>
            SizeType Ip = 0;
            /// <summary>返回时截断到的栈位置（callee 所在下标）。</summary>
            SizeType ReturnBase = 0;
            /// <summary>局部槽窗口的起始下标（形参从这一格开始）。</summary>
            SizeType LocalBase = 0;
            /// <summary>当前函数捕获的外层环境句柄。</summary>
            UInt32 Environment = ScriptValue::InvalidHandle;
            /// <summary>当前函数被提升的局部环境句柄。</summary>
            UInt32 LocalEnvironment = ScriptValue::InvalidHandle;
            /// <summary>当前字节码块在所属模块中的下标（跨模块调用时为原模块下标）。</summary>
            UInt32 ChunkIndex = InvalidChunkIndex;
            /// <summary>优化模式下的 JIT 块状态下标（-1 表示该块没有循环或未启用）。</summary>
            Int32 JitChunk = -1;
            /// <summary>按 IP 索引的循环提示表（大于 0 为循环头，小于 0 为回边，0 为无）。</summary>
            Int32* LoopHints = nullptr;
            /// <summary>循环提示表长度。</summary>
            SizeType LoopHintCount = 0;
            /// <summary>返回值交付方式：0 压入操作数栈，1 写全局槽，2 写调用者局部槽。</summary>
            UInt8 ReturnKind = 0;
            /// <summary>ReturnKind 非 0 时的目标槽号。</summary>
            Int32 ReturnSlot = -1;

            /// <summary>异常处理器：catch 入口与抛出时恢复到的操作数栈深度。</summary>
            struct Handler final
            {
                /// <summary>catch 入口指令下标。</summary>
                Int32 Target = -1;
                /// <summary>进入 try 时的操作数栈深度（局部槽窗口保留）。</summary>
                SizeType StackSize = 0;
            };

            /// <summary>本帧的异常处理器栈（内层在后）。</summary>
            std::vector<Handler> Handlers;
        };

        /// <summary>运行时状态。</summary>
        ScriptRuntime& runtime;
        /// <summary>正在执行的编译产物。</summary>
        const ScriptModule& module;
        /// <summary>是否按 Lua 真值规则执行。</summary>
        bool luaMode = false;
        /// <summary>优化模式的循环 JIT 缓存（可为 nullptr）。</summary>
        ScriptJitCache* jitCache = nullptr;
        /// <summary>本次执行内按字节码块建立的 JIT 状态（回边索引 / 循环状态）。</summary>
        struct JitLoopState final
        {
            /// <summary>循环头 IP。</summary>
            SizeType HeaderIp = 0;
            /// <summary>回边 IP。</summary>
            SizeType BackEdgeIp = 0;
            /// <summary>已编译代码块（nullptr 表示尚未编译或不受支持）。</summary>
            const ScriptJitBlock* Block = nullptr;
            /// <summary>解释器观测到的回边命中次数。</summary>
            UInt64 BackEdgeHits = 0;
            /// <summary>入口类型守卫失败次数。</summary>
            UInt32 Deopts = 0;
            /// <summary>是否已尝试过编译（避免每次回边重复分析）。</summary>
            bool CompileAttempted = false;
            /// <summary>是否因 deopt 过多而禁用该循环的 JIT。</summary>
            bool Disabled = false;
        };
        /// <summary>一个字节码块内的循环索引表。</summary>
        struct JitChunkState final
        {
            /// <summary>对应字节码块。</summary>
            const ScriptChunk* Chunk = nullptr;
            /// <summary>是否发现至少一个循环候选。</summary>
            bool HasLoops = false;
            /// <summary>按 IP 索引的循环提示：大于 0 为循环头（下标+1），小于 0 为回边（-(下标+1)），0 为无。</summary>
            std::vector<Int32> Hints;
            /// <summary>循环状态。</summary>
            std::vector<JitLoopState> Loops;
        };
        /// <summary>本次执行已解析的字节码块 JIT 状态。</summary>
        std::vector<JitChunkState> jitChunks;
        /// <summary>字节码块指针到 jitChunks 下标的映射。</summary>
        std::vector<std::pair<const ScriptChunk*, Int32>> jitChunkLookup;
        /// <summary>最近一次解析的字节码块（函数调用热路径复用）。</summary>
        const ScriptChunk* lastJitChunk = nullptr;
        /// <summary>最近一次解析得到的 jitChunks 下标。</summary>
        Int32 lastJitIndex = -1;
        /// <summary>最近解析块的循环提示表（无循环时为 nullptr）。</summary>
        Int32* lastJitHints = nullptr;
        /// <summary>最近解析块的循环提示表长度。</summary>
        SizeType lastJitHintCount = 0;
        /// <summary>原生循环调用复用的数值槽快照缓冲。</summary>
        std::vector<Float64> jitNumbers;
        /// <summary>原生循环调用复用的对象字段值地址缓冲。</summary>
        std::vector<const ScriptValue*> jitFieldValues;
        /// <summary>原生循环调用复用的数组元素首地址缓冲。</summary>
        std::vector<const ScriptValue*> jitArrayItems;
        /// <summary>原生循环调用复用的捕获单元地址缓冲。</summary>
        std::vector<const ScriptValue*> jitCaptureCells;
        /// <summary>原生循环调用复用的字符串缓冲地址表（追加循环用）。</summary>
        std::vector<void*> jitStringBuffers;
        /// <summary>原生循环调用复用的字符串字面量地址表（追加循环用）。</summary>
        std::vector<const char*> jitStringData;
        /// <summary>上一个回收根访问器（嵌套执行时沿链标记，外层栈保持为根）。</summary>
        void (*previousGcVisitor)(void*, ScriptRuntime&) = nullptr;
        /// <summary>上一个回收根访问器的上下文。</summary>
        void* previousGcVisitorContext = nullptr;
        /// <summary>操作数栈（局部槽窗口也在这里）。</summary>
        std::vector<ScriptValue> stack;
        /// <summary>调用帧栈。</summary>
        std::vector<Frame> frames;
        /// <summary>
        /// 本次执行内按 chunk 下标缓存的函数体。
        /// </summary>
        /// <remarks>
        /// MakeFunction 每次执行都会 ShareChunk 复制常量池、指令流、捕获表和
        /// 对象键表；函数声明落在循环里时这是纯粹的重复工作。缓存后同一 chunk
        /// 只复制一次，函数值仍持有共享所有权，原模块销毁后依旧安全。
        /// </remarks>
        std::vector<Memory::SharedPointer<const ScriptChunk>> chunkCache;
        /// <summary>最近一次 Pop 弹出的值（顶层表达式结果兜底）。</summary>
        ScriptValue lastPopped;

        /// <summary>是否启用热点采样。</summary>
        bool profilerEnabled = false;
        /// <summary>宿主提供的报告目标（可为 nullptr）。</summary>
        ScriptHotPathReport* profilerReport = nullptr;
        /// <summary>每个 chunk、每条指令的执行次数。</summary>
        std::vector<std::vector<UInt64>> ipHits;
        /// <summary>每个 chunk 每条指令所属的全局基本块下标。</summary>
        std::vector<std::vector<SizeType>> ipBlock;
        /// <summary>全局基本块描述（按 chunk 拼接）。</summary>
        std::vector<ScriptBasicBlock> blocks;
        /// <summary>全局基本块所属 chunk。</summary>
        std::vector<UInt32> blockChunk;
        /// <summary>全局基本块执行次数。</summary>
        std::vector<UInt64> blockHits;
        /// <summary>全局基本块回边命中数。</summary>
        std::vector<UInt64> backEdges;

        /// <summary>构造执行器（仅供 Execute 使用）。</summary>
        /// <param name="runtimeState">运行时状态。</param>
        /// <param name="compiled">编译产物。</param>
        VirtualMachine(ScriptRuntime& runtimeState, const ScriptModule& compiled, bool lua,
                       const ScriptHotPathOptions* hotPath, ScriptHotPathReport* report,
                       ScriptJitCache* jit = nullptr)
            : runtime(runtimeState), module(compiled), luaMode(lua),
              jitCache(jit),
              profilerEnabled(hotPath != nullptr && hotPath->Enabled),
              profilerReport(report)
        {}

        VirtualMachine(const VirtualMachine&) = delete;
        VirtualMachine& operator=(const VirtualMachine&) = delete;

        /// <summary>准备热点采样所需的基本块映射。</summary>
        void PrepareProfile()
        {
            ipHits.assign(module.Chunks.size(), {});
            ipBlock.assign(module.Chunks.size(), {});
            blocks.clear();
            blockChunk.clear();
            for (SizeType c = 0; c < module.Chunks.size(); ++c)
            {
                const ScriptChunk& chunk = module.Chunks[c];
                const std::vector<ScriptBasicBlock> planned = ScriptHotPathPlanner::Build(chunk);
                const SizeType base = blocks.size();
                for (const ScriptBasicBlock& block : planned)
                {
                    blocks.push_back(block);
                    blockChunk.push_back(static_cast<UInt32>(c));
                }
                ipHits[c].assign(chunk.Code.size(), 0);
                ipBlock[c].assign(chunk.Code.size(), blocks.empty() ? 0 : base);
                for (SizeType b = 0; b < planned.size(); ++b)
                {
                    for (SizeType ip = planned[b].Begin; ip < planned[b].End; ++ip)
                    {
                        ipBlock[c][ip] = base + b;
                    }
                }
            }
            blockHits.assign(blocks.size(), 0);
            backEdges.assign(blocks.size(), 0);
        }

        /// <summary>采样一条指令，并统计回边命中。</summary>
        /// <param name="frame">当前帧。</param>
        /// <param name="instruction">指令。</param>
        /// <param name="ipIndex">指令下标。</param>
        void RecordInstruction(const Frame& frame, const Instruction& instruction,
                               SizeType ipIndex)
        {
            const UInt32 c = frame.ChunkIndex;
            // 跨模块函数体的 chunk 是共享拷贝，地址与当前模块不匹配，跳过采样。
            if (c >= module.Chunks.size() || &module.Chunks[c] != frame.Chunk) { return; }
            if (ipIndex < ipHits[c].size()) { ++ipHits[c][ipIndex]; }
            switch (instruction.Op)
            {
            case OpCode::Jump:
            case OpCode::JumpIfFalse:
            case OpCode::JumpIfFalseKeep:
            case OpCode::JumpIfTrueKeep:
            case OpCode::JumpIfNotNullishKeep:
            case OpCode::JumpIfLocalCompareFalse:
            case OpCode::JumpIfGlobalCompareFalse:
            case OpCode::JumpIfCompareFalse:
            case OpCode::IncLocalJump:
            case OpCode::AddLocalConstJump:
            case OpCode::AddGlobalConstJump:
                // 目标不前进即为回边（循环），是局部 JIT 的主要候选。
                if (instruction.A >= 0 && static_cast<SizeType>(instruction.A) <= ipIndex)
                {
                    const SizeType block = ipBlock[c][ipIndex];
                    if (block < backEdges.size()) { ++backEdges[block]; }
                }
                break;
            default:
                break;
            }
        }

        /// <summary>把指令级采样汇总成基本块级报告。</summary>
        void FinalizeProfile()
        {
            if (!profilerEnabled || profilerReport == nullptr) { return; }
            for (SizeType b = 0; b < blockHits.size(); ++b) { blockHits[b] = 0; }
            for (SizeType c = 0; c < ipHits.size(); ++c)
            {
                for (SizeType ip = 0; ip < ipHits[c].size(); ++ip)
                {
                    const UInt64 hits = ipHits[c][ip];
                    if (hits == 0) { continue; }
                    const SizeType block = ipBlock[c][ip];
                    if (block < blockHits.size()) { blockHits[block] += hits; }
                }
            }
            profilerReport->Executed = blockHits;
            profilerReport->BackEdges = backEdges;
            profilerReport->Blocks = blocks;
            profilerReport->BlockChunk = blockChunk;
        }

        /// <summary>执行主循环。</summary>
        /// <param name="result">结果输出。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>是否成功。</returns>
        bool Run(ScriptValue& result, std::string& error)
        {
            runtime.ResetSteps();
            if (!module.Success || module.Chunks.empty() || module.Chunks[0].Code.empty())
            {
                error = "empty or invalid script module";
                return false;
            }
            // 记录句柄池基线：退出时回收本次执行新增的数组/对象
            runtime.BeginExecution();
            BeginGcRoots();
            jitChunks.clear();
            jitChunkLookup.clear();
            lastJitChunk = nullptr;
            lastJitIndex = -1;
            lastJitHints = nullptr;
            lastJitHintCount = 0;
            if (profilerEnabled) { PrepareProfile(); }

            // 复用 VM 内部容量：常见脚本不再在每次执行时重复申请栈/帧缓冲。
            stack.clear();
            frames.clear();
            stack.reserve(512);
            frames.reserve(128);
            chunkCache.assign(module.Chunks.size(),
                              Memory::SharedPointer<const ScriptChunk>());
            PushFrame(module.Chunks[0], 0, 0, ScriptValue::InvalidHandle,
                      ScriptValue::InvalidHandle, 0);

            const bool ok = DispatchLoop(result, error);
            EndGcRoots();
            return ok;
        }

        /// <summary>注册本机的根访问器，并记住上一个（嵌套执行形成根链）。</summary>
        void BeginGcRoots()
        {
            previousGcVisitor = runtime.GcRootVisitorFn();
            previousGcVisitorContext = runtime.GcRootVisitorContext();
            runtime.SetGcRootVisitor(&VisitGcRoots, this);
        }

        /// <summary>恢复上一个根访问器（嵌套执行退出）。</summary>
        void EndGcRoots()
        {
            runtime.SetGcRootVisitor(previousGcVisitor, previousGcVisitorContext);
            previousGcVisitor = nullptr;
            previousGcVisitorContext = nullptr;
        }

        /// <summary>回收器根访问器：把操作数栈、栈顶缓存与各帧的闭包环境交给标记阶段。</summary>
        /// <param name="context">虚拟机实例。</param>
        /// <param name="runtimeState">运行时状态。</param>
        static void VisitGcRoots(void* context, ScriptRuntime& runtimeState)
        {
            VirtualMachine* machine = static_cast<VirtualMachine*>(context);
            if (machine == nullptr) { return; }
            for (const ScriptValue& value : machine->stack)
            {
                runtimeState.MarkValue(value);
            }
            runtimeState.MarkValue(machine->lastPopped);
            // 帧持有的环境句柄是活跃根：闭包提升出去的局部环境只被帧直接引用，
            // 不标记就会被回收并复用，闭包随后读到不相干的单元。
            for (const Frame& frame : machine->frames)
            {
                runtimeState.MarkEnvironment(frame.Environment);
                runtimeState.MarkEnvironment(frame.LocalEnvironment);
            }
            // 嵌套执行（宿主 → 脚本 → 宿主 → 脚本）时，外层虚拟机只是暂停，
            // 它的栈与环境仍然是活跃根，必须沿链继续标记。
            if (machine->previousGcVisitor != nullptr)
            {
                machine->previousGcVisitor(machine->previousGcVisitorContext, runtimeState);
            }
        }

    public:
        /// <summary>
        /// 调用一个脚本函数（宿主 → 脚本）。可用于把 GUI 事件、定时器回调、
        /// 宿主异步结果送回脚本。
        /// </summary>
        /// <param name="runtime">运行时状态。</param>
        /// <param name="module">该函数所属的编译产物（闭包自带函数体时可为空模块）。</param>
        /// <param name="function">函数值（Function 或 Native）。</param>
        /// <param name="arguments">实参数组，可为 nullptr。</param>
        /// <param name="argumentCount">实参个数。</param>
        /// <param name="result">返回值输出。</param>
        /// <param name="error">失败原因。</param>
        /// <param name="luaMode">是否按 Lua 语义执行（1 基索引等）。</param>
        /// <param name="jitCache">优化模式的循环 JIT 缓存；nullptr 表示一般脚本模式。</param>
        /// <returns>是否成功。</returns>
        static bool Invoke(ScriptRuntime& runtime, const ScriptModule& module,
                           const ScriptValue& function, const ScriptValue* arguments,
                           SizeType argumentCount, ScriptValue& result, std::string& error,
                           bool luaMode = false, ScriptJitCache* jitCache = nullptr)
        {
            VirtualMachine machine(runtime, module, luaMode, nullptr, nullptr, jitCache);
            return machine.InvokeFunction(function, arguments, argumentCount, result, error);
        }

    private:
        /// <summary>结束当前帧并交付返回值（按 ReturnKind 压栈或写入目标槽）。</summary>
        /// <param name="returned">返回值。</param>
        void CompleteReturn(ScriptValue returned)
        {
            const Frame& frame = frames.back();
            const SizeType target = frame.ReturnBase;
            const UInt8 kind = frame.ReturnKind;
            const Int32 slot = frame.ReturnSlot;
            frames.pop_back();
            stack.resize(target);
            if (kind == 1)
            {
                runtime.WriteGlobalRef(static_cast<UInt32>(slot)) = returned;
                return;
            }
            if (kind == 2)
            {
                if (!frames.empty() && slot >= 0)
                {
                    const SizeType index =
                        frames.back().LocalBase + static_cast<SizeType>(slot);
                    if (index < stack.size()) { stack[index] = returned; }
                }
                return;
            }
            stack.push_back(std::move(returned));
        }

        /// <summary>零参调用并把结果写入指定槽（不经过操作数栈）。</summary>
        /// <param name="callee">被调值。</param>
        /// <param name="destKind">交付方式：1 全局槽，2 调用者局部槽。</param>
        /// <param name="destSlot">目标槽号。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>是否成功。</returns>
        bool CallZeroInto(const ScriptValue& callee, UInt8 destKind, Int32 destSlot,
                          std::string& error)
        {
            if (frames.size() >= 128)
            {
                error = "call depth exceeded";
                return false;
            }
            if (callee.Type() == ScriptType::Native)
            {
                const UInt32 handle = callee.HandleValue();
                const ScriptValue returned = runtime.CallHost(handle, nullptr, 0);
                if (runtime.HostError().Length() != 0)
                {
                    const String& message = runtime.HostError();
                    error.assign(message.Data(), message.Length());
                    runtime.ClearHostError();
                    return false;
                }
                if (destKind == 1)
                {
                    runtime.WriteGlobalRef(static_cast<UInt32>(destSlot)) = returned;
                }
                else if (!frames.empty() && destSlot >= 0)
                {
                    const SizeType index =
                        frames.back().LocalBase + static_cast<SizeType>(destSlot);
                    if (index < stack.size()) { stack[index] = returned; }
                }
                return true;
            }
            if (callee.Type() != ScriptType::Function)
            {
                error = "value is not callable";
                return false;
            }
            const ScriptRuntime::FunctionInfo* info =
                runtime.GetFunction(callee.HandleValue());
            if (info == nullptr)
            {
                error = "invalid function handle";
                return false;
            }
            if (!info->Body && info->ChunkIndex >= module.Chunks.size())
            {
                error = "function chunk out of range";
                return false;
            }
            const ScriptChunk& target =
                info->Body ? *info->Body : module.Chunks[info->ChunkIndex];
            const SizeType stackBase = stack.size();
            PushFrame(target, stackBase, stackBase, info->Environment,
                      ScriptValue::InvalidHandle, info->ChunkIndex, destKind, destSlot);
            return true;
        }

        /// <summary>零参全局函数调用并把结果写入全局槽。</summary>
        bool ExecCallGlobalZero(Int32 calleeSlot, Int32 destSlot, std::string& error)
        {
            if (calleeSlot < 0 || destSlot < 0)
            {
                error = "global slot out of range";
                return false;
            }
            const ScriptValue callee =
                runtime.ReadGlobalRef(static_cast<UInt32>(calleeSlot));
            return CallZeroInto(callee, 1, destSlot, error);
        }

        /// <summary>零参局部函数调用并把结果写入调用者局部槽。</summary>
        bool ExecCallLocalZero(const Frame& frame, Int32 calleeSlot, Int32 destSlot,
                               std::string& error)
        {
            if (calleeSlot < 0 || destSlot < 0)
            {
                error = "local slot out of range";
                return false;
            }
            const SizeType index = frame.LocalBase + static_cast<SizeType>(calleeSlot);
            if (index >= stack.size())
            {
                error = "local slot out of range";
                return false;
            }
            const ScriptValue callee = stack[index];
            return CallZeroInto(callee, 2, destSlot, error);
        }

        /// <summary>把「被调值 + 实参」组织成一次调用并跑到返回。</summary>
        /// <remarks>
        /// 支持**嵌套**：脚本正跑到一半时宿主回调进来（典型场景是窗口消息循环里
        /// 派发按钮点击），这里把外层栈与调用帧整体挪走，内层跑完再原样放回，
        /// 因此不需要先把控制权交还外层脚本。代价是嵌套期间外层的栈引用全部失效，
        /// 但外层循环每轮都重新取 <c>frames.back()</c>，不受影响。
        ///
        /// 步数预算同样要"挪走再放回"：外层 VM 与内层 VM 共享同一个 <c>ScriptRuntime</c>，
        /// 内层执行会 ResetSteps/EndExecution 把步数清零。若不保存/恢复，外层在回调
        /// 返回后会重新获得完整的步数预算，死循环保护（SetMaxSteps）即可被宿主回调
        /// 无限重置。这里用 RAII 守卫在进入内层前保存、退出时恢复外层已消耗步数。
        /// </remarks>
        /// <param name="function">函数值。</param>
        /// <param name="arguments">实参数组。</param>
        /// <param name="argumentCount">实参个数。</param>
        /// <param name="result">返回值输出。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>是否成功。</returns>
        bool InvokeFunction(const ScriptValue& function, const ScriptValue* arguments,
                            SizeType argumentCount, ScriptValue& result, std::string& error)
        {
            if (function.Type() != ScriptType::Function && function.Type() != ScriptType::Native)
            {
                error = "value is not callable";
                return false;
            }

            std::vector<ScriptValue> savedStack = std::move(stack);
            std::vector<Frame> savedFrames = std::move(frames);
            const ScriptValue savedLastPopped = lastPopped;

            // 保存外层已消耗步数；内层执行（ResetSteps + EndExecution）会把步数清零，
            // 必须在退出时（含异常路径）恢复，否则外层预算被白白重置。
            const SizeType outerSteps = runtime.Steps();
            struct StepsGuard final
            {
                ScriptRuntime& runtime;
                SizeType saved;
                ~StepsGuard() { runtime.RestoreSteps(saved); }
            } stepsGuard{runtime, outerSteps};

            runtime.ResetSteps();
            runtime.BeginExecution();
            BeginGcRoots();
            jitChunks.clear();
            jitChunkLookup.clear();
            lastJitChunk = nullptr;
            lastJitIndex = -1;
            lastJitHints = nullptr;
            lastJitHintCount = 0;
            stack.clear();
            frames.clear();
            stack.reserve(512);
            frames.reserve(128);

            // Call 的约定：栈上是「被调值 + 实参」，它负责建立帧。
            stack.push_back(function);
            for (SizeType i = 0; i < argumentCount; ++i)
            {
                stack.push_back(arguments == nullptr ? ScriptValue::Undefined() : arguments[i]);
            }

            bool ok = Call(argumentCount, error);
            if (!ok)
            {
                runtime.EndExecution();
            }
            else
            {
                ok = DispatchLoop(result, error);
            }
            EndGcRoots();

            stack = std::move(savedStack);
            frames = std::move(savedFrames);
            lastPopped = savedLastPopped;
            return ok;
        }

        /// <summary>解析（或建立）一个字节码块的 JIT 循环索引。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <returns>jitChunks 下标；未启用优化模式或启用了热点采样时返回 -1。</returns>
        Int32 ResolveJitChunk(const ScriptChunk& chunk)
        {
            if (jitCache == nullptr || profilerEnabled)
            {
                return -1;
            }
            if (lastJitChunk == &chunk)
            {
                return lastJitIndex;
            }
            for (const std::pair<const ScriptChunk*, Int32>& entry : jitChunkLookup)
            {
                if (entry.first == &chunk)
                {
                    lastJitChunk = &chunk;
                    lastJitIndex = entry.second;
                    JitChunkState& cached = jitChunks[static_cast<SizeType>(entry.second)];
                    lastJitHints = cached.HasLoops ? cached.Hints.data() : nullptr;
                    lastJitHintCount = cached.HasLoops ? cached.Hints.size() : 0;
                    return entry.second;
                }
            }
            JitChunkState state;
            state.Chunk = &chunk;
            const SizeType codeSize = chunk.Code.size();
            state.Hints.assign(codeSize, 0);
            std::vector<std::pair<SizeType, SizeType>> candidates;
            for (SizeType ip = 0; ip < codeSize; ++ip)
            {
                const Instruction& in = chunk.Code[ip];
                const bool branch = in.Op == OpCode::Jump || in.Op == OpCode::JumpIfFalse ||
                                    in.Op == OpCode::JumpIfFalseKeep ||
                                    in.Op == OpCode::JumpIfTrueKeep ||
                                    in.Op == OpCode::IncLocalJump ||
                                    in.Op == OpCode::AddLocalConstJump ||
                                    in.Op == OpCode::AddGlobalConstJump ||
                                    in.Op == OpCode::JumpIfLocalCompareFalse ||
                                    in.Op == OpCode::JumpIfGlobalCompareFalse ||
                                    in.Op == OpCode::JumpIfCompareFalse;
                if (!branch || in.A < 0)
                {
                    continue;
                }
                const SizeType target = static_cast<SizeType>(in.A);
                if (target > ip)
                {
                    continue;
                }
                bool merged = false;
                for (std::pair<SizeType, SizeType>& candidate : candidates)
                {
                    if (candidate.first == target)
                    {
                        candidate.second = ip;  // 同一循环头取最靠后的回边（最外层）
                        merged = true;
                        break;
                    }
                }
                if (!merged)
                {
                    candidates.emplace_back(target, ip);
                }
            }
            for (const std::pair<SizeType, SizeType>& candidate : candidates)
            {
                JitLoopState loop;
                loop.HeaderIp = candidate.first;
                loop.BackEdgeIp = candidate.second;
                loop.Block = jitCache->Find(chunk, loop.HeaderIp, loop.BackEdgeIp);
                const Int32 index = static_cast<Int32>(state.Loops.size());
                state.Loops.push_back(loop);
                state.Hints[loop.BackEdgeIp] = -(index + 1);
                state.Hints[loop.HeaderIp] = index + 1;
            }
            state.HasLoops = !state.Loops.empty();
            const Int32 index = static_cast<Int32>(jitChunks.size());
            jitChunks.push_back(std::move(state));
            jitChunkLookup.emplace_back(&chunk, index);
            lastJitChunk = &chunk;
            lastJitIndex = index;
            JitChunkState& stored = jitChunks.back();
            lastJitHints = stored.HasLoops ? stored.Hints.data() : nullptr;
            lastJitHintCount = stored.HasLoops ? stored.Hints.size() : 0;
            return index;
        }

        /// <summary>把已失效循环的提示清零；若 chunk 内没有仍可能编译/运行的循环则关闭本帧 JIT 检查。</summary>
        /// <param name="frame">当前调用帧。</param>
        /// <param name="loop">已禁用或编译失败的循环。</param>
        void DeactivateFrameLoopHint(Frame& frame, const JitLoopState& loop)
        {
            if (frame.LoopHints != nullptr)
            {
                frame.LoopHints[loop.HeaderIp] = 0;
                frame.LoopHints[loop.BackEdgeIp] = 0;
            }
            if (frame.JitChunk < 0)
            {
                return;
            }
            const JitChunkState& jitState = jitChunks[static_cast<SizeType>(frame.JitChunk)];
            for (const JitLoopState& candidate : jitState.Loops)
            {
                if (!candidate.Disabled &&
                    (candidate.Block != nullptr || !candidate.CompileAttempted))
                {
                    return;
                }
            }
            frame.JitChunk = -1;
            frame.LoopHints = nullptr;
        }

        /// <summary>在回边处做插装计数，达到阈值时触发循环编译。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="loop">循环状态。</param>
        void InstrumentJitBackEdge(const ScriptChunk& chunk, JitLoopState& loop)
        {
            if (jitCache == nullptr || loop.Disabled || loop.Block != nullptr ||
                loop.CompileAttempted)
            {
                return;
            }
            ++loop.BackEdgeHits;
            ++jitCache->statistics_.InstrumentedBackEdges;
            if (loop.BackEdgeHits < static_cast<UInt64>(jitCache->HotThreshold()))
            {
                return;
            }
            loop.CompileAttempted = true;
            // 解析循环内零参闭包调用的被调函数体（供整段内联进原生循环）。
            ScriptJitCompiler::InlineTarget targets[4];
            SizeType targetCount = 0;
            for (SizeType ip = loop.HeaderIp;
                 ip <= loop.BackEdgeIp && ip < chunk.Code.size() && targetCount < 4; ++ip)
            {
                if (chunk.Code[ip].Op != OpCode::CallGlobalZero) { continue; }
                const Int32 slot = chunk.Code[ip].A;
                if (slot < 0) { continue; }
                const ScriptValue callee = runtime.GetGlobalSlot(static_cast<UInt32>(slot));
                if (callee.Type() != ScriptType::Function) { continue; }
                const ScriptRuntime::FunctionInfo* info =
                    runtime.GetFunction(callee.HandleValue());
                if (info == nullptr || !info->Body) { continue; }
                targets[targetCount].CalleeGlobal = slot;
                targets[targetCount].Body = info->Body.Get();
                ++targetCount;
            }
            const ScriptJitBlock* block = jitCache->FindOrCompile(
                chunk, loop.HeaderIp, loop.BackEdgeIp,
                targetCount == 0 ? nullptr : targets, targetCount);
            if (block == nullptr)
            {
                ++jitCache->statistics_.UnsupportedLoops;
                return;
            }
            loop.Block = block;
        }

        /// <summary>尝试在循环头执行已编译的原生循环。</summary>
        /// <param name="frame">当前调用帧（成功后更新 Ip）。</param>
        /// <param name="loop">循环状态。</param>
        /// <param name="error">致命错误输出（预算超限等）。</param>
        /// <param name="ran">输出：是否实际执行了原生代码。</param>
        /// <returns>发生致命错误返回 false；否则返回 true（含守卫失败回退）。</returns>
        bool TryRunJitLoop(Frame& frame, JitLoopState& loop, std::string& error, bool& ran)
        {
            ran = false;
            if (jitCache == nullptr || loop.Block == nullptr || loop.Disabled)
            {
                return true;
            }
            const ScriptJitBlock& block = *loop.Block;
            const SizeType remaining =
                runtime.Steps() <= runtime.MaxSteps() ? runtime.MaxSteps() - runtime.Steps() : 0;
            // 进入 DispatchLoop 时已经为当前循环头 Tick 过 1 步；原生代码从该指令
            // 开始计数，因此本轮原生执行总共可用的步数额度是 remaining + 1。
            const SizeType available = remaining == static_cast<SizeType>(-1)
                                           ? remaining : remaining + 1;
            if (available < block.RegionLength)
            {
                return true;  // 预算不足以完整跑一轮：交给解释器精确处理
            }
            const SizeType requiredSlots = static_cast<SizeType>(block.LocalSlotBase) +
                                           static_cast<SizeType>(block.GlobalSlotCount);
            if (jitNumbers.size() < requiredSlots)
            {
                jitNumbers.resize(requiredSlots);
            }
            bool numeric = true;
            for (Int32 slot : block.LocalSlots)
            {
                const SizeType index = frame.LocalBase + static_cast<SizeType>(slot);
                if (index >= stack.size() || stack[index].Type() != ScriptType::Number)
                {
                    numeric = false;
                    break;
                }
                jitNumbers[static_cast<SizeType>(slot)] = stack[index].AsNumber();
            }
            if (numeric)
            {
                for (Int32 slot : block.GlobalSlots)
                {
                    const ScriptValue value =
                        runtime.GetGlobalSlot(static_cast<UInt32>(slot));
                    if (value.Type() != ScriptType::Number)
                    {
                        numeric = false;
                        break;
                    }
                    jitNumbers[static_cast<SizeType>(block.LocalSlotBase) +
                               static_cast<SizeType>(slot)] = value.AsNumber();
                }
            }
            // 整数取模的语义前提：这些槽必须是非负整数（原生代码用无符号 DIV）。
            if (numeric)
            {
                for (Int32 slot : block.IntegerSlots)
                {
                    const Float64 value = jitNumbers[static_cast<SizeType>(slot)];
                    if (!(value >= 0.0) || value > 9007199254740992.0 ||
                        value != std::floor(value))
                    {
                        numeric = false;
                        break;
                    }
                }
            }
            // 对象字段绑定：对象必须是 Object、字段必须已存在且为 Number，
            // 原生代码随后直接读写该字段的 8 字节载荷。
            const SizeType fieldCount = block.Fields.size();
            if (numeric && fieldCount > 0)
            {
                if (jitFieldValues.size() < fieldCount)
                {
                    jitFieldValues.resize(fieldCount);
                }
                for (SizeType index = 0; index < fieldCount; ++index)
                {
                    const ScriptJitBlock::FieldBinding& binding = block.Fields[index];
                    const ScriptValue object =
                        runtime.GetGlobalSlot(static_cast<UInt32>(binding.GlobalSlot));
                    const ScriptValue* field =
                        runtime.FindFieldById(object, binding.KeyId);
                    if (field == nullptr || field->Type() != ScriptType::Number)
                    {
                        numeric = false;
                        break;
                    }
                    jitFieldValues[index] = field;
                }
                // 字段值常驻寄存器时要求各绑定解析出的地址两两不同，
                // 否则两次累加会各自写回同一格、丢掉其中一次。
                if (numeric && block.ResidentFields)
                {
                    for (SizeType left = 0; left < fieldCount && numeric; ++left)
                    {
                        for (SizeType right = left + 1; right < fieldCount; ++right)
                        {
                            if (jitFieldValues[left] == jitFieldValues[right])
                            {
                                numeric = false;
                                break;
                            }
                        }
                    }
                }
            }
            // 数组绑定：必须是 Array、长度不小于下标上界、前 CheckCount 个元素都是 Number。
            // 满足后原生代码里 idx ∈ [0, CheckCount) 必然合法，可省掉边界与类型检查。
            const SizeType arrayCount = block.Arrays.size();
            if (numeric && arrayCount > 0)
            {
                if (jitArrayItems.size() < arrayCount)
                {
                    jitArrayItems.resize(arrayCount);
                }
                for (SizeType index = 0; index < arrayCount; ++index)
                {
                    const ScriptJitBlock::ArrayBinding& binding = block.Arrays[index];
                    ScriptValue value;
                    if (binding.Slot < block.LocalSlotBase)
                    {
                        const SizeType stackIndex =
                            frame.LocalBase + static_cast<SizeType>(binding.Slot);
                        if (stackIndex < stack.size()) { value = stack[stackIndex]; }
                    }
                    else
                    {
                        value = runtime.GetGlobalSlot(static_cast<UInt32>(
                            binding.Slot - block.LocalSlotBase));
                    }
                    std::vector<ScriptRuntime::ScriptArray>& arrays = runtime.Arrays();
                    if (value.Type() != ScriptType::Array ||
                        value.HandleValue() >= arrays.size())
                    {
                        numeric = false;
                        break;
                    }
                    std::vector<ScriptValue>& items = arrays[value.HandleValue()].Items;
                    if (items.size() < static_cast<SizeType>(binding.CheckCount))
                    {
                        numeric = false;
                        break;
                    }
                    bool allNumbers = true;
                    for (Int32 item = 0; item < binding.CheckCount; ++item)
                    {
                        if (items[static_cast<SizeType>(item)].Type() != ScriptType::Number)
                        {
                            allNumbers = false;
                            break;
                        }
                    }
                    if (!allNumbers)
                    {
                        numeric = false;
                        break;
                    }
                    jitArrayItems[index] = items.data();
                }
            }
            // 内联闭包绑定：被调函数体结构一致、环境单元都是 Number。
            const SizeType inlineCount = block.Inlines.size();
            if (numeric && inlineCount > 0)
            {
                if (jitCaptureCells.size() <
                    static_cast<SizeType>(block.CaptureCellCount))
                {
                    jitCaptureCells.resize(static_cast<SizeType>(block.CaptureCellCount));
                }
                for (SizeType index = 0; index < inlineCount && numeric; ++index)
                {
                    const ScriptJitBlock::InlineBinding& binding = block.Inlines[index];
                    const ScriptValue callee =
                        runtime.GetGlobalSlot(static_cast<UInt32>(binding.CalleeGlobal));
                    if (callee.Type() != ScriptType::Function)
                    {
                        numeric = false;
                        break;
                    }
                    const ScriptRuntime::FunctionInfo* info =
                        runtime.GetFunction(callee.HandleValue());
                    if (info == nullptr || !info->Body ||
                        info->Environment == ScriptRuntime::InvalidEnvironment)
                    {
                        numeric = false;
                        break;
                    }
                    const ScriptChunk& body = *info->Body;
                    if (body.Code.size() != binding.Body.size())
                    {
                        numeric = false;
                        break;
                    }
                    for (const std::pair<Int32, UInt64>& literal : binding.ConstantLiterals)
                    {
                        if (literal.first < 0 ||
                            static_cast<SizeType>(literal.first) >= body.Constants.Count())
                        {
                            numeric = false;
                            break;
                        }
                        const Float64 value =
                            body.Constants[static_cast<SizeType>(literal.first)].AsNumber();
                        UInt64 bits = 0;
                        std::memcpy(&bits, &value, sizeof(bits));
                        if (bits != literal.second)
                        {
                            numeric = false;
                            break;
                        }
                    }
                    if (!numeric) { break; }
                    if (binding.Source != &body)
                    {
                        for (SizeType ip = 0; ip < binding.Body.size(); ++ip)
                        {
                            const Instruction& left = binding.Body[ip];
                            const Instruction& right = body.Code[ip];
                            if (left.Op != right.Op || left.A != right.A ||
                                left.B != right.B || left.C != right.C)
                            {
                                numeric = false;
                                break;
                            }
                        }
                        if (!numeric) { break; }
                    }
                    std::vector<ScriptValue>* cells =
                        runtime.EnvironmentSlots(info->Environment);
                    if (cells == nullptr ||
                        cells->size() < static_cast<SizeType>(binding.CaptureCount))
                    {
                        numeric = false;
                        break;
                    }
                    for (Int32 cell = 0; cell < binding.CaptureCount; ++cell)
                    {
                        if ((*cells)[static_cast<SizeType>(cell)].Type() != ScriptType::Number)
                        {
                            numeric = false;
                            break;
                        }
                    }
                    if (!numeric) { break; }
                    for (Int32 cell = 0; cell < binding.CaptureCount; ++cell)
                    {
                        jitCaptureCells[static_cast<SizeType>(binding.CaptureBase + cell)] =
                            &(*cells)[static_cast<SizeType>(cell)];
                    }
                }
            }
            // 字符串追加循环：累加槽必须是字符串，且入口把它变成「唯一持有」（写时复制），
            // 原生代码随后直接对这块缓冲做批量追加；计数器必须是整数（轮数才能精确换算）。
            if (numeric && block.StringAppendIdiom)
            {
                const ScriptJitBlock::StringAppendBinding& binding = block.StringAppend;
                const Float64 counter =
                    jitNumbers[static_cast<SizeType>(binding.CounterSlot)];
                if (!(counter == std::floor(counter)) ||
                    std::fabs(counter) > 9007199254740992.0)
                {
                    numeric = false;
                }
                ScriptStringBuffer* buffer = nullptr;
                if (numeric)
                {
                    if (binding.Slot < block.LocalSlotBase)
                    {
                        const SizeType index =
                            frame.LocalBase + static_cast<SizeType>(binding.Slot);
                        if (index < stack.size())
                        {
                            buffer = runtime.UniqueStringBuffer(stack[index]);
                        }
                    }
                    else
                    {
                        ScriptValue& slotRef = runtime.WriteGlobalRef(static_cast<UInt32>(
                            binding.Slot - block.LocalSlotBase));
                        buffer = runtime.UniqueStringBuffer(slotRef);
                    }
                    if (buffer == nullptr)
                    {
                        numeric = false;
                    }
                }
                if (numeric)
                {
                    if (jitStringBuffers.empty()) { jitStringBuffers.resize(1); }
                    if (jitStringData.empty()) { jitStringData.resize(1); }
                    jitStringBuffers[0] = buffer;
                    jitStringData[0] = block.StringAppend.Literal.data();
                }
            }
            if (!numeric)
            {
                ++loop.Deopts;
                ++jitCache->statistics_.NativeDeopts;
                if (loop.Deopts >= jitCache->MaxDeopts())
                {
                    loop.Disabled = true;
                }
                return true;
            }
            ScriptJitCallFrame callFrame;
            callFrame.Slots = jitNumbers.data();
            callFrame.Constants = block.Constants.data();
            callFrame.FieldValues = jitFieldValues.data();
            callFrame.ArrayItems = jitArrayItems.data();
            callFrame.CaptureCells = jitCaptureCells.data();
            callFrame.StringBuffers = jitStringBuffers.data();
            callFrame.StringData = jitStringData.data();
            callFrame.ExitIp = static_cast<Int64>(block.HeaderIp);
            callFrame.StepsConsumed = 0;
            callFrame.StepLimit = available - block.RegionLength;
            (void)block.Function(&callFrame);
            // 当前循环头那一步已由 DispatchLoop 的 Tick 计入，这里只补记剩余指令。
            const SizeType consumed =
                callFrame.StepsConsumed > 0
                    ? static_cast<SizeType>(callFrame.StepsConsumed - 1) : 0;
            if (!runtime.AdvanceSteps(consumed))
            {
                error = "execution budget exceeded (possible infinite loop)";
                return false;
            }
            for (Int32 slot : block.LocalSlots)
            {
                const SizeType index = frame.LocalBase + static_cast<SizeType>(slot);
                if (index < stack.size())
                {
                    stack[index] =
                        ScriptValue::Number(jitNumbers[static_cast<SizeType>(slot)]);
                }
            }
            for (Int32 slot : block.GlobalSlots)
            {
                runtime.SetGlobalSlot(
                    static_cast<UInt32>(slot),
                    ScriptValue::Number(
                        jitNumbers[static_cast<SizeType>(block.LocalSlotBase) +
                                   static_cast<SizeType>(slot)]));
            }
            ++jitCache->statistics_.NativeInvocations;
            if (callFrame.ExitIp < 0)
            {
                ++jitCache->statistics_.NativeYields;
                frame.Ip = loop.HeaderIp;
            }
            else
            {
                const SizeType exitIp = static_cast<SizeType>(callFrame.ExitIp);
                if (exitIp > frame.Chunk->Code.size())
                {
                    error = "jump target out of range";
                    return false;
                }
                ++jitCache->statistics_.NativeExits;
                frame.Ip = exitIp;
            }
            ran = true;
            return true;
        }

        /// <summary>执行主循环（Run 与 Invoke 共用）。</summary>
        /// <param name="result">结果输出。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>是否成功。</returns>
        bool DispatchLoop(ScriptValue& result, std::string& error)
        {
            // 步数预算批量化：循环内用寄存器计数，只有进入 JIT / 调用宿主 /
            // 交给冷路径 Step 时才写回 runtime，语义与逐条 Tick 完全一致。
            SizeType localSteps = runtime.Steps();
            const SizeType maxSteps = runtime.MaxSteps();
            for (;;)
            {
                if (++localSteps > maxSteps)
                {
                    runtime.EndExecution();
                    error = "execution budget exceeded (possible infinite loop)";
                    return false;
                }
                // GC 安全点：每条指令边界都是安全点（此刻操作数栈即全部活跃根），
                // 分配超过阈值时在这里回收，避免在构造中途回收半成品。
                if (runtime.GcPending())
                {
                    runtime.CollectGarbage();
                }

                Frame& frame = frames.back();
                if (frame.Ip >= frame.CodeSize)
                {
                    // 函数体自然结束：等价于 return undefined
                    CompleteReturn(ScriptValue::Undefined());
                    if (frames.empty())
                    {
                        result = stack.empty() ? lastPopped : stack.back();
                        runtime.EndExecution(&result);
                        return true;
                    }
                    continue;
                }
                const SizeType ipIndex = frame.Ip;
                if (frame.JitChunk >= 0)
                {
                    const Int32 hint = frame.LoopHints[ipIndex];
                    if (hint != 0)
                    {
                        JitLoopState& loop =
                            jitChunks[static_cast<SizeType>(frame.JitChunk)]
                                .Loops[static_cast<SizeType>(hint > 0 ? hint - 1 : -hint - 1)];
                        if (hint > 0)
                        {
                            if (loop.Block != nullptr && !loop.Disabled)
                            {
                                runtime.RestoreSteps(localSteps);
                                bool ran = false;
                                if (!TryRunJitLoop(frame, loop, error, ran))
                                {
                                    runtime.EndExecution();
                                    return false;
                                }
                                localSteps = runtime.Steps();
                                if (loop.Disabled)
                                {
                                    DeactivateFrameLoopHint(frame, loop);
                                }
                                if (ran)
                                {
                                    continue;
                                }
                            }
                        }
                        else if (!loop.Disabled && !loop.CompileAttempted)
                        {
                            InstrumentJitBackEdge(*frame.Chunk, loop);
                            if (loop.CompileAttempted && loop.Block == nullptr)
                            {
                                // 不可编译的循环清掉提示；整个 chunk 没有可编译循环时
                                // 直接关闭本帧的 JIT 检查，优化模式退回与一般模式同速。
                                DeactivateFrameLoopHint(frame, loop);
                            }
                        }
                    }
                }

                const Instruction& instruction = frame.Code[ipIndex];
                ++frame.Ip;
                if (profilerEnabled) { RecordInstruction(frame, instruction, ipIndex); }
                // ---- 热指令直通路径 --------------------------------------
                // Step 很大（全内联后一片散乱的跳转表），常见指令每次绕一圈
                // 要 30+ 周期。这里用一个小而紧凑的 switch 直接执行循环里
                // 出现最多的取/存/算术/比较/跳转；遇到冷指令或非数值操作数
                // 则原样交给 Step，保证语义与错误消息完全一致。
                {
                    const Int32 hotA = instruction.A;
                    const ScriptChunk& hotChunk = *frame.Chunk;
                    bool hotHandled = true;
                    switch (instruction.Op)
                    {
                    case OpCode::Constant:
                        if (hotA < 0 || hotA >= static_cast<Int32>(hotChunk.Constants.size()))
                        {
                            error = "constant index out of range";
                            runtime.EndExecution();
                            return false;
                        }
                        stack.push_back(hotChunk.Constants[static_cast<SizeType>(hotA)]);
                        break;
                    case OpCode::Undefined: stack.push_back(ScriptValue::Undefined()); break;
                    case OpCode::Null:      stack.push_back(ScriptValue::Null()); break;
                    case OpCode::True:      stack.push_back(ScriptValue::Boolean(true)); break;
                    case OpCode::False:     stack.push_back(ScriptValue::Boolean(false)); break;
                    case OpCode::Pop:
                        if (!Need(1))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        lastPopped = std::move(stack.back());
                        stack.pop_back();
                        break;
                    case OpCode::Dup:
                        if (!Need(1))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        stack.push_back(stack.back());
                        break;
                    case OpCode::GetLocal:
                    {
                        const SizeType slot = frame.LocalBase + static_cast<SizeType>(hotA);
                        if (hotA < 0 || slot >= stack.size())
                        {
                            error = "local slot out of range";
                            runtime.EndExecution();
                            return false;
                        }
                        stack.push_back(stack[slot]);
                        break;
                    }
                    case OpCode::SetLocal:
                    case OpCode::SetLocalDiscard:
                    {
                        const SizeType slot = frame.LocalBase + static_cast<SizeType>(hotA);
                        if (!Need(1) || hotA < 0 || slot >= stack.size())
                        {
                            error = "local slot out of range";
                            runtime.EndExecution();
                            return false;
                        }
                        stack[slot] = stack.back();
                        if (instruction.Op == OpCode::SetLocalDiscard) { stack.pop_back(); }
                        break;
                    }
                    case OpCode::GetGlobal:
                        stack.push_back(runtime.ReadGlobalRef(static_cast<UInt32>(hotA)));
                        break;
                    case OpCode::SetGlobal:
                    case OpCode::SetGlobalDiscard:
                        if (!Need(1))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        runtime.WriteGlobalRef(static_cast<UInt32>(hotA)) = stack.back();
                        if (instruction.Op == OpCode::SetGlobalDiscard) { stack.pop_back(); }
                        break;
                    case OpCode::IncLocal:
                    {
                        if (hotA < 0)
                        {
                            error = "local slot out of range";
                            runtime.EndExecution();
                            return false;
                        }
                        const SizeType slot = frame.LocalBase + static_cast<SizeType>(hotA);
                        if (slot >= stack.size())
                        {
                            error = "local slot out of range";
                            runtime.EndExecution();
                            return false;
                        }
                        if (stack[slot].Type() != ScriptType::Number) { hotHandled = false; break; }
                        stack[slot] = ScriptValue::Number(
                            stack[slot].AsNumber() + static_cast<Float64>(instruction.B));
                        break;
                    }
                    case OpCode::Add:
                    case OpCode::Sub:
                    case OpCode::Mul:
                    case OpCode::Div:
                    case OpCode::Mod:
                    {
                        if (!Need(2))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        const SizeType top = stack.size();
                        if (stack[top - 2].Type() != ScriptType::Number ||
                            stack[top - 1].Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 x = stack[top - 2].AsNumber();
                        const Float64 y = stack[top - 1].AsNumber();
                        Float64 value = 0.0;
                        switch (instruction.Op)
                        {
                        case OpCode::Add: value = x + y; break;
                        case OpCode::Sub: value = x - y; break;
                        case OpCode::Mul: value = x * y; break;
                        case OpCode::Div: value = x / y; break;
                        default: value = ModuloValues(x, y, luaMode); break;
                        }
                        stack.pop_back();
                        stack.back() = ScriptValue::Number(value);
                        break;
                    }
                    case OpCode::Neg:
                    {
                        if (!Need(1))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        if (stack.back().Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        stack.back() = ScriptValue::Number(-stack.back().AsNumber());
                        break;
                    }
                    case OpCode::Less:
                    case OpCode::LessEqual:
                    case OpCode::Greater:
                    case OpCode::GreaterEqual:
                    case OpCode::Equal:
                    case OpCode::NotEqual:
                    case OpCode::StrictEqual:
                    case OpCode::StrictNotEqual:
                    {
                        if (!Need(2))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        const SizeType top = stack.size();
                        if (stack[top - 2].Type() != ScriptType::Number ||
                            stack[top - 1].Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 x = stack[top - 2].AsNumber();
                        const Float64 y = stack[top - 1].AsNumber();
                        bool result = false;
                        switch (instruction.Op)
                        {
                        case OpCode::Less:           result = x < y; break;
                        case OpCode::LessEqual:      result = x <= y; break;
                        case OpCode::Greater:        result = x > y; break;
                        case OpCode::GreaterEqual:   result = x >= y; break;
                        case OpCode::Equal:
                        case OpCode::StrictEqual:    result = x == y; break;
                        default:                     result = x != y; break;
                        }
                        stack.pop_back();
                        stack.back() = ScriptValue::Boolean(result);
                        break;
                    }
                    case OpCode::JumpIfFalseKeep:
                    case OpCode::JumpIfTrueKeep:
                    {
                        if (!Need(1))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        const ScriptValue& condition = stack.back();
                        bool truthy;
                        if (condition.Type() == ScriptType::Number)
                        {
                            const Float64 number = condition.AsNumber();
                            truthy = luaMode ? true : (number != 0.0 && !std::isnan(number));
                        }
                        else
                        {
                            truthy = luaMode ? ScriptRuntime::LuaTruthy(condition)
                                             : ScriptRuntime::JavaScriptTruthy(condition);
                        }
                        const bool take = instruction.Op == OpCode::JumpIfTrueKeep ? truthy : !truthy;
                        if (take && hotA >= 0) { frame.Ip = static_cast<SizeType>(hotA); }
                        break;
                    }
                    case OpCode::CompareLocalConst:
                    {
                        if (hotA < 0 || instruction.B < 0) { hotHandled = false; break; }
                        const UInt32 packed = static_cast<UInt32>(instruction.B);
                        const SizeType constantIndex = static_cast<SizeType>(packed >> 4);
                        const SizeType slot = frame.LocalBase + static_cast<SizeType>(hotA);
                        if (slot >= stack.size() || constantIndex >= hotChunk.Constants.Count())
                        {
                            hotHandled = false;
                            break;
                        }
                        const ScriptValue& leftValue = stack[slot];
                        const ScriptValue& rightValue = hotChunk.Constants[constantIndex];
                        if (leftValue.Type() != ScriptType::Number ||
                            rightValue.Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 x = leftValue.AsNumber();
                        const Float64 y = rightValue.AsNumber();
                        bool result = false;
                        switch (packed & 0xFu)
                        {
                        case 0: result = x < y; break;
                        case 1: result = x <= y; break;
                        case 2: result = x > y; break;
                        case 3: result = x >= y; break;
                        case 4: case 6: result = x == y; break;
                        default: result = x != y; break;
                        }
                        stack.push_back(ScriptValue::Boolean(result));
                        break;
                    }
                    case OpCode::Jump:
                        if (hotA < 0 || hotA > static_cast<Int32>(hotChunk.Code.size()))
                        {
                            error = "jump target out of range";
                            runtime.EndExecution();
                            return false;
                        }
                        frame.Ip = static_cast<SizeType>(hotA);
                        break;
                    case OpCode::JumpIfFalse:
                    {
                        if (!Need(1))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        const ScriptValue& condition = stack.back();
                        bool truthy;
                        if (condition.Type() == ScriptType::Number)
                        {
                            const Float64 number = condition.AsNumber();
                            truthy = luaMode ? true : (number != 0.0 && !std::isnan(number));
                        }
                        else
                        {
                            truthy = luaMode ? ScriptRuntime::LuaTruthy(condition)
                                             : ScriptRuntime::JavaScriptTruthy(condition);
                        }
                        stack.pop_back();
                        if (!truthy && hotA >= 0) { frame.Ip = static_cast<SizeType>(hotA); }
                        break;
                    }
                    case OpCode::ModLocalConst:
                    {
                        if (hotA < 0 || instruction.B < 0) { hotHandled = false; break; }
                        const SizeType constantIndex = static_cast<SizeType>(instruction.B);
                        const SizeType slot = frame.LocalBase + static_cast<SizeType>(hotA);
                        if (slot >= stack.size() || constantIndex >= hotChunk.Constants.Count())
                        {
                            hotHandled = false;
                            break;
                        }
                        const ScriptValue& divisor = hotChunk.Constants[constantIndex];
                        if (stack[slot].Type() != ScriptType::Number ||
                            divisor.Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        stack.push_back(ScriptValue::Number(
                            ModuloValues(stack[slot].AsNumber(), divisor.AsNumber(), luaMode)));
                        break;
                    }
                    case OpCode::ModLocalToLocal:
                    {
                        if (hotA < 0 || instruction.B < 0 || instruction.C < 0)
                        {
                            hotHandled = false;
                            break;
                        }
                        const SizeType constantIndex = static_cast<SizeType>(instruction.C);
                        const SizeType dstSlot = frame.LocalBase + static_cast<SizeType>(hotA);
                        const SizeType srcSlot = frame.LocalBase + static_cast<SizeType>(instruction.B);
                        if (dstSlot >= stack.size() || srcSlot >= stack.size() ||
                            constantIndex >= hotChunk.Constants.Count())
                        {
                            hotHandled = false;
                            break;
                        }
                        const ScriptValue& divisor = hotChunk.Constants[constantIndex];
                        if (stack[srcSlot].Type() != ScriptType::Number ||
                            divisor.Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        stack[dstSlot] = ScriptValue::Number(
                            ModuloValues(stack[srcSlot].AsNumber(), divisor.AsNumber(), luaMode));
                        break;
                    }
                    case OpCode::AddLocalConst:
                    {
                        if (hotA < 0 || instruction.B < 0) { hotHandled = false; break; }
                        const SizeType constantIndex = static_cast<SizeType>(instruction.B);
                        const SizeType slot = frame.LocalBase + static_cast<SizeType>(hotA);
                        if (slot >= stack.size() || constantIndex >= hotChunk.Constants.Count())
                        {
                            hotHandled = false;
                            break;
                        }
                        ScriptValue& dst = stack[slot];
                        const ScriptValue& right = hotChunk.Constants[constantIndex];
                        if (dst.Type() == ScriptType::Number && right.Type() == ScriptType::Number)
                        {
                            dst = ScriptValue::Number(dst.AsNumber() + right.AsNumber());
                        }
                        else if (dst.Type() == ScriptType::String && right.Type() == ScriptType::String)
                        {
                            if (!dst.TryAppendInPlace(right)) { dst = runtime.Add(dst, right); }
                        }
                        else
                        {
                            hotHandled = false;
                        }
                        break;
                    }
                    case OpCode::AddGlobalLocal:
                    {
                        if (hotA < 0 || instruction.B < 0) { hotHandled = false; break; }
                        const SizeType localSlot = frame.LocalBase + static_cast<SizeType>(instruction.B);
                        if (localSlot >= stack.size()) { hotHandled = false; break; }
                        ScriptValue& dst = runtime.WriteGlobalRef(static_cast<UInt32>(hotA));
                        const ScriptValue& right = stack[localSlot];
                        if (dst.Type() == ScriptType::Number && right.Type() == ScriptType::Number)
                        {
                            dst = ScriptValue::Number(dst.AsNumber() + right.AsNumber());
                        }
                        else if (dst.Type() == ScriptType::String && right.Type() == ScriptType::String)
                        {
                            if (!dst.TryAppendInPlace(right)) { dst = runtime.Add(dst, right); }
                        }
                        else
                        {
                            hotHandled = false;
                        }
                        break;
                    }
                    case OpCode::AddGlobalGlobal:
                    {
                        if (hotA < 0 || instruction.B < 0) { hotHandled = false; break; }
                        ScriptValue& dst = runtime.WriteGlobalRef(static_cast<UInt32>(hotA));
                        const ScriptValue& right =
                            runtime.ReadGlobalRef(static_cast<UInt32>(instruction.B));
                        if (&dst == &right)
                        {
                            if (dst.Type() == ScriptType::Number)
                            {
                                dst = ScriptValue::Number(dst.AsNumber() * 2.0);
                            }
                            else
                            {
                                const ScriptValue copy = dst;
                                dst = runtime.Add(copy, copy);
                            }
                        }
                        else if (dst.Type() == ScriptType::Number && right.Type() == ScriptType::Number)
                        {
                            dst = ScriptValue::Number(dst.AsNumber() + right.AsNumber());
                        }
                        else if (dst.Type() == ScriptType::String && right.Type() == ScriptType::String)
                        {
                            if (!dst.TryAppendInPlace(right)) { dst = runtime.Add(dst, right); }
                        }
                        else
                        {
                            hotHandled = false;
                        }
                        break;
                    }
                    case OpCode::AddGlobalConst:
                    {
                        if (hotA < 0 || instruction.B < 0) { hotHandled = false; break; }
                        const SizeType constantIndex = static_cast<SizeType>(instruction.B);
                        if (constantIndex >= hotChunk.Constants.Count()) { hotHandled = false; break; }
                        ScriptValue& dst = runtime.WriteGlobalRef(static_cast<UInt32>(hotA));
                        const ScriptValue& right = hotChunk.Constants[constantIndex];
                        if (dst.Type() == ScriptType::Number && right.Type() == ScriptType::Number)
                        {
                            dst = ScriptValue::Number(dst.AsNumber() + right.AsNumber());
                        }
                        else if (dst.Type() == ScriptType::String && right.Type() == ScriptType::String)
                        {
                            if (!dst.TryAppendInPlace(right)) { dst = runtime.Add(dst, right); }
                        }
                        else
                        {
                            hotHandled = false;
                        }
                        break;
                    }
                    case OpCode::JumpIfLocalCompareFalse:
                    {
                        if (hotA < 0 || hotA > static_cast<Int32>(hotChunk.Code.size()) ||
                            instruction.B < 0 || instruction.C < 0)
                        {
                            hotHandled = false;
                            break;
                        }
                        const UInt32 packed = static_cast<UInt32>(instruction.C);
                        const SizeType constantIndex = static_cast<SizeType>(packed >> 4);
                        const SizeType slot = frame.LocalBase + static_cast<SizeType>(instruction.B);
                        if (slot >= stack.size() || constantIndex >= hotChunk.Constants.Count())
                        {
                            hotHandled = false;
                            break;
                        }
                        const ScriptValue& leftValue = stack[slot];
                        const ScriptValue& rightValue = hotChunk.Constants[constantIndex];
                        if (leftValue.Type() != ScriptType::Number ||
                            rightValue.Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 x = leftValue.AsNumber();
                        const Float64 y = rightValue.AsNumber();
                        bool result = false;
                        switch (packed & 0xFu)
                        {
                        case 0: result = x < y; break;
                        case 1: result = x <= y; break;
                        case 2: result = x > y; break;
                        case 3: result = x >= y; break;
                        case 4: case 6: result = x == y; break;
                        default: result = x != y; break;
                        }
                        if (!result) { frame.Ip = static_cast<SizeType>(hotA); }
                        break;
                    }
                    case OpCode::JumpIfGlobalCompareFalse:
                    {
                        if (hotA < 0 || hotA > static_cast<Int32>(hotChunk.Code.size()) ||
                            instruction.B < 0 || instruction.C < 0)
                        {
                            hotHandled = false;
                            break;
                        }
                        const UInt32 packed = static_cast<UInt32>(instruction.C);
                        const SizeType constantIndex = static_cast<SizeType>(packed >> 4);
                        if (constantIndex >= hotChunk.Constants.Count())
                        {
                            hotHandled = false;
                            break;
                        }
                        const ScriptValue& leftValue =
                            runtime.ReadGlobalRef(static_cast<UInt32>(instruction.B));
                        const ScriptValue& rightValue = hotChunk.Constants[constantIndex];
                        if (leftValue.Type() != ScriptType::Number ||
                            rightValue.Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 x = leftValue.AsNumber();
                        const Float64 y = rightValue.AsNumber();
                        bool result = false;
                        switch (packed & 0xFu)
                        {
                        case 0: result = x < y; break;
                        case 1: result = x <= y; break;
                        case 2: result = x > y; break;
                        case 3: result = x >= y; break;
                        case 4: case 6: result = x == y; break;
                        default: result = x != y; break;
                        }
                        if (!result) { frame.Ip = static_cast<SizeType>(hotA); }
                        break;
                    }
                    case OpCode::JumpIfCompareFalse:
                    {
                        if (hotA < 0 || hotA > static_cast<Int32>(hotChunk.Code.size()))
                        {
                            hotHandled = false;
                            break;
                        }
                        if (!Need(2))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        const SizeType top = stack.size();
                        const OpCode compareOp = static_cast<OpCode>(instruction.B);
                        if (stack[top - 2].Type() != ScriptType::Number ||
                            stack[top - 1].Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 x = stack[top - 2].AsNumber();
                        const Float64 y = stack[top - 1].AsNumber();
                        bool result = false;
                        bool valid = true;
                        switch (compareOp)
                        {
                        case OpCode::Less:           result = x < y; break;
                        case OpCode::LessEqual:      result = x <= y; break;
                        case OpCode::Greater:        result = x > y; break;
                        case OpCode::GreaterEqual:   result = x >= y; break;
                        case OpCode::Equal:
                        case OpCode::StrictEqual:    result = x == y; break;
                        case OpCode::NotEqual:
                        case OpCode::StrictNotEqual: result = x != y; break;
                        default: valid = false; break;
                        }
                        if (!valid)
                        {
                            hotHandled = false;
                            break;
                        }
                        stack.pop_back();
                        stack.pop_back();
                        if (!result) { frame.Ip = static_cast<SizeType>(hotA); }
                        break;
                    }
                    case OpCode::IncLocalJump:
                    {
                        if (hotA < 0 || hotA > static_cast<Int32>(hotChunk.Code.size()) ||
                            instruction.B < 0)
                        {
                            hotHandled = false;
                            break;
                        }
                        const SizeType slot = frame.LocalBase + static_cast<SizeType>(instruction.B);
                        if (slot >= stack.size() || stack[slot].Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        stack[slot] = ScriptValue::Number(
                            stack[slot].AsNumber() + static_cast<Float64>(instruction.C));
                        frame.Ip = static_cast<SizeType>(hotA);
                        break;
                    }
                    case OpCode::SwitchJump:
                    {
                        if (hotA < 0 ||
                            static_cast<SizeType>(hotA) >= hotChunk.SwitchTables.size())
                        {
                            hotHandled = false;
                            break;
                        }
                        const ScriptSwitchTable& table =
                            hotChunk.SwitchTables[static_cast<SizeType>(hotA)];
                        const SizeType slot =
                            frame.LocalBase + static_cast<SizeType>(table.SubjectSlot);
                        if (slot >= stack.size() || stack[slot].Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 key = stack[slot].AsNumber();
                        Int32 target = table.DefaultTarget;
                        if (table.SortedByNumber)
                        {
                            SizeType low = 0;
                            SizeType high = (std::min)(table.Keys.size(), table.Targets.size());
                            while (low < high)
                            {
                                const SizeType mid = low + (high - low) / 2;
                                if (table.Keys[mid].AsNumber() < key) { low = mid + 1; }
                                else { high = mid; }
                            }
                            if (low < table.Keys.size() && low < table.Targets.size() &&
                                table.Keys[low].AsNumber() == key)
                            {
                                target = table.Targets[low];
                            }
                        }
                        else
                        {
                            const SizeType count =
                                (std::min)(table.Keys.size(), table.Targets.size());
                            for (SizeType index = 0; index < count; ++index)
                            {
                                if (table.Keys[index].Type() == ScriptType::Number &&
                                    table.Keys[index].AsNumber() == key)
                                {
                                    target = table.Targets[index];
                                    break;
                                }
                            }
                        }
                        if (target < 0 ||
                            static_cast<SizeType>(target) > hotChunk.Code.size())
                        {
                            hotHandled = false;
                            break;
                        }
                        frame.Ip = static_cast<SizeType>(target);
                        break;
                    }
                    case OpCode::JumpIfIndexBeyondLength:
                    {
                        if (hotA < 0 || hotA > static_cast<Int32>(hotChunk.Code.size()) ||
                            instruction.B < 0)
                        {
                            hotHandled = false;
                            break;
                        }
                        const UInt32 packed = static_cast<UInt32>(instruction.B);
                        const SizeType indexSlot =
                            frame.LocalBase + static_cast<SizeType>(packed >> 16);
                        const SizeType arraySlot =
                            frame.LocalBase + static_cast<SizeType>(packed & 0xFFFFu);
                        if (indexSlot >= stack.size() || arraySlot >= stack.size() ||
                            stack[indexSlot].Type() != ScriptType::Number ||
                            stack[arraySlot].Type() != ScriptType::Array)
                        {
                            hotHandled = false;
                            break;
                        }
                        const UInt32 handle = stack[arraySlot].HandleValue();
                        const auto& arrays = runtime.Arrays();
                        if (handle >= arrays.size())
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 length = static_cast<Float64>(arrays[handle].Items.size());
                        if (!(stack[indexSlot].AsNumber() < length))
                        {
                            frame.Ip = static_cast<SizeType>(hotA);
                        }
                        break;
                    }
                    case OpCode::AddFieldGlobalConst:
                    {
                        if (hotA < 0 || instruction.B < 0 || instruction.C < 0)
                        {
                            hotHandled = false;
                            break;
                        }
                        const SizeType constantIndex = static_cast<SizeType>(instruction.C);
                        if (constantIndex >= hotChunk.Constants.Count())
                        {
                            hotHandled = false;
                            break;
                        }
                        const ScriptValue object = runtime.ReadGlobalRef(static_cast<UInt32>(hotA));
                        if (object.Type() != ScriptType::Object)
                        {
                            hotHandled = false;
                            break;
                        }
                        ScriptValue* field = runtime.FindFieldById(object, static_cast<UInt32>(instruction.B));
                        const ScriptValue& constant = hotChunk.Constants[constantIndex];
                        if (field == nullptr || field->Type() != ScriptType::Number ||
                            constant.Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        *field = ScriptValue::Number(field->AsNumber() + constant.AsNumber());
                        break;
                    }
                    case OpCode::GetIndexLocalToGlobal:
                    {
                        if (hotA < 0 || instruction.B < 0) { hotHandled = false; break; }
                        const UInt32 packed = static_cast<UInt32>(instruction.B);
                        const SizeType arraySlot = frame.LocalBase +
                            static_cast<SizeType>((packed >> 16) & 0xFFFFu);
                        const SizeType indexSlot =
                            frame.LocalBase + static_cast<SizeType>(packed & 0xFFFFu);
                        const SizeType windowEnd = frame.LocalBase + frame.Chunk->LocalCount;
                        if (arraySlot >= windowEnd || indexSlot >= windowEnd ||
                            arraySlot >= stack.size() || indexSlot >= stack.size())
                        {
                            hotHandled = false;
                            break;
                        }
                        const ScriptValue& target = stack[arraySlot];
                        const ScriptValue& index = stack[indexSlot];
                        if (target.Type() != ScriptType::Array ||
                            index.Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const UInt32 handle = target.HandleValue();
                        const auto& arrays = runtime.Arrays();
                        if (handle >= arrays.size()) { hotHandled = false; break; }
                        const auto& items = arrays[handle].Items;
                        const Float64 position = index.AsNumber();
                        if (!(position >= 0.0) ||
                            !(position < static_cast<Float64>(items.size())))
                        {
                            hotHandled = false;
                            break;
                        }
                        runtime.WriteGlobalRef(static_cast<UInt32>(hotA)) =
                            items[static_cast<SizeType>(position)];
                        break;
                    }
                    case OpCode::GetField:
                    case OpCode::GetFieldKeep:
                        if (!Need(1))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        {
                            const ScriptValue value =
                                runtime.GetFieldById(stack.back(), static_cast<UInt32>(hotA));
                            if (instruction.Op == OpCode::GetField) { stack.back() = value; }
                            else { stack.push_back(value); }
                        }
                        break;
                    case OpCode::SetField:
                    case OpCode::SetFieldDiscard:
                    {
                        if (!Need(2))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        const SizeType top = stack.size();
                        const ScriptValue value = stack[top - 1];
                        const ScriptValue target = stack[top - 2];
                        stack.resize(top - 2);
                        runtime.SetFieldById(target, static_cast<UInt32>(hotA), value);
                        if (instruction.Op == OpCode::SetField) { stack.push_back(value); }
                        break;
                    }
                    case OpCode::GetIndex:
                    case OpCode::GetIndexKeep:
                    {
                        if (!Need(2))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        const SizeType top = stack.size();
                        const ScriptValue indexValue = stack[top - 1];
                        const ScriptValue targetValue = stack[top - 2];
                        const ScriptValue value = runtime.GetIndex(targetValue, indexValue);
                        if (instruction.Op == OpCode::GetIndex)
                        {
                            stack.pop_back();
                            stack.back() = value;
                        }
                        else
                        {
                            stack.push_back(value);
                        }
                        break;
                    }
                    case OpCode::GetIndexLocalLocal:
                    {
                        if (hotA < 0 || instruction.B < 0) { hotHandled = false; break; }
                        const UInt32 packed = static_cast<UInt32>(instruction.B);
                        const SizeType arraySlot = frame.LocalBase +
                            static_cast<SizeType>((packed >> 16) & 0xFFFFu);
                        const SizeType indexSlot =
                            frame.LocalBase + static_cast<SizeType>(packed & 0xFFFFu);
                        const SizeType dstSlot = frame.LocalBase + static_cast<SizeType>(hotA);
                        const SizeType windowEnd = frame.LocalBase + frame.Chunk->LocalCount;
                        if (arraySlot >= windowEnd || indexSlot >= windowEnd ||
                            dstSlot >= windowEnd || dstSlot >= stack.size() ||
                            arraySlot >= stack.size() || indexSlot >= stack.size())
                        {
                            hotHandled = false;
                            break;
                        }
                        const ScriptValue& arrayValue = stack[arraySlot];
                        const ScriptValue& indexValue = stack[indexSlot];
                        if (arrayValue.Type() == ScriptType::Array &&
                            indexValue.Type() == ScriptType::Number)
                        {
                            const UInt32 handle = arrayValue.HandleValue();
                            const auto& arrays = runtime.Arrays();
                            if (handle < arrays.size())
                            {
                                const auto& items = arrays[handle].Items;
                                const Float64 position = indexValue.AsNumber();
                                if (position >= 0.0 && std::isfinite(position) &&
                                    position < static_cast<Float64>(items.size()))
                                {
                                    stack[dstSlot] = items[static_cast<SizeType>(position)];
                                    break;
                                }
                                stack[dstSlot] = ScriptValue::Undefined();
                                break;
                            }
                        }
                        stack[dstSlot] = runtime.GetIndex(arrayValue, indexValue);
                        break;
                    }
                    case OpCode::SetIndex:
                    case OpCode::SetIndexDiscard:
                    {
                        if (!Need(3))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        const SizeType top = stack.size();
                        const ScriptValue value = stack[top - 1];
                        const ScriptValue indexValue = stack[top - 2];
                        const ScriptValue targetValue = stack[top - 3];
                        stack.resize(top - 3);
                        runtime.SetIndex(targetValue, indexValue, value);
                        if (instruction.Op == OpCode::SetIndex) { stack.push_back(value); }
                        break;
                    }
                    case OpCode::GetCapture:
                        if (hotA < 0 || frame.Environment == ScriptValue::InvalidHandle)
                        {
                            error = "capture slot out of range";
                            runtime.EndExecution();
                            return false;
                        }
                        stack.push_back(runtime.GetCapture(frame.Environment, static_cast<UInt32>(hotA)));
                        break;
                    case OpCode::GetLocalCapture:
                        if (hotA < 0 || frame.LocalEnvironment == ScriptValue::InvalidHandle)
                        {
                            error = "local capture out of range";
                            runtime.EndExecution();
                            return false;
                        }
                        stack.push_back(runtime.GetCapture(frame.LocalEnvironment, static_cast<UInt32>(hotA)));
                        break;
                    case OpCode::SetCapture:
                    case OpCode::SetCaptureDiscard:
                        if (hotA < 0 || frame.Environment == ScriptValue::InvalidHandle || !Need(1))
                        {
                            error = "capture slot out of range";
                            runtime.EndExecution();
                            return false;
                        }
                        runtime.SetCapture(frame.Environment, static_cast<UInt32>(hotA), stack.back());
                        if (instruction.Op == OpCode::SetCaptureDiscard) { stack.pop_back(); }
                        break;
                    case OpCode::SetLocalCapture:
                    case OpCode::SetLocalCaptureDiscard:
                        if (hotA < 0 || frame.LocalEnvironment == ScriptValue::InvalidHandle || !Need(1))
                        {
                            error = "local capture out of range";
                            runtime.EndExecution();
                            return false;
                        }
                        runtime.SetCapture(frame.LocalEnvironment, static_cast<UInt32>(hotA), stack.back());
                        if (instruction.Op == OpCode::SetLocalCaptureDiscard) { stack.pop_back(); }
                        break;
                    case OpCode::Call:
                        runtime.RestoreSteps(localSteps);
                        if (!Call(static_cast<SizeType>(hotA), error))
                        {
                            runtime.EndExecution();
                            return false;
                        }
                        localSteps = runtime.Steps();
                        break;
                    case OpCode::Return:
                    {
                        if (frames.size() <= 1)
                        {
                            result = TakeResult();
                            runtime.EndExecution(&result);
                            return true;
                        }
                        ScriptValue returned = stack.empty()
                            ? ScriptValue::Undefined() : std::move(stack.back());
                        if (!stack.empty()) { stack.pop_back(); }
                        CompleteReturn(std::move(returned));
                        break;
                    }
                    case OpCode::CalcLocalConst:
                    {
                        if (hotA < 0 || instruction.B < 0 || instruction.C < 0)
                        {
                            hotHandled = false;
                            break;
                        }
                        const SizeType slot = frame.LocalBase + static_cast<SizeType>(hotA);
                        const SizeType constantIndex = static_cast<SizeType>(instruction.B);
                        const OpCode arithmetic = static_cast<OpCode>(instruction.C);
                        if (slot >= stack.size() || constantIndex >= hotChunk.Constants.Count() ||
                            stack[slot].Type() != ScriptType::Number ||
                            hotChunk.Constants[constantIndex].Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 x = stack[slot].AsNumber();
                        const Float64 y = hotChunk.Constants[constantIndex].AsNumber();
                        Float64 value = 0.0;
                        switch (arithmetic)
                        {
                        case OpCode::Add: value = x + y; break;
                        case OpCode::Sub: value = x - y; break;
                        case OpCode::Mul: value = x * y; break;
                        case OpCode::Div: value = x / y; break;
                        default: hotHandled = false; break;
                        }
                        if (!hotHandled) { break; }
                        stack.push_back(ScriptValue::Number(value));
                        break;
                    }
                    case OpCode::Dup2:
                    {
                        if (!Need(2))
                        {
                            error = "operand stack underflow";
                            runtime.EndExecution();
                            return false;
                        }
                        const ScriptValue first = stack[stack.size() - 2];
                        const ScriptValue second = stack[stack.size() - 1];
                        stack.push_back(first);
                        stack.push_back(second);
                        break;
                    }
                    case OpCode::AddIndexConst:
                    {
                        if (hotA < 0 ||
                            static_cast<SizeType>(hotA) >= hotChunk.Constants.Count() || !Need(3))
                        {
                            hotHandled = false;
                            break;
                        }
                        const SizeType top = stack.size();
                        const ScriptValue& target = stack[top - 3];
                        const ScriptValue& indexValue = stack[top - 2];
                        const ScriptValue& value = stack[top - 1];
                        const ScriptValue& constant = hotChunk.Constants[static_cast<SizeType>(hotA)];
                        if (target.Type() != ScriptType::Array ||
                            indexValue.Type() != ScriptType::Number ||
                            value.Type() != ScriptType::Number ||
                            constant.Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const UInt32 handle = target.HandleValue();
                        if (handle >= runtime.Arrays().size())
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 position = indexValue.AsNumber();
                        if (!(position >= 0.0) || !std::isfinite(position) ||
                            position >= 2147483647.0)
                        {
                            hotHandled = false;
                            break;
                        }
                        const ScriptValue updated =
                            ScriptValue::Number(value.AsNumber() + constant.AsNumber());
                        const ScriptValue targetCopy = target;
                        const ScriptValue indexCopy = indexValue;
                        stack.resize(top - 3);
                        runtime.SetIndex(targetCopy, indexCopy, updated);
                        break;
                    }
                    case OpCode::AddLocalConstJump:
                    case OpCode::AddGlobalConstJump:
                    {
                        if (hotA < 0 || hotA > static_cast<Int32>(hotChunk.Code.size()) ||
                            instruction.B < 0 || instruction.C < 0)
                        {
                            hotHandled = false;
                            break;
                        }
                        const SizeType constantIndex = static_cast<SizeType>(instruction.C);
                        if (constantIndex >= hotChunk.Constants.Count())
                        {
                            hotHandled = false;
                            break;
                        }
                        const ScriptValue& right = hotChunk.Constants[constantIndex];
                        ScriptValue* destination = nullptr;
                        if (instruction.Op == OpCode::AddGlobalConstJump)
                        {
                            destination = &runtime.WriteGlobalRef(static_cast<UInt32>(instruction.B));
                        }
                        else
                        {
                            const SizeType slot =
                                frame.LocalBase + static_cast<SizeType>(instruction.B);
                            if (slot >= stack.size()) { hotHandled = false; break; }
                            destination = &stack[slot];
                        }
                        ScriptValue& dst = *destination;
                        if (dst.Type() == ScriptType::Number && right.Type() == ScriptType::Number)
                        {
                            dst = ScriptValue::Number(dst.AsNumber() + right.AsNumber());
                        }
                        else if (dst.Type() == ScriptType::String &&
                                 right.Type() == ScriptType::String)
                        {
                            if (!dst.TryAppendInPlace(right)) { dst = runtime.Add(dst, right); }
                        }
                        else
                        {
                            hotHandled = false;
                            break;
                        }
                        frame.Ip = static_cast<SizeType>(hotA);
                        break;
                    }
                    case OpCode::CallGlobalZero:
                        if (!ExecCallGlobalZero(hotA, instruction.B, error))
                        {
                            runtime.EndExecution();
                            return false;
                        }
                        break;
                    case OpCode::CallLocalZero:
                        if (!ExecCallLocalZero(frame, hotA, instruction.B, error))
                        {
                            runtime.EndExecution();
                            return false;
                        }
                        break;
                    case OpCode::CalcLocalLocal:
                    {
                        if (hotA < 0 || instruction.B < 0 || instruction.C < 0)
                        {
                            hotHandled = false;
                            break;
                        }
                        const SizeType leftSlot = frame.LocalBase + static_cast<SizeType>(hotA);
                        const SizeType rightSlot =
                            frame.LocalBase + static_cast<SizeType>(instruction.B);
                        const OpCode arithmetic = static_cast<OpCode>(instruction.C);
                        if (leftSlot >= stack.size() || rightSlot >= stack.size() ||
                            stack[leftSlot].Type() != ScriptType::Number ||
                            stack[rightSlot].Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 x = stack[leftSlot].AsNumber();
                        const Float64 y = stack[rightSlot].AsNumber();
                        Float64 value = 0.0;
                        switch (arithmetic)
                        {
                        case OpCode::Add: value = x + y; break;
                        case OpCode::Sub: value = x - y; break;
                        case OpCode::Mul: value = x * y; break;
                        case OpCode::Div: value = x / y; break;
                        default: hotHandled = false; break;
                        }
                        if (!hotHandled) { break; }
                        stack.push_back(ScriptValue::Number(value));
                        break;
                    }
                    case OpCode::LocalBinaryStore:
                    case OpCode::GlobalBinaryStore:
                    {
                        if (hotA < 0 || instruction.B < 0 || !Need(2))
                        {
                            hotHandled = false;
                            break;
                        }
                        const OpCode arithmetic = static_cast<OpCode>(instruction.B);
                        if (arithmetic != OpCode::Add && arithmetic != OpCode::Sub &&
                            arithmetic != OpCode::Mul && arithmetic != OpCode::Div)
                        {
                            hotHandled = false;
                            break;
                        }
                        const SizeType top = stack.size();
                        if (stack[top - 2].Type() != ScriptType::Number ||
                            stack[top - 1].Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 x = stack[top - 2].AsNumber();
                        const Float64 y = stack[top - 1].AsNumber();
                        Float64 value = 0.0;
                        switch (arithmetic)
                        {
                        case OpCode::Add: value = x + y; break;
                        case OpCode::Sub: value = x - y; break;
                        case OpCode::Mul: value = x * y; break;
                        default: value = x / y; break;
                        }
                        const ScriptValue result = ScriptValue::Number(value);
                        if (instruction.Op == OpCode::LocalBinaryStore)
                        {
                            const SizeType slot =
                                frame.LocalBase + static_cast<SizeType>(hotA);
                            if (slot >= top - 2)
                            {
                                hotHandled = false;
                                break;
                            }
                            stack.resize(top - 2);
                            stack[slot] = result;
                        }
                        else
                        {
                            stack.resize(top - 2);
                            runtime.WriteGlobalRef(static_cast<UInt32>(hotA)) = result;
                        }
                        break;
                    }
                    case OpCode::IndexUpdateAdd:
                    {
                        if (hotA < 0 ||
                            static_cast<SizeType>(hotA) >= hotChunk.Constants.Count() ||
                            !Need(4))
                        {
                            hotHandled = false;
                            break;
                        }
                        const SizeType top = stack.size();
                        const ScriptValue& target1 = stack[top - 4];
                        const ScriptValue& index1 = stack[top - 3];
                        const ScriptValue& target2 = stack[top - 2];
                        const ScriptValue& index2 = stack[top - 1];
                        const ScriptValue& constant =
                            hotChunk.Constants[static_cast<SizeType>(hotA)];
                        if (target1.Type() != ScriptType::Array ||
                            index1.Type() != ScriptType::Number ||
                            target2.Type() != ScriptType::Array ||
                            index2.Type() != ScriptType::Number ||
                            constant.Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const UInt32 handle2 = target2.HandleValue();
                        const UInt32 handle1 = target1.HandleValue();
                        auto& arrays = runtime.Arrays();
                        if (handle2 >= arrays.size() || handle1 >= arrays.size())
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 readPosition = index2.AsNumber();
                        const auto& sourceItems = arrays[handle2].Items;
                        if (!(readPosition >= 0.0) ||
                            !(readPosition < static_cast<Float64>(sourceItems.size())))
                        {
                            hotHandled = false;
                            break;
                        }
                        const ScriptValue& old = sourceItems[static_cast<SizeType>(readPosition)];
                        if (old.Type() != ScriptType::Number)
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 writePosition = index1.AsNumber();
                        if (!(writePosition >= 0.0) || !std::isfinite(writePosition) ||
                            writePosition >= 2147483647.0)
                        {
                            hotHandled = false;
                            break;
                        }
                        const Float64 updatedValue = old.AsNumber() + constant.AsNumber();
                        stack.resize(top - 4);
                        auto& targetItems = runtime.Arrays()[handle1].Items;
                        const SizeType position = static_cast<SizeType>(writePosition);
                        if (position >= targetItems.size())
                        {
                            targetItems.resize(position + 1u, ScriptValue::Undefined());
                        }
                        targetItems[position] = ScriptValue::Number(updatedValue);
                        break;
                    }
                    default:
                        hotHandled = false;
                        break;
                    }
                    if (hotHandled) { continue; }
                }
                // 必须在执行之前判断：函数内的 Return 会弹帧，
                // 执行后 frames.size() 也可能变成 1，不能据此当成顶层返回。
                const bool topLevelReturn =
                    instruction.Op == OpCode::Return && frames.size() <= 1;
                runtime.RestoreSteps(localSteps);
                if (!Step(instruction, error))
                {
                    runtime.EndExecution();
                    return false;
                }
                localSteps = runtime.Steps();
                if (instruction.Op == OpCode::Halt || topLevelReturn)
                {
                    result = TakeResult();
                    // 返回值可能是本次执行刚创建的对象，压缩句柄池时必须作为根。
                    runtime.EndExecution(&result);
                    return true;
                }
            }
        }

        /// <summary>取顶层结果：局部槽就在操作数栈底部，必须跳过窗口再取值。</summary>
        /// <returns>脚本结果值。</returns>
        [[nodiscard]] ScriptValue TakeResult() const
        {
            if (frames.empty())
            {
                return stack.empty() ? lastPopped : stack.back();
            }
            const Frame& top = frames.back();
            const SizeType windowEnd = top.LocalBase + top.Chunk->LocalCount;
            return stack.size() > windowEnd ? stack.back() : lastPopped;
        }

        /// <summary>在栈上开辟一个调用帧的局部槽窗口。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="returnBase">返回时截断到的位置。</param>
        /// <param name="localBase">窗口起始位置。</param>
        void PushFrame(const ScriptChunk& chunk, SizeType returnBase, SizeType localBase,
                       UInt32 environment = ScriptValue::InvalidHandle,
                       UInt32 localEnvironment = ScriptValue::InvalidHandle,
                       UInt32 chunkIndex = InvalidChunkIndex,
                       UInt8 returnKind = 0, Int32 returnSlot = -1)
        {
            if (stack.size() < localBase)
            {
                stack.resize(localBase, ScriptValue::Undefined());
            }
            stack.resize(localBase + chunk.LocalCount, ScriptValue::Undefined());
            if (localEnvironment == ScriptValue::InvalidHandle && chunk.LocalEnvironmentCount != 0)
            {
                localEnvironment = runtime.CreateEnvironment(chunk.LocalEnvironmentCount);
                for (SizeType i = 0; i < chunk.LocalCaptureSlots.size(); ++i)
                {
                    const Int32 capture = chunk.LocalCaptureSlots[i];
                    if (capture >= 0 && localBase + i < stack.size())
                    {
                        runtime.SetCapture(localEnvironment, static_cast<UInt32>(capture), stack[localBase + i]);
                    }
                }
            }
            // 闭包调用（Call 传 info->Environment 作 environment 且未给
            // localEnvironment 时）：捕获单元池同时充当本帧的局部捕获环境
            if (localEnvironment == ScriptValue::InvalidHandle &&
                environment != ScriptValue::InvalidHandle)
            {
                localEnvironment = environment;
            }
            // 原地构造帧：避免 Frame 含 Handlers vector 时整体拷贝。
            frames.emplace_back();
            Frame& frame = frames.back();
            frame.Chunk = &chunk;
            frame.Code = chunk.Code.Data();
            frame.CodeSize = chunk.Code.Count();
            frame.Constants = chunk.Constants.Data();
            frame.ConstantCount = chunk.Constants.Count();
            frame.ReturnBase = returnBase;
            frame.LocalBase = localBase;
            frame.Environment = environment;
            frame.LocalEnvironment = localEnvironment;
            frame.ChunkIndex = chunkIndex;
            frame.JitChunk = -1;
            frame.LoopHints = nullptr;
            frame.LoopHintCount = 0;
            if (jitCache != nullptr && !profilerEnabled)
            {
                if (lastJitChunk != &chunk)
                {
                    (void)ResolveJitChunk(chunk);
                }
                if (lastJitChunk == &chunk && lastJitHints != nullptr)
                {
                    frame.JitChunk = lastJitIndex;
                    frame.LoopHints = lastJitHints;
                    frame.LoopHintCount = lastJitHintCount;
                }
            }
            frame.ReturnKind = returnKind;
            frame.ReturnSlot = returnSlot;
        }

        /// <summary>栈深是否足够。</summary>
        /// <param name="count">需要的元素个数。</param>
        /// <returns>不足时返回 false。</returns>
        [[nodiscard]] bool Need(SizeType count) const noexcept
        {
            return stack.size() >= count;
        }

        /// <summary>弹出栈顶（移动语义）。</summary>
        /// <returns>栈顶值的副本外移结果。</returns>
        [[nodiscard]] ScriptValue Pop() noexcept
        {
            ScriptValue value = std::move(stack.back());
            stack.pop_back();
            return value;
        }

        /// <summary>执行单条指令。</summary>
        /// <param name="instruction">指令。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>是否成功。</returns>
        ASL_NOINLINE bool Step(const Instruction& instruction, std::string& error)
        {
            Frame& frame = frames.back();
            const ScriptChunk& chunk = *frame.Chunk;
            const Int32 a = instruction.A;

            switch (instruction.Op)
            {
            case OpCode::Constant:
                if (a < 0 || a >= static_cast<Int32>(chunk.Constants.size()))
                {
                    error = "constant index out of range";
                    return false;
                }
                stack.push_back(chunk.Constants[static_cast<SizeType>(a)]);
                return true;
            case OpCode::Dup:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                stack.push_back(stack.back());
                return true;
            case OpCode::Undefined: stack.push_back(ScriptValue::Undefined()); return true;
            case OpCode::Null:      stack.push_back(ScriptValue::Null()); return true;
            case OpCode::True:      stack.push_back(ScriptValue::Boolean(true)); return true;
            case OpCode::False:     stack.push_back(ScriptValue::Boolean(false)); return true;
            case OpCode::Pop:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                lastPopped = std::move(stack.back());
                stack.pop_back();
                return true;
            case OpCode::GetGlobal:
                stack.push_back(runtime.GetGlobalSlot(static_cast<UInt32>(a)));
                return true;
            case OpCode::SetGlobal:
            case OpCode::SetGlobalDiscard:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                runtime.SetGlobalSlot(static_cast<UInt32>(a), stack.back());
                if (instruction.Op == OpCode::SetGlobalDiscard) { stack.pop_back(); }
                return true;
            case OpCode::GetCapture:
                if (a < 0 || frame.Environment == ScriptValue::InvalidHandle)
                {
                    error = "capture slot out of range";
                    return false;
                }
                stack.push_back(runtime.GetCapture(frame.Environment, static_cast<UInt32>(a)));
                return true;
            case OpCode::GetLocalCapture:
            {
                const SizeType slot = frame.LocalBase + static_cast<SizeType>(a);
                if (a < 0 || frame.LocalEnvironment == ScriptValue::InvalidHandle)
                { error = "local capture out of range"; return false; }
                stack.push_back(runtime.GetCapture(frame.LocalEnvironment, static_cast<UInt32>(a)));
                return true;
            }
            case OpCode::SetLocalCapture:
            case OpCode::SetLocalCaptureDiscard:
            {
                const SizeType slot = frame.LocalBase + static_cast<SizeType>(a);
                if (a < 0 || frame.LocalEnvironment == ScriptValue::InvalidHandle || !Need(1))
                { error = "local capture out of range"; return false; }
                runtime.SetCapture(frame.LocalEnvironment, static_cast<UInt32>(a), stack.back());
                if (instruction.Op == OpCode::SetLocalCaptureDiscard) { stack.pop_back(); }
                return true;
            }
            case OpCode::AddLocalLocal:
            case OpCode::SubLocalLocal:
            case OpCode::MulLocalLocal:
            {
                if (a < 0 || instruction.B < 0)
                {
                    error = "local slot out of range";
                    return false;
                }
                const SizeType dst = frame.LocalBase + static_cast<SizeType>(a);
                const SizeType lhs =
                    frame.LocalBase + static_cast<SizeType>(
                        (static_cast<UInt32>(instruction.B) >> 16) & 0xFFFFu);
                const SizeType rhs =
                    frame.LocalBase + static_cast<SizeType>(
                        static_cast<UInt32>(instruction.B) & 0xFFFFu);
                if (dst >= stack.size() || lhs >= stack.size() || rhs >= stack.size())
                {
                    error = "local slot out of range";
                    return false;
                }
                if (instruction.Op == OpCode::AddLocalLocal)
                {
                    if (dst == lhs && stack[lhs].TryAppendInPlace(stack[rhs]))
                    {
                        // 原地追加：缓冲唯一持有且 dst 就是左操作数槽
                    }
                    else
                    {
                        stack[dst] = runtime.Add(stack[lhs], stack[rhs]);
                    }
                }
                else
                {
                    const Float64 x = ScriptRuntime::ToNumber(stack[lhs]);
                    const Float64 y = ScriptRuntime::ToNumber(stack[rhs]);
                    stack[dst] = ScriptValue::Number(
                        instruction.Op == OpCode::SubLocalLocal ? x - y : x * y);
                }
                return true;
            }
            case OpCode::CompareLocalConst:
            {
                if (a < 0 || instruction.B < 0)
                {
                    error = "local slot or constant out of range";
                    return false;
                }
                const UInt32 packed = static_cast<UInt32>(instruction.B);
                const SizeType constantIndex = static_cast<SizeType>(packed >> 4);
                const SizeType slot = frame.LocalBase + static_cast<SizeType>(a);
                if (slot >= stack.size() || constantIndex >= chunk.Constants.Count())
                {
                    error = "local slot or constant out of range";
                    return false;
                }
                stack.push_back(ScriptValue::Boolean(CompareValues(
                    CompareKindToOp(packed & 0xFu), stack[slot],
                    chunk.Constants[constantIndex])));
                return true;
            }
            case OpCode::ModLocalConst:
            {
                if (a < 0 || instruction.B < 0)
                {
                    error = "local slot or constant out of range";
                    return false;
                }
                const SizeType constantIndex = static_cast<SizeType>(instruction.B);
                const SizeType slot = frame.LocalBase + static_cast<SizeType>(a);
                if (slot >= stack.size() || constantIndex >= chunk.Constants.Count())
                {
                    error = "local slot or constant out of range";
                    return false;
                }
                const Float64 x = ScriptRuntime::ToNumber(stack[slot]);
                const Float64 y = ScriptRuntime::ToNumber(chunk.Constants[constantIndex]);
                stack.push_back(ScriptValue::Number(ModuloValues(x, y, luaMode)));
                return true;
            }
            case OpCode::SetCapture:
            case OpCode::SetCaptureDiscard:
                if (a < 0 || frame.Environment == ScriptValue::InvalidHandle || !Need(1))
                {
                    error = "capture slot out of range";
                    return false;
                }
                runtime.SetCapture(frame.Environment, static_cast<UInt32>(a), stack.back());
                if (instruction.Op == OpCode::SetCaptureDiscard) { stack.pop_back(); }
                return true;
            case OpCode::GetLocal:
            {
                const SizeType slot = frame.LocalBase + static_cast<SizeType>(a);
                if (a < 0 || slot >= stack.size())
                {
                    error = "local slot out of range";
                    return false;
                }
                stack.push_back(stack[slot]);
                return true;
            }
            case OpCode::SetLocal:
            case OpCode::SetLocalDiscard:
            {
                const SizeType slot = frame.LocalBase + static_cast<SizeType>(a);
                if (!Need(1) || a < 0 || slot >= stack.size())
                {
                    error = "local slot out of range";
                    return false;
                }
                stack[slot] = stack.back();
                if (instruction.Op == OpCode::SetLocalDiscard) { stack.pop_back(); }
                return true;
            }
            case OpCode::IncLocal:
            {
                if (a < 0) { error = "local slot out of range"; return false; }
                const SizeType slot = frame.LocalBase + static_cast<SizeType>(a);
                if (slot >= stack.size()) { error = "local slot out of range"; return false; }
                const Float64 delta = static_cast<Float64>(instruction.B);
                if (instruction.B >= 0)
                {
                    // 正增量走 Add 语义：左值是字符串时按拼接处理。
                    stack[slot] = runtime.Add(stack[slot], ScriptValue::Number(delta));
                }
                else
                {
                    // 负增量走减法语义：先转数值，避免 "5" - 1 被当成拼接。
                    stack[slot] = ScriptValue::Number(
                        ScriptRuntime::ToNumber(stack[slot]) + delta);
                }
                return true;
            }
            case OpCode::IncField:
            case OpCode::IncFieldDiscard:
            {
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                const ScriptValue target = Pop();
                const ScriptValue old = runtime.GetFieldById(target, static_cast<UInt32>(a));
                const UInt32 flags = static_cast<UInt32>(instruction.B);
                const Float64 delta = (flags & 1u) != 0 ? -1.0 : 1.0;
                const ScriptValue updated =
                    ScriptValue::Number(ScriptRuntime::ToNumber(old) + delta);
                runtime.SetFieldById(target, static_cast<UInt32>(a), updated);
                if (instruction.Op != OpCode::IncFieldDiscard)
                {
                    stack.push_back((flags & 2u) != 0 ? old : updated);
                }
                return true;
            }
            case OpCode::IncIndex:
            case OpCode::IncIndexDiscard:
            {
                if (!Need(2)) { error = "operand stack underflow"; return false; }
                const ScriptValue index = Pop();
                const ScriptValue target = Pop();
                const ScriptValue old = runtime.GetIndex(target, index);
                const UInt32 flags = static_cast<UInt32>(instruction.B);
                const Float64 delta = (flags & 1u) != 0 ? -1.0 : 1.0;
                const ScriptValue updated =
                    ScriptValue::Number(ScriptRuntime::ToNumber(old) + delta);
                runtime.SetIndex(target, index, updated);
                if (instruction.Op != OpCode::IncIndexDiscard)
                {
                    stack.push_back((flags & 2u) != 0 ? old : updated);
                }
                return true;
            }
            case OpCode::GetField:
            case OpCode::GetFieldKeep:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                {
                    const ScriptValue value =
                        runtime.GetFieldById(stack.back(), static_cast<UInt32>(a));
                    if (instruction.Op == OpCode::GetField) { stack.back() = value; }
                    else { stack.push_back(value); }
                }
                return true;
            case OpCode::SetField:
            case OpCode::SetFieldDiscard:
                if (!Need(2)) { error = "operand stack underflow"; return false; }
                {
                    const ScriptValue value = Pop();
                    const ScriptValue target = Pop();
                    runtime.SetFieldById(target, static_cast<UInt32>(a), value);
                    if (instruction.Op == OpCode::SetField) { stack.push_back(value); }
                }
                return true;
            case OpCode::GetIndex:
            case OpCode::GetIndexKeep:
                if (!Need(2)) { error = "operand stack underflow"; return false; }
                {
                    const ScriptValue index = stack[stack.size() - 1];
                    const ScriptValue target = stack[stack.size() - 2];
                    const ScriptValue value = runtime.GetIndex(target, index);
                    if (instruction.Op == OpCode::GetIndex)
                    {
                        stack.pop_back();
                        stack.back() = value;
                    }
                    else
                    {
                        stack.push_back(value);
                    }
                }
                return true;
            case OpCode::GetIndexLocalLocal:
            {
                if (a < 0 || instruction.B < 0)
                {
                    error = "local slot out of range";
                    return false;
                }
                const UInt32 packed = static_cast<UInt32>(instruction.B);
                const SizeType arraySlot = frame.LocalBase +
                    static_cast<SizeType>((packed >> 16) & 0xFFFFu);
                const SizeType indexSlot =
                    frame.LocalBase + static_cast<SizeType>(packed & 0xFFFFu);
                const SizeType dstSlot = frame.LocalBase + static_cast<SizeType>(a);
                const SizeType windowEnd = frame.LocalBase + frame.Chunk->LocalCount;
                if (arraySlot >= windowEnd || indexSlot >= windowEnd ||
                    dstSlot >= windowEnd || dstSlot >= stack.size() ||
                    arraySlot >= stack.size() || indexSlot >= stack.size())
                {
                    error = "local slot out of range";
                    return false;
                }
                // 必须在写回之前求值：dst 允许与 array / index 是同一个槽。
                const ScriptValue value = runtime.GetIndex(stack[arraySlot], stack[indexSlot]);
                stack[dstSlot] = value;
                return true;
            }
            case OpCode::SetIndex:
            case OpCode::SetIndexDiscard:
                if (!Need(3)) { error = "operand stack underflow"; return false; }
                {
                    const ScriptValue value = Pop();
                    const ScriptValue index = Pop();
                    const ScriptValue target = Pop();
                    runtime.SetIndex(target, index, value);
                    if (instruction.Op == OpCode::SetIndex) { stack.push_back(value); }
                }
                return true;
            case OpCode::DeleteField:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                {
                    const bool removed = runtime.DeleteFieldById(
                        stack.back(), static_cast<UInt32>(a));
                    stack.back() = ScriptValue::Boolean(removed);
                }
                return true;
            case OpCode::DeleteIndex:
                if (!Need(2)) { error = "operand stack underflow"; return false; }
                {
                    const ScriptValue index = Pop();
                    const ScriptValue target = Pop();
                    stack.push_back(ScriptValue::Boolean(
                        runtime.DeleteIndex(target, index)));
                }
                return true;
            case OpCode::HasProperty:
                if (!Need(2)) { error = "operand stack underflow"; return false; }
                {
                    const ScriptValue target = Pop();
                    const ScriptValue key = Pop();
                    stack.push_back(ScriptValue::Boolean(
                        runtime.HasProperty(target, key)));
                }
                return true;
            case OpCode::Add:
            case OpCode::Sub:
            case OpCode::Mul:
            case OpCode::Div:
            case OpCode::Mod:
            case OpCode::FloorDiv:
            case OpCode::Pow:
                if (!Need(2)) { error = "operand stack underflow"; return false; }
                {
                    // 数值快路径：直接读写栈顶两槽，避免 Pop 复制与运行时二次分派。
                    // 循环累加/计数（s += i、i * 3）是解释执行最常见形态。
                    if (stack[stack.size() - 2].Type() == ScriptType::Number &&
                        stack[stack.size() - 1].Type() == ScriptType::Number)
                    {
                        const Float64 x = stack[stack.size() - 2].AsNumber();
                        const Float64 y = stack[stack.size() - 1].AsNumber();
                        Float64 value = 0.0;
                        switch (instruction.Op)
                        {
                        case OpCode::Add: value = x + y; break;
                        case OpCode::Sub: value = x - y; break;
                        case OpCode::Mul: value = x * y; break;
                        case OpCode::Div: value = x / y; break;
                        case OpCode::FloorDiv: value = std::floor(x / y); break;
                        case OpCode::Pow: value = std::pow(x, y); break;
                        default: value = ModuloValues(x, y, luaMode); break;
                        }
                        stack.pop_back();
                        stack.back() = ScriptValue::Number(value);
                        return true;
                    }
                    const ScriptValue right = Pop();
                    ScriptValue left = Pop();
                    if (instruction.Op == OpCode::Add)
                    {
                        // Add 兼顾数值加法与字符串连接，由运行时按类型分派。
                        // 原地追加快路径：left 弹出后若其字符串缓冲唯一持有，
                        // 直接在缓冲里追加（s = s + 'x' 的 O(n²) 拷贝降为 O(n)）
                        if (left.TryAppendInPlace(right))
                        {
                            stack.push_back(std::move(left));
                        }
                        else
                        {
                            stack.push_back(runtime.Add(left, right));
                        }
                    }
                    else
                    {
                        const Float64 x = ScriptRuntime::ToNumber(left);
                        const Float64 y = ScriptRuntime::ToNumber(right);
                        Float64 value = 0.0;
                        switch (instruction.Op)
                        {
                        case OpCode::Sub: value = x - y; break;
                        case OpCode::Mul: value = x * y; break;
                        case OpCode::Div: value = x / y; break;
                        case OpCode::FloorDiv: value = std::floor(x / y); break;
                        case OpCode::Pow: value = std::pow(x, y); break;
                        case OpCode::Mod:
                            value = ModuloValues(x, y, luaMode);
                            break;
                        default:          value = std::fmod(x, y); break;
                        }
                        stack.push_back(ScriptValue::Number(value));
                    }
                }
                return true;
            case OpCode::Concat:
                if (!Need(2)) { error = "operand stack underflow"; return false; }
                {
                    const ScriptValue right = Pop();
                    const ScriptValue left = Pop();
                    String text = runtime.ToStringValue(left);
                    text.Append(runtime.ToStringValue(right));
                    stack.push_back(ScriptValue::Text(text));
                }
                return true;
            case OpCode::BitAnd:
            case OpCode::BitOr:
            case OpCode::BitXor:
            case OpCode::ShiftLeft:
            case OpCode::ShiftRight:
            case OpCode::ShiftRightUnsigned:
                if (!Need(2)) { error = "operand stack underflow"; return false; }
                {
                    const ScriptValue right = Pop();
                    const ScriptValue left = Pop();
                    const Int32 leftInt = ToInt32Value(ScriptRuntime::ToNumber(left));
                    const Int32 rightInt = ToInt32Value(ScriptRuntime::ToNumber(right));
                    const UInt32 shift = static_cast<UInt32>(rightInt) & 31u;
                    Float64 value = 0.0;
                    switch (instruction.Op)
                    {
                    case OpCode::BitAnd:
                        value = static_cast<Float64>(leftInt & rightInt);
                        break;
                    case OpCode::BitOr:
                        value = static_cast<Float64>(leftInt | rightInt);
                        break;
                    case OpCode::BitXor:
                        value = static_cast<Float64>(leftInt ^ rightInt);
                        break;
                    case OpCode::ShiftLeft:
                        value = static_cast<Float64>(
                            static_cast<Int32>(static_cast<UInt32>(leftInt) << shift));
                        break;
                    case OpCode::ShiftRight:
                        value = static_cast<Float64>(leftInt >> shift);
                        break;
                    default:
                        value = static_cast<Float64>(
                            static_cast<UInt32>(leftInt) >> shift);
                        break;
                    }
                    stack.push_back(ScriptValue::Number(value));
                }
                return true;
            case OpCode::BitNot:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                {
                    const Int32 value = ToInt32Value(ScriptRuntime::ToNumber(Pop()));
                    stack.push_back(ScriptValue::Number(static_cast<Float64>(~value)));
                }
                return true;
            case OpCode::Neg:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                stack.push_back(ScriptValue::Number(-ScriptRuntime::ToNumber(Pop())));
                return true;
            case OpCode::Not:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                stack.push_back(ScriptValue::Boolean(!(luaMode ? ScriptRuntime::LuaTruthy(Pop())
                                                                   : ScriptRuntime::JavaScriptTruthy(Pop()))));
                return true;
            case OpCode::Length:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                stack.push_back(runtime.Length(Pop()));
                return true;
            case OpCode::Typeof:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                {
                    static const char* names[] = {"undefined", "object", "boolean", "number",
                                                 "string", "object", "object", "function",
                                                 "function"};
                    stack.push_back(ScriptValue::Text(
                        String(names[static_cast<UInt8>(Pop().Type())])));
                }
                return true;
            case OpCode::Equal: case OpCode::NotEqual:
            case OpCode::StrictEqual: case OpCode::StrictNotEqual:
            case OpCode::Less: case OpCode::LessEqual:
            case OpCode::Greater: case OpCode::GreaterEqual:
                return Compare(instruction.Op, error);
            case OpCode::Jump:
                if (a < 0 || a > static_cast<Int32>(chunk.Code.size()))
                {
                    error = "jump target out of range";
                    return false;
                }
                frame.Ip = static_cast<SizeType>(a);
                return true;
            case OpCode::JumpIfFalse:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                {
                    const ScriptValue condition = Pop();
                    const bool truthy = luaMode ? ScriptRuntime::LuaTruthy(condition)
                                                : ScriptRuntime::JavaScriptTruthy(condition);
                    if (!truthy && a >= 0) { frame.Ip = static_cast<SizeType>(a); }
                }
                return true;
            case OpCode::JumpIfFalseKeep:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                if (!(luaMode ? ScriptRuntime::LuaTruthy(stack.back())
                              : ScriptRuntime::JavaScriptTruthy(stack.back())) && a >= 0)
                {
                    frame.Ip = static_cast<SizeType>(a);
                }
                return true;
            case OpCode::JumpIfTrueKeep:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                if ((luaMode ? ScriptRuntime::LuaTruthy(stack.back())
                             : ScriptRuntime::JavaScriptTruthy(stack.back())) && a >= 0)
                {
                    frame.Ip = static_cast<SizeType>(a);
                }
                return true;
            case OpCode::JumpIfNotNullishKeep:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                {
                    const ScriptType type = stack.back().Type();
                    if (type != ScriptType::Null && type != ScriptType::Undefined && a >= 0)
                    {
                        frame.Ip = static_cast<SizeType>(a);
                    }
                }
                return true;
            case OpCode::SwitchJump:
            {
                if (a < 0 || static_cast<SizeType>(a) >= chunk.SwitchTables.size())
                {
                    error = "switch table index out of range";
                    return false;
                }
                const ScriptSwitchTable& table = chunk.SwitchTables[static_cast<SizeType>(a)];
                const SizeType slot = frame.LocalBase + static_cast<SizeType>(table.SubjectSlot);
                if (slot >= stack.size())
                {
                    error = "switch subject slot out of range";
                    return false;
                }
                Int32 target = table.DefaultTarget;
                if (table.SortedByNumber && stack[slot].Type() == ScriptType::Number)
                {
                    // 全数值键已排序；类型不是 Number 时不能走二分，
                    // 否则字符串 "2" 会被错误地当成数字 case 2 命中。
                    const Float64 key = stack[slot].AsNumber();
                    SizeType low = 0;
                    SizeType high = table.Keys.size();
                    while (low < high)
                    {
                        const SizeType mid = low + (high - low) / 2;
                        if (table.Keys[mid].AsNumber() < key) { low = mid + 1; }
                        else { high = mid; }
                    }
                    if (low < table.Keys.size() && low < table.Targets.size() &&
                        table.Keys[low].AsNumber() == key)
                    {
                        target = table.Targets[low];
                    }
                }
                else
                {
                    for (SizeType i = 0; i < table.Keys.size() && i < table.Targets.size(); ++i)
                    {
                        if (runtime.Equals(stack[slot], table.Keys[i], true))
                        {
                            target = table.Targets[i];
                            break;
                        }
                    }
                }
                if (target < 0 || static_cast<SizeType>(target) > chunk.Code.Count())
                {
                    error = "switch jump target out of range";
                    return false;
                }
                frame.Ip = static_cast<SizeType>(target);
                return true;
            }
            case OpCode::JumpIfIndexBeyondLength:
            {
                if (a < 0 || instruction.B < 0 ||
                    static_cast<SizeType>(a) > chunk.Code.Count())
                {
                    error = "for-of slot or jump target out of range";
                    return false;
                }
                const UInt32 packed = static_cast<UInt32>(instruction.B);
                const SizeType indexSlot =
                    frame.LocalBase + static_cast<SizeType>(packed >> 16);
                const SizeType arraySlot =
                    frame.LocalBase + static_cast<SizeType>(packed & 0xFFFFu);
                if (indexSlot >= stack.size() || arraySlot >= stack.size())
                {
                    error = "for-of slot out of range";
                    return false;
                }
                // 与原始五连（GetLocal idx; GetLocal arr; GetField length;
                // Less; JumpIfFalse）完全等价：每轮读取 length，并走通用 Less
                // 比较（两侧均为数值时走数值快路径，字符串等类型保持原语义）。
                const ScriptValue lengthValue = runtime.GetField(stack[arraySlot], "length");
                if (!CompareValues(OpCode::Less, stack[indexSlot], lengthValue))
                {
                    frame.Ip = static_cast<SizeType>(a);
                }
                return true;
            }
            case OpCode::MakeArray:
                if (a < 0 || !Need(static_cast<SizeType>(a))) 
                {
                    error = "operand stack underflow";
                    return false;
                }
                {
                    const SizeType count = static_cast<SizeType>(a);
                    const ScriptValue array =
                        runtime.CreateArray(stack.data() + stack.size() - count, count);
                    stack.resize(stack.size() - count);
                    stack.push_back(array);
                }
                return true;
            case OpCode::MakeObject:
                if (a < 0 || !Need(static_cast<SizeType>(a) * 2))
                {
                    error = "operand stack underflow";
                    return false;
                }
                {
                    const ScriptValue object = runtime.CreateObject();
                    const SizeType pairs = static_cast<SizeType>(a);
                    const SizeType start = stack.size() - pairs * 2;
                    for (SizeType i = 0; i < pairs; ++i)
                    {
                        const ScriptValue& key = stack[start + i * 2];
                        const ScriptValue& value = stack[start + i * 2 + 1];
                        if (key.IsString())
                        {
                            runtime.SetField(object, ViewOf(key.AsString()), value);
                        }
                        else
                        {
                            runtime.SetField(object, ViewOf(runtime.ToStringValue(key)), value);
                        }
                    }
                    stack.resize(start);
                    stack.push_back(object);
                }
                return true;
            case OpCode::MakeObjectNamed:
                if (a < 0 || instruction.B < 0 || !Need(static_cast<SizeType>(a)))
                {
                    error = "operand stack underflow";
                    return false;
                }
                {
                    const SizeType pairs = static_cast<SizeType>(a);
                    const SizeType keysAt = static_cast<SizeType>(instruction.B);
                    if (keysAt + pairs > chunk.ObjectKeys.size())
                    {
                        error = "object key table out of range";
                        return false;
                    }
                const SizeType start = stack.size() - pairs;
                const ScriptValue object = runtime.CreateNamedObject(
                    chunk.ObjectKeys.data() + keysAt, stack.data() + start, pairs);
                stack.resize(start);
                stack.push_back(object);
                }
                return true;
            case OpCode::MakeFunction:
                if (a < 0 || a >= static_cast<Int32>(module.Chunks.size()))
                {
                    error = "function chunk index out of range";
                    return false;
                }
                {
                    const ScriptChunk& target = module.Chunks[static_cast<SizeType>(a)];
                    ScriptRuntime::FunctionInfo info;
                    info.Name = target.Name;
                    info.ChunkIndex = static_cast<UInt32>(a);
                    info.OwnerModule = static_cast<const void*>(&module);
                    const SizeType chunkIndex = static_cast<SizeType>(a);
                    if (chunkIndex < chunkCache.size() && chunkCache[chunkIndex])
                    {
                        info.Body = chunkCache[chunkIndex];
                    }
                    else
                    {
                        info.Body = ShareChunk(target);
                        if (chunkIndex < chunkCache.size())
                        {
                            chunkCache[chunkIndex] = info.Body;
                        }
                    }
                    info.ParameterCount = target.ParameterCount;
                    if (target.CaptureCount != 0 || target.LocalEnvironmentCount != 0)
                    {
                        bool canShare = true;
                        UInt32 sharedEnvironment = ScriptValue::InvalidHandle;
                        for (SizeType captureIndex = 0; captureIndex < target.Captures.size(); ++captureIndex)
                        {
                            const ScriptCapture& capture = target.Captures[captureIndex];
                            if (capture.ParentSlot != captureIndex)
                            {
                                canShare = false;
                                break;
                            }
                            const UInt32 sourceEnvironment = capture.FromLocalEnvironment
                                ? frame.LocalEnvironment : frame.Environment;
                            if (captureIndex == 0) { sharedEnvironment = sourceEnvironment; }
                            else if (sharedEnvironment != sourceEnvironment) { canShare = false; break; }
                        }
                        if (canShare && sharedEnvironment != ScriptValue::InvalidHandle)
                        {
                            info.Environment = sharedEnvironment;
                        }
                        else
                        {
                            std::vector<ScriptValue> cells;
                            cells.reserve(target.CaptureCount);
                            for (const ScriptCapture& capture : target.Captures)
                            {
                                cells.push_back(capture.FromLocalEnvironment
                                    ? runtime.GetCapture(frame.LocalEnvironment, capture.ParentSlot)
                                    : runtime.GetCapture(frame.Environment, capture.ParentSlot));
                            }
                            info.Environment = runtime.CreateEnvironment(cells);
                        }
                    }
                    stack.push_back(runtime.CreateFunction(info));
                }
                return true;
            case OpCode::Call:
                return Call(static_cast<SizeType>(a), error);
            case OpCode::CallMethod:
            {
                if (a < 0) { error = "negative instruction count"; return false; }
                const SizeType arguments = static_cast<SizeType>(a);
                if (!Need(arguments + 2))
                {
                    error = "call stack underflow";
                    return false;
                }
                // obj:method(x) 的栈是 receiver, callee, x；交换前两格后
                // 等价于普通调用 callee(receiver, x)，可以直接复用 Call。
                const SizeType receiverIndex = stack.size() - arguments - 2;
                if (stack[receiverIndex + 1].Type() == ScriptType::Native)
                {
                    // 宿主方法已经把 C++ 实例捕获在回调里，receiver 不再作为
                    // 第一个实参传入；否则 `obj:m(x)` 会变成 `m(obj, x)`，
                    // 参数整体错位（数值参数会收到一个对象）。
                    for (SizeType i = receiverIndex; i + 1 < stack.size(); ++i)
                    {
                        stack[i] = std::move(stack[i + 1]);
                    }
                    stack.pop_back();
                    return Call(arguments, error);
                }
                std::swap(stack[receiverIndex], stack[receiverIndex + 1]);
                return Call(arguments + 1, error);
            }
            case OpCode::Return:
                if (frames.size() <= 1)
                {
                    return true;   // 顶层返回由 Run 统一取值
                }
                {
                    ScriptValue returned =
                        stack.empty() ? ScriptValue::Undefined() : Pop();
                    CompleteReturn(std::move(returned));
                }
                return true;
            case OpCode::ObjectKeys:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                stack.back() = runtime.KeysOf(stack.back());
                return true;
            case OpCode::Throw:
                if (!Need(1)) { error = "operand stack underflow"; return false; }
                return ThrowValue(Pop(), error);
            case OpCode::PushHandler:
                frame.Handlers.push_back(Frame::Handler{a, stack.size()});
                return true;
            case OpCode::PopHandler:
                if (!frame.Handlers.empty()) { frame.Handlers.pop_back(); }
                return true;
            case OpCode::AddLocalConst:
            {
                if (a < 0 || instruction.B < 0)
                {
                    error = "local slot or constant out of range";
                    return false;
                }
                const SizeType slot = frame.LocalBase + static_cast<SizeType>(a);
                const SizeType constantIndex = static_cast<SizeType>(instruction.B);
                if (slot >= stack.size() || constantIndex >= chunk.Constants.Count())
                {
                    error = "local slot or constant out of range";
                    return false;
                }
                ScriptValue& dst = stack[slot];
                const ScriptValue& right = chunk.Constants[constantIndex];
                if (dst.Type() == ScriptType::Number && right.Type() == ScriptType::Number)
                {
                    dst = ScriptValue::Number(dst.AsNumber() + right.AsNumber());
                }
                else if (dst.Type() == ScriptType::String &&
                         right.Type() == ScriptType::String && dst.TryAppendInPlace(right))
                {
                    // 原地追加完成
                }
                else
                {
                    dst = runtime.Add(dst, right);
                }
                return true;
            }
            case OpCode::AddGlobalLocal:
            {
                if (a < 0 || instruction.B < 0)
                {
                    error = "global or local slot out of range";
                    return false;
                }
                const SizeType localSlot =
                    frame.LocalBase + static_cast<SizeType>(instruction.B);
                if (localSlot >= stack.size())
                {
                    error = "local slot out of range";
                    return false;
                }
                ScriptValue& dst = runtime.WriteGlobalRef(static_cast<UInt32>(a));
                const ScriptValue& right = stack[localSlot];
                if (dst.Type() == ScriptType::Number && right.Type() == ScriptType::Number)
                {
                    dst = ScriptValue::Number(dst.AsNumber() + right.AsNumber());
                }
                else if (dst.Type() == ScriptType::String &&
                         right.Type() == ScriptType::String && dst.TryAppendInPlace(right))
                {
                }
                else
                {
                    dst = runtime.Add(dst, right);
                }
                return true;
            }
            case OpCode::AddGlobalGlobal:
            {
                if (a < 0 || instruction.B < 0)
                {
                    error = "global slot out of range";
                    return false;
                }
                ScriptValue& dst = runtime.WriteGlobalRef(static_cast<UInt32>(a));
                const ScriptValue& right =
                    runtime.ReadGlobalRef(static_cast<UInt32>(instruction.B));
                if (&dst == &right)
                {
                    if (dst.Type() == ScriptType::Number)
                    {
                        dst = ScriptValue::Number(dst.AsNumber() + dst.AsNumber());
                    }
                    else
                    {
                        const ScriptValue copy = dst;
                        dst = runtime.Add(copy, copy);
                    }
                }
                else if (dst.Type() == ScriptType::Number &&
                         right.Type() == ScriptType::Number)
                {
                    dst = ScriptValue::Number(dst.AsNumber() + right.AsNumber());
                }
                else if (dst.Type() == ScriptType::String &&
                         right.Type() == ScriptType::String && dst.TryAppendInPlace(right))
                {
                }
                else
                {
                    dst = runtime.Add(dst, right);
                }
                return true;
            }
            case OpCode::AddGlobalConst:
            {
                if (a < 0 || instruction.B < 0)
                {
                    error = "global slot or constant out of range";
                    return false;
                }
                const SizeType constantIndex = static_cast<SizeType>(instruction.B);
                if (constantIndex >= chunk.Constants.Count())
                {
                    error = "constant index out of range";
                    return false;
                }
                ScriptValue& dst = runtime.WriteGlobalRef(static_cast<UInt32>(a));
                const ScriptValue& right = chunk.Constants[constantIndex];
                if (dst.Type() == ScriptType::Number && right.Type() == ScriptType::Number)
                {
                    dst = ScriptValue::Number(dst.AsNumber() + right.AsNumber());
                }
                else if (dst.Type() == ScriptType::String &&
                         right.Type() == ScriptType::String && dst.TryAppendInPlace(right))
                {
                }
                else
                {
                    dst = runtime.Add(dst, right);
                }
                return true;
            }
            case OpCode::GetIndexLocalToGlobal:
            {
                if (a < 0 || instruction.B < 0)
                {
                    error = "local slot or global slot out of range";
                    return false;
                }
                const UInt32 packed = static_cast<UInt32>(instruction.B);
                const SizeType arraySlot = frame.LocalBase +
                    static_cast<SizeType>((packed >> 16) & 0xFFFFu);
                const SizeType indexSlot =
                    frame.LocalBase + static_cast<SizeType>(packed & 0xFFFFu);
                const SizeType windowEnd = frame.LocalBase + frame.Chunk->LocalCount;
                if (arraySlot >= windowEnd || indexSlot >= windowEnd ||
                    arraySlot >= stack.size() || indexSlot >= stack.size())
                {
                    error = "local slot out of range";
                    return false;
                }
                const ScriptValue value = runtime.GetIndex(stack[arraySlot], stack[indexSlot]);
                runtime.WriteGlobalRef(static_cast<UInt32>(a)) = value;
                return true;
            }
            case OpCode::ModLocalToLocal:
            {
                if (a < 0 || instruction.B < 0 || instruction.C < 0)
                {
                    error = "local slot or constant out of range";
                    return false;
                }
                const SizeType dstSlot = frame.LocalBase + static_cast<SizeType>(a);
                const SizeType srcSlot = frame.LocalBase + static_cast<SizeType>(instruction.B);
                const SizeType constantIndex = static_cast<SizeType>(instruction.C);
                if (dstSlot >= stack.size() || srcSlot >= stack.size() ||
                    constantIndex >= chunk.Constants.Count())
                {
                    error = "local slot or constant out of range";
                    return false;
                }
                const Float64 x = ScriptRuntime::ToNumber(stack[srcSlot]);
                const Float64 y = ScriptRuntime::ToNumber(chunk.Constants[constantIndex]);
                stack[dstSlot] = ScriptValue::Number(ModuloValues(x, y, luaMode));
                return true;
            }
            case OpCode::AddFieldGlobalConst:
            {
                if (a < 0 || instruction.B < 0 || instruction.C < 0)
                {
                    error = "field operand out of range";
                    return false;
                }
                const SizeType constantIndex = static_cast<SizeType>(instruction.C);
                if (constantIndex >= chunk.Constants.Count())
                {
                    error = "constant index out of range";
                    return false;
                }
                const ScriptValue object = runtime.ReadGlobalRef(static_cast<UInt32>(a));
                const ScriptValue& constant = chunk.Constants[constantIndex];
                const ScriptValue old = runtime.GetFieldById(object, static_cast<UInt32>(instruction.B));
                ScriptValue updated;
                if (old.Type() == ScriptType::Number && constant.Type() == ScriptType::Number)
                {
                    updated = ScriptValue::Number(old.AsNumber() + constant.AsNumber());
                }
                else
                {
                    updated = runtime.Add(old, constant);
                }
                runtime.SetFieldById(object, static_cast<UInt32>(instruction.B), updated);
                return true;
            }
            case OpCode::JumpIfLocalCompareFalse:
            {
                if (a < 0 || a > static_cast<Int32>(chunk.Code.size()) ||
                    instruction.B < 0 || instruction.C < 0)
                {
                    error = "local slot or constant out of range";
                    return false;
                }
                const UInt32 packed = static_cast<UInt32>(instruction.C);
                const SizeType constantIndex = static_cast<SizeType>(packed >> 4);
                const SizeType slot = frame.LocalBase + static_cast<SizeType>(instruction.B);
                if (slot >= stack.size() || constantIndex >= chunk.Constants.Count())
                {
                    error = "local slot or constant out of range";
                    return false;
                }
                const bool result = CompareValues(
                    CompareKindToOp(packed & 0xFu), stack[slot],
                    chunk.Constants[constantIndex]);
                if (!result) { frame.Ip = static_cast<SizeType>(a); }
                return true;
            }
            case OpCode::JumpIfGlobalCompareFalse:
            {
                if (a < 0 || a > static_cast<Int32>(chunk.Code.size()) ||
                    instruction.B < 0 || instruction.C < 0)
                {
                    error = "global slot or constant out of range";
                    return false;
                }
                const UInt32 packed = static_cast<UInt32>(instruction.C);
                const SizeType constantIndex = static_cast<SizeType>(packed >> 4);
                if (constantIndex >= chunk.Constants.Count())
                {
                    error = "constant index out of range";
                    return false;
                }
                const ScriptValue& left = runtime.ReadGlobalRef(static_cast<UInt32>(instruction.B));
                const bool result = CompareValues(
                    CompareKindToOp(packed & 0xFu), left,
                    chunk.Constants[constantIndex]);
                if (!result) { frame.Ip = static_cast<SizeType>(a); }
                return true;
            }
            case OpCode::JumpIfCompareFalse:
            {
                if (a < 0 || a > static_cast<Int32>(chunk.Code.size()))
                {
                    error = "jump target out of range";
                    return false;
                }
                if (!Need(2))
                {
                    error = "operand stack underflow";
                    return false;
                }
                const OpCode compare = static_cast<OpCode>(instruction.B);
                const bool validCompare =
                    compare == OpCode::Less || compare == OpCode::LessEqual ||
                    compare == OpCode::Greater || compare == OpCode::GreaterEqual ||
                    compare == OpCode::Equal || compare == OpCode::NotEqual ||
                    compare == OpCode::StrictEqual || compare == OpCode::StrictNotEqual;
                if (!validCompare)
                {
                    error = "unknown compare opcode";
                    return false;
                }
                const SizeType top = stack.size();
                const bool result = CompareValues(compare, stack[top - 2], stack[top - 1]);
                stack.pop_back();
                stack.pop_back();
                if (!result) { frame.Ip = static_cast<SizeType>(a); }
                return true;
            }
            case OpCode::IncLocalJump:
            {
                if (a < 0 || a > static_cast<Int32>(chunk.Code.size()) || instruction.B < 0)
                {
                    error = "local slot out of range";
                    return false;
                }
                const SizeType slot = frame.LocalBase + static_cast<SizeType>(instruction.B);
                if (slot >= stack.size())
                {
                    error = "local slot out of range";
                    return false;
                }
                const Float64 delta = static_cast<Float64>(instruction.C);
                if (instruction.C >= 0)
                {
                    if (stack[slot].Type() == ScriptType::Number)
                    {
                        stack[slot] = ScriptValue::Number(stack[slot].AsNumber() + delta);
                    }
                    else
                    {
                        stack[slot] = runtime.Add(stack[slot], ScriptValue::Number(delta));
                    }
                }
                else
                {
                    stack[slot] = ScriptValue::Number(
                        ScriptRuntime::ToNumber(stack[slot]) + delta);
                }
                frame.Ip = static_cast<SizeType>(a);
                return true;
            }
            case OpCode::CalcLocalConst:
            {
                if (a < 0 || instruction.B < 0 || instruction.C < 0)
                {
                    error = "local slot or constant out of range";
                    return false;
                }
                const SizeType slot = frame.LocalBase + static_cast<SizeType>(a);
                const SizeType constantIndex = static_cast<SizeType>(instruction.B);
                const OpCode arithmetic = static_cast<OpCode>(instruction.C);
                if (slot >= stack.size() || constantIndex >= chunk.Constants.Count())
                {
                    error = "local slot or constant out of range";
                    return false;
                }
                const ScriptValue& left = stack[slot];
                const ScriptValue& right = chunk.Constants[constantIndex];
                if (arithmetic == OpCode::Add)
                {
                    if (left.Type() == ScriptType::Number &&
                        right.Type() == ScriptType::Number)
                    {
                        stack.push_back(ScriptValue::Number(left.AsNumber() + right.AsNumber()));
                    }
                    else
                    {
                        stack.push_back(runtime.Add(left, right));
                    }
                    return true;
                }
                const Float64 x = ScriptRuntime::ToNumber(left);
                const Float64 y = ScriptRuntime::ToNumber(right);
                Float64 value = 0.0;
                switch (arithmetic)
                {
                case OpCode::Sub: value = x - y; break;
                case OpCode::Mul: value = x * y; break;
                case OpCode::Div: value = x / y; break;
                default:
                    error = "unknown arithmetic opcode";
                    return false;
                }
                stack.push_back(ScriptValue::Number(value));
                return true;
            }
            case OpCode::Dup2:
            {
                if (!Need(2))
                {
                    error = "operand stack underflow";
                    return false;
                }
                const ScriptValue first = stack[stack.size() - 2];
                const ScriptValue second = stack[stack.size() - 1];
                stack.push_back(first);
                stack.push_back(second);
                return true;
            }
            case OpCode::AddIndexConst:
            {
                if (a < 0 || static_cast<SizeType>(a) >= chunk.Constants.Count())
                {
                    error = "constant index out of range";
                    return false;
                }
                if (!Need(3))
                {
                    error = "operand stack underflow";
                    return false;
                }
                const SizeType top = stack.size();
                ScriptValue value = std::move(stack[top - 1]);
                ScriptValue indexValue = std::move(stack[top - 2]);
                ScriptValue target = std::move(stack[top - 3]);
                stack.resize(top - 3);
                ScriptValue updated;
                const ScriptValue& constant = chunk.Constants[static_cast<SizeType>(a)];
                if (value.Type() == ScriptType::Number &&
                    constant.Type() == ScriptType::Number)
                {
                    updated = ScriptValue::Number(value.AsNumber() + constant.AsNumber());
                }
                else
                {
                    updated = runtime.Add(value, constant);
                }
                runtime.SetIndex(target, indexValue, updated);
                return true;
            }
            case OpCode::AddLocalConstJump:
            case OpCode::AddGlobalConstJump:
            {
                if (a < 0 || a > static_cast<Int32>(chunk.Code.size()) ||
                    instruction.B < 0 || instruction.C < 0)
                {
                    error = "slot or constant out of range";
                    return false;
                }
                const SizeType constantIndex = static_cast<SizeType>(instruction.C);
                if (constantIndex >= chunk.Constants.Count())
                {
                    error = "constant index out of range";
                    return false;
                }
                const ScriptValue& right = chunk.Constants[constantIndex];
                const bool global = instruction.Op == OpCode::AddGlobalConstJump;
                ScriptValue* destination = nullptr;
                if (global)
                {
                    destination = &runtime.WriteGlobalRef(static_cast<UInt32>(instruction.B));
                }
                else
                {
                    const SizeType slot =
                        frame.LocalBase + static_cast<SizeType>(instruction.B);
                    if (slot >= stack.size())
                    {
                        error = "local slot out of range";
                        return false;
                    }
                    destination = &stack[slot];
                }
                ScriptValue& dst = *destination;
                if (dst.Type() == ScriptType::Number && right.Type() == ScriptType::Number)
                {
                    dst = ScriptValue::Number(dst.AsNumber() + right.AsNumber());
                }
                else if (dst.Type() == ScriptType::String &&
                         right.Type() == ScriptType::String && dst.TryAppendInPlace(right))
                {
                }
                else
                {
                    dst = runtime.Add(dst, right);
                }
                frame.Ip = static_cast<SizeType>(a);
                return true;
            }
            case OpCode::CallGlobalZero:
                return ExecCallGlobalZero(a, instruction.B, error);
            case OpCode::CallLocalZero:
                return ExecCallLocalZero(frame, a, instruction.B, error);
            case OpCode::CalcLocalLocal:
            {
                if (a < 0 || instruction.B < 0 || instruction.C < 0)
                {
                    error = "local slot out of range";
                    return false;
                }
                const SizeType leftSlot = frame.LocalBase + static_cast<SizeType>(a);
                const SizeType rightSlot = frame.LocalBase + static_cast<SizeType>(instruction.B);
                const OpCode arithmetic = static_cast<OpCode>(instruction.C);
                if (leftSlot >= stack.size() || rightSlot >= stack.size())
                {
                    error = "local slot out of range";
                    return false;
                }
                const ScriptValue& left = stack[leftSlot];
                const ScriptValue& right = stack[rightSlot];
                if (arithmetic == OpCode::Add)
                {
                    if (left.Type() == ScriptType::Number &&
                        right.Type() == ScriptType::Number)
                    {
                        stack.push_back(
                            ScriptValue::Number(left.AsNumber() + right.AsNumber()));
                    }
                    else
                    {
                        stack.push_back(runtime.Add(left, right));
                    }
                    return true;
                }
                const Float64 x = ScriptRuntime::ToNumber(left);
                const Float64 y = ScriptRuntime::ToNumber(right);
                Float64 value = 0.0;
                switch (arithmetic)
                {
                case OpCode::Sub: value = x - y; break;
                case OpCode::Mul: value = x * y; break;
                case OpCode::Div: value = x / y; break;
                default:
                    error = "unknown arithmetic opcode";
                    return false;
                }
                stack.push_back(ScriptValue::Number(value));
                return true;
            }
            case OpCode::LocalBinaryStore:
            case OpCode::GlobalBinaryStore:
            {
                const OpCode arithmetic = static_cast<OpCode>(instruction.B);
                if (instruction.B < 0 || a < 0 || !Need(2))
                {
                    error = instruction.B < 0 ? "unknown arithmetic opcode"
                                              : "operand stack underflow";
                    return false;
                }
                const SizeType top = stack.size();
                ScriptValue right = std::move(stack[top - 1]);
                ScriptValue left = std::move(stack[top - 2]);
                stack.resize(top - 2);
                ScriptValue result;
                if (arithmetic == OpCode::Add)
                {
                    if (left.Type() == ScriptType::Number &&
                        right.Type() == ScriptType::Number)
                    {
                        result = ScriptValue::Number(left.AsNumber() + right.AsNumber());
                    }
                    else
                    {
                        result = runtime.Add(left, right);
                    }
                }
                else
                {
                    const Float64 x = ScriptRuntime::ToNumber(left);
                    const Float64 y = ScriptRuntime::ToNumber(right);
                    switch (arithmetic)
                    {
                    case OpCode::Sub: result = ScriptValue::Number(x - y); break;
                    case OpCode::Mul: result = ScriptValue::Number(x * y); break;
                    case OpCode::Div: result = ScriptValue::Number(x / y); break;
                    default:
                        error = "unknown arithmetic opcode";
                        return false;
                    }
                }
                if (instruction.Op == OpCode::LocalBinaryStore)
                {
                    const SizeType slot = frame.LocalBase + static_cast<SizeType>(a);
                    if (slot >= stack.size())
                    {
                        error = "local slot out of range";
                        return false;
                    }
                    stack[slot] = result;
                }
                else
                {
                    runtime.WriteGlobalRef(static_cast<UInt32>(a)) = result;
                }
                return true;
            }
            case OpCode::IndexUpdateAdd:
            {
                if (a < 0 || static_cast<SizeType>(a) >= chunk.Constants.Count())
                {
                    error = "constant index out of range";
                    return false;
                }
                if (!Need(4))
                {
                    error = "operand stack underflow";
                    return false;
                }
                const SizeType top = stack.size();
                ScriptValue index2 = std::move(stack[top - 1]);
                ScriptValue target2 = std::move(stack[top - 2]);
                ScriptValue index1 = std::move(stack[top - 3]);
                ScriptValue target1 = std::move(stack[top - 4]);
                stack.resize(top - 4);
                const ScriptValue old = runtime.GetIndex(target2, index2);
                const ScriptValue& constant = chunk.Constants[static_cast<SizeType>(a)];
                ScriptValue updated;
                if (old.Type() == ScriptType::Number &&
                    constant.Type() == ScriptType::Number)
                {
                    updated = ScriptValue::Number(old.AsNumber() + constant.AsNumber());
                }
                else
                {
                    updated = runtime.Add(old, constant);
                }
                runtime.SetIndex(target1, index1, updated);
                return true;
            }
            case OpCode::Halt:
                return true;
            }
            error = "unknown opcode";
            return false;
        }

        /// <summary>
        /// 抛出一个脚本值：沿帧链寻找最近的活动处理器，展开被调用帧并把
        /// 异常值压到处理器所在帧的 catch 入口；没有处理器则视为未捕获异常。
        /// </summary>
        /// <param name="exception">异常值。</param>
        /// <param name="error">未捕获时的错误输出。</param>
        /// <returns>被某个处理器接住返回 true。</returns>
        bool ThrowValue(ScriptValue exception, std::string& error)
        {
            for (SizeType index = frames.size(); index > 0; --index)
            {
                Frame& candidate = frames[index - 1];
                if (candidate.Handlers.empty()) { continue; }
                const Frame::Handler handler = candidate.Handlers.back();
                candidate.Handlers.pop_back();
                // 展开到处理器所在帧：被调用帧的局部窗口一并丢弃
                while (frames.size() > index) { frames.pop_back(); }
                Frame& target = frames.back();
                if (handler.Target < 0 ||
                    static_cast<SizeType>(handler.Target) >= target.Chunk->Code.size())
                {
                    error = "invalid exception handler target";
                    return false;
                }
                if (handler.StackSize <= stack.size()) { stack.resize(handler.StackSize); }
                else { stack.resize(handler.StackSize, ScriptValue::Undefined()); }
                stack.push_back(std::move(exception));
                target.Ip = static_cast<SizeType>(handler.Target);
                return true;
            }
            const String text = runtime.ToStringValue(exception);
            error = "uncaught exception: ";
            error.append(text.CStr(), text.Length());
            return false;
        }

        /// <summary>执行比较类指令。</summary>
        /// <param name="op">操作码。</param>
        /// <returns>是否成功。</returns>
        bool Compare(OpCode op, std::string& error)
        {
            if (!Need(2))
            {
                error = "operand stack underflow";
                return false;
            }
            const ScriptValue right = Pop();
            const ScriptValue left = Pop();
            stack.push_back(ScriptValue::Boolean(CompareValues(op, left, right)));
            return true;
        }

        /// <summary>按操作码比较两个值（不改变操作数栈）。</summary>
        /// <param name="op">比较操作码。</param>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>比较结果。</returns>
        [[nodiscard]] bool CompareValues(OpCode op, const ScriptValue& left,
                                         const ScriptValue& right) const
        {
            switch (op)
            {
            case OpCode::Equal:          return runtime.Equals(left, right, false);
            case OpCode::NotEqual:       return !runtime.Equals(left, right, false);
            case OpCode::StrictEqual:    return runtime.Equals(left, right, true);
            case OpCode::StrictNotEqual: return !runtime.Equals(left, right, true);
            default: break;
            }
            // 两侧都是字符串时按字典序比较，其余按数值比较（JS / Lua 一致）
            if (left.IsString() && right.IsString())
            {
                const int order = left.AsString().CompareTo(right.AsString());
                switch (op)
                {
                case OpCode::Less:      return order < 0;
                case OpCode::LessEqual: return order <= 0;
                case OpCode::Greater:   return order > 0;
                default:                return order >= 0;
                }
            }
            const Float64 x = ScriptRuntime::ToNumber(left);
            const Float64 y = ScriptRuntime::ToNumber(right);
            switch (op)
            {
            case OpCode::Less:      return x < y;
            case OpCode::LessEqual: return x <= y;
            case OpCode::Greater:   return x > y;
            default:                return x >= y;
            }
        }

        /// <summary>把数值按 ECMAScript ToInt32 规则转换（NaN/无穷 → 0，模 2^32）。</summary>
        /// <param name="value">输入数值。</param>
        /// <returns>32 位有符号整数。</returns>
        [[nodiscard]] static Int32 ToInt32Value(Float64 value) noexcept
        {
            if (!std::isfinite(value)) { return 0; }
            const Float64 truncated = std::trunc(value);
            const Float64 modulo = std::fmod(truncated, 4294967296.0);
            Float64 normalized = modulo;
            if (normalized < 0.0) { normalized += 4294967296.0; }
            const UInt32 bits = static_cast<UInt32>(normalized);
            return static_cast<Int32>(bits);
        }

        /// <summary>按当前语言语义计算取模。</summary>
        /// <param name="x">被除数。</param>
        /// <param name="y">除数。</param>
        /// <param name="lua">是否 Lua 的向下取整语义。</param>
        /// <returns>取模结果。</returns>
        [[nodiscard]] static Float64 ModuloValues(Float64 x, Float64 y, bool lua) noexcept
        {
            if (lua) { return x - std::floor(x / y) * y; }
            if (y != 0.0 && std::fabs(x) < 9007199254740992.0 &&
                std::fabs(y) < 9007199254740992.0 &&
                x == std::floor(x) && y == std::floor(y))
            {
                // 整数快速路径：fmod 是 libm 调用，比硬件取模贵一个量级。
                // 两侧都是 |v| <= 2^53 的整数时，JS 的 %（向零取整）
                // 与整数取模结果一致。
                return static_cast<Float64>(
                    static_cast<Int64>(x) % static_cast<Int64>(y));
            }
            return std::fmod(x, y);
        }

        /// <summary>把比较种类编号还原成操作码。</summary>
        /// <param name="kind">0..7 的种类编号。</param>
        /// <returns>对应操作码。</returns>
        [[nodiscard]] static OpCode CompareKindToOp(UInt32 kind) noexcept
        {
            switch (kind)
            {
            case 0: return OpCode::Less;
            case 1: return OpCode::LessEqual;
            case 2: return OpCode::Greater;
            case 3: return OpCode::GreaterEqual;
            case 4: return OpCode::Equal;
            case 5: return OpCode::NotEqual;
            case 6: return OpCode::StrictEqual;
            default: return OpCode::StrictNotEqual;
            }
        }

        /// <summary>执行调用指令。</summary>
        /// <param name="argumentCount">实参个数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>是否成功。</returns>
        bool Call(SizeType argumentCount, std::string& error)
        {
            if (stack.size() < argumentCount + 1)
            {
                error = "call stack underflow";
                return false;
            }
            if (frames.size() >= 128)
            {
                error = "call depth exceeded";
                return false;
            }
            const SizeType calleeIndex = stack.size() - argumentCount - 1;
            const SizeType stackBase = calleeIndex;
            if (stack[calleeIndex].Type() == ScriptType::Native)
            {
                // 直接把操作数栈尾部当作参数视图，避免每次调用复制一份 vector
                const UInt32 handle = stack[calleeIndex].HandleValue();
                const ScriptValue* arguments =
                    argumentCount == 0 ? nullptr : stack.data() + calleeIndex + 1;
                const ScriptValue returned = runtime.CallHost(handle, arguments, argumentCount);
                // 宿主函数可以通过 SetHostError 报告参数/业务错误，
                // 这里把它转成正常的脚本执行错误，而不是静默返回 undefined。
                if (runtime.HostError().Length() != 0)
                {
                    const String& message = runtime.HostError();
                    error.assign(message.Data(), message.Length());
                    runtime.ClearHostError();
                    return false;
                }
                stack.resize(stackBase);
                stack.push_back(returned);
                return true;
            }
            if (stack[calleeIndex].Type() != ScriptType::Function)
            {
                error = "value is not callable";
                return false;
            }
            const ScriptRuntime::FunctionInfo* info =
                runtime.GetFunction(stack[calleeIndex].HandleValue());
            if (info == nullptr)
            {
                error = "invalid function handle";
                return false;
            }
            // 自带函数体时不需要 ChunkIndex 在当前模块里有效（跨模块调用）。
            if (!info->Body && info->ChunkIndex >= module.Chunks.size())
            {
                error = "function chunk out of range";
                return false;
            }

            // 优先用函数自带的函数体：它可能来自另一个模块，甚至原模块已销毁。
            const ScriptChunk& target =
                info->Body ? *info->Body : module.Chunks[info->ChunkIndex];
            // 纯数值函数：优化模式下走整函数原生代码（含自递归）。
            if (jitCache != nullptr && argumentCount <= 4)
            {
                bool handled = false;
                if (!TryNativeFunctionCall(target, stackBase, argumentCount, error, handled))
                {
                    return false;
                }
                if (handled) { return true; }
            }
            // 形参已经在栈上占住窗口的前几格，只需把窗口补到 LocalCount
            PushFrame(target, stackBase, stackBase + 1, info->Environment,
                      ScriptValue::InvalidHandle, info->ChunkIndex);
            return true;
        }

        /// <summary>尝试用已编译的数值函数执行一次调用。</summary>
        /// <param name="target">被调函数的字节码块。</param>
        /// <param name="stackBase">操作数栈上 callee 所在下标。</param>
        /// <param name="argumentCount">实参个数。</param>
        /// <param name="error">失败原因输出。</param>
        /// <param name="handled">输出：是否已由原生代码完成调用。</param>
        /// <returns>发生致命错误返回 false。</returns>
        bool TryNativeFunctionCall(const ScriptChunk& target, SizeType stackBase,
                                   SizeType argumentCount, std::string& error, bool& handled)
        {
            handled = false;
            // 廉价预筛：带捕获环境、形参过多或没有局部槽的函数不属于纯数值函数。
            if (target.CaptureCount != 0 || target.LocalEnvironmentCount != 0 ||
                target.ParameterCount > 4 || target.LocalCount == 0 ||
                argumentCount != target.ParameterCount)
            {
                return true;
            }
            const ScriptJitFunctionBlock* block = jitCache->FindOrCompileFunction(target);
            if (block == nullptr || argumentCount != block->ParameterCount)
            {
                return true;
            }
            Float64 arguments[4] = {0.0, 0.0, 0.0, 0.0};
            for (SizeType index = 0; index < argumentCount; ++index)
            {
                const ScriptValue& value = stack[stackBase + 1 + index];
                if (value.Type() != ScriptType::Number) { return true; }
                arguments[index] = value.AsNumber();
            }
            // 自递归守卫：这些全局槽必须仍指向同一个函数体，否则回退解释执行。
            for (Int32 slot : block->SelfGlobals)
            {
                const ScriptValue value = runtime.GetGlobalSlot(static_cast<UInt32>(slot));
                if (value.Type() != ScriptType::Function) { return true; }
                const ScriptRuntime::FunctionInfo* info = runtime.GetFunction(value.HandleValue());
                if (info == nullptr) { return true; }
                if (!info->Body || info->Body.Get() != &target) { return true; }
            }
            UInt64 steps = 0;
            Int64 depth = 0;
            ScriptJitFunctionFrame frame;
            frame.Args = arguments;
            frame.ArgumentCount = static_cast<UInt32>(argumentCount);
            frame.Steps = &steps;
            frame.StepLimit = runtime.Steps() <= runtime.MaxSteps()
                                  ? runtime.MaxSteps() - runtime.Steps() : 0;
            frame.Depth = &depth;
            frame.MaxDepth = static_cast<Int64>(128 - frames.size());
            frame.Self = reinterpret_cast<void*>(block->Function);
            frame.Constants = block->Constants.data();
            const Int64 code = block->Function(&frame);
            if (!runtime.AdvanceSteps(static_cast<SizeType>(steps)))
            {
                error = "execution budget exceeded (possible infinite loop)";
                return false;
            }
            if (code == 1)
            {
                error = "execution budget exceeded (possible infinite loop)";
                return false;
            }
            if (code == 2)
            {
                error = "call depth exceeded";
                return false;
            }
            ++jitCache->statistics_.FunctionInvocations;
            stack.resize(stackBase);
            stack.push_back(ScriptValue::Number(frame.Result));
            handled = true;
            return true;
        }
    };
}  // namespace ASL::Scripting
