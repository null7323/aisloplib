#pragma once

// ============================================================================
//  ASL/Scripting/Scripting.h
//  脚本引擎门类汇总头 —— 运行时编译并执行 JavaScript / TypeScript / Lua
//
//  内容
//  --------------------------------------------------------------------------
//    * ScriptValue.h          —— 动态值、句柄对象池、内建函数与宿主函数注册
//    * NameTable.h            —— 名字驻留表与槽式全局表（专用设施）
//    * Bytecode.h             —— 指令集、字节码块、编译产物、Chunk 构造器
//    * BytecodeVerifier.h     —— 执行前的静态字节码安全校验
//    * Optimizer.h            —— 字节码后处理优化（superinstruction 融合、跳转压缩）
//    * HotPath.h              —— 基本块计划与可选的热点采样报告
//    * Disassembler.h          —— 反汇编与静态指令统计（不在 VM 热路径插桩）
//    * VirtualMachine.h       —— 栈式 VM、调用帧、执行预算与错误保护
//    * JavaScriptCompiler.h   —— JS / TS 前端（类型注解擦除与静态检查）
//    * LuaCompiler.h          —— Lua 前端（1-based 表、.. 连接、# 长度）
//    * ScriptEngine.h         —— 门面：Compile / Execute / Run / 宿主绑定
//    * EventLoop.h            —— 脚本事件循环（微任务 + 定时器，可注入时钟）
//    * Promise.h              —— Promises/A+ 子集（then/catch 链 + 微任务派发，第 141 轮）
//    * NativeBinding.h        —— 类型安全的宿主绑定（函数 / 值 / C++ 对象方法）
//    * GraphicsBinding.h      —— 可选扩展：把 Graphics::Ui 暴露成脚本 `ui` 对象
//    * CronBridge.h           —— 可选扩展：Cron 调度 → 脚本回调（依赖 Time 门类）
//                                （搭界面 / 渲染 PNG / 开窗），需显式包含与安装
//
//  两套前端编译到同一字节码、共用同一个 VM 与宿主函数表；
//  编译与执行分离，编译产物可缓存复用。头文件均为 header-only。
//
//  标准库（ScriptRuntime::InstallStandardLibrary）
//  --------------------------------------------------------------------------
//  按 **函数式** 形式提供（接收者作为第一个参数），与既有的 push / len / str
//  一致；命名空间对象的字段可直接调用（走对象字段 → Native 值这条路径）。
//
//      字符串  split(s, sep) · join(a, sep) · trim(s) · upper(s) · lower(s)
//              substr(s, start, len) · indexOf(容器, 值) · replace(s, from, to)
//              repeat(s, n)
//      数组    push(a, ...) · pop(a) · shift(a) · slice(a, start, end)
//              reverse(a) · sort(a) · indexOf(a, v)
//      数值    parseInt(s[, radix]) · parseFloat(s) · isNaN(x) · isFinite(x)
//              round / trunc / sign / pow / log / exp / sin / cos / tan /
//              atan2 / hypot / random
//      命名空间 Math.{abs,floor,ceil,sqrt,min,max,round,trunc,sign,pow,log,exp,
//                    sin,cos,tan,atan2,hypot,random,PI,E}
//              JSON.{stringify,parse} · Object.{keys,values}
//
//  值布局：`ScriptValue` 为 16 字节（1 字节 tag + 8 字节 payload + 尾部对齐），
//  字符串走共享缓冲，所以拷贝是位拷贝。去掉历史上从未参与语义的 4 字节
//  padding 后，操作数栈 / 局部槽每格的内存流量降 1/3；同机 A/B 实测
//  loop accumulate -25%、object field -24%、closure counter -8%。
// ============================================================================

#include "Bytecode.h"
#include "BytecodeVerifier.h"
#include "Disassembler.h"
#include "HotPath.h"
#include "JavaScriptCompiler.h"
#include "NameTable.h"
#include "LuaCompiler.h"
#include "NativeBinding.h"
#include "Optimizer.h"
#include "ScriptEngine.h"
#include "EventLoop.h"
#include "Promise.h"
#include "ScriptValue.h"
#include "VirtualMachine.h"
#include "RegisterMachine.h"
#include "SchemeInterpreter.h"
#include "ForthInterpreter.h"
#include "ScriptSourceMap.h"
#include "ScriptDiagnosticFormatter.h"
#include "ScriptRepl.h"
#include "ScriptModuleCache.h"
#include "ScriptTemplate.h"
#include "ScriptAssert.h"
#include "ScriptBenchmark.h"
#include "ScriptBatchRunner.h"
#include "BytecodeDiff.h"
#include "ScriptValueFormatter.h"
#include "RegisterOptimizer.h"
#include "ScriptSession.h"

// ---- 合并自 Scripting/BytecodeVerifyFast.h ----
// ============================================================================
//  ASL/Scripting/BytecodeVerifyFast.h
//  字节码栈深度校验：宽度表推进 + 栈实效累加与上下界检查
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  虚拟机加载外部字节码前必须确认每条指令的栈深度变化不会下溢或超过
//  帧上限，否则会在运行中破坏栈指针。本文件同时接受操作码宽度表和栈
//  实效表，单遍累加深度并记录峰值：下溢、非法操作码、截断指令与超限
//  均立即返回 false，调用方无需构造完整反汇编结果。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>字节码栈深度静态校验工具。</summary>
    class BytecodeVerifyFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BytecodeVerifyFast() = delete;

        /// <summary>检查栈实效表中每项是否处于 -8..8。</summary>
        /// <param name="effects">栈实效数组。</param>
        /// <param name="count">表长度。</param>
        /// <returns>全部合法返回 true。</returns>
        [[nodiscard]] static bool IsValidEffectTable(const Int8* effects,
                                                       SizeType count) noexcept
        {
            if (effects == nullptr || count == 0) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (effects[i] < -8 || effects[i] > 8) { return false; }
            }
            return true;
        }

        /// <summary>计算字节码执行后的峰值与末尾栈深。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <param name="effects">栈实效表。</param>
        /// <param name="effectCount">栈实效表长度。</param>
        /// <param name="initialDepth">初始栈深。</param>
        /// <param name="maxDepth">成功时写入执行期间峰值栈深。</param>
        /// <param name="finalDepth">成功时写入末尾栈深。</param>
        /// <returns>无下溢、截断与非法操作码返回 true；失败不改输出。</returns>
        [[nodiscard]] static bool Compute(const UInt8* code, SizeType length,
                                            const UInt8* widths,
                                            SizeType widthCount,
                                            const Int8* effects,
                                            SizeType effectCount,
                                            SizeType initialDepth,
                                            SizeType& maxDepth,
                                            SizeType& finalDepth) noexcept
        {
            if ((length != 0 && (code == nullptr || widths == nullptr ||
                                 effects == nullptr)) ||
                widthCount == 0 || effectCount == 0 ||
                initialDepth > static_cast<SizeType>(0x7FFFFFFFu))
            {
                return false;
            }
            SizeType depth = initialDepth;
            SizeType peak = initialDepth;
            SizeType pc = 0;
            while (pc < length)
            {
                const UInt8 op = code[pc];
                if (static_cast<SizeType>(op) >= widthCount ||
                    static_cast<SizeType>(op) >= effectCount)
                {
                    return false;
                }
                const SizeType width = widths[op];
                if (width == 0 || width > 8 || width > length - pc)
                {
                    return false;
                }
                const int delta = effects[op];
                if (delta < 0)
                {
                    const SizeType pop = static_cast<SizeType>(-delta);
                    if (pop > depth) { return false; }
                    depth -= pop;
                }
                else
                {
                    depth += static_cast<SizeType>(delta);
                }
                if (depth > peak) { peak = depth; }
                pc += width;
            }
            maxDepth = peak;
            finalDepth = depth;
            return true;
        }

        /// <summary>校验字节码栈深不越过指定上限。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <param name="effects">栈实效表。</param>
        /// <param name="effectCount">栈实效表长度。</param>
        /// <param name="initialDepth">初始栈深。</param>
        /// <param name="allowedMaxDepth">允许的最大栈深。</param>
        /// <param name="finalDepth">成功时写入末尾栈深。</param>
        /// <returns>合法且峰值不超过 allowedMaxDepth 返回 true。</returns>
        [[nodiscard]] static bool Verify(const UInt8* code, SizeType length,
                                           const UInt8* widths,
                                           SizeType widthCount,
                                           const Int8* effects,
                                           SizeType effectCount,
                                           SizeType initialDepth,
                                           SizeType allowedMaxDepth,
                                           SizeType& finalDepth) noexcept
        {
            SizeType peak = 0;
            if (!Compute(code, length, widths, widthCount, effects, effectCount,
                         initialDepth, peak, finalDepth))
            {
                return false;
            }
            return peak <= allowedMaxDepth;
        }
    };
}  // namespace ASL::Scripting

// ---- 合并自 Scripting/BytecodeWalkFast.h ----
// ============================================================================
//  ASL/Scripting/BytecodeWalkFast.h
//  字节码宽度表遍历：单遍指令计数、对齐检查与操作码统计
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  反汇编、校验器与热点扫描都需要按操作码宽度表从字节码流逐条推进。
//  每次手写 switch 解析宽度会重复边界判断且容易漏掉截断指令；本文件
//  接受调用方提供的 256 项宽度表，单遍推进 pc，提供指令数、完整性、
//  指定操作码计数与下一条定位，全部无分配且不依赖具体 VM 指令枚举。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>按外部宽度表遍历字节码的工具。</summary>
    class BytecodeWalkFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BytecodeWalkFast() = delete;

        /// <summary>检查宽度表中每项是否在 1..8 字节范围内。</summary>
        /// <param name="widths">宽度表。</param>
        /// <param name="count">表长度。</param>
        /// <returns>全部有效返回 true；空指针或零长度返回 false。</returns>
        [[nodiscard]] static bool IsValidWidthTable(const UInt8* widths,
                                                      SizeType count) noexcept
        {
            if (widths == nullptr || count == 0) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (widths[i] == 0 || widths[i] > 8) { return false; }
            }
            return true;
        }

        /// <summary>从字节码缓冲读取下一条指令。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节码长度。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <param name="pc">读写程序计数器，成功时推进到下一条。</param>
        /// <param name="start">成功时写入本条指令起始偏移。</param>
        /// <param name="opcode">成功时写入操作码。</param>
        /// <returns>指令完整且操作码有效返回 true；越界返回 false。</returns>
        [[nodiscard]] static bool Next(const UInt8* code, SizeType length,
                                         const UInt8* widths, SizeType widthCount,
                                         SizeType& pc, SizeType& start,
                                         UInt8& opcode) noexcept
        {
            if (code == nullptr || widths == nullptr || pc >= length)
            {
                return false;
            }
            const UInt8 op = code[pc];
            if (static_cast<SizeType>(op) >= widthCount) { return false; }
            const SizeType width = widths[op];
            if (width == 0 || width > 8 || width > length - pc) { return false; }
            start = pc;
            opcode = op;
            pc += width;
            return true;
        }

        /// <summary>统计字节码中完整指令的条数。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <returns>指令条数；尾部截断或非法操作码时返回已解析条数。</returns>
        [[nodiscard]] static SizeType Count(const UInt8* code, SizeType length,
                                              const UInt8* widths,
                                              SizeType widthCount) noexcept
        {
            SizeType pc = 0;
            SizeType start = 0;
            UInt8 op = 0;
            SizeType instructions = 0;
            while (Next(code, length, widths, widthCount, pc, start, op))
            {
                ++instructions;
            }
            return instructions;
        }

        /// <summary>判断字节码能否被宽度表正好完整覆盖。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <returns>无截断且无非法操作码返回 true；空字节码返回 true。</returns>
        [[nodiscard]] static bool IsAligned(const UInt8* code, SizeType length,
                                              const UInt8* widths,
                                              SizeType widthCount) noexcept
        {
            SizeType pc = 0;
            SizeType start = 0;
            UInt8 op = 0;
            while (pc < length)
            {
                if (!Next(code, length, widths, widthCount, pc, start, op))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>统计指定操作码出现次数。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <param name="target">目标操作码。</param>
        /// <returns>完整指令中目标操作码出现次数。</returns>
        [[nodiscard]] static SizeType CountOpcode(const UInt8* code,
                                                    SizeType length,
                                                    const UInt8* widths,
                                                    SizeType widthCount,
                                                    UInt8 target) noexcept
        {
            SizeType pc = 0;
            SizeType start = 0;
            UInt8 op = 0;
            SizeType total = 0;
            while (Next(code, length, widths, widthCount, pc, start, op))
            {
                if (op == target) { ++total; }
            }
            return total;
        }
    };
}  // namespace ASL::Scripting

// ---- 合并自 Scripting/DebugLineMapFast.h ----
// ============================================================================
//  ASL/Scripting/DebugLineMapFast.h
//  调试行号映射表：按程序计数器二分查找源码行/列与行段范围
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  断点命中与异常堆栈需要把字节码 PC 映射回源码行号。行映射表按 PC
//  升序保存，线性查找在长脚本上代价高；本文件对外部条目数组执行二分
//  查找得到最近的前驱行记录，并支持查询同一源码行对应的 PC 区间。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>一条 PC 到源码位置的映射记录。</summary>
    struct DebugLineEntry
    {
        /// <summary>字节码程序计数器。</summary>
        UInt32 Pc = 0;
        /// <summary>1 基源码行号。</summary>
        UInt32 Line = 0;
        /// <summary>0 基列号。</summary>
        UInt16 Column = 0;
    };

    /// <summary>PC/源码行映射表的二分查询工具。</summary>
    class DebugLineMapFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DebugLineMapFast() = delete;

        /// <summary>判断行映射表是否按 PC 升序。</summary>
        /// <param name="entries">映射数组。</param>
        /// <param name="count">条目数。</param>
        /// <returns>升序或空表返回 true。</returns>
        [[nodiscard]] static bool IsSorted(const DebugLineEntry* entries,
                                             SizeType count) noexcept
        {
            if (entries == nullptr || count < 2) { return true; }
            for (SizeType i = 1; i < count; ++i)
            {
                if (entries[i].Pc < entries[i - 1].Pc) { return false; }
            }
            return true;
        }

        /// <summary>查找不超过 pc 的最后一条映射记录。</summary>
        /// <param name="entries">升序映射数组。</param>
        /// <param name="count">条目数。</param>
        /// <param name="pc">字节码程序计数器。</param>
        /// <param name="entry">成功时写入匹配记录。</param>
        /// <returns>存在前驱记录返回 true；空表或 pc 小于首条返回 false。</returns>
        [[nodiscard]] static bool Lookup(const DebugLineEntry* entries,
                                           SizeType count, UInt32 pc,
                                           DebugLineEntry& entry) noexcept
        {
            if (entries == nullptr || count == 0 || pc < entries[0].Pc)
            {
                return false;
            }
            SizeType low = 0;
            SizeType high = count;
            while (low + 1 < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (entries[mid].Pc <= pc) { low = mid; }
                else { high = mid; }
            }
            entry = entries[low];
            return true;
        }

        /// <summary>查询 pc 对应的源码行列。</summary>
        /// <param name="entries">升序映射数组。</param>
        /// <param name="count">条目数。</param>
        /// <param name="pc">字节码程序计数器。</param>
        /// <param name="line">成功时写入 1 基行号。</param>
        /// <param name="column">成功时写入 0 基列号。</param>
        /// <returns>存在前驱记录返回 true。</returns>
        [[nodiscard]] static bool LineForPc(const DebugLineEntry* entries,
                                              SizeType count, UInt32 pc,
                                              UInt32& line,
                                              UInt16& column) noexcept
        {
            DebugLineEntry entry;
            if (!Lookup(entries, count, pc, entry)) { return false; }
            line = entry.Line;
            column = entry.Column;
            return true;
        }

        /// <summary>计算指定源码行在映射表中覆盖的 PC 区间。</summary>
        /// <param name="entries">升序映射数组。</param>
        /// <param name="count">条目数。</param>
        /// <param name="line">目标 1 基行号。</param>
        /// <param name="beginPc">成功时写入最小 PC。</param>
        /// <param name="endPc">成功时写入下一条映射 PC 或最后一条 PC+1。</param>
        /// <returns>该行存在映射记录返回 true。</returns>
        [[nodiscard]] static bool SpanForLine(const DebugLineEntry* entries,
                                                SizeType count, UInt32 line,
                                                UInt32& beginPc,
                                                UInt32& endPc) noexcept
        {
            if (entries == nullptr || count == 0) { return false; }
            SizeType first = count;
            for (SizeType i = 0; i < count; ++i)
            {
                if (entries[i].Line == line)
                {
                    first = i;
                    break;
                }
            }
            if (first == count) { return false; }
            beginPc = entries[first].Pc;
            SizeType last = first;
            while (last + 1 < count && entries[last + 1].Line == line) { ++last; }
            if (last + 1 < count) { endPc = entries[last + 1].Pc; }
            else { endPc = entries[last].Pc + 1u; }
            return true;
        }
    };
}  // namespace ASL::Scripting

// ---- 合并自 Scripting/InstructionOffsetFast.h ----
// ============================================================================
//  ASL/Scripting/InstructionOffsetFast.h
//  指令起点偏移表：一次宽度遍历建表并支持 PC/下标双向定位
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  调试器、反汇编器与热点分析常需要在 PC 字节偏移与"第几条指令"之间
//  反复转换。每次从零遍历字节码是 O(n)；本文件按宽度表一次建立升序
//  起点数组，之后精确查找、最近前驱与顺序读取均为 O(1) 或 O(log n)，
//  不允许非法/截断字节码进入结果表。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>字节码指令起点偏移表构建与查询工具。</summary>
    class InstructionOffsetFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InstructionOffsetFast() = delete;

        /// <summary>按宽度表构建每条指令的起始偏移。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <param name="offsets">输出起点数组，最多写 capacity 项。</param>
        /// <param name="capacity">输出数组容量。</param>
        /// <returns>总指令数；字节码非法或截断返回 0。</returns>
        [[nodiscard]] static SizeType Build(const UInt8* code, SizeType length,
                                              const UInt8* widths,
                                              SizeType widthCount,
                                              UInt32* offsets,
                                              SizeType capacity) noexcept
        {
            if (length != 0 && (code == nullptr || widths == nullptr))
            {
                return 0;
            }
            SizeType count = 0;
            SizeType pc = 0;
            while (pc < length)
            {
                const UInt8 op = code[pc];
                if (static_cast<SizeType>(op) >= widthCount) { return 0; }
                const SizeType width = widths[op];
                if (width == 0 || width > 8 || width > length - pc) { return 0; }
                if (count < capacity) { offsets[count] = static_cast<UInt32>(pc); }
                ++count;
                pc += width;
            }
            return count;
        }

        /// <summary>查找指令起点正好等于 pc 的指令下标。</summary>
        /// <param name="offsets">升序起点数组。</param>
        /// <param name="count">指令条数。</param>
        /// <param name="pc">目标字节偏移。</param>
        /// <returns>找到返回下标；未找到返回 count。</returns>
        [[nodiscard]] static SizeType IndexOfPc(const UInt32* offsets,
                                                  SizeType count,
                                                  UInt32 pc) noexcept
        {
            if (offsets == nullptr || count == 0) { return count; }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (offsets[mid] < pc) { low = mid + 1; }
                else { high = mid; }
            }
            return (low < count && offsets[low] == pc) ? low : count;
        }

        /// <summary>按下标读取指令起始偏移。</summary>
        /// <param name="offsets">起点数组。</param>
        /// <param name="count">指令条数。</param>
        /// <param name="index">指令下标。</param>
        /// <param name="pc">成功时写入起始偏移。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] static bool PcAt(const UInt32* offsets, SizeType count,
                                         SizeType index, UInt32& pc) noexcept
        {
            if (offsets == nullptr || index >= count) { return false; }
            pc = offsets[index];
            return true;
        }

        /// <summary>查找起点不超过 pc 的最后一条指令。</summary>
        /// <param name="offsets">升序起点数组。</param>
        /// <param name="count">指令条数。</param>
        /// <param name="pc">目标字节偏移。</param>
        /// <param name="pcOut">成功时写入该指令起点。</param>
        /// <param name="index">成功时写入该指令下标。</param>
        /// <returns>存在前驱指令返回 true。</returns>
        [[nodiscard]] static bool NearestBefore(const UInt32* offsets,
                                                  SizeType count, UInt32 pc,
                                                  UInt32& pcOut,
                                                  SizeType& index) noexcept
        {
            if (offsets == nullptr || count == 0 || pc < offsets[0])
            {
                return false;
            }
            SizeType low = 0;
            SizeType high = count;
            while (low + 1 < high)
            {
                const SizeType mid = low + (high - low) / 2;
                if (offsets[mid] <= pc) { low = mid; }
                else { high = mid; }
            }
            pcOut = offsets[low];
            index = low;
            return true;
        }
    };
}  // namespace ASL::Scripting

// ---- 合并自 Scripting/JumpPatchFast.h ----
// ============================================================================
//  ASL/Scripting/JumpPatchFast.h
//  前向跳转回填表：记录补丁点、校验范围并一次写回绝对目标
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  单次遍字节码生成遇到前向跳转时，目标地址尚未确定，需要暂存补丁点，
//  等标签确定再把 32 位目标写入指令的操作数字段。本文件用紧凑的
//  (Site, Target) 数组管理补丁，支持去重记录、范围校验、按站点查询
//  与小端绝对地址回填，全部无内部分配。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>单个跳转回填点：指令操作数起始偏移与目标偏移。</summary>
    struct JumpPatch
    {
        /// <summary>待写入目标的字节起始偏移。</summary>
        SizeType Site = 0;
        /// <summary>目标字节码偏移。</summary>
        SizeType Target = 0;
    };

    /// <summary>跳转回填记录与写入工具。</summary>
    class JumpPatchFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JumpPatchFast() = delete;

        /// <summary>记录一个跳转补丁点（同 Site 重复时忽略）。</summary>
        /// <param name="patches">补丁数组。</param>
        /// <param name="count">当前补丁数量，成功时加 1。</param>
        /// <param name="capacity">补丁数组容量。</param>
        /// <param name="site">操作数字节偏移。</param>
        /// <param name="target">目标字节码偏移。</param>
        /// <returns>成功记录返回 true；满、空指针或重复站点返回 false。</returns>
        [[nodiscard]] static bool Record(JumpPatch* patches, SizeType& count,
                                           SizeType capacity, SizeType site,
                                           SizeType target) noexcept
        {
            if (patches == nullptr || count >= capacity) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (patches[i].Site == site) { return false; }
            }
            patches[count].Site = site;
            patches[count].Target = target;
            ++count;
            return true;
        }

        /// <summary>按站点查找目标偏移。</summary>
        /// <param name="patches">补丁数组。</param>
        /// <param name="count">补丁数量。</param>
        /// <param name="site">操作数字节偏移。</param>
        /// <param name="target">成功时写入目标偏移。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Resolve(const JumpPatch* patches,
                                            SizeType count, SizeType site,
                                            SizeType& target) noexcept
        {
            if (patches == nullptr) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (patches[i].Site == site)
                {
                    target = patches[i].Target;
                    return true;
                }
            }
            return false;
        }

        /// <summary>统计指向同一目标的补丁数。</summary>
        /// <param name="patches">补丁数组。</param>
        /// <param name="count">补丁数量。</param>
        /// <param name="target">目标字节码偏移。</param>
        /// <returns>匹配数量；空指针返回 0。</returns>
        [[nodiscard]] static SizeType CountTargeting(const JumpPatch* patches,
                                                       SizeType count,
                                                       SizeType target) noexcept
        {
            if (patches == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (patches[i].Target == target) { ++total; }
            }
            return total;
        }

        /// <summary>校验所有补丁的 4 字节写区与目标都在字节码范围内。</summary>
        /// <param name="codeLength">字节码总长度。</param>
        /// <param name="patches">补丁数组。</param>
        /// <param name="count">补丁数量。</param>
        /// <returns>全部合法返回 true；越界或空指针返回 false。</returns>
        [[nodiscard]] static bool Validate(SizeType codeLength,
                                             const JumpPatch* patches,
                                             SizeType count) noexcept
        {
            if (patches == nullptr) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (patches[i].Site > codeLength ||
                    codeLength - patches[i].Site < 4 ||
                    patches[i].Target >= codeLength)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>把全部补丁的小端 32 位绝对目标写入字节码。</summary>
        /// <param name="code">可写字节码缓冲。</param>
        /// <param name="codeLength">字节码总长度。</param>
        /// <param name="patches">补丁数组。</param>
        /// <param name="count">补丁数量。</param>
        /// <returns>全部合法并写入返回 true；失败时不修改字节码。</returns>
        [[nodiscard]] static bool Apply(UInt8* code, SizeType codeLength,
                                          const JumpPatch* patches,
                                          SizeType count) noexcept
        {
            if (code == nullptr || !Validate(codeLength, patches, count))
            {
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt32 target = static_cast<UInt32>(patches[i].Target);
                const SizeType site = patches[i].Site;
                code[site] = static_cast<UInt8>(target & 0xFFu);
                code[site + 1] = static_cast<UInt8>((target >> 8) & 0xFFu);
                code[site + 2] = static_cast<UInt8>((target >> 16) & 0xFFu);
                code[site + 3] = static_cast<UInt8>((target >> 24) & 0xFFu);
            }
            return true;
        }
    };
}  // namespace ASL::Scripting

// ---- 合并自 Scripting/ReadyQueueFast.h ----
// ============================================================================
//  ASL/Scripting/ReadyQueueFast.h
//  事件循环就绪队列：定长环形 UInt32 ID、O(1) 入队出队与线性移除
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  脚本事件循环与 Promise 调度器需要频繁把就绪任务 ID 入队并按 FIFO
//  取出。通用队列每次扩容可能移动元素；本文件在调用方提供的定长数组上
//  维护环形缓冲，容量固定、失败显式返回 false，并额外支持 Contains 与
//  Remove 用于取消尚未执行的任务。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>绑定外部数组的定长 FIFO 就绪 ID 队列。</summary>
    class ReadyQueueFast final
    {
    public:
        /// <summary>构造未绑定的空队列。</summary>
        ReadyQueueFast() noexcept = default;

        /// <summary>绑定外部缓冲并重置队列。</summary>
        /// <param name="storage">UInt32 数组。</param>
        /// <param name="capacity">容量，必须大于 0。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt32* storage, SizeType capacity) noexcept
        {
            if (storage == nullptr || capacity == 0) { return false; }
            storage_ = storage;
            capacity_ = capacity;
            Clear();
            return true;
        }

        /// <summary>清空队列（不改动底层数组）。</summary>
        void Clear() noexcept { head_ = 0; count_ = 0; }

        /// <summary>当前元素数。</summary>
        /// <returns>队列长度。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>队列容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>队列是否为空。</summary>
        /// <returns>长度为 0 返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return count_ == 0; }

        /// <summary>队列是否已满。</summary>
        /// <returns>长度等于容量返回 true。</returns>
        [[nodiscard]] bool IsFull() const noexcept
        {
            return storage_ == nullptr || count_ == capacity_;
        }

        /// <summary>入队一个任务 ID。</summary>
        /// <param name="id">任务 ID。</param>
        /// <returns>未满返回 true；未绑定或已满返回 false。</returns>
        [[nodiscard]] bool Push(UInt32 id) noexcept
        {
            if (storage_ == nullptr || count_ >= capacity_) { return false; }
            const SizeType tail = (head_ + count_) % capacity_;
            storage_[tail] = id;
            ++count_;
            return true;
        }

        /// <summary>出队最早入队的任务 ID。</summary>
        /// <param name="id">成功时写入任务 ID。</param>
        /// <returns>非空返回 true；空队列返回 false 且不改输出。</returns>
        [[nodiscard]] bool Pop(UInt32& id) noexcept
        {
            if (count_ == 0) { return false; }
            id = storage_[head_];
            head_ = (head_ + 1) % capacity_;
            --count_;
            return true;
        }

        /// <summary>读取队首元素而不出队。</summary>
        /// <param name="id">成功时写入任务 ID。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool Peek(UInt32& id) const noexcept
        {
            if (count_ == 0) { return false; }
            id = storage_[head_];
            return true;
        }

        /// <summary>判断队列是否包含指定 ID。</summary>
        /// <param name="id">目标 ID。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(UInt32 id) const noexcept
        {
            for (SizeType i = 0; i < count_; ++i)
            {
                if (storage_[(head_ + i) % capacity_] == id) { return true; }
            }
            return false;
        }

        /// <summary>移除队列中第一个匹配的 ID 并前移后续元素。</summary>
        /// <param name="id">目标 ID。</param>
        /// <returns>找到并移除返回 true；未找到返回 false。</returns>
        [[nodiscard]] bool Remove(UInt32 id) noexcept
        {
            for (SizeType i = 0; i < count_; ++i)
            {
                const SizeType pos = (head_ + i) % capacity_;
                if (storage_[pos] != id) { continue; }
                for (SizeType j = i; j + 1 < count_; ++j)
                {
                    const SizeType from = (head_ + j + 1) % capacity_;
                    const SizeType to = (head_ + j) % capacity_;
                    storage_[to] = storage_[from];
                }
                --count_;
                return true;
            }
            return false;
        }

    private:
        UInt32* storage_ = nullptr;
        SizeType capacity_ = 0;
        SizeType head_ = 0;
        SizeType count_ = 0;
    };
}  // namespace ASL::Scripting

// ---- 合并自 Scripting/RegisterSlotFast.h ----
// ============================================================================
//  ASL/Scripting/RegisterSlotFast.h
//  虚拟机寄存器槽与脏位图：按字批量标记、查询首个脏槽与提交清理
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  寄存器虚拟机与 JIT 写回阶段需要知道哪些寄存器槽被修改过。每次分配
//  一个 bool 数组会增加内存占用并逐项扫描；本文件把脏位压缩进 UInt32
//  位图，每次写寄存器只置一位，FirstDirty 按字跳过全零字，CommitAll
//  一次清零，适合数百个虚拟寄存器的高频写回。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>绑定外部寄存器数组与脏位图的寄存器文件。</summary>
    class RegisterSlotFast final
    {
    public:
        /// <summary>构造未绑定的寄存器文件。</summary>
        RegisterSlotFast() noexcept = default;

        /// <summary>绑定寄存器值数组与脏位图并清零脏位。</summary>
        /// <param name="values">UInt64 寄存器数组。</param>
        /// <param name="dirtyWords">脏位图数组，长度至少为 (slotCount+31)/32。</param>
        /// <param name="slotCount">寄存器个数。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt64* values, UInt32* dirtyWords,
                                  SizeType slotCount) noexcept
        {
            if (values == nullptr || dirtyWords == nullptr || slotCount == 0)
            {
                return false;
            }
            values_ = values;
            dirtyWords_ = dirtyWords;
            slotCount_ = slotCount;
            CommitAll();
            return true;
        }

        /// <summary>写入寄存器并置脏位。</summary>
        /// <param name="slot">寄存器下标。</param>
        /// <param name="value">写入值。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] bool Set(SizeType slot, UInt64 value) noexcept
        {
            if (values_ == nullptr || slot >= slotCount_) { return false; }
            values_[slot] = value;
            dirtyWords_[slot / 32] |= (1u << (slot % 32));
            return true;
        }

        /// <summary>读取寄存器值。</summary>
        /// <param name="slot">寄存器下标。</param>
        /// <param name="value">成功时写入寄存器值。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] bool Get(SizeType slot, UInt64& value) const noexcept
        {
            if (values_ == nullptr || slot >= slotCount_) { return false; }
            value = values_[slot];
            return true;
        }

        /// <summary>判断寄存器是否脏。</summary>
        /// <param name="slot">寄存器下标。</param>
        /// <returns>脏返回 true；越界返回 false。</returns>
        [[nodiscard]] bool IsDirty(SizeType slot) const noexcept
        {
            if (dirtyWords_ == nullptr || slot >= slotCount_) { return false; }
            return (dirtyWords_[slot / 32] & (1u << (slot % 32))) != 0;
        }

        /// <summary>清除单个寄存器的脏位。</summary>
        /// <param name="slot">寄存器下标。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] bool ClearDirty(SizeType slot) noexcept
        {
            if (dirtyWords_ == nullptr || slot >= slotCount_) { return false; }
            dirtyWords_[slot / 32] &= ~(1u << (slot % 32));
            return true;
        }

        /// <summary>查找从 from 起第一个脏寄存器。</summary>
        /// <param name="from">起始下标，超过寄存器个数时按末尾处理。</param>
        /// <param name="slot">成功时写入脏寄存器下标。</param>
        /// <returns>找到返回 true；无脏寄存器返回 false。</returns>
        [[nodiscard]] bool FirstDirty(SizeType from, SizeType& slot) const noexcept
        {
            if (dirtyWords_ == nullptr) { return false; }
            if (from >= slotCount_) { return false; }
            const SizeType wordCount = (slotCount_ + 31) / 32;
            SizeType word = from / 32;
            UInt32 mask = dirtyWords_[word] & (~0u << (from % 32));
            while (word < wordCount)
            {
                if (mask != 0)
                {
                    SizeType bit = 0;
                    while ((mask & 1u) == 0) { mask >>= 1; ++bit; }
                    const SizeType found = word * 32 + bit;
                    if (found < slotCount_) { slot = found; return true; }
                    return false;
                }
                ++word;
                if (word < wordCount) { mask = dirtyWords_[word]; }
            }
            return false;
        }

        /// <summary>统计脏寄存器个数。</summary>
        /// <returns>脏位为 1 的寄存器数量。</returns>
        [[nodiscard]] SizeType CountDirty() const noexcept
        {
            if (dirtyWords_ == nullptr) { return 0; }
            SizeType count = 0;
            const SizeType wordCount = (slotCount_ + 31) / 32;
            for (SizeType w = 0; w < wordCount; ++w)
            {
                UInt32 bits = dirtyWords_[w];
                if (w + 1 == wordCount && (slotCount_ % 32) != 0)
                {
                    bits &= (1u << (slotCount_ % 32)) - 1u;
                }
                while (bits != 0)
                {
                    bits &= bits - 1u;
                    ++count;
                }
            }
            return count;
        }

        /// <summary>清空所有脏位（模拟写回完成）。</summary>
        void CommitAll() noexcept
        {
            if (dirtyWords_ == nullptr) { return; }
            const SizeType wordCount = (slotCount_ + 31) / 32;
            for (SizeType w = 0; w < wordCount; ++w) { dirtyWords_[w] = 0; }
        }

        /// <summary>清零寄存器值与脏位。</summary>
        void Reset() noexcept
        {
            if (values_ == nullptr) { return; }
            for (SizeType i = 0; i < slotCount_; ++i) { values_[i] = 0; }
            CommitAll();
        }

    private:
        UInt64* values_ = nullptr;
        UInt32* dirtyWords_ = nullptr;
        SizeType slotCount_ = 0;
    };
}  // namespace ASL::Scripting

// ---- 合并自 Scripting/ScriptOperandFast.h ----
// ============================================================================
//  ASL/Scripting/ScriptOperandFast.h
//  虚拟机操作数字压缩与变长流：标签+56 位负载打包及紧凑读写
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  字节码常量索引、寄存器号与小立即数通常远小于 64 位，但固定宽度存储
//  会放大指令体积；类型标签又常与负载一起传递。本文件提供高 8 位标签
//  加低 56 位负载的单字打包，以及"标签 + 宽度 + 小端负载"的紧凑字节流
//  读写，按负载实际位数写 1..8 字节，失败不改游标。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>带类型标签的紧凑操作数打包与流读写工具。</summary>
    class ScriptOperandFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ScriptOperandFast() = delete;

        /// <summary>把 8 位标签与低 56 位负载打包为 UInt64。</summary>
        /// <param name="tag">操作类型标签。</param>
        /// <param name="payload">负载，仅低 56 位有效。</param>
        /// <returns>打包结果。</returns>
        [[nodiscard]] static UInt64 Pack(UInt8 tag, UInt64 payload) noexcept
        {
            return (static_cast<UInt64>(tag) << 56) | (payload & 0x00FFFFFFFFFFFFFFull);
        }

        /// <summary>提取打包操作数的标签。</summary>
        /// <param name="operand">打包值。</param>
        /// <returns>高 8 位标签。</returns>
        [[nodiscard]] static UInt8 Tag(UInt64 operand) noexcept
        {
            return static_cast<UInt8>(operand >> 56);
        }

        /// <summary>提取打包操作数的 56 位负载。</summary>
        /// <param name="operand">打包值。</param>
        /// <returns>低 56 位负载。</returns>
        [[nodiscard]] static UInt64 Payload(UInt64 operand) noexcept
        {
            return operand & 0x00FFFFFFFFFFFFFFull;
        }

        /// <summary>把三个 16 位寄存器号打包到一个 UInt64。</summary>
        /// <param name="first">第一操作数寄存器。</param>
        /// <param name="second">第二操作数寄存器。</param>
        /// <param name="third">目标寄存器。</param>
        /// <returns>每 16 位一槽的打包值。</returns>
        [[nodiscard]] static UInt64 PackRegisters(UInt16 first, UInt16 second,
                                                    UInt16 third) noexcept
        {
            return static_cast<UInt64>(first) |
                   (static_cast<UInt64>(second) << 16) |
                   (static_cast<UInt64>(third) << 32);
        }

        /// <summary>读取三寄存器打包值中的指定槽。</summary>
        /// <param name="packed">打包值。</param>
        /// <param name="index">槽序号 0..2。</param>
        /// <returns>对应 16 位寄存器号；越界返回 0。</returns>
        [[nodiscard]] static UInt16 RegisterAt(UInt64 packed,
                                                 SizeType index) noexcept
        {
            if (index >= 3) { return 0; }
            return static_cast<UInt16>((packed >> (index * 16)) & 0xFFFFu);
        }

        /// <summary>把标签与负载以最短小端形式写入字节流。</summary>
        /// <param name="buffer">输出缓冲。</param>
        /// <param name="capacity">输出缓冲容量。</param>
        /// <param name="tag">标签字节。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>写入字节数（2..9）；空指针或容量不足返回 0 且不写缓冲。</returns>
        [[nodiscard]] static SizeType Write(UInt8* buffer, SizeType capacity,
                                              UInt8 tag, UInt64 payload) noexcept
        {
            if (buffer == nullptr) { return 0; }
            SizeType width = 1;
            while (width < 8 && (payload >> (width * 8)) != 0) { ++width; }
            const SizeType total = width + 2;
            if (total > capacity) { return 0; }
            buffer[0] = tag;
            buffer[1] = static_cast<UInt8>(width);
            for (SizeType i = 0; i < width; ++i)
            {
                buffer[2 + i] = static_cast<UInt8>((payload >> (i * 8)) & 0xFFu);
            }
            return total;
        }

        /// <summary>从字节流读取一个紧凑操作数。</summary>
        /// <param name="buffer">字节流。</param>
        /// <param name="length">可用字节数。</param>
        /// <param name="offset">读写偏移，成功时推进。</param>
        /// <param name="tag">成功时写入标签。</param>
        /// <param name="payload">成功时写入负载。</param>
        /// <returns>读取成功返回 true；宽度非法或截断返回 false 且偏移不变。</returns>
        [[nodiscard]] static bool Read(const UInt8* buffer, SizeType length,
                                         SizeType& offset, UInt8& tag,
                                         UInt64& payload) noexcept
        {
            if (buffer == nullptr || offset + 2 > length ||
                offset + 2 < offset)
            {
                return false;
            }
            const UInt8 width = buffer[offset + 1];
            if (width == 0 || width > 8 || offset + 2 + width > length)
            {
                return false;
            }
            UInt64 value = 0;
            for (SizeType i = 0; i < width; ++i)
            {
                value |= static_cast<UInt64>(buffer[offset + 2 + i]) << (i * 8);
            }
            tag = buffer[offset];
            payload = value;
            offset += 2 + width;
            return true;
        }
    };
}  // namespace ASL::Scripting

// ---- 合并自 Scripting/StackFrameFast.h ----
// ============================================================================
//  ASL/Scripting/StackFrameFast.h
//  固定容量调用栈帧：返回地址与寄存器基址分离存储、批量回退
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  栈式虚拟机每次函数调用需要保存返回 pc 与局部变量基址。把帧对象作为
//  单个大结构压栈会复制无用负载；本文件在调用方提供的两个定长数组中
//  并行存放返回地址与基址，Push/Pop 只写两项，UnwindTo 一次回退多层，
//  零动态分配且容量上限显式检查。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>绑定外部数组的定长调用栈帧集合。</summary>
    class StackFrameFast final
    {
    public:
        /// <summary>构造未绑定的空栈。</summary>
        StackFrameFast() noexcept = default;

        /// <summary>绑定调用方提供的返回地址与基址数组。</summary>
        /// <param name="returnPcs">返回程序计数器数组。</param>
        /// <param name="baseSlots">局部变量基址数组。</param>
        /// <param name="capacity">帧容量，两个数组均须至少容纳该长度。</param>
        /// <returns>参数合法并清空栈返回 true。</returns>
        [[nodiscard]] bool Bind(UInt32* returnPcs, UInt32* baseSlots,
                                  SizeType capacity) noexcept
        {
            if (returnPcs == nullptr || baseSlots == nullptr || capacity == 0)
            {
                return false;
            }
            returnPcs_ = returnPcs;
            baseSlots_ = baseSlots;
            capacity_ = capacity;
            depth_ = 0;
            return true;
        }

        /// <summary>清空栈帧计数（不改动数组内容）。</summary>
        void Clear() noexcept { depth_ = 0; }

        /// <summary>当前栈深。</summary>
        /// <returns>活动帧数。</returns>
        [[nodiscard]] SizeType Depth() const noexcept { return depth_; }

        /// <summary>栈容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>栈是否为空。</summary>
        /// <returns>深度为 0 返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return depth_ == 0; }

        /// <summary>压入一帧。</summary>
        /// <param name="returnPc">返回程序计数器。</param>
        /// <param name="baseSlot">局部变量基址。</param>
        /// <returns>未绑定或已满返回 false；成功返回 true。</returns>
        [[nodiscard]] bool Push(UInt32 returnPc, UInt32 baseSlot) noexcept
        {
            if (returnPcs_ == nullptr || depth_ >= capacity_) { return false; }
            returnPcs_[depth_] = returnPc;
            baseSlots_[depth_] = baseSlot;
            ++depth_;
            return true;
        }

        /// <summary>弹出栈顶帧。</summary>
        /// <param name="returnPc">成功时写入返回程序计数器。</param>
        /// <param name="baseSlot">成功时写入局部变量基址。</param>
        /// <returns>栈非空返回 true；空栈返回 false 且输出不变。</returns>
        [[nodiscard]] bool Pop(UInt32& returnPc, UInt32& baseSlot) noexcept
        {
            if (depth_ == 0) { return false; }
            --depth_;
            returnPc = returnPcs_[depth_];
            baseSlot = baseSlots_[depth_];
            return true;
        }

        /// <summary>读取栈顶帧而不弹出。</summary>
        /// <param name="returnPc">成功时写入返回程序计数器。</param>
        /// <param name="baseSlot">成功时写入局部变量基址。</param>
        /// <returns>栈非空返回 true。</returns>
        [[nodiscard]] bool Peek(UInt32& returnPc, UInt32& baseSlot) const noexcept
        {
            if (depth_ == 0) { return false; }
            returnPc = returnPcs_[depth_ - 1];
            baseSlot = baseSlots_[depth_ - 1];
            return true;
        }

        /// <summary>将栈回退到指定深度。</summary>
        /// <param name="targetDepth">目标深度，大于当前深度时不改动。</param>
        /// <returns>目标深度不超过当前深度返回 true。</returns>
        [[nodiscard]] bool UnwindTo(SizeType targetDepth) noexcept
        {
            if (targetDepth > depth_) { return false; }
            depth_ = targetDepth;
            return true;
        }

    private:
        UInt32* returnPcs_ = nullptr;
        UInt32* baseSlots_ = nullptr;
        SizeType capacity_ = 0;
        SizeType depth_ = 0;
    };
}  // namespace ASL::Scripting

// ---- 合并自 Scripting/StringInternFast.h ----
// ============================================================================
//  ASL/Scripting/StringInternFast.h
//  脚本名称字符串驻留：FNV 哈希 + 外部视图数组去重与删除
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  脚本编译器与名称表会反复遇到相同的标识符、文件名与属性键。每次都按
//  完整字符串比较会放大 O(n²) 成本；本文件在调用方提供的视图与哈希数组
//  上缓存 FNV 哈希，先比哈希再比内容，重复名称直接返回原 ID，新名称追加
//  到表尾，容量用尽或空指针时返回哨兵值且不修改表。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Scripting
{
    /// <summary>基于外部数组的字符串驻留工具。</summary>
    class StringInternFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StringInternFast() = delete;

        /// <summary>计算字符串视图的 32 位 FNV-1a 哈希。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>哈希值；空视图返回偏移基数。</returns>
        [[nodiscard]] static UInt32 Hash(StringView text) noexcept
        {
            UInt32 state = 2166136261u;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                state ^= static_cast<UInt32>(static_cast<unsigned char>(text[i]));
                state *= 16777619u;
            }
            return state;
        }

        /// <summary>在驻留表中查找文本。</summary>
        /// <param name="entries">已驻留字符串视图数组。</param>
        /// <param name="hashes">对应的哈希数组。</param>
        /// <param name="count">已驻留项数。</param>
        /// <param name="key">查找文本。</param>
        /// <param name="hash">预先计算的 key 哈希（可用 Hash 获得）。</param>
        /// <returns>找到返回下标；未找到返回 count。</returns>
        [[nodiscard]] static SizeType Find(const StringView* entries,
                                             const UInt32* hashes,
                                             SizeType count, StringView key,
                                             UInt32 hash) noexcept
        {
            if (entries == nullptr || hashes == nullptr) { return count; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (hashes[i] == hash && entries[i] == key) { return i; }
            }
            return count;
        }

        /// <summary>查找或追加字符串，返回稳定驻留下标。</summary>
        /// <param name="entries">字符串视图数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="count">当前项数，追加成功时加 1。</param>
        /// <param name="capacity">数组容量。</param>
        /// <param name="key">待驻留文本。</param>
        /// <returns>驻留下标；表满或参数非法时返回当前 count 且不修改。</returns>
        [[nodiscard]] static SizeType Intern(StringView* entries, UInt32* hashes,
                                               SizeType& count, SizeType capacity,
                                               StringView key)
        {
            if (entries == nullptr || hashes == nullptr || count >= capacity)
            {
                return count;
            }
            const UInt32 hash = Hash(key);
            const SizeType existing = Find(entries, hashes, count, key, hash);
            if (existing < count) { return existing; }
            entries[count] = key;
            hashes[count] = hash;
            const SizeType id = count;
            ++count;
            return id;
        }

        /// <summary>按下标删除驻留项并前移后续元素。</summary>
        /// <param name="entries">字符串视图数组。</param>
        /// <param name="hashes">哈希数组。</param>
        /// <param name="count">当前项数，成功时减 1。</param>
        /// <param name="index">待删除下标。</param>
        /// <returns>下标合法返回 true。</returns>
        [[nodiscard]] static bool RemoveAt(StringView* entries, UInt32* hashes,
                                             SizeType& count,
                                             SizeType index) noexcept
        {
            if (entries == nullptr || hashes == nullptr || index >= count)
            {
                return false;
            }
            for (SizeType i = index; i + 1 < count; ++i)
            {
                entries[i] = entries[i + 1];
                hashes[i] = hashes[i + 1];
            }
            --count;
            return true;
        }
    };
}  // namespace ASL::Scripting
