#pragma once

// ============================================================================
//  ASL/Scripting/ScriptJit.h
//  热点循环的插装、类型特化与 x86-64 机器码 JIT
//
//  两种执行模式
//  --------------------------------------------------------------------------
//  * ScriptExecutionMode::General   —— 一般脚本：纯解释执行 + 静态优化，
//    不做运行期插装、不申请可执行页、不缓存 JIT 代码。
//  * ScriptExecutionMode::Optimized —— 优化脚本：在一般执行的基础上启用
//    回边插装（热点计数 / 预算记账）、热点循环分析与类型特化，达到阈值后
//    用 X64Assembler 生成原生机器码（JitCode）并缓存复用；入口守卫失败时
//    自动回退解释执行并累计 deopt，超过上限则禁用该循环的 JIT。
//
//  JIT 编译对象
//  --------------------------------------------------------------------------
//  只编译「数值型简单循环」：循环区域内的指令全部是受支持的数值/布尔
//  指令（局部槽与全局槽按 Number 快照、常量必须为数值），不含函数调用、
//  属性/下标访问、字符串、异常或取模。局部/全局槽在每次进入循环时做
//  数值类型守卫并快照到 double 数组，循环内全部用 SSE2 标量双精度运算
//  （XMM0..XMM2），退出时一次性写回 ScriptValue::Number。
//
//  语义与预算
//  --------------------------------------------------------------------------
//  * 生成代码遵循本机 x64 ABI（Windows x64 / System V AMD64），只使用易失
//    寄存器并正确恢复 RSP；
//  * 每条字节码指令在原生路径上累加一步计数，回边处检查是否临近
//    SetMaxSteps 预算：临近时返回「让出」状态，由解释器精确记账继续执行，
//    因此无限循环仍会被预算终止；
//  * 入口守卫发现某个槽不是 Number 时不执行原生代码，直接回退解释器，
//    保证字符串拼接等动态语义不被静态假设改变。
// ============================================================================

#include "../Core/Types.h"
#include "Bytecode.h"
#include "JitCode.h"
#include "ScriptValue.h"
#include "X64Assembler.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <utility>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>
    /// 原生代码调用的字符串批量追加助手：把字面量重复追加 <c>repeat</c> 轮。
    /// </summary>
    /// <param name="buffer">唯一持有的字符串缓冲（虚拟机入口守卫负责写时复制）。</param>
    /// <param name="data">字面量字节。</param>
    /// <param name="length">单轮追加长度。</param>
    /// <param name="repeat">重复轮数。</param>
    /// <remarks>
    /// 用 C 链接导出，原生代码通过绝对地址直接调用；不触碰任何脚本堆结构，
    /// 因此不需要 GC 安全点。
    /// </remarks>
    extern "C" inline void AslScriptJitAppendRepeat(void* buffer, const char* data,
                                                    UInt64 length, UInt64 repeat)
    {
        if (buffer == nullptr || data == nullptr || length == 0 || repeat == 0)
        {
            return;
        }
        static_cast<ScriptStringBuffer*>(buffer)->AppendRepeated(
            data, static_cast<SizeType>(length), static_cast<SizeType>(repeat));
    }

    /// <summary>脚本执行模式。</summary>
    enum class ScriptExecutionMode : UInt8
    {
        /// <summary>一般脚本：只做静态优化与解释执行，无运行期插装与 JIT。</summary>
        General = 0,
        /// <summary>优化脚本：回边插装 + 热点循环机器码 JIT + 类型守卫与回退。</summary>
        Optimized = 1,
    };

    /// <summary>优化模式的 JIT / 插装运行统计。</summary>
    struct ScriptJitStatistics final
    {
        /// <summary>解释器在回边处记录的插装命中次数（每条回边一次）。</summary>
        UInt64 InstrumentedBackEdges = 0;
        /// <summary>成功编译并加入缓存的循环数量。</summary>
        UInt64 CompiledLoops = 0;
        /// <summary>其中使用 AVX2/VEX 路径编译的循环数量。</summary>
        UInt64 Avx2CompiledLoops = 0;
        /// <summary>因超出受支持指令集而放弃编译的循环尝试次数。</summary>
        UInt64 UnsupportedLoops = 0;
        /// <summary>成功进入原生机器码执行的次数。</summary>
        UInt64 NativeInvocations = 0;
        /// <summary>原生循环正常退出（条件不满足、break 等）的次数。</summary>
        UInt64 NativeExits = 0;
        /// <summary>原生循环因接近步数预算而让出回解释器的次数。</summary>
        UInt64 NativeYields = 0;
        /// <summary>入口数值守卫失败而回退解释器的次数。</summary>
        UInt64 NativeDeopts = 0;
        /// <summary>已缓存的原生代码总字节数。</summary>
        UInt64 CompiledBytes = 0;
        /// <summary>成功编译为原生代码的数值函数数量。</summary>
        UInt64 CompiledFunctions = 0;
        /// <summary>数值函数被原生执行的次数。</summary>
        UInt64 FunctionInvocations = 0;

        /// <summary>把全部统计清零。</summary>
        void Reset() noexcept
        {
            *this = ScriptJitStatistics{};
        }
    };

    /// <summary>
    /// 生成代码与运行时之间的调用帧：槽快照、常量池、退出位置与预算。
    /// </summary>
    struct ScriptJitCallFrame final
    {
        /// <summary>数值槽快照数组（局部槽在前、全局槽在后）。</summary>
        Float64* Slots = nullptr;
        /// <summary>常量池（双精度数组；索引 0/1/2 固定为 0.0 / 1.0 / 符号位掩码）。</summary>
        const Float64* Constants = nullptr;
        /// <summary>输出：退出到的字节码 IP；-1 表示因预算临近而让出。</summary>
        Int64 ExitIp = 0;
        /// <summary>输出：本次原生执行消耗的字节码指令步数。</summary>
        UInt64 StepsConsumed = 0;
        /// <summary>输入：本次原生执行允许消耗的步数上限（不超过剩余预算）。</summary>
        UInt64 StepLimit = 0;
        /// <summary>对象字段值地址表（入口守卫解析；每个绑定一格）。</summary>
        const ScriptValue** FieldValues = nullptr;
        /// <summary>数组元素首地址表（入口守卫解析；每个数组槽一格）。</summary>
        const ScriptValue** ArrayItems = nullptr;
        /// <summary>捕获单元地址表（内联闭包用；每个内联绑定占用连续若干格）。</summary>
        const ScriptValue** CaptureCells = nullptr;
        /// <summary>字符串追加缓冲表（追加循环用；每格一个唯一持有的字符串缓冲）。</summary>
        void** StringBuffers = nullptr;
        /// <summary>字符串追加字面量的字节首地址表（追加循环用）。</summary>
        const char** StringData = nullptr;
    };

    /// <summary>原生循环函数指针签名（参数为调用帧，返回值为退出 IP，-1 表示因预算临近让出）。</summary>
    using ScriptJitLoopFunction = Int64 (*)(ScriptJitCallFrame*);

    /// <summary>一个已编译循环的描述：原生代码、常量池、槽清单与结构校验信息。</summary>
    struct ScriptJitBlock final
    {
        /// <summary>W^X 可执行代码对象。</summary>
        JitCode Code;
        /// <summary>原生函数入口。</summary>
        ScriptJitLoopFunction Function = nullptr;
        /// <summary>该循环是否使用 AVX2/VEX 指令路径生成（否则为 SSE2 路径）。</summary>
        bool UsesAvx2 = false;
        /// <summary>常量池（双精度值；用于原生代码的常量装载）。</summary>
        std::vector<Float64> Constants;
        /// <summary>循环内使用的局部槽下标（升序去重）。</summary>
        std::vector<Int32> LocalSlots;
        /// <summary>循环内使用的全局槽下标（升序去重）。</summary>
        std::vector<Int32> GlobalSlots;
        /// <summary>局部槽在数值槽数组中的基数（最大局部槽下标 + 1）。</summary>
        Int32 LocalSlotBase = 0;
        /// <summary>全局槽数量（最大全局槽下标 + 1；未使用全局时为 0）。</summary>
        Int32 GlobalSlotCount = 0;
        /// <summary>
        /// 入口必须守卫为「非负整数」的槽（局部槽在前、全局槽用 LocalSlotBase + 下标）。
        /// </summary>
        /// <remarks>
        /// 整数取模在原生代码里走 CVTTSD2SI + 无符号 DIV；只有被除数是「非负整数」
        /// 时该序列才与脚本的 <c>%</c> 语义一致。这些槽在循环内只被保值指令写入
        /// （自增、加整数常量、对整数安全槽取整模），因此入口守卫一次即可。
        /// </remarks>
        std::vector<Int32> IntegerSlots;
        /// <summary>原生代码直接读写的对象字段绑定（入口守卫解析出字段值地址）。</summary>
        struct FieldBinding final
        {
            /// <summary>对象所在的全局槽下标。</summary>
            Int32 GlobalSlot = 0;
            /// <summary>编译期驻留的字段键 id。</summary>
            UInt32 KeyId = 0;
            /// <summary>加数在 JIT 常量池中的下标。</summary>
            Int32 Constant = 0;
        };
        /// <summary>对象字段绑定表；下标与生成代码里的字段槽号一致。</summary>
        std::vector<FieldBinding> Fields;
        /// <summary>
        /// 字段值是否常驻 XMM 寄存器（循环内不读写内存，出口统一写回）。
        /// </summary>
        /// <remarks>
        /// 常驻的前提是同一循环内各绑定解析出的字段地址两两不同（运行期在入口守卫里校验），
        /// 且区域内没有调用或其它可能观察该字段的访存，因此可以把「读-加-写」压成一条加法，
        /// 只在原生入口装填、在出口（含让出与 deopt 路径）统一写回。
        /// </remarks>
        bool ResidentFields = false;
        /// <summary>原生代码直接读写的数组绑定（入口守卫解析元素首地址）。</summary>
        struct ArrayBinding final
        {
            /// <summary>数组所在的槽（局部槽下标，或 LocalSlotBase + 全局槽下标）。</summary>
            Int32 Slot = 0;
            /// <summary>下标上界（= 取模的除数），同时要求前 CheckCount 个元素都是数值。</summary>
            Int32 CheckCount = 0;
        };
        /// <summary>数组绑定表；下标与生成代码里的数组槽号一致。</summary>
        std::vector<ArrayBinding> Arrays;
        /// <summary>循环内被内联的零参闭包调用。</summary>
        struct InlineBinding final
        {
            /// <summary>被调函数所在的全局槽。</summary>
            Int32 CalleeGlobal = 0;
            /// <summary>返回值写入的全局槽。</summary>
            Int32 DestinationGlobal = 0;
            /// <summary>捕获单元地址在调用帧里的起始下标。</summary>
            Int32 CaptureBase = 0;
            /// <summary>内联函数体的捕获单元数量。</summary>
            Int32 CaptureCount = 0;
            /// <summary>内联函数体的指令条数（原生路径按此记账步数）。</summary>
            Int32 BodyLength = 0;
            /// <summary>内联函数体的指令副本（缓存命中与入口守卫校验）。</summary>
            std::vector<Instruction> Body;
            /// <summary>函数体引用的模块常量（下标与位模式）。</summary>
            std::vector<std::pair<Int32, UInt64>> ConstantLiterals;
            /// <summary>被内联的函数体指针（只做指针同一性比较，不解引用）。</summary>
            const ScriptChunk* Source = nullptr;
        };
        /// <summary>零参闭包内联绑定表。</summary>
        std::vector<InlineBinding> Inlines;
        /// <summary>内联体用到的捕获单元总数（调用帧 CaptureCells 长度）。</summary>
        Int32 CaptureCellCount = 0;
        /// <summary>
        /// 字符串追加循环绑定：循环体是 <c>s = s + '字面量'</c> 的计数循环。
        /// </summary>
        /// <remarks>
        /// 这是「循环惯用法识别」：把 N 轮逐次追加折叠成**一次**批量填充
        /// （<c>Reserve</c> + 整块 memcpy），语义与逐轮拼接完全相同，
        /// 但把 O(N) 次追加调用与 N 次循环派发降成一次调用。
        /// </remarks>
        struct StringAppendBinding final
        {
            /// <summary>被追加的字符串槽（局部槽下标，或 LocalSlotBase + 全局槽下标）。</summary>
            Int32 Slot = 0;
            /// <summary>循环计数器槽（局部槽下标，同时占用数值槽数组的这一格）。</summary>
            Int32 CounterSlot = 0;
            /// <summary>原生常量池里「上限」常量的下标。</summary>
            Int32 LimitConstant = 0;
            /// <summary>字面量所在的模块常量下标（缓存校验用）。</summary>
            Int32 LiteralConstant = 0;
            /// <summary>字面量字节（追加内容）。</summary>
            std::string Literal;
        };
        /// <summary>是否按「字符串追加循环」编译（true 时其余绑定字段均不适用）。</summary>
        bool StringAppendIdiom = false;
        /// <summary>字符串追加绑定（仅 <see cref="StringAppendIdiom"/> 为 true 时有效）。</summary>
        StringAppendBinding StringAppend;
        /// <summary>循环头字节码 IP。</summary>
        SizeType HeaderIp = 0;
        /// <summary>回边指令字节码 IP（循环区域最后一格）。</summary>
        SizeType BackEdgeIp = 0;
        /// <summary>循环区域长度（回边 - 循环头 + 1）。</summary>
        SizeType RegionLength = 0;
        /// <summary>编译时的指令副本，用于缓存命中时校验字节码结构一致。</summary>
        std::vector<Instruction> Region;
        /// <summary>引用的模块常量（下标与位模式），用于缓存命中时校验常量未变。</summary>
        std::vector<std::pair<Int32, UInt64>> ConstantLiterals;
    };

    /// <summary>把受支持的数值循环编译为 x86-64 机器码。</summary>
    /// <remarks>
    /// 无法编译（存在调用、属性访问、字符串、取模、栈深度不一致等）时返回
    /// 空指针，不抛异常，也不修改 chunk。编译流程：先做栈深度与类型数据流
    /// 分析校验受支持指令，再发射原生代码并封装为 ScriptJitBlock。
    /// </remarks>
    class ScriptJitCompiler final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        ScriptJitCompiler() = delete;

        /// <summary>循环 JIT 可见的内联候选：全局槽 → 函数体。</summary>
        struct InlineTarget final
        {
            /// <summary>被调函数所在的全局槽。</summary>
            Int32 CalleeGlobal = 0;
            /// <summary>函数体（生命周期由调用方保证）。</summary>
            const ScriptChunk* Body = nullptr;
        };

        /// <summary>
        /// 零参闭包内联体的接受条件：只读写捕获单元的直线数值代码。
        /// </summary>
        /// <param name="body">被调函数体。</param>
        /// <returns>可整段内联到循环原生代码时为 true。</returns>
        [[nodiscard]] static bool InlineBodySupported(const ScriptChunk& body) noexcept
        {
            constexpr Int32 MaxCaptureCount = 8;
            constexpr Int32 MaxBodyLength = 64;
            if (body.ParameterCount != 0 || body.LocalCount != 0 || body.CaptureCount == 0 ||
                body.CaptureCount > static_cast<UInt32>(MaxCaptureCount) ||
                !body.LocalCaptureSlots.empty() || body.Code.size() == 0 ||
                body.Code.size() > static_cast<SizeType>(MaxBodyLength))
            {
                return false;
            }
            Int32 depth = 0;
            for (SizeType index = 0; index < body.Code.size(); ++index)
            {
                const Instruction& in = body.Code[index];
                if (in.Op == OpCode::Return)
                {
                    return index + 1 == body.Code.size() && depth == 1;
                }
                switch (in.Op)
                {
                case OpCode::Constant:
                    if (in.A < 0 || static_cast<SizeType>(in.A) >= body.Constants.Count() ||
                        body.Constants[static_cast<SizeType>(in.A)].Type() != ScriptType::Number)
                    {
                        return false;
                    }
                    ++depth;
                    break;
                case OpCode::GetCapture:
                    if (in.A < 0 || static_cast<UInt32>(in.A) >= body.CaptureCount)
                    {
                        return false;
                    }
                    ++depth;
                    break;
                case OpCode::SetCapture:
                case OpCode::SetCaptureDiscard:
                    if (in.A < 0 || static_cast<UInt32>(in.A) >= body.CaptureCount || depth < 1)
                    {
                        return false;
                    }
                    if (in.Op == OpCode::SetCaptureDiscard) { --depth; }
                    break;
                case OpCode::Add:
                case OpCode::Sub:
                case OpCode::Mul:
                case OpCode::Div:
                    if (depth < 2) { return false; }
                    --depth;
                    break;
                case OpCode::Dup:
                    if (depth < 1) { return false; }
                    ++depth;
                    break;
                case OpCode::Pop:
                    if (depth < 1) { return false; }
                    --depth;
                    break;
                default:
                    return false;
                }
                if (depth > 8) { return false; }
            }
            return false;
        }

        /// <summary>当前进程是否检测到 AVX2（决定生成 VEX 还是 SSE2 指令路径）。</summary>
        /// <returns>支持 AVX2 时为 true。</returns>
        [[nodiscard]] static bool Avx2Available() noexcept
        {
            return ASL::Detail::RuntimeHasAvx2();
        }

        /// <summary>
        /// 识别并编译「字符串追加循环」：<c>s = s + '字面量'</c> 的计数循环。
        /// </summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="headerIp">循环头 IP。</param>
        /// <param name="backEdgeIp">回边 IP。</param>
        /// <returns>编译结果；不符合该形态时返回空指针（调用方继续走通用数值路径）。</returns>
        /// <remarks>
        /// <para>形态固定为三格区域：<c>JumpIfLocalCmpFalse</c>（计数器 &lt; 上限）、
        /// <c>AddGlobalConst</c> / <c>AddLocalConst</c>（追加字符串字面量）、
        /// <c>IncLocalJump</c>（计数器自增并回跳）。这是「循环惯用法识别」：
        /// 把 N 轮逐次追加折叠成一次 <c>Reserve</c> + 整块拷贝，语义与逐轮拼接完全一致。</para>
        /// <para>原生代码只做三件事：把「剩余轮数」换算成整数、调用批量追加助手、
        /// 把计数器推进到上限后回到循环头。条件判定仍由解释器复核，
        /// 因此浮点比较的特殊值（NaN / 非整数计数器）与步数预算都不会被绕过。</para>
        /// </remarks>
        [[nodiscard]] static std::unique_ptr<ScriptJitBlock> CompileStringAppend(
            const ScriptChunk& chunk, SizeType headerIp, SizeType backEdgeIp)
        {
            if (backEdgeIp != headerIp + 2)
            {
                return nullptr;
            }
            const Instruction& test = chunk.Code[headerIp];
            const Instruction& append = chunk.Code[headerIp + 1];
            const Instruction& back = chunk.Code[headerIp + 2];
            if (test.Op != OpCode::JumpIfLocalCompareFalse || test.B < 0)
            {
                return nullptr;
            }
            if (back.Op != OpCode::IncLocalJump || back.A != static_cast<Int32>(headerIp) ||
                back.C != 1 || back.B != test.B)
            {
                return nullptr;
            }
            const UInt32 packed = static_cast<UInt32>(test.C);
            const UInt32 compareKind = packed & 0xFu;
            if (compareKind > 1u)
            {
                return nullptr;  // 只折叠 < 与 <=（整数计数器上的轮数可精确换算）
            }
            const Int32 limitConstant = static_cast<Int32>(packed >> 4);
            if (limitConstant < 0 ||
                static_cast<SizeType>(limitConstant) >= chunk.Constants.Count())
            {
                return nullptr;
            }
            const ScriptValue& limitValue = chunk.Constants[static_cast<SizeType>(limitConstant)];
            if (limitValue.Type() != ScriptType::Number)
            {
                return nullptr;
            }
            const Float64 limit = limitValue.AsNumber();
            if (!(limit == std::floor(limit)) || std::fabs(limit) > 9007199254740992.0)
            {
                return nullptr;
            }
            // 追加指令：字面量必须是字符串常量。
            const Int32 literalConstant = append.B;
            if (literalConstant < 0 ||
                static_cast<SizeType>(literalConstant) >= chunk.Constants.Count())
            {
                return nullptr;
            }
            if (append.Op != OpCode::AddGlobalConst && append.Op != OpCode::AddLocalConst)
            {
                return nullptr;
            }
            const ScriptValue& literalValue =
                chunk.Constants[static_cast<SizeType>(literalConstant)];
            if (literalValue.Type() != ScriptType::String)
            {
                return nullptr;
            }
            const String literalText = literalValue.AsString();
            const SizeType literalLength = literalText.Length();
            if (literalLength == 0 || literalLength > 64)
            {
                return nullptr;
            }
            const bool appendIsGlobal = append.Op == OpCode::AddGlobalConst;
            if (appendIsGlobal && append.A < 0)
            {
                return nullptr;
            }
            if (!appendIsGlobal && append.A == test.B)
            {
                return nullptr;  // 计数器与累加器是同一槽：不是追加循环
            }

            const Int32 counterSlot = test.B;
            const Int32 localSlotBase = counterSlot + 1;
            const Int32 appendSlot =
                appendIsGlobal ? localSlotBase + append.A : append.A;
            const Int32 limitIndex = 3;  // 常量池 0/1/2 固定为 0.0 / 1.0 / 符号位掩码
            constexpr Int32 ValuePayloadOffset = 8;
            (void)ValuePayloadOffset;

            const X64Register argRegister = X64Register::Rcx;
            auto slotMemory = [&](Int32 index) noexcept
            { return X64Memory::At(X64Register::R12, index * 8); };

            X64Assembler assembler;
            assembler.Reserve(320);
            const SizeType exitLoopLabel = assembler.CreateLabel();
            const SizeType resumeHeaderLabel = assembler.CreateLabel();
            const SizeType yieldLabel = assembler.CreateLabel();
            const SizeType epilogueLabel = assembler.CreateLabel();
            const SizeType clampedLabel = assembler.CreateLabel();

            // 序言：保存 5 个 callee-saved 寄存器（保持 16 字节对齐）并预留 32 字节影子空间，
            // 因为函数体内要调用 C 链接的批量追加助手。
            assembler.Push(X64Register::Rbx);
            assembler.Push(X64Register::R12);
            assembler.Push(X64Register::R13);
            assembler.Push(X64Register::R14);
            assembler.Push(X64Register::R15);
            assembler.SubImm(X64Register::Rsp, 32);
            assembler.Mov(X64Register::Rbx, argRegister);
            assembler.Xor(X64Register::R9, X64Register::R9);
            assembler.Mov(X64Register::R12, X64Memory::At(X64Register::Rbx, 0));
            // remaining = 上限 - 计数器
            assembler.Movsd(X64XmmRegister::Xmm0, slotMemory(counterSlot));
            assembler.Mov(X64Register::R11, X64Memory::At(X64Register::Rbx, 8));
            assembler.Movsd(X64XmmRegister::Xmm1,
                            X64Memory::At(X64Register::R11, limitIndex * 8));
            assembler.Subsd(X64XmmRegister::Xmm1, X64XmmRegister::Xmm0);
            assembler.Cvttsd2si(X64Register::Rax, X64XmmRegister::Xmm1);
            if (compareKind == 1u)
            {
                assembler.AddImm(X64Register::Rax, 1);  // <= 语义：多执行一轮
            }
            assembler.Test(X64Register::Rax, X64Register::Rax);
            // 剩余轮数不为正：循环条件已不成立，直接落到循环出口（与解释器一致）。
            assembler.JumpIf(X64Condition::LessOrEqual, exitLoopLabel);
            assembler.Mov(X64Register::R13, X64Register::Rax);  // 原始轮数
            // 步数预算：每轮 3 条指令，按 StepLimit/4 保守截断（4 > 3，必然不超预算）。
            assembler.Mov(X64Register::Rdx, X64Memory::At(X64Register::Rbx, 32));
            assembler.Shift(X64Shift::ShiftRight, X64Register::Rdx, 2);
            assembler.Cmp(X64Register::Rax, X64Register::Rdx);
            assembler.JumpIf(X64Condition::LessOrEqual, clampedLabel);
            assembler.Mov(X64Register::Rax, X64Register::Rdx);
            (void)assembler.BindLabel(clampedLabel);
            assembler.Test(X64Register::Rax, X64Register::Rax);
            assembler.JumpIf(X64Condition::Equal, yieldLabel);
            assembler.Mov(X64Register::R14, X64Register::Rax);  // 实际轮数
            // 批量追加：助手（缓冲, 字面量, 长度, 轮数）
            assembler.Mov(X64Register::R15, X64Memory::At(X64Register::Rbx, 64));
            assembler.Mov(X64Register::Rcx, X64Memory::At(X64Register::R15, 0));
            assembler.Mov(X64Register::R15, X64Memory::At(X64Register::Rbx, 72));
            assembler.Mov(X64Register::Rdx, X64Memory::At(X64Register::R15, 0));
            assembler.MovImm(X64Register::R8, static_cast<Int64>(literalLength));
            assembler.Mov(X64Register::R9, X64Register::R14);
            assembler.CallAbsolute(reinterpret_cast<const void*>(&AslScriptJitAppendRepeat));
            // 计数器推进「实际轮数」轮
            assembler.Movsd(X64XmmRegister::Xmm0, slotMemory(counterSlot));
            assembler.Cvtsi2sd(X64XmmRegister::Xmm2, X64Register::R14);
            assembler.Addsd(X64XmmRegister::Xmm0, X64XmmRegister::Xmm2);
            assembler.Movsd(slotMemory(counterSlot), X64XmmRegister::Xmm0);
            // 步数 = 3 * 实际轮数
            assembler.Mov(X64Register::R9, X64Register::R14);
            assembler.Add(X64Register::R9, X64Register::R14);
            assembler.Add(X64Register::R9, X64Register::R14);
            // 预算允许跑完全部剩余轮数 → 循环结束；被截断 → 回循环头继续（仍有进展，不会空转）。
            assembler.Cmp(X64Register::R14, X64Register::R13);
            assembler.JumpIf(X64Condition::Below, resumeHeaderLabel);

            (void)assembler.BindLabel(exitLoopLabel);
            // 循环出口 = 头部比较失败时的跳转目标（与解释器的落点一致）。
            assembler.MovImm(X64Register::Rax, static_cast<Int64>(test.A));
            assembler.Mov(X64Memory::At(X64Register::Rbx, 16), X64Register::Rax);
            assembler.Jump(epilogueLabel);

            (void)assembler.BindLabel(resumeHeaderLabel);
            assembler.MovImm(X64Register::Rax, static_cast<Int64>(headerIp));
            assembler.Mov(X64Memory::At(X64Register::Rbx, 16), X64Register::Rax);
            assembler.Jump(epilogueLabel);

            (void)assembler.BindLabel(yieldLabel);
            assembler.MovImm(X64Register::Rax, -1);
            assembler.Mov(X64Memory::At(X64Register::Rbx, 16), X64Register::Rax);

            (void)assembler.BindLabel(epilogueLabel);
            assembler.Mov(X64Memory::At(X64Register::Rbx, 24), X64Register::R9);
            assembler.AddImm(X64Register::Rsp, 32);
            assembler.Pop(X64Register::R15);
            assembler.Pop(X64Register::R14);
            assembler.Pop(X64Register::R13);
            assembler.Pop(X64Register::R12);
            assembler.Pop(X64Register::Rbx);
            assembler.Ret();
            if (assembler.Failed() || assembler.HasUnboundLabels())
            {
                return nullptr;
            }
            JitCode code = JitCode::FromAssembler(assembler);
            if (!code.IsValid())
            {
                return nullptr;
            }
            ScriptJitLoopFunction function = code.Entry<ScriptJitLoopFunction>();
            if (function == nullptr)
            {
                return nullptr;
            }

            auto block = std::make_unique<ScriptJitBlock>();
            block->Function = function;
            block->UsesAvx2 = false;
            block->Code = std::move(code);
            block->Constants.push_back(0.0);
            block->Constants.push_back(1.0);
            {
                const UInt64 signBits = 0x8000000000000000ULL;
                Float64 signMask = 0.0;
                std::memcpy(&signMask, &signBits, sizeof(signMask));
                block->Constants.push_back(signMask);
            }
            block->Constants.push_back(limit);
            block->LocalSlots.push_back(counterSlot);
            block->LocalSlotBase = localSlotBase;
            block->GlobalSlotCount = 0;
            block->StringAppendIdiom = true;
            block->StringAppend.Slot = appendSlot;
            block->StringAppend.CounterSlot = counterSlot;
            block->StringAppend.LimitConstant = limitIndex;
            block->StringAppend.LiteralConstant = literalConstant;
            block->StringAppend.Literal.assign(literalText.Data(), literalLength);
            UInt64 limitBits = 0;
            std::memcpy(&limitBits, &limit, sizeof(limitBits));
            block->ConstantLiterals.emplace_back(limitConstant, limitBits);
            block->HeaderIp = headerIp;
            block->BackEdgeIp = backEdgeIp;
            block->RegionLength = 3;
            block->Region.assign(chunk.Code.begin() + static_cast<std::ptrdiff_t>(headerIp),
                                 chunk.Code.begin() + static_cast<std::ptrdiff_t>(headerIp) + 3);
            return block;
        }

        /// <summary>编译一个循环区域。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="headerIp">循环头 IP。</param>
        /// <param name="backEdgeIp">回边指令 IP。</param>
        /// <param name="inlineTargets">零参闭包内联候选表（可为 nullptr）。</param>
        /// <param name="inlineTargetCount">内联候选个数。</param>
        /// <returns>编译成功时返回代码块；不支持或平台不可用时返回空指针。</returns>
        [[nodiscard]] static std::unique_ptr<ScriptJitBlock> Compile(
            const ScriptChunk& chunk, SizeType headerIp, SizeType backEdgeIp,
            const InlineTarget* inlineTargets = nullptr, SizeType inlineTargetCount = 0)
        {
            if (headerIp > backEdgeIp || backEdgeIp >= chunk.Code.size() ||
                headerIp > 0x7FFFFFFFu || backEdgeIp > 0x7FFFFFFFu)
            {
                return nullptr;
            }
            const SizeType regionLength = backEdgeIp - headerIp + 1;
            if (regionLength > 2048)
            {
                return nullptr;
            }
            const Instruction& lastInstruction = chunk.Code[backEdgeIp];
            const bool lastIsBackJump =
                (lastInstruction.Op == OpCode::Jump ||
                 lastInstruction.Op == OpCode::JumpIfFalse ||
                 lastInstruction.Op == OpCode::JumpIfFalseKeep ||
                 lastInstruction.Op == OpCode::JumpIfTrueKeep ||
                 lastInstruction.Op == OpCode::IncLocalJump ||
                 lastInstruction.Op == OpCode::AddLocalConstJump ||
                 lastInstruction.Op == OpCode::AddGlobalConstJump) &&
                lastInstruction.A == static_cast<Int32>(headerIp);
            if (!lastIsBackJump)
            {
                return nullptr;
            }
            // ScriptValue 布局探针：原生对象字段读写假定「双精度载荷在偏移 8」。
            constexpr Int32 ValuePayloadOffset = 8;
            {
                const ScriptValue probe = ScriptValue::Number(1.0);
                Float64 payload = 0.0;
                std::memcpy(&payload, reinterpret_cast<const unsigned char*>(&probe) + 8,
                            sizeof(payload));
                if (payload != 1.0)
                {
                    return nullptr;
                }
            }

            // ---- 循环惯用法：字符串追加（s = s + '字面量' 的计数循环）----
            // 折叠成一次批量填充，是这一族循环最主要的加速来源；识别失败时继续走通用数值路径。
            if (std::unique_ptr<ScriptJitBlock> appendBlock =
                    CompileStringAppend(chunk, headerIp, backEdgeIp))
            {
                return appendBlock;
            }

            // ---------------- 数据流分析：栈深度 / 槽类型 / 可支持性 ----------------
            enum : UInt8
            {
                ValueNumber = 1,
                ValueBoolean = 2,
                /// <summary>数组引用（不进入数值快照，由数组绑定守卫）。</summary>
                ValueArrayRef = 4,
            };
            constexpr SizeType MaxStackDepth = 64;

            // ---- 整数安全槽分析 ----
            // 原生整数取模（CVTTSD2SI + 无符号 DIV）要求被除数是非负整数。若某槽在
            // 循环内只被「保持整数性」的指令写入（自增、加减乘整数常量、对整数安全
            // 槽取整数模），入口守卫一次即可保证整个循环内始终成立。
            auto slotKey = [](bool global, Int32 slot) -> Int64
            { return global ? static_cast<Int64>(slot) + 65536 : static_cast<Int64>(slot); };
            std::vector<Int64> rejectedSlots;
            std::vector<std::pair<Int64, Int64>> moduloEdges;
            auto isRejected = [&](Int64 key) -> bool
            { return std::find(rejectedSlots.begin(), rejectedSlots.end(), key) != rejectedSlots.end(); };
            auto rejectSlot = [&](Int64 key)
            {
                if (!isRejected(key)) { rejectedSlots.push_back(key); }
            };
            auto constantIsIntegral = [&](Int32 index) -> bool
            {
                if (index < 0 || static_cast<SizeType>(index) >= chunk.Constants.Count())
                {
                    return false;
                }
                const ScriptValue& value = chunk.Constants[static_cast<SizeType>(index)];
                if (value.Type() != ScriptType::Number) { return false; }
                const Float64 number = value.AsNumber();
                return number == std::floor(number) &&
                       std::fabs(number) <= 9007199254740992.0;
            };
            auto arithmeticKeepsIntegral = [](OpCode op) -> bool
            {
                return op == OpCode::Add || op == OpCode::Sub || op == OpCode::Mul;
            };
            for (SizeType index = 0; index < regionLength; ++index)
            {
                const Instruction& in = chunk.Code[headerIp + index];
                switch (in.Op)
                {
                case OpCode::SetLocal:
                case OpCode::SetLocalDiscard:
                    rejectSlot(slotKey(false, in.A));
                    break;
                case OpCode::SetGlobal:
                case OpCode::SetGlobalDiscard:
                    rejectSlot(slotKey(true, in.A));
                    break;
                case OpCode::CallGlobalZero:
                    rejectSlot(slotKey(true, in.B));
                    break;
                case OpCode::AddLocalConst:
                    if (!constantIsIntegral(in.B)) { rejectSlot(slotKey(false, in.A)); }
                    break;
                case OpCode::AddLocalConstJump:
                    if (!constantIsIntegral(in.C)) { rejectSlot(slotKey(false, in.B)); }
                    break;
                case OpCode::AddGlobalConst:
                    if (!constantIsIntegral(in.B)) { rejectSlot(slotKey(true, in.A)); }
                    break;
                case OpCode::AddGlobalConstJump:
                    if (!constantIsIntegral(in.C)) { rejectSlot(slotKey(true, in.B)); }
                    break;
                case OpCode::AddGlobalLocal:
                case OpCode::AddGlobalGlobal:
                    rejectSlot(slotKey(true, in.A));
                    break;
                case OpCode::CalcLocalConst:
                    if (!arithmeticKeepsIntegral(static_cast<OpCode>(in.C)) ||
                        !constantIsIntegral(in.B))
                    {
                        rejectSlot(slotKey(false, in.A));
                    }
                    break;
                case OpCode::CalcLocalLocal:
                case OpCode::LocalBinaryStore:
                    rejectSlot(slotKey(false, in.A));
                    break;
                case OpCode::GlobalBinaryStore:
                    rejectSlot(slotKey(true, in.A));
                    break;
                case OpCode::ModLocalToLocal:
                    if (in.A >= 0 && in.B >= 0)
                    {
                        moduloEdges.emplace_back(slotKey(false, in.A), slotKey(false, in.B));
                    }
                    else
                    {
                        rejectSlot(slotKey(false, in.A));
                    }
                    break;
                default:
                    break;
                }
            }
            for (int round = 0; round < 4; ++round)
            {
                bool changed = false;
                for (const std::pair<Int64, Int64>& edge : moduloEdges)
                {
                    if (isRejected(edge.second) && !isRejected(edge.first))
                    {
                        rejectedSlots.push_back(edge.first);
                        changed = true;
                    }
                }
                if (!changed) { break; }
            }
            std::vector<Int32> integerLocals;
            std::vector<Int32> integerGlobals;
            auto requireIntegral = [&](bool global, Int32 slot) -> bool
            {
                if (slot < 0 || slot > 65535) { return false; }
                if (isRejected(slotKey(global, slot))) { return false; }
                if (global) { integerGlobals.push_back(slot); }
                else { integerLocals.push_back(slot); }
                return true;
            };
            // 正整数常量除数（返回 0 表示不是可用作整数取模的常量）。
            auto integralDivisor = [&](Int32 index) -> Int32
            {
                if (!constantIsIntegral(index)) { return 0; }
                const Float64 divisor =
                    chunk.Constants[static_cast<SizeType>(index)].AsNumber();
                if (!(divisor >= 1.0) || divisor > 1048576.0) { return 0; }
                return static_cast<Int32>(divisor);
            };

            // ---- 数组槽识别 ----
            // 目前只支持 `a[idx] = a[idx] + k` 一种数组访问形态（Optimizer 把它融合成
            // GetLocal/GetGlobal + ModLocalConst + Dup2 + IndexUpdateAdd 四条指令）。
            // 识别出窗口后登记数组槽：入口守卫检查数组类型、长度 ≥ 除数、前「除数」个
            // 元素都是 Number；于是循环内 idx ∈ [0, 除数) 必然合法，可省略边界与类型检查。
            std::vector<Int64> arraySlotKeys;
            std::vector<Int32> arrayCheckCounts;
            auto arraySlotKey = [](bool global, Int32 slot) -> Int64
            { return global ? static_cast<Int64>(slot) + 65536 : static_cast<Int64>(slot); };
            for (SizeType index = 3; index < regionLength; ++index)
            {
                if (chunk.Code[headerIp + index].Op != OpCode::IndexUpdateAdd) { continue; }
                const Instruction& source = chunk.Code[headerIp + index - 3];
                const Instruction& modulo = chunk.Code[headerIp + index - 2];
                const Instruction& duplicate = chunk.Code[headerIp + index - 1];
                if ((source.Op != OpCode::GetLocal && source.Op != OpCode::GetGlobal) ||
                    modulo.Op != OpCode::ModLocalConst || duplicate.Op != OpCode::Dup2 ||
                    source.A < 0)
                {
                    return nullptr;
                }
                const Int32 checkCount = integralDivisor(modulo.B);
                if (checkCount <= 0 || checkCount > 256) { return nullptr; }
                const Int64 key = arraySlotKey(source.Op == OpCode::GetGlobal, source.A);
                const auto found = std::find(arraySlotKeys.begin(), arraySlotKeys.end(), key);
                if (found == arraySlotKeys.end())
                {
                    arraySlotKeys.push_back(key);
                    arrayCheckCounts.push_back(checkCount);
                }
                else
                {
                    Int32& existing =
                        arrayCheckCounts[static_cast<SizeType>(found - arraySlotKeys.begin())];
                    if (existing < checkCount) { existing = checkCount; }
                }
            }
            auto arraySlotIndex = [&](bool global, Int32 slot) -> Int32
            {
                const Int64 key = arraySlotKey(global, slot);
                const auto found = std::find(arraySlotKeys.begin(), arraySlotKeys.end(), key);
                if (found == arraySlotKeys.end()) { return -1; }
                return static_cast<Int32>(found - arraySlotKeys.begin());
            };

            // ---- 字段绑定预扫描 ----
            // 提前确定循环内 AddFieldGlobalConst 的顺序与常量，便于在原生入口一次性把字段值
            // 装进 XMM 寄存器（循环体内只剩一条加法），出口统一写回形成写回屏障。
            std::vector<ScriptJitBlock::FieldBinding> fieldPlan;
            for (SizeType index = 0; index < regionLength; ++index)
            {
                const Instruction& probe = chunk.Code[headerIp + index];
                if (probe.Op != OpCode::AddFieldGlobalConst) { continue; }
                ScriptJitBlock::FieldBinding plan;
                plan.GlobalSlot = probe.A;
                plan.KeyId = static_cast<UInt32>(probe.B);
                plan.Constant = probe.C;
                fieldPlan.push_back(plan);
            }
            // 同 (全局槽, 键) 出现多次时无法区分写入顺序，退化为逐次访存。
            bool residentFields = !fieldPlan.empty() && fieldPlan.size() <= 2;
            for (SizeType left = 0; left < fieldPlan.size() && residentFields; ++left)
            {
                for (SizeType right = left + 1; right < fieldPlan.size(); ++right)
                {
                    if (fieldPlan[left].GlobalSlot == fieldPlan[right].GlobalSlot &&
                        fieldPlan[left].KeyId == fieldPlan[right].KeyId)
                    {
                        residentFields = false;
                        break;
                    }
                }
            }

            std::vector<std::vector<UInt8>> states(regionLength);
            std::vector<bool> reached(regionLength, false);
            std::vector<SizeType> work;
            work.reserve(16);
            work.push_back(headerIp);
            reached[0] = true;
            // 区域内被跳转指令指向的 IP：融合发射会改变控制流入口，必须避开这些位置。
            std::vector<bool> jumpTargets(regionLength, false);
            // 区域是否是「直线体」：所有分支要么跳出循环、要么是唯一的回边。
            // 这种循环每轮必然执行完整区域，可以把逐指令步数记账合并成回边处一次加法。
            bool uniformSteps = true;
            auto markTarget = [&](Int64 target)
            {
                if (target >= static_cast<Int64>(headerIp) &&
                    target <= static_cast<Int64>(backEdgeIp))
                {
                    jumpTargets[static_cast<SizeType>(target) - headerIp] = true;
                }
            };
            auto markBranchTarget = [&](Int64 target)
            {
                markTarget(target);
                if (target != static_cast<Int64>(headerIp) &&
                    target >= static_cast<Int64>(headerIp) &&
                    target <= static_cast<Int64>(backEdgeIp))
                {
                    uniformSteps = false;
                }
            };
            for (SizeType index = 0; index < regionLength; ++index)
            {
                const Instruction& probe = chunk.Code[headerIp + index];
                switch (probe.Op)
                {
                case OpCode::Jump:
                case OpCode::JumpIfFalse:
                case OpCode::JumpIfFalseKeep:
                case OpCode::JumpIfTrueKeep:
                case OpCode::JumpIfLocalCompareFalse:
                case OpCode::JumpIfGlobalCompareFalse:
                case OpCode::IncLocalJump:
                case OpCode::AddLocalConstJump:
                case OpCode::AddGlobalConstJump:
                    markBranchTarget(probe.A);
                    break;
                case OpCode::SwitchJump:
                    if (probe.A >= 0 &&
                        static_cast<SizeType>(probe.A) < chunk.SwitchTables.size())
                    {
                        const ScriptSwitchTable& table =
                            chunk.SwitchTables[static_cast<SizeType>(probe.A)];
                        for (Int32 target : table.Targets) { markBranchTarget(target); }
                        markBranchTarget(table.DefaultTarget);
                    }
                    break;
                default:
                    break;
                }
            }
            std::vector<Int32> usedLocals;
            std::vector<Int32> usedGlobals;
            usedLocals.reserve(8);
            usedGlobals.reserve(8);

            auto pushState = [&](SizeType targetIp, const std::vector<UInt8>& state) -> bool
            {
                if (targetIp < headerIp || targetIp > backEdgeIp)
                {
                    // 离开循环：目标处 VM 操作数栈必须保持进入时状态（相对深度 0）。
                    return state.empty();
                }
                const SizeType index = targetIp - headerIp;
                if (!reached[index])
                {
                    reached[index] = true;
                    states[index] = state;
                    work.push_back(targetIp);
                    return true;
                }
                return states[index] == state;
            };
            auto recordLocal = [&](Int32 slot) -> bool
            {
                if (slot < 0 || slot > 65535)
                {
                    return false;
                }
                usedLocals.push_back(slot);
                return true;
            };
            auto recordGlobal = [&](Int32 slot) -> bool
            {
                if (slot < 0 || slot > 65535)
                {
                    return false;
                }
                usedGlobals.push_back(slot);
                return true;
            };

            while (!work.empty())
            {
                const SizeType ip = work.back();
                work.pop_back();
                const SizeType ipIndex = ip - headerIp;
                const Instruction& in = chunk.Code[ip];
                std::vector<UInt8> stackState = states[ipIndex];
                if (stackState.size() > MaxStackDepth)
                {
                    return nullptr;
                }
                switch (in.Op)
                {
                case OpCode::Constant:
                    if (in.A < 0 || static_cast<SizeType>(in.A) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.A)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueNumber);
                    break;
                case OpCode::Undefined:
                case OpCode::Null:
                case OpCode::GetCapture:
                case OpCode::GetLocalCapture:
                case OpCode::SetCapture:
                case OpCode::SetLocalCapture:
                case OpCode::SetCaptureDiscard:
                case OpCode::SetLocalCaptureDiscard:
                case OpCode::IncField:
                case OpCode::IncFieldDiscard:
                case OpCode::IncIndex:
                case OpCode::IncIndexDiscard:
                case OpCode::JumpIfIndexBeyondLength:
                case OpCode::GetField:
                case OpCode::GetFieldKeep:
                case OpCode::SetField:
                case OpCode::SetFieldDiscard:
                case OpCode::GetIndex:
                case OpCode::GetIndexKeep:
                case OpCode::GetIndexLocalLocal:
                case OpCode::SetIndex:
                case OpCode::SetIndexDiscard:
                case OpCode::DeleteField:
                case OpCode::DeleteIndex:
                case OpCode::HasProperty:
                case OpCode::Mod:
                case OpCode::FloorDiv:
                case OpCode::Pow:
                case OpCode::BitAnd:
                case OpCode::BitOr:
                case OpCode::BitXor:
                case OpCode::ShiftLeft:
                case OpCode::ShiftRight:
                case OpCode::ShiftRightUnsigned:
                case OpCode::BitNot:
                case OpCode::Not:
                case OpCode::Concat:
                case OpCode::Length:
                case OpCode::Typeof:
                case OpCode::MakeArray:
                case OpCode::MakeObject:
                case OpCode::MakeObjectNamed:
                case OpCode::MakeFunction:
                case OpCode::Call:
                case OpCode::CallMethod:
                case OpCode::Return:
                case OpCode::ObjectKeys:
                case OpCode::Throw:
                case OpCode::PushHandler:
                case OpCode::PopHandler:
                case OpCode::Halt:
                case OpCode::JumpIfNotNullishKeep:
                    return nullptr;
                case OpCode::True:
                case OpCode::False:
                    stackState.push_back(ValueBoolean);
                    break;
                case OpCode::Dup:
                    if (stackState.empty())
                    {
                        return nullptr;
                    }
                    stackState.push_back(stackState.back());
                    break;
                case OpCode::Pop:
                    if (stackState.empty())
                    {
                        return nullptr;
                    }
                    stackState.pop_back();
                    break;
                case OpCode::GetLocal:
                    if (arraySlotIndex(false, in.A) >= 0)
                    {
                        stackState.push_back(ValueArrayRef);
                        break;
                    }
                    if (!recordLocal(in.A))
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueNumber);
                    break;
                case OpCode::GetGlobal:
                    if (arraySlotIndex(true, in.A) >= 0)
                    {
                        stackState.push_back(ValueArrayRef);
                        break;
                    }
                    if (!recordGlobal(in.A))
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueNumber);
                    break;
                case OpCode::SetLocal:
                case OpCode::SetLocalDiscard:
                    if (stackState.empty() || stackState.back() != ValueNumber ||
                        !recordLocal(in.A))
                    {
                        return nullptr;
                    }
                    if (in.Op == OpCode::SetLocalDiscard)
                    {
                        stackState.pop_back();
                    }
                    break;
                case OpCode::SetGlobal:
                case OpCode::SetGlobalDiscard:
                    if (stackState.empty() || stackState.back() != ValueNumber ||
                        !recordGlobal(in.A))
                    {
                        return nullptr;
                    }
                    if (in.Op == OpCode::SetGlobalDiscard)
                    {
                        stackState.pop_back();
                    }
                    break;
                case OpCode::IncLocal:
                    if (!recordLocal(in.A))
                    {
                        return nullptr;
                    }
                    break;
                case OpCode::AddLocalLocal:
                case OpCode::SubLocalLocal:
                case OpCode::MulLocalLocal:
                {
                    if (in.A < 0 || in.B < 0)
                    {
                        return nullptr;
                    }
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    const Int32 lhs = static_cast<Int32>((packed >> 16) & 0xFFFFu);
                    const Int32 rhs = static_cast<Int32>(packed & 0xFFFFu);
                    if (!recordLocal(in.A) || !recordLocal(lhs) || !recordLocal(rhs))
                    {
                        return nullptr;
                    }
                    break;
                }
                case OpCode::CompareLocalConst:
                {
                    if (in.A < 0 || in.B < 0)
                    {
                        return nullptr;
                    }
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    const SizeType constantIndex = static_cast<SizeType>(packed >> 4);
                    if ((packed & 0xFu) > 7u || constantIndex >= chunk.Constants.Count() ||
                        chunk.Constants[constantIndex].Type() != ScriptType::Number ||
                        !recordLocal(in.A))
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueBoolean);
                    break;
                }
                case OpCode::Add:
                case OpCode::Sub:
                case OpCode::Mul:
                case OpCode::Div:
                    if (stackState.size() < 2 ||
                        stackState[stackState.size() - 2] != ValueNumber ||
                        stackState[stackState.size() - 1] != ValueNumber)
                    {
                        return nullptr;
                    }
                    stackState.pop_back();
                    break;
                case OpCode::Neg:
                    if (stackState.empty() || stackState.back() != ValueNumber)
                    {
                        return nullptr;
                    }
                    break;
                case OpCode::Less:
                case OpCode::LessEqual:
                case OpCode::Greater:
                case OpCode::GreaterEqual:
                case OpCode::Equal:
                case OpCode::NotEqual:
                case OpCode::StrictEqual:
                case OpCode::StrictNotEqual:
                    if (stackState.size() < 2 ||
                        stackState[stackState.size() - 2] != ValueNumber ||
                        stackState[stackState.size() - 1] != ValueNumber)
                    {
                        return nullptr;
                    }
                    stackState.pop_back();
                    stackState.back() = ValueBoolean;
                    break;
                case OpCode::AddLocalConst:
                    if (!recordLocal(in.A) || in.B < 0 ||
                        static_cast<SizeType>(in.B) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.B)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    break;
                case OpCode::AddGlobalLocal:
                    if (!recordGlobal(in.A) || !recordLocal(in.B))
                    {
                        return nullptr;
                    }
                    break;
                case OpCode::AddGlobalGlobal:
                    if (!recordGlobal(in.A) || !recordGlobal(in.B))
                    {
                        return nullptr;
                    }
                    break;
                case OpCode::AddGlobalConst:
                    if (!recordGlobal(in.A) || in.B < 0 ||
                        static_cast<SizeType>(in.B) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.B)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    break;
                case OpCode::AddFieldGlobalConst:
                {
                    // 对象本身不是数值槽：不做 recordGlobal，改由字段绑定在入口守卫。
                    if (in.A < 0 || in.B < 0 || in.C < 0 ||
                        static_cast<SizeType>(in.C) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.C)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    break;
                }
                case OpCode::CalcLocalConst:
                {
                    const OpCode arithmetic = static_cast<OpCode>(in.C);
                    const bool validArithmetic = arithmetic == OpCode::Add ||
                        arithmetic == OpCode::Sub || arithmetic == OpCode::Mul ||
                        arithmetic == OpCode::Div;
                    if (!recordLocal(in.A) || !validArithmetic || in.B < 0 ||
                        static_cast<SizeType>(in.B) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.B)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueNumber);
                    break;
                }
                case OpCode::Dup2:
                {
                    if (stackState.size() < 2) { return nullptr; }
                    const UInt8 second = stackState[stackState.size() - 1];
                    const UInt8 first = stackState[stackState.size() - 2];
                    stackState.push_back(first);
                    stackState.push_back(second);
                    break;
                }
                case OpCode::ModLocalToLocal:
                {
                    const Int32 divisor = integralDivisor(in.C);
                    if (in.A < 0 || in.B < 0 || divisor <= 0 || !recordLocal(in.A) ||
                        !recordLocal(in.B) || !requireIntegral(false, in.B))
                    {
                        return nullptr;
                    }
                    break;
                }
                case OpCode::ModLocalConst:
                {
                    const Int32 divisor = integralDivisor(in.B);
                    if (in.A < 0 || divisor <= 0 || !recordLocal(in.A) ||
                        !requireIntegral(false, in.A))
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueNumber);
                    break;
                }
                case OpCode::SwitchJump:
                {
                    if (!stackState.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) >= chunk.SwitchTables.size())
                    {
                        return nullptr;
                    }
                    const ScriptSwitchTable& table =
                        chunk.SwitchTables[static_cast<SizeType>(in.A)];
                    if (table.SubjectSlot > 65535u ||
                        table.Keys.size() != table.Targets.size() ||
                        table.DefaultTarget < 0 ||
                        static_cast<SizeType>(table.DefaultTarget) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    for (const ScriptValue& key : table.Keys)
                    {
                        if (key.Type() != ScriptType::Number) { return nullptr; }
                    }
                    if (!recordLocal(static_cast<Int32>(table.SubjectSlot)))
                    {
                        return nullptr;
                    }
                    const std::vector<UInt8> emptyState;
                    for (Int32 target : table.Targets)
                    {
                        if (target < 0 ||
                            static_cast<SizeType>(target) > chunk.Code.size() ||
                            !pushState(static_cast<SizeType>(target), emptyState))
                        {
                            return nullptr;
                        }
                    }
                    if (!pushState(static_cast<SizeType>(table.DefaultTarget), emptyState))
                    {
                        return nullptr;
                    }
                    continue;
                }
                case OpCode::AddLocalConstJump:
                    if (!stackState.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size() ||
                        !recordLocal(in.B) || in.C < 0 ||
                        static_cast<SizeType>(in.C) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.C)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    {
                        const std::vector<UInt8> emptyState;
                        if (!pushState(static_cast<SizeType>(in.A), emptyState))
                        {
                            return nullptr;
                        }
                    }
                    continue;
                case OpCode::AddGlobalConstJump:
                    if (!stackState.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size() ||
                        !recordGlobal(in.B) || in.C < 0 ||
                        static_cast<SizeType>(in.C) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.C)].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    {
                        const std::vector<UInt8> emptyState;
                        if (!pushState(static_cast<SizeType>(in.A), emptyState))
                        {
                            return nullptr;
                        }
                    }
                    continue;
                case OpCode::IndexUpdateAdd:
                {
                    if (in.A < 0 || static_cast<SizeType>(in.A) >= chunk.Constants.Count() ||
                        chunk.Constants[static_cast<SizeType>(in.A)].Type() != ScriptType::Number ||
                        stackState.size() < 4 ||
                        stackState[stackState.size() - 4] != ValueArrayRef ||
                        stackState[stackState.size() - 3] != ValueNumber ||
                        stackState[stackState.size() - 2] != ValueArrayRef ||
                        stackState[stackState.size() - 1] != ValueNumber)
                    {
                        return nullptr;
                    }
                    stackState.pop_back();
                    stackState.pop_back();
                    stackState.pop_back();
                    stackState.pop_back();
                    break;
                }
                case OpCode::CallGlobalZero:
                {
                    if (!stackState.empty() || in.A < 0 || in.B < 0) { return nullptr; }
                    const ScriptChunk* calleeBody = nullptr;
                    for (SizeType index = 0; index < inlineTargetCount; ++index)
                    {
                        if (inlineTargets[index].CalleeGlobal == in.A &&
                            inlineTargets[index].Body != nullptr)
                        {
                            calleeBody = inlineTargets[index].Body;
                            break;
                        }
                    }
                    if (calleeBody == nullptr || !InlineBodySupported(*calleeBody) ||
                        !recordGlobal(in.B))
                    {
                        return nullptr;
                    }
                    break;
                }
                case OpCode::AddIndexConst:
                case OpCode::CallLocalZero:
                    return nullptr;
                case OpCode::CalcLocalLocal:
                {
                    const OpCode arithmetic = static_cast<OpCode>(in.C);
                    const bool validArithmetic = arithmetic == OpCode::Add ||
                        arithmetic == OpCode::Sub || arithmetic == OpCode::Mul ||
                        arithmetic == OpCode::Div;
                    if (!recordLocal(in.A) || !recordLocal(in.B) || !validArithmetic)
                    {
                        return nullptr;
                    }
                    stackState.push_back(ValueNumber);
                    break;
                }
                case OpCode::LocalBinaryStore:
                case OpCode::GlobalBinaryStore:
                {
                    const OpCode arithmetic = static_cast<OpCode>(in.B);
                    const bool validArithmetic = arithmetic == OpCode::Add ||
                        arithmetic == OpCode::Sub || arithmetic == OpCode::Mul ||
                        arithmetic == OpCode::Div;
                    if (!validArithmetic || stackState.size() < 2 ||
                        stackState[stackState.size() - 2] != ValueNumber ||
                        stackState[stackState.size() - 1] != ValueNumber)
                    {
                        return nullptr;
                    }
                    if (in.Op == OpCode::LocalBinaryStore)
                    {
                        if (!recordLocal(in.A)) { return nullptr; }
                    }
                    else if (!recordGlobal(in.A))
                    {
                        return nullptr;
                    }
                    stackState.pop_back();
                    stackState.pop_back();
                    break;
                }
                case OpCode::JumpIfLocalCompareFalse:
                case OpCode::JumpIfGlobalCompareFalse:
                {
                    if (!stackState.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size() || in.C < 0 ||
                        static_cast<SizeType>(static_cast<UInt32>(in.C) >> 4) >=
                            chunk.Constants.Count() ||
                        (static_cast<UInt32>(in.C) & 0xFu) > 7u)
                    {
                        return nullptr;
                    }
                    if (in.Op == OpCode::JumpIfLocalCompareFalse)
                    {
                        if (!recordLocal(in.B)) { return nullptr; }
                    }
                    else if (!recordGlobal(in.B))
                    {
                        return nullptr;
                    }
                    const SizeType constantIndex =
                        static_cast<SizeType>(static_cast<UInt32>(in.C) >> 4);
                    if (chunk.Constants[constantIndex].Type() != ScriptType::Number)
                    {
                        return nullptr;
                    }
                    const std::vector<UInt8> emptyState;
                    if (!pushState(static_cast<SizeType>(in.A), emptyState))
                    {
                        return nullptr;
                    }
                    if (ip != backEdgeIp && !pushState(ip + 1, emptyState))
                    {
                        return nullptr;
                    }
                    continue;
                }
                case OpCode::JumpIfCompareFalse:
                {
                    if (stackState.size() != 2 || stackState[0] != ValueNumber ||
                        stackState[1] != ValueNumber || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const OpCode compare = static_cast<OpCode>(in.B);
                    const bool validCompare =
                        compare == OpCode::Less || compare == OpCode::LessEqual ||
                        compare == OpCode::Greater || compare == OpCode::GreaterEqual ||
                        compare == OpCode::Equal || compare == OpCode::NotEqual ||
                        compare == OpCode::StrictEqual || compare == OpCode::StrictNotEqual;
                    if (!validCompare) { return nullptr; }
                    const std::vector<UInt8> emptyState;
                    if (!pushState(static_cast<SizeType>(in.A), emptyState))
                    {
                        return nullptr;
                    }
                    if (ip != backEdgeIp && !pushState(ip + 1, emptyState))
                    {
                        return nullptr;
                    }
                    continue;
                }
                case OpCode::IncLocalJump:
                    if (!stackState.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size() ||
                        !recordLocal(in.B))
                    {
                        return nullptr;
                    }
                    {
                        const std::vector<UInt8> emptyState;
                        if (!pushState(static_cast<SizeType>(in.A), emptyState))
                        {
                            return nullptr;
                        }
                    }
                    continue;
                case OpCode::Jump:
                    if (!stackState.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    if (!pushState(static_cast<SizeType>(in.A), stackState))
                    {
                        return nullptr;
                    }
                    continue;
                case OpCode::JumpIfFalse:
                {
                    if (stackState.size() != 1 || stackState[0] != ValueBoolean ||
                        in.A < 0 || static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const std::vector<UInt8> emptyState;
                    if (!pushState(static_cast<SizeType>(in.A), emptyState))
                    {
                        return nullptr;
                    }
                    if (ip != backEdgeIp && !pushState(ip + 1, emptyState))
                    {
                        return nullptr;
                    }
                    continue;
                }
                case OpCode::JumpIfFalseKeep:
                case OpCode::JumpIfTrueKeep:
                    return nullptr;
                default:
                    return nullptr;
                }
                if (stackState.size() > MaxStackDepth)
                {
                    return nullptr;
                }
                if (ip == backEdgeIp)
                {
                    if (!stackState.empty())
                    {
                        return nullptr;
                    }
                }
                else if (!pushState(ip + 1, stackState))
                {
                    return nullptr;
                }
            }
            for (SizeType i = 0; i < regionLength; ++i)
            {
                if (!reached[i])
                {
                    return nullptr;
                }
            }

            std::sort(usedLocals.begin(), usedLocals.end());
            usedLocals.erase(std::unique(usedLocals.begin(), usedLocals.end()), usedLocals.end());
            std::sort(usedGlobals.begin(), usedGlobals.end());
            usedGlobals.erase(std::unique(usedGlobals.begin(), usedGlobals.end()),
                              usedGlobals.end());
            const Int32 localSlotBase =
                usedLocals.empty() ? 0 : usedLocals.back() + 1;
            const Int32 globalSlotCount =
                usedGlobals.empty() ? 0 : usedGlobals.back() + 1;
            if (localSlotBase + globalSlotCount > 4096)
            {
                return nullptr;
            }

            // ---------------- 原生代码生成（寄存器虚拟栈 + AVX2 / SSE2 双路径） ----------------
            const bool useAvx2 = ASL::Detail::RuntimeHasAvx2();
            X64Assembler assembler;
            assembler.Reserve(regionLength * 20 + 128);

            // 常量池：0=0.0，1=1.0，2=符号位掩码（-0.0；后随 padding 供 128 位内存操作），
            // 之后是循环引用的数值常量。
            std::vector<Float64> constantPool;
            constantPool.reserve(16);
            constantPool.push_back(0.0);
            constantPool.push_back(1.0);
            {
                const UInt64 signBits = 0x8000000000000000ULL;
                Float64 signMask = 0.0;
                std::memcpy(&signMask, &signBits, sizeof(signMask));
                constantPool.push_back(signMask);
            }
            constantPool.push_back(0.0);
            auto internConstant = [&](Float64 value) -> Int32
            {
                UInt64 bits = 0;
                std::memcpy(&bits, &value, sizeof(bits));
                for (SizeType i = 0; i < constantPool.size(); ++i)
                {
                    UInt64 existingBits = 0;
                    std::memcpy(&existingBits, &constantPool[i], sizeof(existingBits));
                    if (existingBits == bits)
                    {
                        return static_cast<Int32>(i);
                    }
                }
                constantPool.push_back(value);
                return static_cast<Int32>(constantPool.size() - 1);
            };
            std::vector<Int32> chunkConstantMap(chunk.Constants.Count(), -1);
            auto mapChunkConstant = [&](Int32 chunkIndex) -> Int32
            {
                if (chunkIndex < 0 ||
                    static_cast<SizeType>(chunkIndex) >= chunk.Constants.Count())
                {
                    return -1;
                }
                if (chunkConstantMap[static_cast<SizeType>(chunkIndex)] < 0)
                {
                    const ScriptValue& value = chunk.Constants[static_cast<SizeType>(chunkIndex)];
                    if (value.Type() != ScriptType::Number)
                    {
                        return -1;
                    }
                    chunkConstantMap[static_cast<SizeType>(chunkIndex)] =
                        internConstant(value.AsNumber());
                }
                return chunkConstantMap[static_cast<SizeType>(chunkIndex)];
            };

            const Int32 totalSlots = localSlotBase + globalSlotCount;
            // 统计槽访问频度，最多把 3 个最热槽固定到 XMM3..XMM5；其余槽保持内存位置。
            std::vector<Int32> slotScore(static_cast<SizeType>(totalSlots), 0);
            auto addScore = [&](Int32 slot, Int32 weight)
            {
                if (slot >= 0 && slot < totalSlots)
                {
                    slotScore[static_cast<SizeType>(slot)] += weight;
                }
            };
            for (SizeType i = 0; i < regionLength; ++i)
            {
                const Instruction& in = chunk.Code[headerIp + i];
                switch (in.Op)
                {
                case OpCode::GetLocal:
                case OpCode::SetLocal:
                case OpCode::SetLocalDiscard:
                case OpCode::CompareLocalConst:
                    addScore(in.A, 2);
                    break;
                case OpCode::IncLocal:
                    addScore(in.A, 3);
                    break;
                case OpCode::IncLocalJump:
                case OpCode::AddLocalConstJump:
                    addScore(in.B, 3);
                    break;
                case OpCode::AddGlobalConstJump:
                    addScore(localSlotBase + in.B, 3);
                    break;
                case OpCode::CalcLocalConst:
                case OpCode::CalcLocalLocal:
                    addScore(in.A, 2);
                    if (in.Op == OpCode::CalcLocalLocal) { addScore(in.B, 1); }
                    break;
                case OpCode::ModLocalToLocal:
                    addScore(in.A, 3);
                    addScore(in.B, 2);
                    break;
                case OpCode::ModLocalConst:
                    addScore(in.A, 2);
                    break;
                case OpCode::SwitchJump:
                {
                    if (in.A >= 0 && static_cast<SizeType>(in.A) < chunk.SwitchTables.size())
                    {
                        addScore(static_cast<Int32>(
                                     chunk.SwitchTables[static_cast<SizeType>(in.A)]
                                         .SubjectSlot),
                                 2);
                    }
                    break;
                }
                case OpCode::LocalBinaryStore:
                    addScore(in.A, 3);
                    break;
                case OpCode::GlobalBinaryStore:
                    addScore(localSlotBase + in.A, 3);
                    break;
                case OpCode::AddLocalConst:
                    addScore(in.A, 3);
                    break;
                case OpCode::AddGlobalLocal:
                    addScore(localSlotBase + in.A, 3);
                    addScore(in.B, 1);
                    break;
                case OpCode::AddGlobalGlobal:
                    addScore(localSlotBase + in.A, 3);
                    addScore(localSlotBase + in.B, 1);
                    break;
                case OpCode::AddGlobalConst:
                    addScore(localSlotBase + in.A, 3);
                    break;
                case OpCode::JumpIfLocalCompareFalse:
                    addScore(in.B, 2);
                    break;
                case OpCode::JumpIfGlobalCompareFalse:
                    addScore(localSlotBase + in.B, 2);
                    break;
                case OpCode::AddLocalLocal:
                case OpCode::SubLocalLocal:
                case OpCode::MulLocalLocal:
                {
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    addScore(in.A, 3);
                    addScore(static_cast<Int32>((packed >> 16) & 0xFFFFu), 1);
                    addScore(static_cast<Int32>(packed & 0xFFFFu), 1);
                    break;
                }
                case OpCode::GetGlobal:
                case OpCode::SetGlobal:
                case OpCode::SetGlobalDiscard:
                    addScore(localSlotBase + in.A, 2);
                    break;
                default:
                    break;
                }
            }
            std::vector<Int32> slotOrder;
            for (Int32 slot = 0; slot < totalSlots; ++slot)
            {
                if (slotScore[static_cast<SizeType>(slot)] > 0)
                {
                    slotOrder.push_back(slot);
                }
            }
            std::sort(slotOrder.begin(), slotOrder.end(),
                      [&](Int32 a, Int32 b)
                      { return slotScore[static_cast<SizeType>(a)] >
                               slotScore[static_cast<SizeType>(b)]; });
            std::vector<Int32> slotXmm(static_cast<SizeType>(totalSlots), -1);
            std::vector<Int32> registerSlots;
            bool reservedRegister[6] = {false, false, false, false, false, false};
            for (Int32 slot : slotOrder)
            {
                if (registerSlots.size() >= 3)
                {
                    break;
                }
                const Int32 xmmIndex = 5 - static_cast<Int32>(registerSlots.size());
                slotXmm[static_cast<SizeType>(slot)] = xmmIndex;
                reservedRegister[xmmIndex] = true;
                registerSlots.push_back(slot);
            }
            bool tempUsed[6] = {false, false, false, false, false, false};
            // 字段值常驻寄存器：从 XMM0 起分配（槽寄存器占用 XMM3..5），
            // 常驻期间不会被临时寄存器复用。
            std::vector<Int32> fieldXmm(fieldPlan.size(), -1);
            if (residentFields)
            {
                for (SizeType index = 0; index < fieldPlan.size(); ++index)
                {
                    Int32 candidate = -1;
                    for (Int32 reg = 0; reg < 6; ++reg)
                    {
                        if (!reservedRegister[reg] && !tempUsed[reg])
                        {
                            candidate = reg;
                            break;
                        }
                    }
                    if (candidate < 0)
                    {
                        residentFields = false;
                        break;
                    }
                    reservedRegister[candidate] = true;
                    fieldXmm[index] = candidate;
                }
                if (residentFields && fieldPlan.size() != fieldXmm.size())
                {
                    residentFields = false;
                }
            }
            bool encodeFailed = false;
            auto XmmOf = [](Int32 index) noexcept
            { return static_cast<X64XmmRegister>(index); };
            auto acquireTemp = [&]() -> Int32
            {
                for (Int32 index = 0; index < 6; ++index)
                {
                    if (!reservedRegister[index] && !tempUsed[index])
                    {
                        tempUsed[index] = true;
                        return index;
                    }
                }
                encodeFailed = true;
                return 0;
            };
            auto releaseTemp = [&](Int32 index)
            {
                if (index >= 0 && index < 6 && !reservedRegister[index])
                {
                    tempUsed[index] = false;
                }
            };

            enum class LocKind : UInt8
            {
                SlotReg,
                SlotMem,
                Temp,
                ConstMem,
                /// <summary>数组元素首地址绑定下标（Slot 字段存绑定号，不占寄存器）。</summary>
                ArrayRef,
            };
            struct ValueLoc final
            {
                LocKind Kind = LocKind::Temp;
                Int32 Slot = 0;
                Int32 Reg = 0;
                Int32 ConstIndex = 0;
            };
            auto MakeSlotLoc = [&](Int32 slot) -> ValueLoc
            {
                const Int32 xmmIndex = slotXmm[static_cast<SizeType>(slot)];
                if (xmmIndex >= 0)
                {
                    return ValueLoc{LocKind::SlotReg, slot, xmmIndex, 0};
                }
                return ValueLoc{LocKind::SlotMem, slot, 0, 0};
            };
            auto MakeTempLoc = [](Int32 reg) -> ValueLoc
            { return ValueLoc{LocKind::Temp, 0, reg, 0}; };
            auto MakeConstLoc = [](Int32 index) -> ValueLoc
            { return ValueLoc{LocKind::ConstMem, 0, 0, index}; };
            auto LocMemory = [&](const ValueLoc& loc) -> X64Memory
            {
                if (loc.Kind == LocKind::SlotMem)
                {
                    return X64Memory::At(X64Register::R10, loc.Slot * 8);
                }
                return X64Memory::At(X64Register::R11, loc.ConstIndex * 8);
            };
            auto SlotMemory = [](Int32 slot) -> X64Memory
            { return X64Memory::At(X64Register::R10, slot * 8); };
            auto ConstantMemory = [](Int32 index) -> X64Memory
            { return X64Memory::At(X64Register::R11, index * 8); };

            auto emitMoveReg = [&](Int32 destination, Int32 source)
            {
                if (destination == source)
                {
                    return;
                }
                if (useAvx2)
                {
                    assembler.Vmovapd(XmmOf(destination), XmmOf(source));
                }
                else
                {
                    assembler.Movsd(XmmOf(destination), XmmOf(source));
                }
            };
            auto emitLoadReg = [&](Int32 destination, const ValueLoc& loc)
            {
                if (loc.Kind == LocKind::Temp || loc.Kind == LocKind::SlotReg)
                {
                    emitMoveReg(destination, loc.Reg);
                    return;
                }
                if (useAvx2)
                {
                    assembler.Vmovsd(XmmOf(destination), LocMemory(loc));
                }
                else
                {
                    assembler.Movsd(XmmOf(destination), LocMemory(loc));
                }
            };
            auto emitLoadConstant = [&](Int32 destination, Int32 constantIndex)
            {
                if (useAvx2)
                {
                    assembler.Vmovsd(XmmOf(destination), ConstantMemory(constantIndex));
                }
                else
                {
                    assembler.Movsd(XmmOf(destination), ConstantMemory(constantIndex));
                }
            };
            auto releaseLoc = [&](const ValueLoc& loc)
            {
                if (loc.Kind == LocKind::Temp)
                {
                    releaseTemp(loc.Reg);
                }
            };
            std::vector<ValueLoc> vstack;
            std::vector<ScriptJitBlock::FieldBinding> fieldBindings;
            std::vector<ScriptJitBlock::InlineBinding> inlines;
            Int32 captureCellCount = 0;
            auto materializeSlotRefs = [&](Int32 slot)
            {
                for (ValueLoc& loc : vstack)
                {
                    if ((loc.Kind == LocKind::SlotReg || loc.Kind == LocKind::SlotMem) &&
                        loc.Slot == slot)
                    {
                        const Int32 temp = acquireTemp();
                        if (encodeFailed)
                        {
                            return;
                        }
                        emitLoadReg(temp, loc);
                        loc = MakeTempLoc(temp);
                    }
                }
            };
            auto emitStoreSlotValue = [&](Int32 slot, const ValueLoc& value)
            {
                const bool sameSlotLoc =
                    (value.Kind == LocKind::SlotReg || value.Kind == LocKind::SlotMem) &&
                    value.Slot == slot;
                if (sameSlotLoc)
                {
                    return;
                }
                const Int32 slotReg = slotXmm[static_cast<SizeType>(slot)];
                const X64Memory slotMem = SlotMemory(slot);
                if (slotReg >= 0)
                {
                    if (value.Kind == LocKind::SlotReg || value.Kind == LocKind::Temp)
                    {
                        emitMoveReg(slotReg, value.Reg);
                    }
                    else if (useAvx2)
                    {
                        assembler.Vmovsd(XmmOf(slotReg), LocMemory(value));
                    }
                    else
                    {
                        assembler.Movsd(XmmOf(slotReg), LocMemory(value));
                    }
                    return;
                }
                if (value.Kind == LocKind::SlotReg || value.Kind == LocKind::Temp)
                {
                    if (useAvx2)
                    {
                        assembler.Vmovsd(slotMem, XmmOf(value.Reg));
                    }
                    else
                    {
                        assembler.Movsd(slotMem, XmmOf(value.Reg));
                    }
                    return;
                }
                const Int32 temp = acquireTemp();
                if (encodeFailed)
                {
                    return;
                }
                emitLoadReg(temp, value);
                if (useAvx2)
                {
                    assembler.Vmovsd(slotMem, XmmOf(temp));
                }
                else
                {
                    assembler.Movsd(slotMem, XmmOf(temp));
                }
                releaseTemp(temp);
            };

            auto emitArithmetic = [&](OpCode op, ValueLoc lhs, ValueLoc rhs) -> ValueLoc
            {
                Int32 lhsReg = 0;
                bool lhsOwnedTemp = false;
                if (lhs.Kind == LocKind::Temp || lhs.Kind == LocKind::SlotReg)
                {
                    lhsReg = lhs.Reg;
                    lhsOwnedTemp = (lhs.Kind == LocKind::Temp);
                }
                else
                {
                    lhsReg = acquireTemp();
                    if (encodeFailed)
                    {
                        return MakeTempLoc(0);
                    }
                    emitLoadReg(lhsReg, lhs);
                    lhsOwnedTemp = true;
                }
                Int32 dest = 0;
                bool transferredRhsTemp = false;
                if (lhsOwnedTemp)
                {
                    dest = lhsReg;
                }
                else if (useAvx2 && rhs.Kind == LocKind::Temp)
                {
                    dest = rhs.Reg;
                    transferredRhsTemp = true;
                }
                else
                {
                    dest = acquireTemp();
                    if (encodeFailed)
                    {
                        return MakeTempLoc(0);
                    }
                    if (!useAvx2)
                    {
                        emitMoveReg(dest, lhsReg);
                        lhsReg = dest;
                    }
                }
                const bool rhsIsMemory =
                    rhs.Kind == LocKind::SlotMem || rhs.Kind == LocKind::ConstMem;
                switch (op)
                {
                case OpCode::Add:
                    if (useAvx2)
                    {
                        if (rhsIsMemory)
                        {
                            assembler.Vaddsd(XmmOf(dest), XmmOf(lhsReg), LocMemory(rhs));
                        }
                        else
                        {
                            assembler.Vaddsd(XmmOf(dest), XmmOf(lhsReg), XmmOf(rhs.Reg));
                        }
                    }
                    else if (rhsIsMemory)
                    {
                        assembler.Addsd(XmmOf(dest), LocMemory(rhs));
                    }
                    else
                    {
                        assembler.Addsd(XmmOf(dest), XmmOf(rhs.Reg));
                    }
                    break;
                case OpCode::Sub:
                    if (useAvx2)
                    {
                        if (rhsIsMemory)
                        {
                            assembler.Vsubsd(XmmOf(dest), XmmOf(lhsReg), LocMemory(rhs));
                        }
                        else
                        {
                            assembler.Vsubsd(XmmOf(dest), XmmOf(lhsReg), XmmOf(rhs.Reg));
                        }
                    }
                    else if (rhsIsMemory)
                    {
                        assembler.Subsd(XmmOf(dest), LocMemory(rhs));
                    }
                    else
                    {
                        assembler.Subsd(XmmOf(dest), XmmOf(rhs.Reg));
                    }
                    break;
                case OpCode::Mul:
                    if (useAvx2)
                    {
                        if (rhsIsMemory)
                        {
                            assembler.Vmulsd(XmmOf(dest), XmmOf(lhsReg), LocMemory(rhs));
                        }
                        else
                        {
                            assembler.Vmulsd(XmmOf(dest), XmmOf(lhsReg), XmmOf(rhs.Reg));
                        }
                    }
                    else if (rhsIsMemory)
                    {
                        assembler.Mulsd(XmmOf(dest), LocMemory(rhs));
                    }
                    else
                    {
                        assembler.Mulsd(XmmOf(dest), XmmOf(rhs.Reg));
                    }
                    break;
                default:
                    if (useAvx2)
                    {
                        if (rhsIsMemory)
                        {
                            assembler.Vdivsd(XmmOf(dest), XmmOf(lhsReg), LocMemory(rhs));
                        }
                        else
                        {
                            assembler.Vdivsd(XmmOf(dest), XmmOf(lhsReg), XmmOf(rhs.Reg));
                        }
                    }
                    else if (rhsIsMemory)
                    {
                        assembler.Divsd(XmmOf(dest), LocMemory(rhs));
                    }
                    else
                    {
                        assembler.Divsd(XmmOf(dest), XmmOf(rhs.Reg));
                    }
                    break;
                }
                if (rhs.Kind == LocKind::Temp && !transferredRhsTemp)
                {
                    releaseTemp(rhs.Reg);
                }
                return MakeTempLoc(dest);
            };

            auto emitUnaryNeg = [&](ValueLoc value) -> ValueLoc
            {
                Int32 dest = 0;
                if (value.Kind == LocKind::Temp)
                {
                    dest = value.Reg;
                }
                else
                {
                    dest = acquireTemp();
                    if (encodeFailed)
                    {
                        return MakeTempLoc(0);
                    }
                    emitLoadReg(dest, value);
                }
                const X64Memory maskMemory = ConstantMemory(2);
                if (useAvx2)
                {
                    assembler.Vxorpd(XmmOf(dest), XmmOf(dest), maskMemory);
                }
                else
                {
                    assembler.Xorpd(XmmOf(dest), maskMemory);
                }
                return MakeTempLoc(dest);
            };

            auto emitConditionalJump = [&](UInt32 kind, ValueLoc lhs, ValueLoc rhs,
                                           bool jumpWhenTrue, SizeType targetLabel)
            {
                Int32 leftReg = 0;
                Int32 acquired = -1;
                if (lhs.Kind == LocKind::Temp || lhs.Kind == LocKind::SlotReg)
                {
                    leftReg = lhs.Reg;
                }
                else
                {
                    acquired = acquireTemp();
                    if (encodeFailed)
                    {
                        return;
                    }
                    leftReg = acquired;
                    emitLoadReg(acquired, lhs);
                }
                const bool rhsIsMemory =
                    rhs.Kind == LocKind::SlotMem || rhs.Kind == LocKind::ConstMem;
                if (useAvx2)
                {
                    if (rhsIsMemory)
                    {
                        assembler.Vucomisd(XmmOf(leftReg), LocMemory(rhs));
                    }
                    else
                    {
                        assembler.Vucomisd(XmmOf(leftReg), XmmOf(rhs.Reg));
                    }
                }
                else if (rhsIsMemory)
                {
                    assembler.Ucomisd(XmmOf(leftReg), LocMemory(rhs));
                }
                else
                {
                    assembler.Ucomisd(XmmOf(leftReg), XmmOf(rhs.Reg));
                }
                auto jumpTarget = [&](X64Condition condition)
                { assembler.JumpIf(condition, targetLabel); };
                auto jumpIf = [&](X64Condition condition, SizeType label)
                { assembler.JumpIf(condition, label); };
                switch (kind)
                {
                case 0:  // <
                    if (jumpWhenTrue)
                    {
                        const SizeType skip = assembler.CreateLabel();
                        jumpIf(X64Condition::Parity, skip);
                        jumpTarget(X64Condition::Below);
                        (void)assembler.BindLabel(skip);
                    }
                    else
                    {
                        jumpTarget(X64Condition::Parity);
                        jumpTarget(X64Condition::AboveOrEqual);
                    }
                    break;
                case 1:  // <=
                    if (jumpWhenTrue)
                    {
                        const SizeType skip = assembler.CreateLabel();
                        jumpIf(X64Condition::Parity, skip);
                        jumpTarget(X64Condition::BelowOrEqual);
                        (void)assembler.BindLabel(skip);
                    }
                    else
                    {
                        jumpTarget(X64Condition::Parity);
                        jumpTarget(X64Condition::Above);
                    }
                    break;
                case 2:  // >
                    if (jumpWhenTrue)
                    {
                        jumpTarget(X64Condition::Above);
                    }
                    else
                    {
                        jumpTarget(X64Condition::Parity);
                        jumpTarget(X64Condition::BelowOrEqual);
                    }
                    break;
                case 3:  // >=
                    if (jumpWhenTrue)
                    {
                        jumpTarget(X64Condition::AboveOrEqual);
                    }
                    else
                    {
                        jumpTarget(X64Condition::Below);
                    }
                    break;
                case 4:
                case 6:  // == / ===
                    if (jumpWhenTrue)
                    {
                        const SizeType skip = assembler.CreateLabel();
                        jumpIf(X64Condition::Parity, skip);
                        jumpTarget(X64Condition::Equal);
                        (void)assembler.BindLabel(skip);
                    }
                    else
                    {
                        jumpTarget(X64Condition::Parity);
                        jumpTarget(X64Condition::NotEqual);
                    }
                    break;
                default:  // != / !==
                    if (jumpWhenTrue)
                    {
                        jumpTarget(X64Condition::Parity);
                        jumpTarget(X64Condition::NotEqual);
                    }
                    else
                    {
                        const SizeType skip = assembler.CreateLabel();
                        jumpIf(X64Condition::NotEqual, skip);
                        jumpIf(X64Condition::Parity, skip);
                        assembler.Jump(targetLabel);
                        (void)assembler.BindLabel(skip);
                    }
                    break;
                }
                if (acquired >= 0)
                {
                    releaseTemp(acquired);
                }
            };

            auto emitCompareResult = [&](UInt32 kind, ValueLoc lhs, ValueLoc rhs) -> ValueLoc
            {
                const Int32 dest = acquireTemp();
                if (encodeFailed)
                {
                    return MakeTempLoc(0);
                }
                emitLoadConstant(dest, 0);
                const SizeType trueLabel = assembler.CreateLabel();
                const SizeType endLabel = assembler.CreateLabel();
                emitConditionalJump(kind, lhs, rhs, true, trueLabel);
                assembler.Jump(endLabel);
                (void)assembler.BindLabel(trueLabel);
                emitLoadConstant(dest, 1);
                (void)assembler.BindLabel(endLabel);
                return MakeTempLoc(dest);
            };

            auto emitBoolJump = [&](ValueLoc condition, bool jumpWhenTrue, SizeType targetLabel)
            {
                Int32 reg = 0;
                Int32 acquired = -1;
                if (condition.Kind == LocKind::Temp || condition.Kind == LocKind::SlotReg)
                {
                    reg = condition.Reg;
                }
                else
                {
                    acquired = acquireTemp();
                    if (encodeFailed)
                    {
                        return;
                    }
                    reg = acquired;
                    emitLoadReg(acquired, condition);
                }
                if (useAvx2)
                {
                    assembler.Vucomisd(XmmOf(reg), ConstantMemory(0));
                }
                else
                {
                    assembler.Ucomisd(XmmOf(reg), ConstantMemory(0));
                }
                assembler.JumpIf(jumpWhenTrue ? X64Condition::NotEqual
                                              : X64Condition::Equal,
                                 targetLabel);
                if (acquired >= 0)
                {
                    releaseTemp(acquired);
                }
            };

            auto compareKindOf = [](OpCode op) -> UInt32
            {
                switch (op)
                {
                case OpCode::Less: return 0;
                case OpCode::LessEqual: return 1;
                case OpCode::Greater: return 2;
                case OpCode::GreaterEqual: return 3;
                case OpCode::Equal: return 4;
                case OpCode::NotEqual: return 5;
                case OpCode::StrictEqual: return 6;
                default: return 7;
                }
            };
            auto isCompareOp = [](OpCode op) -> bool
            {
                switch (op)
                {
                case OpCode::Less:
                case OpCode::LessEqual:
                case OpCode::Greater:
                case OpCode::GreaterEqual:
                case OpCode::Equal:
                case OpCode::NotEqual:
                case OpCode::StrictEqual:
                case OpCode::StrictNotEqual:
                    return true;
                default:
                    return false;
                }
            };

            const X64Register argRegister = X64Abi::ArgumentRegister(0);

            // 整数取模：trunc(src) % divisor，余数留在 RDX 后转回双精度。
            // src 由入口守卫保证是非负整数（VM 侧 IntegerSlots 检查），
            // 因此无符号 DIV 与脚本 `%` 的结果一致；RBX 作为除数暂存（序言已保存）。
            auto emitIntegerModulo = [&](const ValueLoc& source, Int32 divisor) -> ValueLoc
            {
                Int32 srcReg = 0;
                bool acquiredSource = false;
                if (source.Kind == LocKind::Temp || source.Kind == LocKind::SlotReg)
                {
                    srcReg = source.Reg;
                }
                else
                {
                    srcReg = acquireTemp();
                    if (encodeFailed) { return MakeTempLoc(0); }
                    emitLoadReg(srcReg, source);
                    acquiredSource = true;
                }
                assembler.Cvttsd2si(X64Register::Rax, XmmOf(srcReg));
                // 2 的幂除数（含最常见的 2/4/8）用按位与代替 DIV：整数 DIV 的
                // 延迟在 20 个周期以上，而 `x % 2^k == x & (2^k - 1)` 对非负整数恒成立。
                if ((divisor & (divisor - 1)) == 0)
                {
                    assembler.AndImm(X64Register::Rax,
                                     static_cast<Int64>(divisor - 1));
                }
                else
                {
                    assembler.MovImm(X64Register::Rbx, static_cast<Int64>(divisor));
                    assembler.Xor(X64Register::Rdx, X64Register::Rdx);
                    assembler.Div(X64Register::Rbx);
                }
                const Int32 destination = acquireTemp();
                if (encodeFailed)
                {
                    if (acquiredSource) { releaseTemp(srcReg); }
                    return MakeTempLoc(0);
                }
                assembler.Cvtsi2sd(XmmOf(destination),
                                   (divisor & (divisor - 1)) == 0 ? X64Register::Rax
                                                                  : X64Register::Rdx);
                if (acquiredSource) { releaseTemp(srcReg); }
                return MakeTempLoc(destination);
            };

            std::vector<SizeType> ipLabels(regionLength);
            for (SizeType i = 0; i < regionLength; ++i)
            {
                ipLabels[i] = assembler.CreateLabel();
            }
            const SizeType epilogueLabel = assembler.CreateLabel();
            const SizeType yieldLabel = assembler.CreateLabel();
            const SizeType noLabel = static_cast<SizeType>(-1);
            SizeType headerLanderLabel = noLabel;
            std::vector<std::pair<Int64, SizeType>> exitStubs;
            auto exitStubLabel = [&](Int64 targetIp) -> SizeType
            {
                for (const std::pair<Int64, SizeType>& stub : exitStubs)
                {
                    if (stub.first == targetIp)
                    {
                        return stub.second;
                    }
                }
                const SizeType label = assembler.CreateLabel();
                exitStubs.emplace_back(targetIp, label);
                return label;
            };
            auto branchTargetLabel = [&](Int64 targetIp) -> SizeType
            {
                if (targetIp >= static_cast<Int64>(headerIp) &&
                    targetIp <= static_cast<Int64>(backEdgeIp))
                {
                    if (static_cast<SizeType>(targetIp) == headerIp)
                    {
                        if (headerLanderLabel == noLabel)
                        {
                            headerLanderLabel = assembler.CreateLabel();
                        }
                        return headerLanderLabel;
                    }
                    return ipLabels[static_cast<SizeType>(targetIp) - headerIp];
                }
                return exitStubLabel(targetIp);
            };

            // 序言：R10 = 槽数组，R11 = 常量池，R8 = 步数上限阈值，R9 = 已执行步数；
            // 已分配的槽寄存器从槽数组装载。RBX 在整数取模里作除数暂存，先保存。
            assembler.Push(X64Register::Rbx);
            assembler.Mov(X64Register::R10, X64Memory::At(argRegister, 0));
            assembler.Mov(X64Register::R11, X64Memory::At(argRegister, 8));
            assembler.Mov(X64Register::R8, X64Memory::At(argRegister, 32));
            assembler.Xor(X64Register::R9, X64Register::R9);
            for (Int32 slot : registerSlots)
            {
                const Int32 xmmIndex = slotXmm[static_cast<SizeType>(slot)];
                if (useAvx2)
                {
                    assembler.Vmovsd(XmmOf(xmmIndex), SlotMemory(slot));
                }
                else
                {
                    assembler.Movsd(XmmOf(xmmIndex), SlotMemory(slot));
                }
            }

            // 字段值装填：只在原生入口执行一次（回边目标是 headerLander，不经过这里），
            // 循环体内因此只剩寄存器加法，出口由写回屏障统一刷回对象内存。
            if (residentFields)
            {
                for (SizeType index = 0; index < fieldXmm.size(); ++index)
                {
                    if (fieldXmm[index] < 0) { continue; }
                    assembler.Mov(X64Register::Rax, X64Memory::At(argRegister, 40));
                    assembler.Mov(X64Register::Rax,
                                  X64Memory::At(X64Register::Rax, index * 8));
                    assembler.Movsd(XmmOf(fieldXmm[index]),
                                    X64Memory::At(X64Register::Rax, ValuePayloadOffset));
                }
            }
            SizeType i = 0;
            while (i < regionLength)
            {
                const SizeType ip = headerIp + i;
                const Instruction& in = chunk.Code[ip];
                (void)assembler.BindLabel(ipLabels[i]);
                if (vstack.size() != states[i].size())
                {
                    return nullptr;
                }

                // ---- 融合：比较 + JumpIfFalse 直接条件分支，不物化布尔值 ----
                if (i + 1 < regionLength &&
                    chunk.Code[headerIp + i + 1].Op == OpCode::JumpIfFalse &&
                    (in.Op == OpCode::CompareLocalConst || isCompareOp(in.Op)))
                {
                    (void)assembler.BindLabel(ipLabels[i + 1]);
                    if (!uniformSteps)
                    {
                        assembler.AddImm(X64Register::R9, 2);
                    }
                    const Instruction& branch = chunk.Code[headerIp + i + 1];
                    if (branch.A < 0 ||
                        static_cast<SizeType>(branch.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const SizeType targetLabel =
                        branchTargetLabel(static_cast<Int64>(branch.A));
                    if (in.Op == OpCode::CompareLocalConst)
                    {
                        const UInt32 packed = static_cast<UInt32>(in.B);
                        const Int32 constantIndex =
                            mapChunkConstant(static_cast<Int32>(packed >> 4));
                        if (constantIndex < 0)
                        {
                            return nullptr;
                        }
                        emitConditionalJump(packed & 0xFu, MakeSlotLoc(in.A),
                                            MakeConstLoc(constantIndex), false, targetLabel);
                    }
                    else
                    {
                        if (vstack.size() < 2)
                        {
                            return nullptr;
                        }
                        const ValueLoc rhs = vstack.back();
                        vstack.pop_back();
                        const ValueLoc lhs = vstack.back();
                        vstack.pop_back();
                        emitConditionalJump(compareKindOf(in.Op), lhs, rhs, false,
                                            targetLabel);
                        releaseLoc(lhs);
                        releaseLoc(rhs);
                    }
                    if (encodeFailed || assembler.Failed())
                    {
                        return nullptr;
                    }
                    if (!vstack.empty())
                    {
                        return nullptr;
                    }
                    i += 2;
                    continue;
                }

                // 直线体循环把步数记账合并到回边（每轮一次加法），否则逐指令记账。
                if (!uniformSteps)
                {
                    assembler.AddImm(X64Register::R9, 1);
                }
                switch (in.Op)
                {
                case OpCode::Constant:
                {
                    const Int32 index = mapChunkConstant(in.A);
                    if (index < 0)
                    {
                        return nullptr;
                    }
                    vstack.push_back(MakeConstLoc(index));
                    break;
                }
                case OpCode::True:
                    vstack.push_back(MakeConstLoc(1));
                    break;
                case OpCode::False:
                    vstack.push_back(MakeConstLoc(0));
                    break;
                case OpCode::GetLocal:
                {
                    const Int32 binding = arraySlotIndex(false, in.A);
                    if (binding >= 0)
                    {
                        vstack.push_back(ValueLoc{LocKind::ArrayRef, binding, 0, 0});
                        break;
                    }
                    vstack.push_back(MakeSlotLoc(in.A));
                    break;
                }
                case OpCode::GetGlobal:
                {
                    const Int32 binding = arraySlotIndex(true, in.A);
                    if (binding >= 0)
                    {
                        vstack.push_back(ValueLoc{LocKind::ArrayRef, binding, 0, 0});
                        break;
                    }
                    vstack.push_back(MakeSlotLoc(localSlotBase + in.A));
                    break;
                }
                case OpCode::Dup:
                {
                    if (vstack.empty())
                    {
                        return nullptr;
                    }
                    const ValueLoc top = vstack.back();
                    if (top.Kind == LocKind::ConstMem || top.Kind == LocKind::ArrayRef)
                    {
                        vstack.push_back(top);
                    }
                    else
                    {
                        const Int32 temp = acquireTemp();
                        if (encodeFailed)
                        {
                            return nullptr;
                        }
                        emitLoadReg(temp, top);
                        vstack.push_back(MakeTempLoc(temp));
                    }
                    break;
                }
                case OpCode::Pop:
                {
                    if (vstack.empty())
                    {
                        return nullptr;
                    }
                    const ValueLoc top = vstack.back();
                    vstack.pop_back();
                    releaseLoc(top);
                    break;
                }
                case OpCode::SetLocal:
                case OpCode::SetLocalDiscard:
                case OpCode::SetGlobal:
                case OpCode::SetGlobalDiscard:
                {
                    const bool discard = in.Op == OpCode::SetLocalDiscard ||
                                         in.Op == OpCode::SetGlobalDiscard;
                    const bool global = in.Op == OpCode::SetGlobal ||
                                        in.Op == OpCode::SetGlobalDiscard;
                    const Int32 targetSlot = global ? localSlotBase + in.A : in.A;
                    if (targetSlot < 0 || targetSlot >= totalSlots || vstack.empty())
                    {
                        return nullptr;
                    }
                    const ValueLoc value = vstack.back();
                    const bool sameSlotRef =
                        (value.Kind == LocKind::SlotReg || value.Kind == LocKind::SlotMem) &&
                        value.Slot == targetSlot;
                    if (discard)
                    {
                        vstack.pop_back();
                    }
                    if (!sameSlotRef)
                    {
                        materializeSlotRefs(targetSlot);
                        if (encodeFailed)
                        {
                            return nullptr;
                        }
                        emitStoreSlotValue(targetSlot, value);
                    }
                    if (discard)
                    {
                        releaseLoc(value);
                    }
                    break;
                }
                case OpCode::IncLocal:
                {
                    if (in.A < 0 || in.A >= localSlotBase)
                    {
                        return nullptr;
                    }
                    const Int32 deltaIndex = internConstant(static_cast<Float64>(in.B));
                    materializeSlotRefs(in.A);
                    if (encodeFailed)
                    {
                        return nullptr;
                    }
                    const Int32 slotReg = slotXmm[static_cast<SizeType>(in.A)];
                    if (slotReg >= 0)
                    {
                        if (useAvx2)
                        {
                            assembler.Vaddsd(XmmOf(slotReg), XmmOf(slotReg),
                                             ConstantMemory(deltaIndex));
                        }
                        else
                        {
                            assembler.Addsd(XmmOf(slotReg), ConstantMemory(deltaIndex));
                        }
                    }
                    else
                    {
                        const Int32 temp = acquireTemp();
                        if (encodeFailed)
                        {
                            return nullptr;
                        }
                        if (useAvx2)
                        {
                            assembler.Vmovsd(XmmOf(temp), SlotMemory(in.A));
                        }
                        else
                        {
                            assembler.Movsd(XmmOf(temp), SlotMemory(in.A));
                        }
                        if (useAvx2)
                        {
                            assembler.Vaddsd(XmmOf(temp), XmmOf(temp),
                                             ConstantMemory(deltaIndex));
                        }
                        else
                        {
                            assembler.Addsd(XmmOf(temp), ConstantMemory(deltaIndex));
                        }
                        if (useAvx2)
                        {
                            assembler.Vmovsd(SlotMemory(in.A), XmmOf(temp));
                        }
                        else
                        {
                            assembler.Movsd(SlotMemory(in.A), XmmOf(temp));
                        }
                        releaseTemp(temp);
                    }
                    break;
                }
                case OpCode::AddLocalLocal:
                case OpCode::SubLocalLocal:
                case OpCode::MulLocalLocal:
                {
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    const Int32 lhsSlot = static_cast<Int32>((packed >> 16) & 0xFFFFu);
                    const Int32 rhsSlot = static_cast<Int32>(packed & 0xFFFFu);
                    if (in.A < 0 || in.A >= localSlotBase || lhsSlot >= localSlotBase ||
                        rhsSlot >= localSlotBase)
                    {
                        return nullptr;
                    }
                    materializeSlotRefs(in.A);
                    if (encodeFailed)
                    {
                        return nullptr;
                    }
                    const OpCode arith = in.Op == OpCode::AddLocalLocal ? OpCode::Add
                                       : in.Op == OpCode::SubLocalLocal ? OpCode::Sub
                                                                        : OpCode::Mul;
                    const ValueLoc result =
                        emitArithmetic(arith, MakeSlotLoc(lhsSlot), MakeSlotLoc(rhsSlot));
                    emitStoreSlotValue(in.A, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::CompareLocalConst:
                {
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    const Int32 constantIndex =
                        mapChunkConstant(static_cast<Int32>(packed >> 4));
                    if (constantIndex < 0)
                    {
                        return nullptr;
                    }
                    vstack.push_back(emitCompareResult(packed & 0xFu, MakeSlotLoc(in.A),
                                                        MakeConstLoc(constantIndex)));
                    break;
                }
                case OpCode::Add:
                case OpCode::Sub:
                case OpCode::Mul:
                case OpCode::Div:
                {
                    if (vstack.size() < 2)
                    {
                        return nullptr;
                    }
                    const ValueLoc rhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc lhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc result = emitArithmetic(in.Op, lhs, rhs);
                    vstack.push_back(result);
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
                    if (vstack.size() < 2)
                    {
                        return nullptr;
                    }
                    const ValueLoc rhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc lhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc result =
                        emitCompareResult(compareKindOf(in.Op), lhs, rhs);
                    releaseLoc(lhs);
                    releaseLoc(rhs);
                    vstack.push_back(result);
                    break;
                }
                case OpCode::Neg:
                {
                    if (vstack.empty())
                    {
                        return nullptr;
                    }
                    const ValueLoc value = vstack.back();
                    vstack.pop_back();
                    vstack.push_back(emitUnaryNeg(value));
                    break;
                }
                case OpCode::Jump:
                {
                    if (!vstack.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    if (uniformSteps && in.A == static_cast<Int32>(headerIp))
                    {
                        assembler.AddImm(X64Register::R9,
                                         static_cast<Int64>(regionLength));
                    }
                    assembler.Jump(branchTargetLabel(static_cast<Int64>(in.A)));
                    break;
                }
                case OpCode::AddLocalConst:
                {
                    if (in.A < 0 || in.A >= localSlotBase) { return nullptr; }
                    const Int32 constantIndex = mapChunkConstant(in.B);
                    if (constantIndex < 0) { return nullptr; }
                    materializeSlotRefs(in.A);
                    if (encodeFailed) { return nullptr; }
                    const ValueLoc result =
                        emitArithmetic(OpCode::Add, MakeSlotLoc(in.A),
                                       MakeConstLoc(constantIndex));
                    emitStoreSlotValue(in.A, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::AddGlobalLocal:
                {
                    const Int32 targetSlot = localSlotBase + in.A;
                    if (in.A < 0 || in.B < 0 || in.B >= localSlotBase ||
                        targetSlot >= totalSlots)
                    {
                        return nullptr;
                    }
                    materializeSlotRefs(targetSlot);
                    if (encodeFailed) { return nullptr; }
                    const ValueLoc result =
                        emitArithmetic(OpCode::Add, MakeSlotLoc(targetSlot),
                                       MakeSlotLoc(in.B));
                    emitStoreSlotValue(targetSlot, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::AddGlobalGlobal:
                {
                    const Int32 targetSlot = localSlotBase + in.A;
                    const Int32 rhsSlot = localSlotBase + in.B;
                    if (in.A < 0 || in.B < 0 || targetSlot >= totalSlots ||
                        rhsSlot >= totalSlots)
                    {
                        return nullptr;
                    }
                    materializeSlotRefs(targetSlot);
                    if (encodeFailed) { return nullptr; }
                    const ValueLoc result =
                        emitArithmetic(OpCode::Add, MakeSlotLoc(targetSlot),
                                       MakeSlotLoc(rhsSlot));
                    emitStoreSlotValue(targetSlot, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::AddGlobalConst:
                {
                    const Int32 targetSlot = localSlotBase + in.A;
                    if (in.A < 0 || targetSlot >= totalSlots) { return nullptr; }
                    const Int32 constantIndex = mapChunkConstant(in.B);
                    if (constantIndex < 0) { return nullptr; }
                    materializeSlotRefs(targetSlot);
                    if (encodeFailed) { return nullptr; }
                    const ValueLoc result =
                        emitArithmetic(OpCode::Add, MakeSlotLoc(targetSlot),
                                       MakeConstLoc(constantIndex));
                    emitStoreSlotValue(targetSlot, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::JumpIfLocalCompareFalse:
                case OpCode::JumpIfGlobalCompareFalse:
                {
                    if (!vstack.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const Int32 slot = in.Op == OpCode::JumpIfLocalCompareFalse
                                           ? in.B : localSlotBase + in.B;
                    if (slot < 0 || slot >= totalSlots) { return nullptr; }
                    const UInt32 packed = static_cast<UInt32>(in.C);
                    const Int32 constantIndex =
                        mapChunkConstant(static_cast<Int32>(packed >> 4));
                    if (constantIndex < 0) { return nullptr; }
                    emitConditionalJump(packed & 0xFu, MakeSlotLoc(slot),
                                        MakeConstLoc(constantIndex), false,
                                        branchTargetLabel(static_cast<Int64>(in.A)));
                    break;
                }
                case OpCode::JumpIfCompareFalse:
                {
                    if (vstack.size() < 2 || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const OpCode compare = static_cast<OpCode>(in.B);
                    const ValueLoc rhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc lhs = vstack.back();
                    vstack.pop_back();
                    emitConditionalJump(compareKindOf(compare), lhs, rhs, false,
                                        branchTargetLabel(static_cast<Int64>(in.A)));
                    releaseLoc(lhs);
                    releaseLoc(rhs);
                    break;
                }
                case OpCode::IncLocalJump:
                {
                    if (!vstack.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size() ||
                        in.B < 0 || in.B >= localSlotBase)
                    {
                        return nullptr;
                    }
                    const Int32 deltaIndex = internConstant(static_cast<Float64>(in.C));
                    materializeSlotRefs(in.B);
                    if (encodeFailed) { return nullptr; }
                    const Int32 slotReg = slotXmm[static_cast<SizeType>(in.B)];
                    if (slotReg >= 0)
                    {
                        if (useAvx2)
                        {
                            assembler.Vaddsd(XmmOf(slotReg), XmmOf(slotReg),
                                             ConstantMemory(deltaIndex));
                        }
                        else
                        {
                            assembler.Addsd(XmmOf(slotReg), ConstantMemory(deltaIndex));
                        }
                    }
                    else
                    {
                        const Int32 temp = acquireTemp();
                        if (encodeFailed) { return nullptr; }
                        if (useAvx2)
                        {
                            assembler.Vmovsd(XmmOf(temp), SlotMemory(in.B));
                            assembler.Vaddsd(XmmOf(temp), XmmOf(temp),
                                             ConstantMemory(deltaIndex));
                            assembler.Vmovsd(SlotMemory(in.B), XmmOf(temp));
                        }
                        else
                        {
                            assembler.Movsd(XmmOf(temp), SlotMemory(in.B));
                            assembler.Addsd(XmmOf(temp), ConstantMemory(deltaIndex));
                            assembler.Movsd(SlotMemory(in.B), XmmOf(temp));
                        }
                        releaseTemp(temp);
                    }
                    if (uniformSteps && in.A == static_cast<Int32>(headerIp))
                    {
                        assembler.AddImm(X64Register::R9,
                                         static_cast<Int64>(regionLength));
                    }
                    assembler.Jump(branchTargetLabel(static_cast<Int64>(in.A)));
                    break;
                }
                case OpCode::JumpIfFalse:
                {
                    if (vstack.size() != 1 || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const ValueLoc condition = vstack.back();
                    vstack.pop_back();
                    emitBoolJump(condition, false,
                                 branchTargetLabel(static_cast<Int64>(in.A)));
                    releaseLoc(condition);
                    break;
                }
                case OpCode::CalcLocalConst:
                {
                    if (in.A < 0 || in.A >= localSlotBase) { return nullptr; }
                    const Int32 constantIndex = mapChunkConstant(in.B);
                    if (constantIndex < 0) { return nullptr; }
                    const OpCode arithmetic = static_cast<OpCode>(in.C);
                    if (arithmetic != OpCode::Add && arithmetic != OpCode::Sub &&
                        arithmetic != OpCode::Mul && arithmetic != OpCode::Div)
                    {
                        return nullptr;
                    }
                    const ValueLoc result =
                        emitArithmetic(arithmetic, MakeSlotLoc(in.A),
                                       MakeConstLoc(constantIndex));
                    vstack.push_back(result);
                    break;
                }
                case OpCode::Dup2:
                {
                    if (vstack.size() < 2) { return nullptr; }
                    const ValueLoc first = vstack[vstack.size() - 2];
                    const ValueLoc second = vstack[vstack.size() - 1];
                    auto duplicate = [&](const ValueLoc& loc) -> bool
                    {
                        if (loc.Kind == LocKind::ConstMem || loc.Kind == LocKind::ArrayRef)
                        {
                            vstack.push_back(loc);
                            return true;
                        }
                        const Int32 temp = acquireTemp();
                        if (encodeFailed) { return false; }
                        emitLoadReg(temp, loc);
                        vstack.push_back(MakeTempLoc(temp));
                        return true;
                    };
                    if (!duplicate(first) || !duplicate(second)) { return nullptr; }
                    break;
                }
                case OpCode::CalcLocalLocal:
                {
                    if (in.A < 0 || in.A >= localSlotBase || in.B < 0 ||
                        in.B >= localSlotBase)
                    {
                        return nullptr;
                    }
                    const OpCode arithmetic = static_cast<OpCode>(in.C);
                    if (arithmetic != OpCode::Add && arithmetic != OpCode::Sub &&
                        arithmetic != OpCode::Mul && arithmetic != OpCode::Div)
                    {
                        return nullptr;
                    }
                    const ValueLoc result =
                        emitArithmetic(arithmetic, MakeSlotLoc(in.A), MakeSlotLoc(in.B));
                    vstack.push_back(result);
                    break;
                }
                case OpCode::LocalBinaryStore:
                case OpCode::GlobalBinaryStore:
                {
                    if (vstack.size() < 2)
                    {
                        return nullptr;
                    }
                    const OpCode arithmetic = static_cast<OpCode>(in.B);
                    if (arithmetic != OpCode::Add && arithmetic != OpCode::Sub &&
                        arithmetic != OpCode::Mul && arithmetic != OpCode::Div)
                    {
                        return nullptr;
                    }
                    const bool global = in.Op == OpCode::GlobalBinaryStore;
                    const Int32 targetSlot = global ? localSlotBase + in.A : in.A;
                    if (in.A < 0 || targetSlot < 0 || targetSlot >= totalSlots ||
                        (!global && in.A >= localSlotBase))
                    {
                        return nullptr;
                    }
                    const ValueLoc rhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc lhs = vstack.back();
                    vstack.pop_back();
                    const ValueLoc result = emitArithmetic(arithmetic, lhs, rhs);
                    materializeSlotRefs(targetSlot);
                    if (encodeFailed) { return nullptr; }
                    emitStoreSlotValue(targetSlot, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::AddLocalConstJump:
                case OpCode::AddGlobalConstJump:
                {
                    if (!vstack.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) > chunk.Code.size())
                    {
                        return nullptr;
                    }
                    const bool global = in.Op == OpCode::AddGlobalConstJump;
                    const Int32 targetSlot = global ? localSlotBase + in.B : in.B;
                    if (in.B < 0 || targetSlot < 0 || targetSlot >= totalSlots ||
                        (!global && in.B >= localSlotBase))
                    {
                        return nullptr;
                    }
                    const Int32 constantIndex = mapChunkConstant(in.C);
                    if (constantIndex < 0) { return nullptr; }
                    materializeSlotRefs(targetSlot);
                    if (encodeFailed) { return nullptr; }
                    const ValueLoc result =
                        emitArithmetic(OpCode::Add, MakeSlotLoc(targetSlot),
                                       MakeConstLoc(constantIndex));
                    emitStoreSlotValue(targetSlot, result);
                    releaseLoc(result);
                    if (uniformSteps && in.A == static_cast<Int32>(headerIp))
                    {
                        assembler.AddImm(X64Register::R9,
                                         static_cast<Int64>(regionLength));
                    }
                    assembler.Jump(branchTargetLabel(static_cast<Int64>(in.A)));
                    break;
                }
                case OpCode::ModLocalToLocal:
                {
                    if (in.A < 0 || in.B < 0 || in.A >= localSlotBase ||
                        in.B >= localSlotBase)
                    {
                        return nullptr;
                    }
                    const Int32 divisor = integralDivisor(in.C);
                    if (divisor <= 0) { return nullptr; }
                    materializeSlotRefs(in.A);
                    if (encodeFailed) { return nullptr; }
                    const ValueLoc result = emitIntegerModulo(MakeSlotLoc(in.B), divisor);
                    if (encodeFailed) { return nullptr; }
                    emitStoreSlotValue(in.A, result);
                    releaseLoc(result);
                    break;
                }
                case OpCode::ModLocalConst:
                {
                    if (in.A < 0 || in.A >= localSlotBase) { return nullptr; }
                    const Int32 divisor = integralDivisor(in.B);
                    if (divisor <= 0) { return nullptr; }
                    // 融合：ModLocalConst + Dup2 + IndexUpdateAdd（a[i % c] += k）。
                    // 下标在寄存器里以整数形式直接传给元素写回，省掉一次
                    // CVTTSD2SI + CVTSI2SD 往返（数组下标模式的主导延迟）。
                    if (i + 2 < regionLength && vstack.size() == 1 &&
                        vstack[0].Kind == LocKind::ArrayRef &&
                        chunk.Code[headerIp + i + 1].Op == OpCode::Dup2 &&
                        chunk.Code[headerIp + i + 2].Op == OpCode::IndexUpdateAdd &&
                        !jumpTargets[i + 1] && !jumpTargets[i + 2])
                    {
                        const Instruction& update = chunk.Code[headerIp + i + 2];
                        const Int32 constantIndex = mapChunkConstant(update.A);
                        if (constantIndex < 0) { return nullptr; }
                        const Int32 binding = vstack[0].Slot;
                        vstack.clear();
                        (void)assembler.BindLabel(ipLabels[i + 1]);
                        (void)assembler.BindLabel(ipLabels[i + 2]);
                        if (!uniformSteps)
                        {
                            assembler.AddImm(X64Register::R9, 2);
                        }
                        const Int32 indexTemp = acquireTemp();
                        const Int32 valueTemp = acquireTemp();
                        if (encodeFailed) { return nullptr; }
                        emitLoadReg(indexTemp, MakeSlotLoc(in.A));
                        assembler.Cvttsd2si(X64Register::Rdx, XmmOf(indexTemp));
                        if ((divisor & (divisor - 1)) == 0)
                        {
                            assembler.AndImm(X64Register::Rdx,
                                             static_cast<Int64>(divisor - 1));
                        }
                        else
                        {
                            assembler.MovImm(X64Register::Rbx,
                                             static_cast<Int64>(divisor));
                            assembler.Mov(X64Register::Rax, X64Register::Rdx);
                            assembler.Xor(X64Register::Rdx, X64Register::Rdx);
                            assembler.Div(X64Register::Rbx);
                        }
                        assembler.Shift(X64Shift::ShiftLeft, X64Register::Rdx, 4);
                        assembler.Mov(X64Register::Rax, X64Memory::At(argRegister, 48));
                        assembler.Mov(X64Register::Rax,
                                      X64Memory::At(X64Register::Rax, binding * 8));
                        assembler.Movsd(
                            XmmOf(valueTemp),
                            X64Memory::Indexed(X64Register::Rax, X64Register::Rdx, 1,
                                               ValuePayloadOffset));
                        assembler.Addsd(XmmOf(valueTemp), ConstantMemory(constantIndex));
                        assembler.Movsd(
                            X64Memory::Indexed(X64Register::Rax, X64Register::Rdx, 1,
                                               ValuePayloadOffset),
                            XmmOf(valueTemp));
                        releaseTemp(indexTemp);
                        releaseTemp(valueTemp);
                        i += 3;
                        continue;
                    }
                    const ValueLoc result = emitIntegerModulo(MakeSlotLoc(in.A), divisor);
                    if (encodeFailed) { return nullptr; }
                    vstack.push_back(result);
                    break;
                }
                case OpCode::SwitchJump:
                {
                    if (!vstack.empty() || in.A < 0 ||
                        static_cast<SizeType>(in.A) >= chunk.SwitchTables.size())
                    {
                        return nullptr;
                    }
                    const ScriptSwitchTable& table =
                        chunk.SwitchTables[static_cast<SizeType>(in.A)];
                    const Int32 subjectSlot = static_cast<Int32>(table.SubjectSlot);
                    if (subjectSlot < 0 || subjectSlot >= localSlotBase) { return nullptr; }
                    const Int32 subjectTemp = acquireTemp();
                    if (encodeFailed) { return nullptr; }
                    emitLoadReg(subjectTemp, MakeSlotLoc(subjectSlot));
                    // 整数安全槽上的 switch：入口守卫已保证是「非负整数」，
                    // 把被比较值一次转成整数后每个 case 只需 cmp + jcc
                    // （省掉每个 case 的 ucomisd + 两条跳转，分支预测压力也减半）。
                    bool integerChain = std::find(integerLocals.begin(), integerLocals.end(),
                                                  subjectSlot) != integerLocals.end();
                    Int64 keyValues[32];
                    if (integerChain && table.Keys.size() <= 32)
                    {
                        for (SizeType index = 0; index < table.Keys.size(); ++index)
                        {
                            const Float64 key = table.Keys[index].AsNumber();
                            if (!(key >= 0.0) || key > 2147483647.0 || key != std::floor(key))
                            {
                                integerChain = false;
                                break;
                            }
                            keyValues[index] = static_cast<Int64>(key);
                        }
                    }
                    else
                    {
                        integerChain = false;
                    }
                    if (integerChain)
                    {
                        assembler.Cvttsd2si(X64Register::Rax, XmmOf(subjectTemp));
                        for (SizeType index = 0; index < table.Keys.size(); ++index)
                        {
                            const Int32 target = table.Targets[index];
                            if (target < 0 || static_cast<SizeType>(target) > chunk.Code.size())
                            {
                                releaseTemp(subjectTemp);
                                return nullptr;
                            }
                            assembler.CmpImm(X64Register::Rax, keyValues[index]);
                            assembler.JumpIf(X64Condition::Equal,
                                             branchTargetLabel(static_cast<Int64>(target)));
                        }
                        assembler.Jump(
                            branchTargetLabel(static_cast<Int64>(table.DefaultTarget)));
                        releaseTemp(subjectTemp);
                        break;
                    }
                    for (SizeType index = 0; index < table.Keys.size(); ++index)
                    {
                        const Int32 target = table.Targets[index];
                        if (target < 0 || static_cast<SizeType>(target) > chunk.Code.size())
                        {
                            releaseTemp(subjectTemp);
                            return nullptr;
                        }
                        const Int32 keyConstant =
                            internConstant(table.Keys[index].AsNumber());
                        emitConditionalJump(4, MakeTempLoc(subjectTemp),
                                            MakeConstLoc(keyConstant), true,
                                            branchTargetLabel(static_cast<Int64>(target)));
                    }
                    assembler.Jump(
                        branchTargetLabel(static_cast<Int64>(table.DefaultTarget)));
                    releaseTemp(subjectTemp);
                    break;
                }
                case OpCode::AddFieldGlobalConst:
                {
                    if (!vstack.empty() || in.A < 0 || in.C < 0) { return nullptr; }
                    const Int32 constantIndex = mapChunkConstant(in.C);
                    if (constantIndex < 0) { return nullptr; }
                    const Int32 bindingIndex = static_cast<Int32>(fieldBindings.size());
                    ScriptJitBlock::FieldBinding binding;
                    binding.GlobalSlot = in.A;
                    binding.KeyId = static_cast<UInt32>(in.B);
                    binding.Constant = constantIndex;
                    fieldBindings.push_back(binding);
                    if (residentFields && bindingIndex >= 0 &&
                        bindingIndex < static_cast<Int32>(fieldXmm.size()) &&
                        fieldXmm[static_cast<SizeType>(bindingIndex)] >= 0)
                    {
                        // 字段值常驻 XMM：循环内只剩一条加法，出口统一写回。
                        assembler.Addsd(XmmOf(fieldXmm[static_cast<SizeType>(bindingIndex)]),
                                        ConstantMemory(constantIndex));
                        break;
                    }
                    const Int32 temp = acquireTemp();
                    if (encodeFailed) { return nullptr; }
                    // RAX = FieldValues[绑定下标]；字段载荷在 ScriptValue 偏移 8，
                    // 类型字节不动（入口已守卫为 Number），因此只读写 8 字节。
                    assembler.Mov(X64Register::Rax, X64Memory::At(argRegister, 40));
                    assembler.Mov(X64Register::Rax,
                                  X64Memory::At(X64Register::Rax, bindingIndex * 8));
                    assembler.Movsd(XmmOf(temp), X64Memory::At(X64Register::Rax, 8));
                    assembler.Addsd(XmmOf(temp), ConstantMemory(constantIndex));
                    assembler.Movsd(X64Memory::At(X64Register::Rax, 8), XmmOf(temp));
                    releaseTemp(temp);
                    break;
                }
                case OpCode::IndexUpdateAdd:
                {
                    if (vstack.size() < 4 || in.A < 0) { return nullptr; }
                    const ValueLoc target1 = vstack[vstack.size() - 4];
                    const ValueLoc index1 = vstack[vstack.size() - 3];
                    const ValueLoc target2 = vstack[vstack.size() - 2];
                    const ValueLoc index2 = vstack[vstack.size() - 1];
                    vstack.resize(vstack.size() - 4);
                    releaseLoc(index1);
                    releaseLoc(index2);
                    if (target1.Kind != LocKind::ArrayRef || target2.Kind != LocKind::ArrayRef ||
                        target1.Slot != target2.Slot || index1.Kind == LocKind::ArrayRef)
                    {
                        return nullptr;
                    }
                    const Int32 constantIndex = mapChunkConstant(in.A);
                    if (constantIndex < 0) { return nullptr; }
                    Int32 indexReg = 0;
                    bool acquiredIndex = false;
                    if (index1.Kind == LocKind::Temp || index1.Kind == LocKind::SlotReg)
                    {
                        indexReg = index1.Reg;
                    }
                    else
                    {
                        indexReg = acquireTemp();
                        if (encodeFailed) { return nullptr; }
                        emitLoadReg(indexReg, index1);
                        acquiredIndex = true;
                    }
                    const Int32 valueTemp = acquireTemp();
                    if (encodeFailed)
                    {
                        if (acquiredIndex) { releaseTemp(indexReg); }
                        return nullptr;
                    }
                    // 索引已由 ModLocalConst 算成 [0, 除数) 的整数，数组长度与前「除数」
                    // 个元素的类型由入口守卫保证，因此这里不做边界与类型检查。
                    assembler.Cvttsd2si(X64Register::Rdx, XmmOf(indexReg));
                    assembler.Shift(X64Shift::ShiftLeft, X64Register::Rdx, 4);
                    assembler.Mov(X64Register::Rax, X64Memory::At(argRegister, 48));
                    assembler.Mov(X64Register::Rax,
                                  X64Memory::At(X64Register::Rax, target1.Slot * 8));
                    assembler.Movsd(
                        XmmOf(valueTemp),
                        X64Memory::Indexed(X64Register::Rax, X64Register::Rdx, 1,
                                           ValuePayloadOffset));
                    assembler.Addsd(XmmOf(valueTemp), ConstantMemory(constantIndex));
                    assembler.Movsd(
                        X64Memory::Indexed(X64Register::Rax, X64Register::Rdx, 1,
                                           ValuePayloadOffset),
                        XmmOf(valueTemp));
                    releaseTemp(valueTemp);
                    if (acquiredIndex) { releaseTemp(indexReg); }
                    break;
                }
                case OpCode::CallGlobalZero:
                {
                    if (!vstack.empty() || in.A < 0 || in.B < 0) { return nullptr; }
                    const ScriptChunk* calleeBody = nullptr;
                    for (SizeType index = 0; index < inlineTargetCount; ++index)
                    {
                        if (inlineTargets[index].CalleeGlobal == in.A &&
                            inlineTargets[index].Body != nullptr)
                        {
                            calleeBody = inlineTargets[index].Body;
                            break;
                        }
                    }
                    if (calleeBody == nullptr || !InlineBodySupported(*calleeBody))
                    {
                        return nullptr;
                    }
                    const ScriptChunk& callee = *calleeBody;
                    const Int32 captureBase = captureCellCount;
                    ScriptJitBlock::InlineBinding binding;
                    binding.CalleeGlobal = in.A;
                    binding.DestinationGlobal = in.B;
                    binding.CaptureBase = captureBase;
                    binding.CaptureCount = static_cast<Int32>(callee.CaptureCount);
                    binding.BodyLength = static_cast<Int32>(callee.Code.size());
                    binding.Source = &callee;
                    binding.Body.reserve(callee.Code.size());
                    for (SizeType index = 0; index < callee.Code.size(); ++index)
                    {
                        binding.Body.push_back(callee.Code[index]);
                    }
                    auto mapCalleeConstant = [&](Int32 index) -> Int32
                    {
                        if (index < 0 ||
                            static_cast<SizeType>(index) >= callee.Constants.Count())
                        {
                            return -1;
                        }
                        const ScriptValue& value = callee.Constants[static_cast<SizeType>(index)];
                        if (value.Type() != ScriptType::Number) { return -1; }
                        const Float64 number = value.AsNumber();
                        UInt64 bits = 0;
                        std::memcpy(&bits, &number, sizeof(bits));
                        bool recorded = false;
                        for (const std::pair<Int32, UInt64>& item : binding.ConstantLiterals)
                        {
                            if (item.first == index) { recorded = true; break; }
                        }
                        if (!recorded) { binding.ConstantLiterals.emplace_back(index, bits); }
                        return internConstant(number);
                    };
                    // 内联体：逐条按其虚拟栈发射（捕获单元通过调用帧的地址表间接访问）。
                    for (SizeType index = 0; index + 1 < callee.Code.size(); ++index)
                    {
                        const Instruction& inner = callee.Code[index];
                        switch (inner.Op)
                        {
                        case OpCode::Constant:
                        {
                            const Int32 constantIndex = mapCalleeConstant(inner.A);
                            if (constantIndex < 0) { return nullptr; }
                            const Int32 temp = acquireTemp();
                            if (encodeFailed) { return nullptr; }
                            emitLoadConstant(temp, constantIndex);
                            vstack.push_back(MakeTempLoc(temp));
                            break;
                        }
                        case OpCode::GetCapture:
                        {
                            if (inner.A < 0) { return nullptr; }
                            const Int32 temp = acquireTemp();
                            if (encodeFailed) { return nullptr; }
                            assembler.Mov(X64Register::Rax, X64Memory::At(argRegister, 56));
                            assembler.Mov(X64Register::Rax,
                                          X64Memory::At(X64Register::Rax,
                                                        (captureBase + inner.A) * 8));
                            assembler.Movsd(XmmOf(temp),
                                            X64Memory::At(X64Register::Rax,
                                                          ValuePayloadOffset));
                            vstack.push_back(MakeTempLoc(temp));
                            break;
                        }
                        case OpCode::SetCapture:
                        case OpCode::SetCaptureDiscard:
                        {
                            if (vstack.empty() || inner.A < 0) { return nullptr; }
                            const ValueLoc top = vstack.back();
                            if (inner.Op == OpCode::SetCaptureDiscard) { vstack.pop_back(); }
                            Int32 sourceReg = 0;
                            bool acquired = false;
                            if (top.Kind == LocKind::Temp || top.Kind == LocKind::SlotReg)
                            {
                                sourceReg = top.Reg;
                            }
                            else
                            {
                                sourceReg = acquireTemp();
                                if (encodeFailed) { return nullptr; }
                                emitLoadReg(sourceReg, top);
                                acquired = true;
                            }
                            assembler.Mov(X64Register::Rax, X64Memory::At(argRegister, 56));
                            assembler.Mov(X64Register::Rax,
                                          X64Memory::At(X64Register::Rax,
                                                        (captureBase + inner.A) * 8));
                            assembler.Movsd(X64Memory::At(X64Register::Rax,
                                                          ValuePayloadOffset),
                                            XmmOf(sourceReg));
                            if (acquired) { releaseTemp(sourceReg); }
                            releaseLoc(top);
                            break;
                        }
                        case OpCode::Add:
                        case OpCode::Sub:
                        case OpCode::Mul:
                        case OpCode::Div:
                        {
                            if (vstack.size() < 2) { return nullptr; }
                            const ValueLoc right = vstack.back();
                            vstack.pop_back();
                            const ValueLoc left = vstack.back();
                            vstack.pop_back();
                            const ValueLoc result = emitArithmetic(inner.Op, left, right);
                            releaseLoc(left);
                            releaseLoc(right);
                            if (encodeFailed) { return nullptr; }
                            vstack.push_back(result);
                            break;
                        }
                        case OpCode::Dup:
                        {
                            if (vstack.empty()) { return nullptr; }
                            const ValueLoc top = vstack.back();
                            const Int32 temp = acquireTemp();
                            if (encodeFailed) { return nullptr; }
                            emitLoadReg(temp, top);
                            vstack.push_back(MakeTempLoc(temp));
                            break;
                        }
                        case OpCode::Pop:
                        {
                            if (vstack.empty()) { return nullptr; }
                            const ValueLoc top = vstack.back();
                            vstack.pop_back();
                            releaseLoc(top);
                            break;
                        }
                        default:
                            return nullptr;
                        }
                        if (encodeFailed || assembler.Failed()) { return nullptr; }
                    }
                    if (vstack.size() != 1) { return nullptr; }
                    {
                        const ValueLoc result = vstack.back();
                        vstack.pop_back();
                        emitStoreSlotValue(localSlotBase + in.B, result);
                        releaseLoc(result);
                    }
                    captureCellCount += static_cast<Int32>(callee.CaptureCount);
                    inlines.push_back(std::move(binding));
                    assembler.AddImm(X64Register::R9, binding.BodyLength);
                    break;
                }
                default:
                    return nullptr;
                }
                if (encodeFailed || assembler.Failed())
                {
                    return nullptr;
                }
                ++i;
            }

            // 区域末尾的自然落下（正常情况下是回边跳转后的不可达路径）。
            assembler.Jump(exitStubLabel(static_cast<Int64>(backEdgeIp + 1)));

            if (headerLanderLabel != noLabel)
            {
                (void)assembler.BindLabel(headerLanderLabel);
                assembler.Cmp(X64Register::R9, X64Register::R8);
                assembler.JumpIf(X64Condition::Above, yieldLabel);
                assembler.Jump(ipLabels[0]);
            }
            for (const std::pair<Int64, SizeType>& stub : exitStubs)
            {
                (void)assembler.BindLabel(stub.second);
                assembler.MovImm(X64Register::Rax, stub.first);
                assembler.Mov(X64Memory::At(argRegister, 16), X64Register::Rax);
                assembler.Jump(epilogueLabel);
            }
            (void)assembler.BindLabel(yieldLabel);
            assembler.MovImm(X64Register::Rax, -1);
            assembler.Mov(X64Memory::At(argRegister, 16), X64Register::Rax);

            (void)assembler.BindLabel(epilogueLabel);
            // 写回屏障：所有退出路径（正常退出、预算让出、deopt）都经过这里，
            // 先把常驻寄存器的字段值写回对象内存，再回写槽快照。
            if (residentFields)
            {
                for (SizeType index = 0; index < fieldXmm.size(); ++index)
                {
                    if (fieldXmm[index] < 0) { continue; }
                    assembler.Mov(X64Register::Rax, X64Memory::At(argRegister, 40));
                    assembler.Mov(X64Register::Rax,
                                  X64Memory::At(X64Register::Rax, index * 8));
                    assembler.Movsd(X64Memory::At(X64Register::Rax, ValuePayloadOffset),
                                    XmmOf(fieldXmm[index]));
                }
            }
            for (Int32 slot : registerSlots)
            {
                const Int32 xmmIndex = slotXmm[static_cast<SizeType>(slot)];
                if (useAvx2)
                {
                    assembler.Vmovsd(SlotMemory(slot), XmmOf(xmmIndex));
                }
                else
                {
                    assembler.Movsd(SlotMemory(slot), XmmOf(xmmIndex));
                }
            }
            assembler.Mov(X64Memory::At(argRegister, 24), X64Register::R9);
            assembler.Pop(X64Register::Rbx);
            assembler.Ret();
            if (assembler.Failed() || assembler.HasUnboundLabels())
            {
                return nullptr;
            }
            JitCode code = JitCode::FromAssembler(assembler);
            if (!code.IsValid())
            {
                return nullptr;
            }
            ScriptJitLoopFunction function = code.Entry<ScriptJitLoopFunction>();
            if (function == nullptr)
            {
                return nullptr;
            }

            auto block = std::make_unique<ScriptJitBlock>();
            block->Function = function;
            block->UsesAvx2 = useAvx2;
            block->Code = std::move(code);
            block->Constants = std::move(constantPool);
            block->LocalSlots = std::move(usedLocals);
            block->GlobalSlots = std::move(usedGlobals);
            block->LocalSlotBase = localSlotBase;
            block->GlobalSlotCount = globalSlotCount;
            block->Fields = std::move(fieldBindings);
            block->ResidentFields = residentFields;
            block->Inlines = std::move(inlines);
            block->CaptureCellCount = captureCellCount;
            std::vector<ScriptJitBlock::ArrayBinding> arrayBindings;
            arrayBindings.reserve(arraySlotKeys.size());
            for (SizeType index = 0; index < arraySlotKeys.size(); ++index)
            {
                ScriptJitBlock::ArrayBinding binding;
                const Int64 key = arraySlotKeys[index];
                binding.Slot = key >= 65536
                                   ? localSlotBase + static_cast<Int32>(key - 65536)
                                   : static_cast<Int32>(key);
                binding.CheckCount = arrayCheckCounts[index];
                arrayBindings.push_back(binding);
            }
            block->Arrays = std::move(arrayBindings);
            std::sort(integerLocals.begin(), integerLocals.end());
            integerLocals.erase(std::unique(integerLocals.begin(), integerLocals.end()),
                                integerLocals.end());
            std::sort(integerGlobals.begin(), integerGlobals.end());
            integerGlobals.erase(std::unique(integerGlobals.begin(), integerGlobals.end()),
                                 integerGlobals.end());
            block->IntegerSlots.reserve(integerLocals.size() + integerGlobals.size());
            for (Int32 slot : integerLocals) { block->IntegerSlots.push_back(slot); }
            for (Int32 slot : integerGlobals)
            {
                block->IntegerSlots.push_back(localSlotBase + slot);
            }
            block->HeaderIp = headerIp;
            block->BackEdgeIp = backEdgeIp;
            block->RegionLength = regionLength;
            block->Region.reserve(regionLength);
            for (SizeType i = 0; i < regionLength; ++i)
            {
                block->Region.push_back(chunk.Code[headerIp + i]);
            }
            for (SizeType index = 0; index < chunkConstantMap.size(); ++index)
            {
                if (chunkConstantMap[index] < 0)
                {
                    continue;
                }
                const Float64 number =
                    chunk.Constants[index].AsNumber();
                UInt64 bits = 0;
                std::memcpy(&bits, &number, sizeof(bits));
                block->ConstantLiterals.emplace_back(static_cast<Int32>(index), bits);
            }
            return block;
        }
    };

    // ========================================================================
    //  数值函数 JIT —— 整函数编译与原生自递归
    // ========================================================================

    /// <summary>数值函数原生调用帧。</summary>
    /// <remarks>
    /// 字段顺序即机器码里的偏移：Args 0、ArgumentCount 8、Result 16、Steps 24、
    /// StepLimit 32、Depth 40、MaxDepth 48、Self 56、Constants 64。
    /// </remarks>
    struct ScriptJitFunctionFrame final
    {
        /// <summary>实参数组（双精度）。</summary>
        const Float64* Args = nullptr;
        /// <summary>实参个数。</summary>
        UInt32 ArgumentCount = 0;
        /// <summary>输出：返回值。</summary>
        Float64 Result = 0.0;
        /// <summary>共享步数计数器（原生代码按执行的字节码条数累加）。</summary>
        UInt64* Steps = nullptr;
        /// <summary>累计步数上限（剩余预算）。</summary>
        UInt64 StepLimit = 0;
        /// <summary>共享递归深度计数器。</summary>
        Int64* Depth = nullptr;
        /// <summary>允许的最大递归深度。</summary>
        Int64 MaxDepth = 0;
        /// <summary>本函数的原生入口（自递归调用用）。</summary>
        void* Self = nullptr;
        /// <summary>常量池首地址。</summary>
        const Float64* Constants = nullptr;
    };

    /// <summary>数值函数原生入口签名；返回值 0 = 正常、1 = 步数超限、2 = 递归过深。</summary>
    using ScriptJitFunctionPointer = Int64 (*)(ScriptJitFunctionFrame*);

    /// <summary>一个已编译的数值函数。</summary>
    struct ScriptJitFunctionBlock final
    {
        /// <summary>W^X 可执行代码对象。</summary>
        JitCode Code;
        /// <summary>原生函数入口。</summary>
        ScriptJitFunctionPointer Function = nullptr;
        /// <summary>是否使用 AVX2/VEX 指令路径（函数 JIT 当前只用 SSE2）。</summary>
        bool UsesAvx2 = false;
        /// <summary>常量池（0 = 0.0、1 = 1.0，其后为函数体引用的数值常量）。</summary>
        std::vector<Float64> Constants;
        /// <summary>形参个数。</summary>
        UInt32 ParameterCount = 0;
        /// <summary>局部槽总数。</summary>
        UInt32 LocalCount = 0;
        /// <summary>编译来源字节码块（只做指针同一性比较，不解引用）。</summary>
        const ScriptChunk* Source = nullptr;
        /// <summary>编译时的指令副本，用于缓存命中校验。</summary>
        std::vector<Instruction> Body;
        /// <summary>自递归引用的全局槽（入口守卫要求仍指向本函数体）。</summary>
        std::vector<Int32> SelfGlobals;
        /// <summary>引用的模块常量（下标与位模式）。</summary>
        std::vector<std::pair<Int32, UInt64>> ConstantLiterals;
    };

    /// <summary>把「纯数值函数」整函数编译为 x86-64 机器码（含自递归原生调用）。</summary>
    /// <remarks>
    /// 支持范围：形参 ≤ 4、无闭包捕获、局部槽都在被读之前写入、指令只涉及数值常量 /
    /// 局部槽算术 / 数值比较 / 条件跳转 / <c>return</c>，以及 <c>GetGlobal</c> +
    /// <c>Call</c> 形式的本函数自递归。局部槽与操作数栈都落在原生栈帧里，常量池与
    /// 步数计数通过调用帧传递；递归深度与步数预算在入口 / 出口检查，超限时按返回码
    /// 交回解释器报错，语义与解释执行一致。
    /// </remarks>
    class ScriptJitFunctionCompiler final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        ScriptJitFunctionCompiler() = delete;

        /// <summary>编译一个数值函数体。</summary>
        /// <param name="chunk">函数体字节码块。</param>
        /// <returns>编译成功时返回函数块；不满足纯数值约束时返回空指针。</returns>
        [[nodiscard]] static std::unique_ptr<ScriptJitFunctionBlock> Compile(
            const ScriptChunk& chunk)
        {
            constexpr Int32 MaxValueDepth = 8;
            constexpr Int32 MaxLocals = 64;
            constexpr Int32 MaxArguments = 4;
            constexpr Int32 ValuePayloadOffset = 8;
            const SizeType bodyLength = chunk.Code.size();
            if (bodyLength == 0 || bodyLength > 512)
            {
                return nullptr;
            }
            if (chunk.ParameterCount > static_cast<UInt32>(MaxArguments) ||
                chunk.LocalCount == 0 || chunk.LocalCount > static_cast<UInt32>(MaxLocals))
            {
                return nullptr;
            }
            if (chunk.CaptureCount != 0 || chunk.LocalEnvironmentCount != 0 ||
                !chunk.LocalCaptureSlots.empty() || !chunk.Captures.empty())
            {
                return nullptr;
            }
            {
                const ScriptValue probe = ScriptValue::Number(1.0);
                Float64 payload = 0.0;
                std::memcpy(&payload,
                            reinterpret_cast<const unsigned char*>(&probe) + ValuePayloadOffset,
                            sizeof(payload));
                if (payload != 1.0) { return nullptr; }
            }
            const Int32 localCount = static_cast<Int32>(chunk.LocalCount);
            const Int32 argumentCount = static_cast<Int32>(chunk.ParameterCount);

            // ---------------- 分析：栈深度 / 局部槽初始化 / 可支持性 ----------------
            struct State final
            {
                /// <summary>栈深度，-1 表示未到达。</summary>
                Int32 Depth = -1;
                /// <summary>已写入的局部槽位图。</summary>
                UInt64 Locals = 0;
                /// <summary>栈上「自函数引用」位置位图。</summary>
                UInt64 SelfRefs = 0;
            };
            std::vector<State> states(bodyLength);
            std::vector<SizeType> work;
            std::vector<Int32> selfGlobals;
            states[0].Depth = 0;
            states[0].Locals = argumentCount >= 64 ? ~0ull : ((1ull << argumentCount) - 1);
            work.push_back(0);
            Int32 maxDepth = 0;
            auto reach = [&](SizeType ip, const State& state) -> bool
            {
                if (ip >= bodyLength || state.Depth < 0 || state.Depth > MaxValueDepth)
                {
                    return false;
                }
                if (states[ip].Depth < 0)
                {
                    states[ip] = state;
                    work.push_back(ip);
                    return true;
                }
                return states[ip].Depth == state.Depth && states[ip].Locals == state.Locals &&
                       states[ip].SelfRefs == state.SelfRefs;
            };
            auto constantIsNumber = [&](Int32 index) -> bool
            {
                return index >= 0 && static_cast<SizeType>(index) < chunk.Constants.Count() &&
                       chunk.Constants[static_cast<SizeType>(index)].Type() == ScriptType::Number;
            };
            auto hasLocal = [](const State& state, Int32 slot) -> bool
            {
                return slot >= 0 && slot < 64 && (state.Locals & (1ull << slot)) != 0;
            };
            while (!work.empty())
            {
                const SizeType ip = work.back();
                work.pop_back();
                const State state = states[ip];
                const Instruction& in = chunk.Code[ip];
                State next = state;
                if (state.Depth > maxDepth) { maxDepth = state.Depth; }
                switch (in.Op)
                {
                case OpCode::Constant:
                    if (!constantIsNumber(in.A)) { return nullptr; }
                    next.Depth = state.Depth + 1;
                    break;
                case OpCode::GetLocal:
                    if (!hasLocal(state, in.A)) { return nullptr; }
                    next.Depth = state.Depth + 1;
                    break;
                case OpCode::SetLocal:
                case OpCode::SetLocalDiscard:
                    if (state.Depth < 1 || in.A < 0 || in.A >= localCount) { return nullptr; }
                    next.Locals = state.Locals | (1ull << in.A);
                    if (in.Op == OpCode::SetLocalDiscard) { --next.Depth; }
                    break;
                case OpCode::IncLocal:
                    if (!hasLocal(state, in.A)) { return nullptr; }
                    break;
                case OpCode::AddLocalConst:
                    if (!hasLocal(state, in.A) || !constantIsNumber(in.B)) { return nullptr; }
                    break;
                case OpCode::CalcLocalConst:
                {
                    const OpCode arithmetic = static_cast<OpCode>(in.C);
                    if (!hasLocal(state, in.A) || !constantIsNumber(in.B) ||
                        (arithmetic != OpCode::Add && arithmetic != OpCode::Sub &&
                         arithmetic != OpCode::Mul && arithmetic != OpCode::Div))
                    {
                        return nullptr;
                    }
                    next.Depth = state.Depth + 1;
                    break;
                }
                case OpCode::Add:
                case OpCode::Sub:
                case OpCode::Mul:
                case OpCode::Div:
                case OpCode::Less:
                case OpCode::LessEqual:
                case OpCode::Greater:
                case OpCode::GreaterEqual:
                    if (state.Depth < 2) { return nullptr; }
                    --next.Depth;
                    break;
                case OpCode::CompareLocalConst:
                {
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    if (!hasLocal(state, in.A) ||
                        !constantIsNumber(static_cast<Int32>(packed >> 4)))
                    {
                        return nullptr;
                    }
                    next.Depth = state.Depth + 1;
                    break;
                }
                case OpCode::Dup:
                    if (state.Depth < 1 || state.Depth >= 63) { return nullptr; }
                    if ((state.SelfRefs & (1ull << (state.Depth - 1))) != 0)
                    {
                        next.SelfRefs = state.SelfRefs | (1ull << state.Depth);
                    }
                    next.Depth = state.Depth + 1;
                    break;
                case OpCode::Pop:
                    if (state.Depth < 1) { return nullptr; }
                    next.Depth = state.Depth - 1;
                    next.SelfRefs = state.SelfRefs & ((1ull << next.Depth) - 1);
                    break;
                case OpCode::GetGlobal:
                    if (in.A < 0 || state.Depth >= 63) { return nullptr; }
                    next.SelfRefs = state.SelfRefs | (1ull << state.Depth);
                    next.Depth = state.Depth + 1;
                    if (std::find(selfGlobals.begin(), selfGlobals.end(), in.A) ==
                        selfGlobals.end())
                    {
                        selfGlobals.push_back(in.A);
                    }
                    break;
                case OpCode::Call:
                {
                    const Int32 count = in.A;
                    if (count != argumentCount || state.Depth < count + 1) { return nullptr; }
                    const Int32 calleeSlot = state.Depth - count - 1;
                    if ((state.SelfRefs & (1ull << calleeSlot)) == 0) { return nullptr; }
                    next.Depth = state.Depth - count;
                    next.SelfRefs =
                        next.Depth <= 0 ? 0ull
                                        : (state.SelfRefs & ((1ull << next.Depth) - 1));
                    if (next.Depth > 0) { next.SelfRefs &= ~(1ull << (next.Depth - 1)); }
                    break;
                }
                case OpCode::Jump:
                    if (in.A < 0 || static_cast<SizeType>(in.A) >= bodyLength) { return nullptr; }
                    if (!reach(static_cast<SizeType>(in.A), state)) { return nullptr; }
                    continue;
                case OpCode::JumpIfFalse:
                    if (state.Depth < 1 || in.A < 0 ||
                        static_cast<SizeType>(in.A) >= bodyLength)
                    {
                        return nullptr;
                    }
                    next.Depth = state.Depth - 1;
                    next.SelfRefs = state.SelfRefs & ((1ull << next.Depth) - 1);
                    if (!reach(static_cast<SizeType>(in.A), next)) { return nullptr; }
                    break;
                case OpCode::JumpIfLocalCompareFalse:
                {
                    const UInt32 packed = static_cast<UInt32>(in.C);
                    if (!hasLocal(state, in.B) ||
                        !constantIsNumber(static_cast<Int32>(packed >> 4)) || in.A < 0 ||
                        static_cast<SizeType>(in.A) >= bodyLength || (packed & 0xFu) > 3u)
                    {
                        return nullptr;
                    }
                    if (!reach(static_cast<SizeType>(in.A), state)) { return nullptr; }
                    break;
                }
                case OpCode::Return:
                    if (state.Depth != 1) { return nullptr; }
                    continue;
                default:
                    return nullptr;
                }
                if (!reach(ip + 1, next)) { return nullptr; }
            }
            for (SizeType ip = 0; ip < bodyLength; ++ip)
            {
                if (states[ip].Depth < 0) { return nullptr; }
            }

            // ---------------- 常量池 ----------------
            std::vector<Float64> constantPool;
            constantPool.push_back(0.0);
            constantPool.push_back(1.0);
            std::vector<Int32> chunkConstantMap(chunk.Constants.Count(), -1);
            auto mapConstant = [&](Int32 index) -> Int32
            {
                if (!constantIsNumber(index)) { return -1; }
                if (chunkConstantMap[static_cast<SizeType>(index)] < 0)
                {
                    const Float64 value =
                        chunk.Constants[static_cast<SizeType>(index)].AsNumber();
                    Int32 found = -1;
                    for (SizeType i = 0; i < constantPool.size(); ++i)
                    {
                        if (constantPool[i] == value)
                        {
                            found = static_cast<Int32>(i);
                            break;
                        }
                    }
                    if (found < 0)
                    {
                        constantPool.push_back(value);
                        found = static_cast<Int32>(constantPool.size() - 1);
                    }
                    chunkConstantMap[static_cast<SizeType>(index)] = found;
                }
                return chunkConstantMap[static_cast<SizeType>(index)];
            };

            // ---------------- 代码生成 ----------------
            const X64Register argRegister = X64Abi::ArgumentRegister(0);
            const Int32 localBytes = 8 * (localCount + 1);
            const Int32 stackBytes = 8 * (maxDepth + 2);
            const Int32 childBase = localBytes + stackBytes;
            const Int32 frameBytes = ((childBase + 8 * 9) + 15) & ~15;
            auto LocalMem = [&](Int32 slot)
            { return X64Memory::At(X64Register::Rbp, -(8 * (slot + 1))); };
            auto StackMem = [&](Int32 position)
            { return X64Memory::At(X64Register::Rbp, -(localBytes + 8 * (position + 1))); };
            // 子帧按「低地址在前」排布：ChildMem(0) 是帧首地址，字段 i 在 +8*i，
            // 这样递归调用把帧首放进 RCX 后，被调方按固定偏移读字段即可。
            auto ChildMem = [&](Int32 field)
            {
                return X64Memory::At(X64Register::Rbp,
                                     -(childBase + 8 * 9) + 8 * field);
            };
            auto ConstantMem = [](Int32 index)
            { return X64Memory::At(X64Register::R12, index * 8); };
            const X64XmmRegister xmmValue = X64XmmRegister::Xmm0;
            const X64XmmRegister xmmOther = X64XmmRegister::Xmm1;

            X64Assembler assembler;
            assembler.Reserve(bodyLength * 32 + 256);
            std::vector<SizeType> ipLabels(bodyLength);
            for (SizeType ip = 0; ip < bodyLength; ++ip)
            {
                ipLabels[ip] = assembler.CreateLabel();
            }
            const SizeType returnLabel = assembler.CreateLabel();
            const SizeType propagateLabel = assembler.CreateLabel();
            const SizeType budgetLabel = assembler.CreateLabel();
            const SizeType depthFailLabel = assembler.CreateLabel();
            const SizeType epilogueLabel = assembler.CreateLabel();

            // 序言：保存 RBX/R12/R13/R15（4 个 push 保持 16 字节对齐），
            // RBX = 调用帧、R12 = 常量池、R15 = 步数累计。
            assembler.Push(X64Register::Rbp);
            assembler.Mov(X64Register::Rbp, X64Register::Rsp);
            assembler.SubImm(X64Register::Rsp, frameBytes);
            assembler.Push(X64Register::Rbx);
            assembler.Push(X64Register::R12);
            assembler.Push(X64Register::R13);
            assembler.Push(X64Register::R15);
            assembler.Mov(X64Register::Rbx, argRegister);
            assembler.Mov(X64Register::R12, X64Memory::At(X64Register::Rbx, 64));
            assembler.Xor(X64Register::R15, X64Register::R15);
            // 递归深度守卫
            assembler.Mov(X64Register::Rax, X64Memory::At(X64Register::Rbx, 40));
            assembler.Mov(X64Register::Rcx, X64Memory::At(X64Register::Rax, 0));
            assembler.Inc(X64Register::Rcx);
            assembler.Mov(X64Memory::At(X64Register::Rax, 0), X64Register::Rcx);
            assembler.Mov(X64Register::Rdx, X64Memory::At(X64Register::Rbx, 48));
            assembler.Cmp(X64Register::Rcx, X64Register::Rdx);
            assembler.JumpIf(X64Condition::Greater, depthFailLabel);
            // 实参装载到局部槽窗口
            assembler.Mov(X64Register::Rdx, X64Memory::At(X64Register::Rbx, 0));
            for (Int32 index = 0; index < argumentCount; ++index)
            {
                assembler.Movsd(xmmValue, X64Memory::At(X64Register::Rdx, index * 8));
                assembler.Movsd(LocalMem(index), xmmValue);
            }
            // 子帧不变量（Steps/StepLimit/Depth/MaxDepth/Self/Constants）
            assembler.Mov(X64Register::Rax, X64Memory::At(X64Register::Rbx, 24));
            assembler.Mov(ChildMem(3), X64Register::Rax);
            assembler.Mov(X64Register::Rax, X64Memory::At(X64Register::Rbx, 32));
            assembler.Mov(ChildMem(4), X64Register::Rax);
            assembler.Mov(X64Register::Rax, X64Memory::At(X64Register::Rbx, 40));
            assembler.Mov(ChildMem(5), X64Register::Rax);
            assembler.Mov(X64Register::Rax, X64Memory::At(X64Register::Rbx, 48));
            assembler.Mov(ChildMem(6), X64Register::Rax);
            assembler.Mov(X64Register::Rax, X64Memory::At(X64Register::Rbx, 56));
            assembler.Mov(ChildMem(7), X64Register::Rax);
            assembler.Mov(X64Register::Rax, X64Memory::At(X64Register::Rbx, 64));
            assembler.Mov(ChildMem(8), X64Register::Rax);

            for (SizeType ip = 0; ip < bodyLength; ++ip)
            {
                const Instruction& in = chunk.Code[ip];
                (void)assembler.BindLabel(ipLabels[ip]);
                Int32 depth = states[ip].Depth;
                assembler.AddImm(X64Register::R15, 1);
                switch (in.Op)
                {
                case OpCode::Constant:
                {
                    const Int32 index = mapConstant(in.A);
                    if (index < 0) { return nullptr; }
                    assembler.Movsd(xmmValue, ConstantMem(index));
                    assembler.Movsd(StackMem(depth), xmmValue);
                    ++depth;
                    break;
                }
                case OpCode::GetLocal:
                    assembler.Movsd(xmmValue, LocalMem(in.A));
                    assembler.Movsd(StackMem(depth), xmmValue);
                    ++depth;
                    break;
                case OpCode::SetLocal:
                case OpCode::SetLocalDiscard:
                    assembler.Movsd(xmmValue, StackMem(depth - 1));
                    assembler.Movsd(LocalMem(in.A), xmmValue);
                    if (in.Op == OpCode::SetLocalDiscard) { --depth; }
                    break;
                case OpCode::IncLocal:
                    assembler.Movsd(xmmValue, LocalMem(in.A));
                    assembler.Addsd(xmmValue, ConstantMem(1));
                    assembler.Movsd(LocalMem(in.A), xmmValue);
                    break;
                case OpCode::AddLocalConst:
                {
                    const Int32 index = mapConstant(in.B);
                    if (index < 0) { return nullptr; }
                    assembler.Movsd(xmmValue, LocalMem(in.A));
                    assembler.Addsd(xmmValue, ConstantMem(index));
                    assembler.Movsd(LocalMem(in.A), xmmValue);
                    break;
                }
                case OpCode::CalcLocalConst:
                {
                    const Int32 index = mapConstant(in.B);
                    if (index < 0) { return nullptr; }
                    assembler.Movsd(xmmValue, LocalMem(in.A));
                    const X64Memory constant = ConstantMem(index);
                    switch (static_cast<OpCode>(in.C))
                    {
                    case OpCode::Add: assembler.Addsd(xmmValue, constant); break;
                    case OpCode::Sub: assembler.Subsd(xmmValue, constant); break;
                    case OpCode::Mul: assembler.Mulsd(xmmValue, constant); break;
                    default: assembler.Divsd(xmmValue, constant); break;
                    }
                    assembler.Movsd(StackMem(depth), xmmValue);
                    ++depth;
                    break;
                }
                case OpCode::Add:
                case OpCode::Sub:
                case OpCode::Mul:
                case OpCode::Div:
                {
                    assembler.Movsd(xmmValue, StackMem(depth - 2));
                    const X64Memory right = StackMem(depth - 1);
                    switch (in.Op)
                    {
                    case OpCode::Add: assembler.Addsd(xmmValue, right); break;
                    case OpCode::Sub: assembler.Subsd(xmmValue, right); break;
                    case OpCode::Mul: assembler.Mulsd(xmmValue, right); break;
                    default: assembler.Divsd(xmmValue, right); break;
                    }
                    assembler.Movsd(StackMem(depth - 2), xmmValue);
                    --depth;
                    break;
                }
                case OpCode::Less:
                case OpCode::LessEqual:
                case OpCode::Greater:
                case OpCode::GreaterEqual:
                {
                    const SizeType trueLabel = assembler.CreateLabel();
                    const SizeType doneLabel = assembler.CreateLabel();
                    assembler.Movsd(xmmValue, StackMem(depth - 2));
                    assembler.Movsd(xmmOther, ConstantMem(0));
                    assembler.Ucomisd(xmmValue, StackMem(depth - 1));
                    switch (in.Op)
                    {
                    case OpCode::Less:
                        assembler.JumpIf(X64Condition::Parity, doneLabel);
                        assembler.JumpIf(X64Condition::Below, trueLabel);
                        break;
                    case OpCode::LessEqual:
                        assembler.JumpIf(X64Condition::Parity, doneLabel);
                        assembler.JumpIf(X64Condition::BelowOrEqual, trueLabel);
                        break;
                    case OpCode::Greater:
                        assembler.JumpIf(X64Condition::Parity, doneLabel);
                        assembler.JumpIf(X64Condition::Above, trueLabel);
                        break;
                    default:
                        assembler.JumpIf(X64Condition::Parity, doneLabel);
                        assembler.JumpIf(X64Condition::AboveOrEqual, trueLabel);
                        break;
                    }
                    assembler.Jump(doneLabel);
                    (void)assembler.BindLabel(trueLabel);
                    assembler.Movsd(xmmOther, ConstantMem(1));
                    (void)assembler.BindLabel(doneLabel);
                    assembler.Movsd(StackMem(depth - 2), xmmOther);
                    --depth;
                    break;
                }
                case OpCode::CompareLocalConst:
                {
                    const UInt32 packed = static_cast<UInt32>(in.B);
                    const Int32 index = mapConstant(static_cast<Int32>(packed >> 4));
                    if (index < 0) { return nullptr; }
                    const SizeType trueLabel = assembler.CreateLabel();
                    const SizeType doneLabel = assembler.CreateLabel();
                    assembler.Movsd(xmmValue, LocalMem(in.A));
                    assembler.Movsd(xmmOther, ConstantMem(0));
                    assembler.Ucomisd(xmmValue, ConstantMem(index));
                    switch (packed & 0xFu)
                    {
                    case 0: assembler.JumpIf(X64Condition::Below, trueLabel); break;
                    case 1: assembler.JumpIf(X64Condition::BelowOrEqual, trueLabel); break;
                    case 2: assembler.JumpIf(X64Condition::Above, trueLabel); break;
                    default: assembler.JumpIf(X64Condition::AboveOrEqual, trueLabel); break;
                    }
                    assembler.Jump(doneLabel);
                    (void)assembler.BindLabel(trueLabel);
                    assembler.Movsd(xmmOther, ConstantMem(1));
                    (void)assembler.BindLabel(doneLabel);
                    assembler.Movsd(StackMem(depth), xmmOther);
                    ++depth;
                    break;
                }
                case OpCode::GetGlobal:
                    // 自函数引用只占栈位（Call 时按编译期身份直接原生调用），
                    // 不落任何数值，因此这里只推进虚拟栈深度。
                    ++depth;
                    break;
                case OpCode::Dup:
                    assembler.Movsd(xmmValue, StackMem(depth - 1));
                    assembler.Movsd(StackMem(depth), xmmValue);
                    ++depth;
                    break;
                case OpCode::Pop:
                    --depth;
                    break;
                case OpCode::Jump:
                    assembler.Jump(ipLabels[static_cast<SizeType>(in.A)]);
                    break;
                case OpCode::JumpIfFalse:
                {
                    assembler.Movsd(xmmValue, StackMem(depth - 1));
                    assembler.Ucomisd(xmmValue, ConstantMem(0));
                    assembler.JumpIf(X64Condition::Parity, ipLabels[static_cast<SizeType>(in.A)]);
                    assembler.JumpIf(X64Condition::Equal, ipLabels[static_cast<SizeType>(in.A)]);
                    --depth;
                    break;
                }
                case OpCode::JumpIfLocalCompareFalse:
                {
                    const UInt32 packed = static_cast<UInt32>(in.C);
                    const Int32 index = mapConstant(static_cast<Int32>(packed >> 4));
                    if (index < 0) { return nullptr; }
                    const SizeType target = ipLabels[static_cast<SizeType>(in.A)];
                    assembler.Movsd(xmmValue, LocalMem(in.B));
                    assembler.Ucomisd(xmmValue, ConstantMem(index));
                    switch (packed & 0xFu)
                    {
                    case 0:
                        assembler.JumpIf(X64Condition::Parity, target);
                        assembler.JumpIf(X64Condition::AboveOrEqual, target);
                        break;
                    case 1:
                        assembler.JumpIf(X64Condition::Parity, target);
                        assembler.JumpIf(X64Condition::Above, target);
                        break;
                    case 2:
                        assembler.JumpIf(X64Condition::BelowOrEqual, target);
                        break;
                    default:
                        assembler.JumpIf(X64Condition::Below, target);
                        break;
                    }
                    break;
                }
                case OpCode::Call:
                {
                    const Int32 count = in.A;
                    const Int32 argumentBase = depth - count;
                    const Int32 resultBase = argumentBase - 1;
                    assembler.Lea(X64Register::Rcx, ChildMem(0));
                    assembler.Lea(X64Register::Rdx, StackMem(argumentBase));
                    assembler.Mov(ChildMem(0), X64Register::Rdx);
                    assembler.MovImm(X64Register::Rax, count);
                    assembler.Mov(ChildMem(1), X64Register::Rax);
                    assembler.Mov(X64Register::Rax, ChildMem(7));
                    assembler.Call(X64Register::Rax);
                    assembler.Test(X64Register::Rax, X64Register::Rax);
                    assembler.JumpIf(X64Condition::NotEqual, propagateLabel);
                    assembler.Movsd(xmmValue, ChildMem(2));
                    assembler.Movsd(StackMem(resultBase), xmmValue);
                    depth = resultBase + 1;
                    break;
                }
                case OpCode::Return:
                    assembler.Movsd(xmmValue, StackMem(depth - 1));
                    assembler.Jump(returnLabel);
                    break;
                default:
                    return nullptr;
                }
                if (assembler.Failed()) { return nullptr; }
            }

            (void)assembler.BindLabel(returnLabel);
            assembler.Movsd(X64Memory::At(X64Register::Rbx, 16), xmmValue);
            // 步数结算 + 预算检查 + 递归深度回退
            assembler.Mov(X64Register::Rax, X64Memory::At(X64Register::Rbx, 24));
            assembler.Mov(X64Register::Rcx, X64Memory::At(X64Register::Rax, 0));
            assembler.Add(X64Register::Rcx, X64Register::R15);
            assembler.Mov(X64Memory::At(X64Register::Rax, 0), X64Register::Rcx);
            assembler.Mov(X64Register::R8, X64Memory::At(X64Register::Rbx, 32));
            assembler.Cmp(X64Register::Rcx, X64Register::R8);
            assembler.JumpIf(X64Condition::Above, budgetLabel);
            assembler.Mov(X64Register::Rax, X64Memory::At(X64Register::Rbx, 40));
            assembler.Mov(X64Register::Rcx, X64Memory::At(X64Register::Rax, 0));
            assembler.Dec(X64Register::Rcx);
            assembler.Mov(X64Memory::At(X64Register::Rax, 0), X64Register::Rcx);
            assembler.Xor(X64Register::Rax, X64Register::Rax);
            assembler.Jump(epilogueLabel);
            (void)assembler.BindLabel(budgetLabel);
            assembler.MovImm(X64Register::Rax, 1);
            assembler.Jump(epilogueLabel);
            (void)assembler.BindLabel(depthFailLabel);
            assembler.MovImm(X64Register::Rax, 2);
            assembler.Jump(epilogueLabel);
            (void)assembler.BindLabel(propagateLabel);
            assembler.Jump(epilogueLabel);
            (void)assembler.BindLabel(epilogueLabel);
            assembler.Pop(X64Register::R15);
            assembler.Pop(X64Register::R13);
            assembler.Pop(X64Register::R12);
            assembler.Pop(X64Register::Rbx);
            assembler.Mov(X64Register::Rsp, X64Register::Rbp);
            assembler.Pop(X64Register::Rbp);
            assembler.Ret();
            if (assembler.Failed() || assembler.HasUnboundLabels())
            {
                return nullptr;
            }
            JitCode code = JitCode::FromAssembler(assembler);
            if (!code.IsValid()) { return nullptr; }
            ScriptJitFunctionPointer function = code.Entry<ScriptJitFunctionPointer>();
            if (function == nullptr) { return nullptr; }

            auto block = std::make_unique<ScriptJitFunctionBlock>();
            block->Function = function;
            block->UsesAvx2 = false;
            block->Constants = std::move(constantPool);
            block->ParameterCount = static_cast<UInt32>(argumentCount);
            block->LocalCount = static_cast<UInt32>(localCount);
            block->Source = &chunk;
            block->Code = std::move(code);
            block->SelfGlobals = std::move(selfGlobals);
            block->Body.reserve(bodyLength);
            for (SizeType ip = 0; ip < bodyLength; ++ip)
            {
                block->Body.push_back(chunk.Code[ip]);
            }
            for (SizeType index = 0; index < chunkConstantMap.size(); ++index)
            {
                if (chunkConstantMap[index] < 0) { continue; }
                const Float64 number = chunk.Constants[index].AsNumber();
                UInt64 bits = 0;
                std::memcpy(&bits, &number, sizeof(bits));
                block->ConstantLiterals.emplace_back(static_cast<Int32>(index), bits);
            }
            return block;
        }
    };

    /// <summary>
    /// 优化模式的循环代码缓存与统计：按「字节码区域 + 引用常量」校验复用，
    /// 不持有模块指针，模块销毁后缓存项仍可安全失效匹配。
    /// </summary>
    class ScriptJitCache final
    {
    public:
        /// <summary>构造空缓存（默认热点阈值 256、最多 4 次 deopt）。</summary>
        ScriptJitCache() = default;

        /// <summary>禁止拷贝构造。</summary>
        ScriptJitCache(const ScriptJitCache&) = delete;

        /// <summary>禁止拷贝赋值。</summary>
        ScriptJitCache& operator=(const ScriptJitCache&) = delete;

        /// <summary>移动构造。</summary>
        ScriptJitCache(ScriptJitCache&&) noexcept = default;

        /// <summary>移动赋值。</summary>
        ScriptJitCache& operator=(ScriptJitCache&&) noexcept = default;

        /// <summary>设置回边命中多少次后触发循环编译。</summary>
        /// <param name="threshold">阈值，0 按 1 处理。</param>
        void SetHotThreshold(UInt32 threshold) noexcept
        {
            hotThreshold_ = threshold == 0 ? 1u : threshold;
        }

        /// <summary>当前热点阈值。</summary>
        /// <returns>阈值。</returns>
        [[nodiscard]] UInt32 HotThreshold() const noexcept
        {
            return hotThreshold_;
        }

        /// <summary>设置入口类型守卫连续失败多少次后禁用该循环的 JIT。</summary>
        /// <param name="count">上限，0 表示首次失败即禁用。</param>
        void SetMaxDeopts(UInt32 count) noexcept
        {
            maxDeopts_ = count;
        }

        /// <summary>当前 deopt 上限。</summary>
        /// <returns>次数上限。</returns>
        [[nodiscard]] UInt32 MaxDeopts() const noexcept
        {
            return maxDeopts_;
        }

        /// <summary>清空缓存代码与统计。</summary>
        void Clear() noexcept
        {
            blocks_.clear();
            functionBlocks_.clear();
            rejectedFunctions_.clear();
            statistics_ = ScriptJitStatistics{};
        }

        /// <summary>
        /// 按字节码结构查找或编译一个数值函数（编译结果与失败结果都会记住）。
        /// </summary>
        /// <param name="chunk">函数体字节码块。</param>
        /// <returns>可用的函数块；该函数不是纯数值函数时返回 nullptr。</returns>
        [[nodiscard]] const ScriptJitFunctionBlock* FindOrCompileFunction(
            const ScriptChunk& chunk)
        {
            for (const std::unique_ptr<ScriptJitFunctionBlock>& block : functionBlocks_)
            {
                if (block->Body.size() != chunk.Code.size() ||
                    block->ParameterCount != chunk.ParameterCount)
                {
                    continue;
                }
                if (block->Source == &chunk)
                {
                    return block.get();
                }
                bool same = true;
                for (SizeType ip = 0; ip < block->Body.size(); ++ip)
                {
                    const Instruction& left = block->Body[ip];
                    const Instruction& right = chunk.Code[ip];
                    if (left.Op != right.Op || left.A != right.A || left.B != right.B ||
                        left.C != right.C)
                    {
                        same = false;
                        break;
                    }
                }
                if (same) { return block.get(); }
            }
            for (const ScriptChunk* rejected : rejectedFunctions_)
            {
                if (rejected == &chunk) { return nullptr; }
            }
            std::unique_ptr<ScriptJitFunctionBlock> compiled =
                ScriptJitFunctionCompiler::Compile(chunk);
            if (!compiled)
            {
                if (rejectedFunctions_.size() < 256)
                {
                    rejectedFunctions_.push_back(&chunk);
                }
                return nullptr;
            }
            statistics_.CompiledFunctions++;
            statistics_.CompiledBytes += compiled->Code.Size();
            functionBlocks_.push_back(std::move(compiled));
            return functionBlocks_.back().get();
        }

        /// <summary>只清零统计，保留已缓存代码。</summary>
        void ResetStatistics() noexcept
        {
            statistics_ = ScriptJitStatistics{};
        }

        /// <summary>读取统计。</summary>
        /// <returns>统计引用。</returns>
        [[nodiscard]] const ScriptJitStatistics& Statistics() const noexcept
        {
            return statistics_;
        }

        /// <summary>按字节码区域查找已编译循环。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="headerIp">循环头 IP。</param>
        /// <param name="backEdgeIp">回边 IP。</param>
        /// <returns>结构一致的已编译代码块；没有则返回 nullptr。</returns>
        [[nodiscard]] const ScriptJitBlock* Find(const ScriptChunk& chunk, SizeType headerIp,
                                                 SizeType backEdgeIp) const noexcept
        {
            for (const std::unique_ptr<ScriptJitBlock>& block : blocks_)
            {
                if (block->HeaderIp == headerIp && block->BackEdgeIp == backEdgeIp &&
                    Matches(*block, chunk))
                {
                    return block.get();
                }
            }
            return nullptr;
        }

        /// <summary>查找或编译一个循环区域（编译成功会写入缓存并更新统计）。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="headerIp">循环头 IP。</param>
        /// <param name="backEdgeIp">回边 IP。</param>
        /// <param name="inlineTargets">零参闭包内联候选表（可为 nullptr）。</param>
        /// <param name="inlineTargetCount">内联候选个数。</param>
        /// <returns>编译结果；不支持时返回 nullptr。</returns>
        [[nodiscard]] const ScriptJitBlock* FindOrCompile(
            const ScriptChunk& chunk, SizeType headerIp, SizeType backEdgeIp,
            const ScriptJitCompiler::InlineTarget* inlineTargets = nullptr,
            SizeType inlineTargetCount = 0) noexcept
        {
            if (const ScriptJitBlock* found = Find(chunk, headerIp, backEdgeIp))
            {
                if (InlineMatches(*found, inlineTargetCount == 0 ? nullptr : inlineTargets,
                                  inlineTargetCount))
                {
                    return found;
                }
            }
            std::unique_ptr<ScriptJitBlock> compiled = ScriptJitCompiler::Compile(
                chunk, headerIp, backEdgeIp, inlineTargets, inlineTargetCount);
            if (!compiled)
            {
                return nullptr;
            }
            statistics_.CompiledLoops++;
            if (compiled->UsesAvx2)
            {
                statistics_.Avx2CompiledLoops++;
            }
            statistics_.CompiledBytes += compiled->Code.Size();
            blocks_.push_back(std::move(compiled));
            return blocks_.back().get();
        }

    private:
        /// <summary>检查缓存块的内联绑定与当前解析结果一致。</summary>
        /// <param name="block">缓存块。</param>
        /// <param name="targets">当前内联候选表。</param>
        /// <param name="count">候选个数。</param>
        /// <returns>一致时为 true。</returns>
        [[nodiscard]] static bool InlineMatches(
            const ScriptJitBlock& block,
            const ScriptJitCompiler::InlineTarget* targets, SizeType count) noexcept
        {
            if (block.Inlines.size() != count) { return false; }
            for (SizeType index = 0; index < count; ++index)
            {
                const ScriptJitBlock::InlineBinding& binding = block.Inlines[index];
                if (targets[index].CalleeGlobal != binding.CalleeGlobal ||
                    targets[index].Body == nullptr)
                {
                    return false;
                }
                const ScriptChunk& body = *targets[index].Body;
                if (body.Code.size() != binding.Body.size()) { return false; }
                if (binding.Source == &body) { continue; }
                for (SizeType ip = 0; ip < binding.Body.size(); ++ip)
                {
                    const Instruction& left = binding.Body[ip];
                    const Instruction& right = body.Code[ip];
                    if (left.Op != right.Op || left.A != right.A || left.B != right.B ||
                        left.C != right.C)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        friend class VirtualMachine;

        /// <summary>检查缓存块与当前字节码结构、引用常量是否一致。</summary>
        /// <param name="block">缓存块。</param>
        /// <param name="chunk">当前字节码块。</param>
        /// <returns>一致时为 true。</returns>
        [[nodiscard]] static bool Matches(const ScriptJitBlock& block,
                                          const ScriptChunk& chunk) noexcept
        {
            if (block.Region.size() != block.RegionLength ||
                chunk.Code.size() <= block.BackEdgeIp ||
                block.HeaderIp + block.RegionLength != block.BackEdgeIp + 1)
            {
                return false;
            }
            for (SizeType i = 0; i < block.RegionLength; ++i)
            {
                const Instruction& live = chunk.Code[block.HeaderIp + i];
                const Instruction& cached = block.Region[i];
                if (live.Op != cached.Op || live.A != cached.A ||
                    live.B != cached.B || live.C != cached.C)
                {
                    return false;
                }
            }
            for (const std::pair<Int32, UInt64>& literal : block.ConstantLiterals)
            {
                if (literal.first < 0 ||
                    static_cast<SizeType>(literal.first) >= chunk.Constants.Count())
                {
                    return false;
                }
                const ScriptValue& value = chunk.Constants[static_cast<SizeType>(literal.first)];
                if (value.Type() != ScriptType::Number)
                {
                    return false;
                }
                UInt64 bits = 0;
                const Float64 number = value.AsNumber();
                std::memcpy(&bits, &number, sizeof(bits));
                if (bits != literal.second)
                {
                    return false;
                }
            }
            if (block.StringAppendIdiom)
            {
                // 追加字面量参与语义：常量池里的字符串必须与编译时字节一致。
                const Int32 index = block.StringAppend.LiteralConstant;
                if (index < 0 || static_cast<SizeType>(index) >= chunk.Constants.Count())
                {
                    return false;
                }
                const ScriptValue& value = chunk.Constants[static_cast<SizeType>(index)];
                if (value.Type() != ScriptType::String)
                {
                    return false;
                }
                const String text = value.AsString();
                if (text.Length() != block.StringAppend.Literal.size() ||
                    std::memcmp(text.Data(), block.StringAppend.Literal.data(),
                                block.StringAppend.Literal.size()) != 0)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>已编译循环代码块（持有可执行内存）。</summary>
        std::vector<std::unique_ptr<ScriptJitBlock>> blocks_;
        /// <summary>已编译的数值函数。</summary>
        std::vector<std::unique_ptr<ScriptJitFunctionBlock>> functionBlocks_;
        /// <summary>已判定为非纯数值函数的字节码块（仅做指针比较）。</summary>
        std::vector<const ScriptChunk*> rejectedFunctions_;
        /// <summary>运行统计。</summary>
        ScriptJitStatistics statistics_;
        /// <summary>热点编译阈值。</summary>
        UInt32 hotThreshold_ = 256;
        /// <summary>入口守卫失败上限。</summary>
        UInt32 maxDeopts_ = 4;
    };
}  // namespace ASL::Scripting
