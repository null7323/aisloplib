#pragma once

// ============================================================================
//  ASL/Scripting/Optimizer.h
//  字节码后处理优化：基本块内 superinstruction 融合 + 跳转链压缩
//
//  设计边界
//  --------------------------------------------------------------------------
//  * 只做**局部、可证明等价**的改写，不做跨基本块的常量传播或死代码消除；
//  * 不引入类型反馈，因此不会把 `a + 1` 强转成数值加法——B&gt;0 仍走 Add
//    语义（字符串左值按拼接），B&lt;0 才走减法（先转数值）；
//  * 融合只针对未提升的局部槽（提升后编译器发射的是 GetLocalCapture），
//    因此不与闭包环境冲突；
//  * 压缩指令数组时必须重映射所有跳转目标，否则回边会指到错误位置。
//
//  为什么不等 JIT
//  --------------------------------------------------------------------------
//  `i++` 在循环里是四连（GetLocal / Constant / Add|Sub / SetLocalDiscard），
//  融合成单条 IncLocal 后每次迭代少 3 次 opcode dispatch 与 3 次栈操作。
//  这在没有类型反馈、没有栈映射的阶段就能兑现，是 JIT 之前性价比最高的
//  一层；热点采样（HotPath）则继续为后续 trace JIT 提供依据。
// ============================================================================

#include "Bytecode.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>字节码后处理优化器。</summary>
    class ScriptOptimizer final
    {
    public:
        /// <summary>构造 <c>ScriptOptimizer</c>：按参数初始化实例。</summary>
        ScriptOptimizer() = delete;

        /// <summary>优化整个模块的所有 chunk。</summary>
        /// <param name="module">编译产物（就地修改）。</param>
        static void Optimize(ScriptModule& module)
        {
            for (ScriptChunk& chunk : module.Chunks)
            {
                // 常量折叠可能级联（3*4 → 12 后 2+12 → 14），
                // 每轮压缩一次跳转目标，最多三轮足以收敛常见表达式。
                for (Int32 foldPass = 0; foldPass < 3; ++foldPass)
                {
                    std::vector<UInt8> foldRemoved(chunk.Code.Count(), 0);
                    const std::vector<UInt8> foldLandings = JumpLandings(chunk);
                    if (!FoldConstants(chunk, foldRemoved, foldLandings)) { break; }
                    Compact(chunk, foldRemoved);
                }

                // 每个融合 pass 之后立即压缩，使后续 pass 看到连续的指令流，
                // 也让跳转落点表始终与当前下标一致。融合只依赖相邻指令形态，
                // 逐 pass 压缩不改变语义，反而避免多个 pass 共用删除标记时
                // 需要反复跨越已删除槽位。
                const auto runPass = [&](auto&& pass)
                {
                    std::vector<UInt8> removed(chunk.Code.Count(), 0);
                    const std::vector<UInt8> landings = JumpLandings(chunk);
                    pass(chunk, removed, landings);
                    Compact(chunk, removed);
                };
                runPass(FuseIncrements);
                runPass(FuseLocalArithmetic);
                runPass(FuseCalcLocalLocal);
                runPass(FuseLocalConstArithmetic);
                runPass(FuseGlobalArithmetic);
                runPass(FuseCallZero);
                runPass(FuseFieldIncrement);
                runPass(FuseGetIndexLocal);
                runPass(FuseGetIndexLocalToGlobal);
                runPass(FuseModLocalConst);
                runPass(FuseModLocalStore);
                runPass(FuseLocalConstExpression);
                runPass(FuseDupPair);
                runPass(FuseAddIndexConst);
                runPass(FuseCompareLocalConst);
                runPass(FuseGlobalCompareJump);
                runPass(FuseCompareLocalConstJump);
                runPass([&](ScriptChunk& c, std::vector<UInt8>& r, const std::vector<UInt8>& l)
                         { FuseJumpIfIndexBeyondLength(module, c, r, l); });
                runPass(FuseStackCompareJump);
                runPass(FuseIncLocalJump);
                runPass(FuseAddConstJump);
                runPass(FuseBinaryStore);
                runPass(FuseIndexUpdateAdd);
                runPass(FuseDiscard);
                ThreadJumps(chunk);
                SortSwitchTables(chunk);
            }
        }

    private:
        /// <summary>按 ECMAScript ToInt32 规则转换常量（NaN/无穷 → 0）。</summary>
        /// <param name="value">数值。</param>
        /// <returns>32 位结果。</returns>
        [[nodiscard]] static Int32 ToInt32Constant(Float64 value) noexcept
        {
            if (!std::isfinite(value)) { return 0; }
            const Float64 truncated = std::trunc(value);
            const Float64 modulo = std::fmod(truncated, 4294967296.0);
            const Float64 normalized = modulo < 0.0 ? modulo + 4294967296.0 : modulo;
            return static_cast<Int32>(static_cast<UInt32>(normalized));
        }

        /// <summary>折行相邻常量运算；成功改写返回 true。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="removed">删除标记（就地写入）。</param>
        /// <param name="landings">跳转落点表。</param>
        /// <returns>本轮是否发生改写。</returns>
        static bool FoldConstants(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                  const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            bool changed = false;
            for (SizeType i = 0; i < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::Constant) { continue; }
                // 取下一个未删除指令；跨过已折叠删除的指令。
                SizeType second = i + 1;
                while (second < count && removed[second] != 0) { ++second; }
                if (second >= count) { continue; }
                if (code[i].A < 0 ||
                    static_cast<SizeType>(code[i].A) >= chunk.Constants.Count())
                {
                    continue;
                }

                // 一元 Neg：Constant; Neg → Constant(-v)
                if (code[second].Op == OpCode::Neg)
                {
                    if (HasLandingIn(landings, second, second)) { continue; }
                    const ScriptValue& value = chunk.Constants[static_cast<SizeType>(code[i].A)];
                    if (value.Type() != ScriptType::Number) { continue; }
                    chunk.Constants.PushBack(
                        ScriptValue::Number(-value.AsNumber()));
                    code[i].A = static_cast<Int32>(chunk.Constants.Count() - 1);
                    removed[second] = 1;
                    changed = true;
                    continue;
                }

                if (code[second].Op != OpCode::Constant) { continue; }
                if (second + 1 >= count) { continue; }
                SizeType third = second + 1;
                while (third < count && removed[third] != 0) { ++third; }
                if (third >= count) { continue; }
                if (HasLandingIn(landings, second, third)) { continue; }
                if (code[second].A < 0 ||
                    static_cast<SizeType>(code[second].A) >= chunk.Constants.Count())
                {
                    continue;
                }

                const ScriptValue& left =
                    chunk.Constants[static_cast<SizeType>(code[i].A)];
                const ScriptValue& right =
                    chunk.Constants[static_cast<SizeType>(code[second].A)];
                ScriptValue folded;
                if (!TryFold(code[third].Op, left, right, folded)) { continue; }
                chunk.Constants.PushBack(folded);
                code[i].A = static_cast<Int32>(chunk.Constants.Count() - 1);
                removed[second] = 1;
                removed[third] = 1;
                changed = true;
            }
            return changed;
        }

        /// <summary>对两个常量执行可安全折叠的运算。</summary>
        /// <param name="op">运算。</param>
        /// <param name="left">左常量。</param>
        /// <param name="right">右常量。</param>
        /// <param name="result">折叠结果。</param>
        /// <returns>可折叠时 true。</returns>
        static bool TryFold(OpCode op, const ScriptValue& left, const ScriptValue& right,
                            ScriptValue& result)
        {
            if (left.Type() != ScriptType::Number ||
                right.Type() != ScriptType::Number)
            {
                return false;
            }
            const Float64 x = left.AsNumber();
            const Float64 y = right.AsNumber();
            switch (op)
            {
            case OpCode::Add: result = ScriptValue::Number(x + y); return true;
            case OpCode::Sub: result = ScriptValue::Number(x - y); return true;
            case OpCode::Mul: result = ScriptValue::Number(x * y); return true;
            case OpCode::Div: result = ScriptValue::Number(x / y); return true;
            case OpCode::FloorDiv: result = ScriptValue::Number(std::floor(x / y)); return true;
            case OpCode::Pow: result = ScriptValue::Number(std::pow(x, y)); return true;
            case OpCode::BitAnd:
                result = ScriptValue::Number(
                    static_cast<Float64>(ToInt32Constant(x) & ToInt32Constant(y)));
                return true;
            case OpCode::BitOr:
                result = ScriptValue::Number(
                    static_cast<Float64>(ToInt32Constant(x) | ToInt32Constant(y)));
                return true;
            case OpCode::BitXor:
                result = ScriptValue::Number(
                    static_cast<Float64>(ToInt32Constant(x) ^ ToInt32Constant(y)));
                return true;
            case OpCode::ShiftLeft:
            {
                const UInt32 shift = static_cast<UInt32>(ToInt32Constant(y)) & 31u;
                result = ScriptValue::Number(static_cast<Float64>(static_cast<Int32>(
                    static_cast<UInt32>(ToInt32Constant(x)) << shift)));
                return true;
            }
            case OpCode::ShiftRight:
            {
                const UInt32 shift = static_cast<UInt32>(ToInt32Constant(y)) & 31u;
                result = ScriptValue::Number(
                    static_cast<Float64>(ToInt32Constant(x) >> shift));
                return true;
            }
            case OpCode::ShiftRightUnsigned:
            {
                const UInt32 shift = static_cast<UInt32>(ToInt32Constant(y)) & 31u;
                result = ScriptValue::Number(static_cast<Float64>(
                    static_cast<UInt32>(ToInt32Constant(x)) >> shift));
                return true;
            }
            case OpCode::Equal: result = ScriptValue::Boolean(x == y); return true;
            case OpCode::NotEqual: result = ScriptValue::Boolean(x != y); return true;
            case OpCode::StrictEqual: result = ScriptValue::Boolean(x == y); return true;
            case OpCode::StrictNotEqual: result = ScriptValue::Boolean(x != y); return true;
            case OpCode::Less: result = ScriptValue::Boolean(x < y); return true;
            case OpCode::LessEqual: result = ScriptValue::Boolean(x <= y); return true;
            case OpCode::Greater: result = ScriptValue::Boolean(x > y); return true;
            case OpCode::GreaterEqual: result = ScriptValue::Boolean(x >= y); return true;
            default:
                return false;
            }
        }
        /// <summary>标出所有跳转落点（含 switch 表的目标）。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <returns>下标 i 为 1 表示有跳转指向第 i 条指令。</returns>
        [[nodiscard]] static std::vector<UInt8> JumpLandings(const ScriptChunk& chunk)
        {
            const SizeType count = chunk.Code.Count();
            std::vector<UInt8> landings(count + 1, 0);
            const auto mark = [&](Int32 target)
            {
                if (target >= 0 && static_cast<SizeType>(target) < landings.size())
                {
                    landings[static_cast<SizeType>(target)] = 1;
                }
            };
            for (const Instruction& instruction : chunk.Code)
            {
                if (IsJump(instruction.Op) || instruction.Op == OpCode::PushHandler)
                {
                    mark(instruction.A);
                }
            }
            for (const ScriptSwitchTable& table : chunk.SwitchTables)
            {
                for (Int32 target : table.Targets) { mark(target); }
                mark(table.DefaultTarget);
            }
            return landings;
        }

        /// <summary>融合区间内是否含有跳转落点。</summary>
        /// <param name="landings">跳转落点表。</param>
        /// <param name="first">被删指令区间的首下标。</param>
        /// <param name="last">被删指令区间的末下标。</param>
        /// <returns>含落点时 true，此时必须放弃融合。</returns>
        [[nodiscard]] static bool HasLandingIn(const std::vector<UInt8>& landings,
                                              SizeType first, SizeType last) noexcept
        {
            for (SizeType i = first; i <= last && i < landings.size(); ++i)
            {
                if (landings[i] != 0) { return true; }
            }
            return false;
        }

        /// <summary>是否为跳转指令。</summary>
        /// <param name="op">操作码。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] static bool IsJump(OpCode op) noexcept
        {
            switch (op)
            {
            case OpCode::Jump:
            case OpCode::JumpIfFalse:
            case OpCode::JumpIfFalseKeep:
            case OpCode::JumpIfTrueKeep:
            case OpCode::JumpIfNotNullishKeep:
            case OpCode::JumpIfIndexBeyondLength:
            case OpCode::JumpIfLocalCompareFalse:
            case OpCode::JumpIfGlobalCompareFalse:
            case OpCode::JumpIfCompareFalse:
            case OpCode::IncLocalJump:
            case OpCode::AddLocalConstJump:
            case OpCode::AddGlobalConstJump:
                return true;
            default:
                return false;
            }
        }

        /// <summary>把 ±1 的自增序列融合成 IncLocal。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="removed">删除标记（就地写入）。</param>
        /// <param name="landings">跳转落点表。</param>
        /// <remarks>
        /// 覆盖编译器实际生成的四种形态（slot 相同）：
        ///   1. GetLocal; Constant; Add|Sub; SetLocalDiscard        —— a = a ± 1
        ///   2. GetLocal; Constant; Add|Sub; SetLocal; Pop          —— ++a 作语句
        ///   3. GetLocal; Dup; Constant; Add|Sub; SetLocalDiscard; Pop —— a++ 作语句
        /// 形态 3 的 Dup 只为返回旧值，后面 Pop 已经把它丢掉，因此可以消除。
        /// 若旧值真被使用（没有 Pop），保留原序列不动。
        /// </remarks>
        static void FuseIncrements(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                   const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 3 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetLocal) { continue; }
                const Int32 slot = code[i].A;
                if (slot < 0) { continue; }

                SizeType cursor = i + 1;
                const bool hasDup = code[cursor].Op == OpCode::Dup;
                if (hasDup) { ++cursor; }
                if (cursor + 2 >= count) { continue; }
                if (code[cursor].Op != OpCode::Constant) { continue; }
                if (code[cursor + 1].Op != OpCode::Add && code[cursor + 1].Op != OpCode::Sub)
                {
                    continue;
                }
                if (code[cursor + 2].A != slot) { continue; }

                SizeType last = 0;
                bool fusible = false;
                if (code[cursor + 2].Op == OpCode::SetLocalDiscard)
                {
                    last = cursor + 2;
                    if (!hasDup) { fusible = true; }
                    else if (cursor + 3 < count && code[cursor + 3].Op == OpCode::Pop)
                    {
                        // 旧值随后被弹出，Dup 可以一并消除。
                        last = cursor + 3;
                        fusible = true;
                    }
                }
                else if (code[cursor + 2].Op == OpCode::SetLocal && !hasDup &&
                         cursor + 3 < count && code[cursor + 3].Op == OpCode::Pop)
                {
                    last = cursor + 3;
                    fusible = true;
                }
                if (!fusible) { continue; }
                // 被删除的指令若正好是某个跳转的目标，Compact 会把它重映射到
                // 融合指令之后，语义就变了；这种序列一律不融合。
                if (HasLandingIn(landings, i + 1, last)) { continue; }

                const Int32 constantIndex = code[cursor].A;
                if (constantIndex < 0 ||
                    static_cast<SizeType>(constantIndex) >= chunk.Constants.Count())
                {
                    continue;
                }
                const ScriptValue& constant =
                    chunk.Constants[static_cast<SizeType>(constantIndex)];
                if (constant.Type() != ScriptType::Number) { continue; }
                const Float64 delta = constant.AsNumber();
                if (delta != 1.0 && delta != -1.0) { continue; }

                const bool subtract = code[cursor + 1].Op == OpCode::Sub;
                code[i].Op = OpCode::IncLocal;
                code[i].A = slot;
                code[i].B = static_cast<Int32>(subtract ? -delta : delta);
                for (SizeType k = i + 1; k <= last; ++k) { removed[k] = 1; }
                i = last;
            }
        }

        /// <summary>把双局部槽算术写回融合成单条指令。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="removed">删除标记（就地写入）。</param>
        /// <param name="landings">跳转落点表。</param>
        /// <remarks>
        /// 形态：GetLocal lhs; GetLocal rhs; Add|Sub|Mul; SetLocalDiscard dst
        ///   或：...; SetLocal dst; Pop
        /// 融合后 dst = lhs op rhs，不改变操作数栈。这是 `s += i` / `c = a + b`
        /// 的常见形态，在循环里每次迭代可省 3 次 dispatch。
        /// 槽号必须都能放进 16 位，否则宁可保留原序列。
        /// </remarks>
        static void FuseLocalArithmetic(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                        const std::vector<UInt8>& landings)
        {
            // 高 16 位槽号若 >= 0x8000，(lhs<<16)|rhs 会溢出成负 Int32，
            // 而 VM / 验证器把负 B 视为非法操作数；这里统一收紧到 0x7FFF。
            constexpr UInt32 SlotLimit = 0x7FFFu;
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 3 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetLocal) { continue; }
                if (code[i + 1].Op != OpCode::GetLocal) { continue; }
                const OpCode arithmetic = code[i + 2].Op;
                if (arithmetic != OpCode::Add && arithmetic != OpCode::Sub &&
                    arithmetic != OpCode::Mul)
                {
                    continue;
                }

                SizeType last = 0;
                Int32 dst = -1;
                if (code[i + 3].Op == OpCode::SetLocalDiscard)
                {
                    dst = code[i + 3].A;
                    last = i + 3;
                }
                else if (code[i + 3].Op == OpCode::SetLocal &&
                         i + 4 < count && code[i + 4].Op == OpCode::Pop)
                {
                    dst = code[i + 3].A;
                    last = i + 4;
                }
                else
                {
                    continue;
                }

                const Int32 lhs = code[i].A;
                const Int32 rhs = code[i + 1].A;
                if (HasLandingIn(landings, i + 1, last)) { continue; }
                if (dst < 0 || lhs < 0 || rhs < 0 ||
                    static_cast<UInt32>(dst) > SlotLimit ||
                    static_cast<UInt32>(lhs) > SlotLimit ||
                    static_cast<UInt32>(rhs) > SlotLimit)
                {
                    continue;
                }

                switch (arithmetic)
                {
                case OpCode::Add: code[i].Op = OpCode::AddLocalLocal; break;
                case OpCode::Sub: code[i].Op = OpCode::SubLocalLocal; break;
                default:          code[i].Op = OpCode::MulLocalLocal; break;
                }
                code[i].A = dst;
                code[i].B = static_cast<Int32>((static_cast<UInt32>(lhs) << 16) |
                                               static_cast<UInt32>(rhs));
                for (SizeType k = i + 1; k <= last; ++k) { removed[k] = 1; }
                i = last;
            }
        }

        /// <summary>把局部槽数组取值四连融合成单条 GetIndexLocalLocal。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="removed">删除标记（就地写入）。</param>
        /// <param name="landings">跳转落点表。</param>
        /// <remarks>
        /// 形态：GetLocal array; GetLocal index; GetIndex; SetLocalDiscard dst
        ///   或：...; SetLocal dst; Pop
        /// 融合后 dst = array[index]，操作数栈净效果为零，与原序列一致。
        /// for...of 的每轮取值、以及 `let x = a[i]`（i 为局部槽）都走这条路径。
        /// 槽号上限取 0x7FFF，保证 (array&lt;&lt;16)|index 打包成 Int32 后非负。
        /// </remarks>
        static void FuseGetIndexLocal(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                      const std::vector<UInt8>& landings)
        {
            constexpr UInt32 SlotLimit = 0x7FFFu;
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 3 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetLocal ||
                    code[i + 1].Op != OpCode::GetLocal ||
                    code[i + 2].Op != OpCode::GetIndex)
                {
                    continue;
                }
                SizeType last = 0;
                Int32 dst = -1;
                if (code[i + 3].Op == OpCode::SetLocalDiscard)
                {
                    dst = code[i + 3].A;
                    last = i + 3;
                }
                else if (code[i + 3].Op == OpCode::SetLocal &&
                         i + 4 < count && code[i + 4].Op == OpCode::Pop)
                {
                    dst = code[i + 3].A;
                    last = i + 4;
                }
                else
                {
                    continue;
                }
                const Int32 arraySlot = code[i].A;
                const Int32 indexSlot = code[i + 1].A;
                if (dst < 0 || arraySlot < 0 || indexSlot < 0 ||
                    static_cast<UInt32>(dst) > SlotLimit ||
                    static_cast<UInt32>(arraySlot) > SlotLimit ||
                    static_cast<UInt32>(indexSlot) > SlotLimit)
                {
                    continue;
                }
                if (HasLandingIn(landings, i + 1, last)) { continue; }
                code[i].Op = OpCode::GetIndexLocalLocal;
                code[i].A = dst;
                code[i].B = static_cast<Int32>(
                    (static_cast<UInt32>(arraySlot) << 16) |
                    static_cast<UInt32>(indexSlot));
                for (SizeType k = i + 1; k <= last; ++k) { removed[k] = 1; }
                i = last;
            }
        }

        /// <summary>把「局部槽 vs 常量取模」三连融合成单条 ModLocalConst。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="removed">删除标记（就地写入）。</param>
        /// <param name="landings">跳转落点表。</param>
        /// <remarks>
        /// 形态：GetLocal a; Constant c; Mod → ModLocalConst a, c
        /// 是 `a[i % 4]` 这类下标计算的常见形态，每次少一次 Constant 压栈
        /// 与一次 dispatch。常量不要求是 Number：VM 仍走 ToNumber，与原序列一致。
        /// </remarks>
        static void FuseModLocalConst(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                      const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 2 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetLocal) { continue; }
                if (code[i + 1].Op != OpCode::Constant) { continue; }
                if (code[i + 2].Op != OpCode::Mod) { continue; }
                const Int32 slot = code[i].A;
                const Int32 constantIndex = code[i + 1].A;
                if (slot < 0 || constantIndex < 0) { continue; }
                if (static_cast<SizeType>(constantIndex) >= chunk.Constants.Count())
                {
                    continue;
                }
                if (HasLandingIn(landings, i + 1, i + 2)) { continue; }
                code[i].Op = OpCode::ModLocalConst;
                code[i].A = slot;
                code[i].B = constantIndex;
                removed[i + 1] = 1;
                removed[i + 2] = 1;
                i += 2;
            }
        }

        /// <summary>把「局部槽 vs 常量」比较三连融合成单条。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="removed">删除标记（就地写入）。</param>
        /// <param name="landings">跳转落点表。</param>
        /// <remarks>
        /// 形态：GetLocal a; Constant c; &lt;比较&gt; → CompareLocalConst a, (c&lt;&lt;4)|kind
        /// 循环条件原本是 `GetLocal; Constant; Less; JumpIfFalse` 四条，
        /// 融合后只剩 `CompareLocalConst; JumpIfFalse` 两条，每轮迭代省 2 条。
        /// 比较语义由 VM 的 CompareValues 复用，因此与原地字节码完全一致。
        /// </remarks>
        static void FuseCompareLocalConst(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                          const std::vector<UInt8>& landings)
        {
            constexpr Int32 SlotLimit = 0xFFFF;
            constexpr Int32 ConstantLimit = 1 << 28;
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 2 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetLocal) { continue; }
                if (code[i + 1].Op != OpCode::Constant) { continue; }
                const Int32 slot = code[i].A;
                const Int32 constantIndex = code[i + 1].A;
                if (slot < 0 || slot > SlotLimit) { continue; }
                if (constantIndex < 0 || constantIndex >= ConstantLimit) { continue; }

                UInt32 kind = 0;
                switch (code[i + 2].Op)
                {
                case OpCode::Less:           kind = 0; break;
                case OpCode::LessEqual:      kind = 1; break;
                case OpCode::Greater:        kind = 2; break;
                case OpCode::GreaterEqual:   kind = 3; break;
                case OpCode::Equal:          kind = 4; break;
                case OpCode::NotEqual:       kind = 5; break;
                case OpCode::StrictEqual:    kind = 6; break;
                case OpCode::StrictNotEqual: kind = 7; break;
                default: continue;
                }

                if (HasLandingIn(landings, i + 1, i + 2)) { continue; }
                code[i].Op = OpCode::CompareLocalConst;
                code[i].A = slot;
                code[i].B = static_cast<Int32>(
                    (static_cast<UInt32>(constantIndex) << 4) | kind);
                removed[i + 1] = 1;
                removed[i + 2] = 1;
                i += 2;
            }
        }

        /// <summary>把语句级「写回 + Pop」融合成对应的 Discard 指令。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="removed">删除标记（就地写入）。</param>
        /// <param name="landings">跳转落点表。</param>
        /// <remarks>
        /// 赋值表达式要给表达式语句留下值，编译器因此统一发射 `SetXxx; Pop`。
        /// 当值确实被丢弃时，改走 Discard 变体可以少一次 dispatch、一次压栈
        /// 与一次弹栈。必须放在其它融合 pass 之后，否则会破坏
        /// `GetLocal; ...; SetLocal; Pop` 这类更长的融合模式。
        /// </remarks>
        static void FuseDiscard(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                if (removed[i] != 0 || removed[i + 1] != 0) { continue; }
                if (code[i + 1].Op != OpCode::Pop) { continue; }
                OpCode discard = OpCode::Halt;
                switch (code[i].Op)
                {
                case OpCode::SetGlobal:        discard = OpCode::SetGlobalDiscard; break;
                case OpCode::SetCapture:       discard = OpCode::SetCaptureDiscard; break;
                case OpCode::SetLocalCapture:  discard = OpCode::SetLocalCaptureDiscard; break;
                case OpCode::SetLocal:         discard = OpCode::SetLocalDiscard; break;
                case OpCode::SetField:         discard = OpCode::SetFieldDiscard; break;
                case OpCode::SetIndex:         discard = OpCode::SetIndexDiscard; break;
                case OpCode::IncField:         discard = OpCode::IncFieldDiscard; break;
                case OpCode::IncIndex:         discard = OpCode::IncIndexDiscard; break;
                default: break;
                }
                if (discard == OpCode::Halt) { continue; }
                // Pop 若是跳转目标，删除后重映射会改变语义。
                if (HasLandingIn(landings, i + 1, i + 1)) { continue; }
                code[i].Op = discard;
                removed[i + 1] = 1;
                ++i;
            }
        }

        /// <summary>匹配「写入全局槽 dst 并结束语句」：SetGlobalDiscard，或 SetGlobal + Pop。</summary>
        /// <returns>返回该序列最后一条指令下标；不匹配返回 -1。</returns>
        [[nodiscard]] static Int32 MatchGlobalStore(const ScriptChunk& chunk, SizeType index,
                                                    Int32 dst) noexcept
        {
            if (index >= chunk.Code.Count()) { return -1; }
            if (chunk.Code[index].Op == OpCode::SetGlobalDiscard &&
                chunk.Code[index].A == dst)
            {
                return static_cast<Int32>(index);
            }
            if (chunk.Code[index].Op == OpCode::SetGlobal && chunk.Code[index].A == dst &&
                index + 1 < chunk.Code.Count() && chunk.Code[index + 1].Op == OpCode::Pop)
            {
                return static_cast<Int32>(index + 1);
            }
            return -1;
        }

        /// <summary>匹配「写入局部槽 dst 并结束语句」：SetLocalDiscard，或 SetLocal + Pop。</summary>
        /// <returns>返回该序列最后一条指令下标；不匹配返回 -1。</returns>
        [[nodiscard]] static Int32 MatchLocalStore(const ScriptChunk& chunk, SizeType index,
                                                   Int32 dst) noexcept
        {
            if (index >= chunk.Code.Count()) { return -1; }
            if (chunk.Code[index].Op == OpCode::SetLocalDiscard && chunk.Code[index].A == dst)
            {
                return static_cast<Int32>(index);
            }
            if (chunk.Code[index].Op == OpCode::SetLocal && chunk.Code[index].A == dst &&
                index + 1 < chunk.Code.Count() && chunk.Code[index + 1].Op == OpCode::Pop)
            {
                return static_cast<Int32>(index + 1);
            }
            return -1;
        }

        /// <summary>把比较操作码映射为 0..7 的比较种类；非比较返回 -1。</summary>
        [[nodiscard]] static Int32 CompareKindOf(OpCode op) noexcept
        {
            switch (op)
            {
            case OpCode::Less:           return 0;
            case OpCode::LessEqual:      return 1;
            case OpCode::Greater:        return 2;
            case OpCode::GreaterEqual:   return 3;
            case OpCode::Equal:          return 4;
            case OpCode::NotEqual:       return 5;
            case OpCode::StrictEqual:    return 6;
            case OpCode::StrictNotEqual: return 7;
            default:                     return -1;
            }
        }

        /// <summary>融合局部槽加法写回：GetLocal a; Constant c; Add; SetLocalDiscard a。</summary>
        /// <remarks>字符串常量左值按原地追加处理；语义与 Add 完全一致。</remarks>
        static void FuseLocalConstArithmetic(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                             const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 3 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetLocal) { continue; }
                const Int32 slot = code[i].A;
                if (slot < 0) { continue; }
                if (code[i + 1].Op != OpCode::Constant || code[i + 2].Op != OpCode::Add)
                {
                    continue;
                }
                const Int32 constantIndex = code[i + 1].A;
                if (constantIndex < 0 ||
                    static_cast<SizeType>(constantIndex) >= chunk.Constants.Count())
                {
                    continue;
                }
                const Int32 last = MatchLocalStore(chunk, i + 3, slot);
                if (last < 0) { continue; }
                if (HasLandingIn(landings, i + 1, static_cast<SizeType>(last))) { continue; }
                code[i].Op = OpCode::AddLocalConst;
                code[i].A = slot;
                code[i].B = constantIndex;
                code[i].C = 0;
                for (SizeType k = i + 1; k <= static_cast<SizeType>(last); ++k)
                {
                    removed[k] = 1;
                }
                i = static_cast<SizeType>(last);
            }
        }

        /// <summary>融合全局槽加法写回（g = g + 局部/全局/常量）。</summary>
        static void FuseGlobalArithmetic(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                         const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 3 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetGlobal) { continue; }
                const Int32 dst = code[i].A;
                if (dst < 0) { continue; }
                if (code[i + 2].Op != OpCode::Add) { continue; }
                OpCode fused = OpCode::Halt;
                Int32 rhsOperand = 0;
                if (code[i + 1].Op == OpCode::GetGlobal)
                {
                    fused = OpCode::AddGlobalGlobal;
                    rhsOperand = code[i + 1].A;
                    if (rhsOperand < 0) { continue; }
                }
                else if (code[i + 1].Op == OpCode::GetLocal)
                {
                    fused = OpCode::AddGlobalLocal;
                    rhsOperand = code[i + 1].A;
                    if (rhsOperand < 0 || rhsOperand > 0x7FFF) { continue; }
                }
                else if (code[i + 1].Op == OpCode::Constant)
                {
                    fused = OpCode::AddGlobalConst;
                    rhsOperand = code[i + 1].A;
                    if (rhsOperand < 0 ||
                        static_cast<SizeType>(rhsOperand) >= chunk.Constants.Count())
                    {
                        continue;
                    }
                }
                else
                {
                    continue;
                }
                const Int32 last = MatchGlobalStore(chunk, i + 3, dst);
                if (last < 0) { continue; }
                if (HasLandingIn(landings, i + 1, static_cast<SizeType>(last))) { continue; }
                code[i].Op = fused;
                code[i].A = dst;
                code[i].B = rhsOperand;
                code[i].C = 0;
                for (SizeType k = i + 1; k <= static_cast<SizeType>(last); ++k)
                {
                    removed[k] = 1;
                }
                i = static_cast<SizeType>(last);
            }
        }

        /// <summary>融合对象字段自增写法 o.x = o.x + c（目标为全局变量）。</summary>
        static void FuseFieldIncrement(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                       const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 5 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetGlobal) { continue; }
                const Int32 objectSlot = code[i].A;
                if (objectSlot < 0) { continue; }
                if (code[i + 1].Op != OpCode::GetGlobal || code[i + 1].A != objectSlot)
                {
                    continue;
                }
                if (code[i + 2].Op != OpCode::GetField ||
                    code[i + 3].Op != OpCode::Constant || code[i + 4].Op != OpCode::Add)
                {
                    continue;
                }
                const Int32 fieldId = code[i + 2].A;
                const Int32 constantIndex = code[i + 3].A;
                if (fieldId < 0 || constantIndex < 0 ||
                    static_cast<SizeType>(constantIndex) >= chunk.Constants.Count())
                {
                    continue;
                }
                SizeType last = 0;
                if (code[i + 5].Op == OpCode::SetFieldDiscard && code[i + 5].A == fieldId)
                {
                    last = i + 5;
                }
                else if (code[i + 5].Op == OpCode::SetField && code[i + 5].A == fieldId &&
                         i + 6 < count && code[i + 6].Op == OpCode::Pop)
                {
                    last = i + 6;
                }
                else
                {
                    continue;
                }
                if (HasLandingIn(landings, i + 1, last)) { continue; }
                code[i].Op = OpCode::AddFieldGlobalConst;
                code[i].A = objectSlot;
                code[i].B = fieldId;
                code[i].C = constantIndex;
                for (SizeType k = i + 1; k <= last; ++k) { removed[k] = 1; }
                i = last;
            }
        }

        /// <summary>融合「局部数组局部下标取值写入全局：GetLocal a; GetLocal i; GetIndex; SetGlobalDiscard g」。</summary>
        static void FuseGetIndexLocalToGlobal(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                              const std::vector<UInt8>& landings)
        {
            constexpr UInt32 SlotLimit = 0x7FFFu;
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 3 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetLocal || code[i + 1].Op != OpCode::GetLocal ||
                    code[i + 2].Op != OpCode::GetIndex)
                {
                    continue;
                }
                const Int32 arraySlot = code[i].A;
                const Int32 indexSlot = code[i + 1].A;
                if (arraySlot < 0 || indexSlot < 0 ||
                    static_cast<UInt32>(arraySlot) > SlotLimit ||
                    static_cast<UInt32>(indexSlot) > SlotLimit)
                {
                    continue;
                }
                if ((code[i + 3].Op != OpCode::SetGlobalDiscard &&
                     code[i + 3].Op != OpCode::SetGlobal) || code[i + 3].A < 0)
                {
                    continue;
                }
                const Int32 dst = code[i + 3].A;
                const Int32 last = MatchGlobalStore(chunk, i + 3, dst);
                if (last < 0) { continue; }
                if (HasLandingIn(landings, i + 1, static_cast<SizeType>(last))) { continue; }
                code[i].Op = OpCode::GetIndexLocalToGlobal;
                code[i].A = dst;
                code[i].B = static_cast<Int32>((static_cast<UInt32>(arraySlot) << 16) |
                                               static_cast<UInt32>(indexSlot));
                code[i].C = 0;
                for (SizeType k = i + 1; k <= static_cast<SizeType>(last); ++k)
                {
                    removed[k] = 1;
                }
                i = static_cast<SizeType>(last);
            }
        }

        /// <summary>融合「局部槽取模后写入局部槽：ModLocalConst; SetLocalDiscard」。</summary>
        static void FuseModLocalStore(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                      const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::ModLocalConst) { continue; }
                if (code[i + 1].A < 0) { continue; }
                const Int32 dst = code[i + 1].A;
                const Int32 last = MatchLocalStore(chunk, i + 1, dst);
                if (last < 0) { continue; }
                if (HasLandingIn(landings, i + 1, static_cast<SizeType>(last))) { continue; }
                const Int32 constantIndex = code[i].B;
                const Int32 sourceSlot = code[i].A;
                code[i].Op = OpCode::ModLocalToLocal;
                code[i].A = dst;
                code[i].B = sourceSlot;
                code[i].C = constantIndex;
                for (SizeType k = i + 1; k <= static_cast<SizeType>(last); ++k)
                {
                    removed[k] = 1;
                }
                i = static_cast<SizeType>(last);
            }
        }

        /// <summary>融合全局槽与常量比较后接 JumpIfFalse：GetGlobal g; Constant c; &lt;比较&gt;; JumpIfFalse。</summary>
        static void FuseGlobalCompareJump(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                          const std::vector<UInt8>& landings)
        {
            constexpr Int32 SlotLimit = 0xFFFF;
            constexpr Int32 ConstantLimit = 1 << 28;
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 3 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetGlobal || code[i + 1].Op != OpCode::Constant)
                {
                    continue;
                }
                const Int32 kind = CompareKindOf(code[i + 2].Op);
                if (kind < 0 || code[i + 3].Op != OpCode::JumpIfFalse) { continue; }
                const Int32 slot = code[i].A;
                const Int32 constantIndex = code[i + 1].A;
                if (slot < 0 || slot > SlotLimit || constantIndex < 0 ||
                    constantIndex >= ConstantLimit)
                {
                    continue;
                }
                if (HasLandingIn(landings, i + 1, i + 3)) { continue; }
                const Int32 target = code[i + 3].A;
                if (target < 0) { continue; }
                code[i].Op = OpCode::JumpIfGlobalCompareFalse;
                code[i].A = target;
                code[i].B = slot;
                code[i].C = static_cast<Int32>((static_cast<UInt32>(constantIndex) << 4) |
                                               static_cast<UInt32>(kind));
                removed[i + 1] = 1;
                removed[i + 2] = 1;
                removed[i + 3] = 1;
                i += 3;
            }
        }

        /// <summary>融合 CompareLocalConst 后接 JumpIfFalse 为单条条件跳转。</summary>
        static void FuseCompareLocalConstJump(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                              const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::CompareLocalConst ||
                    code[i + 1].Op != OpCode::JumpIfFalse)
                {
                    continue;
                }
                if (HasLandingIn(landings, i + 1, i + 1)) { continue; }
                const Int32 target = code[i + 1].A;
                if (target < 0) { continue; }
                const Int32 slot = code[i].A;
                const Int32 packed = code[i].B;
                code[i].Op = OpCode::JumpIfLocalCompareFalse;
                code[i].A = target;
                code[i].B = slot;
                code[i].C = packed;
                removed[i + 1] = 1;
                ++i;
            }
        }

        /// <summary>融合通用比较指令后接 JumpIfFalse 为单条条件跳转。</summary>
        static void FuseStackCompareJump(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                         const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (CompareKindOf(code[i].Op) < 0 || code[i + 1].Op != OpCode::JumpIfFalse)
                {
                    continue;
                }
                if (HasLandingIn(landings, i + 1, i + 1)) { continue; }
                const Int32 target = code[i + 1].A;
                if (target < 0) { continue; }
                const Int32 compareOp = static_cast<Int32>(code[i].Op);
                code[i].Op = OpCode::JumpIfCompareFalse;
                code[i].A = target;
                code[i].B = compareOp;
                code[i].C = 0;
                removed[i + 1] = 1;
                ++i;
            }
        }

        /// <summary>融合 for...of / Python range 边界检查五连为 JumpIfIndexBeyondLength。</summary>
        template <typename ModuleType>
        static void FuseJumpIfIndexBeyondLength(const ModuleType& module, ScriptChunk& chunk,
                                                std::vector<UInt8>& removed,
                                                const std::vector<UInt8>& landings)
        {
            constexpr UInt32 SlotLimit = 0x7FFFu;
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 4 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetLocal || code[i + 1].Op != OpCode::GetLocal ||
                    code[i + 2].Op != OpCode::GetField || code[i + 3].Op != OpCode::Less ||
                    code[i + 4].Op != OpCode::JumpIfFalse)
                {
                    continue;
                }
                const Int32 indexSlot = code[i].A;
                const Int32 arraySlot = code[i + 1].A;
                const Int32 nameId = code[i + 2].A;
                const Int32 target = code[i + 4].A;
                if (indexSlot < 0 || arraySlot < 0 ||
                    static_cast<UInt32>(indexSlot) > SlotLimit ||
                    static_cast<UInt32>(arraySlot) > SlotLimit ||
                    nameId < 0 || target < 0)
                {
                    continue;
                }
                if (module.Names.View(static_cast<UInt32>(nameId)) != "length") { continue; }
                if (HasLandingIn(landings, i + 1, i + 4)) { continue; }
                code[i].Op = OpCode::JumpIfIndexBeyondLength;
                code[i].A = target;
                code[i].B = static_cast<Int32>((static_cast<UInt32>(indexSlot) << 16) |
                                               static_cast<UInt32>(arraySlot));
                code[i].C = 0;
                removed[i + 1] = 1;
                removed[i + 2] = 1;
                removed[i + 3] = 1;
                removed[i + 4] = 1;
                i += 4;
            }
        }

        /// <summary>融合局部槽自增后接无条件跳转：IncLocal; Jump → IncLocalJump。</summary>
        static void FuseIncLocalJump(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                     const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::IncLocal || code[i + 1].Op != OpCode::Jump)
                {
                    continue;
                }
                if (HasLandingIn(landings, i + 1, i + 1)) { continue; }
                const Int32 target = code[i + 1].A;
                if (target < 0) { continue; }
                const Int32 slot = code[i].A;
                const Int32 delta = code[i].B;
                code[i].Op = OpCode::IncLocalJump;
                code[i].A = target;
                code[i].B = slot;
                code[i].C = delta;
                removed[i + 1] = 1;
                ++i;
            }
        }

        /// <summary>判断指令是否为纯压栈（无副作用、栈净增 1），用于公共子表达式复用。</summary>
        [[nodiscard]] static bool IsPurePush(const Instruction& in) noexcept
        {
            switch (in.Op)
            {
            case OpCode::GetLocal:
            case OpCode::GetGlobal:
            case OpCode::Constant:
            case OpCode::ModLocalConst:
            case OpCode::GetCapture:
            case OpCode::GetLocalCapture:
                return true;
            default:
                return false;
            }
        }

        /// <summary>融合零参函数调用并写回：GetGlobal/GetLocal; Call 0; SetGlobal/SetLocal。</summary>
        static void FuseCallZero(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                 const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 2 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetGlobal && code[i].Op != OpCode::GetLocal)
                {
                    continue;
                }
                if (code[i + 1].Op != OpCode::Call || code[i + 1].A != 0) { continue; }
                const bool global = code[i].Op == OpCode::GetGlobal;
                const Int32 calleeSlot = code[i].A;
                if (calleeSlot < 0) { continue; }
                Int32 dstSlot = -1;
                Int32 last = -1;
                if (global)
                {
                    if (code[i + 2].Op == OpCode::SetGlobalDiscard)
                    {
                        dstSlot = code[i + 2].A;
                        last = static_cast<Int32>(i + 2);
                    }
                    else if (code[i + 2].Op == OpCode::SetGlobal && i + 3 < count &&
                             code[i + 3].Op == OpCode::Pop)
                    {
                        dstSlot = code[i + 2].A;
                        last = static_cast<Int32>(i + 3);
                    }
                }
                else
                {
                    if (code[i + 2].Op == OpCode::SetLocalDiscard)
                    {
                        dstSlot = code[i + 2].A;
                        last = static_cast<Int32>(i + 2);
                    }
                    else if (code[i + 2].Op == OpCode::SetLocal && i + 3 < count &&
                             code[i + 3].Op == OpCode::Pop)
                    {
                        dstSlot = code[i + 2].A;
                        last = static_cast<Int32>(i + 3);
                    }
                }
                if (dstSlot < 0) { continue; }
                if (HasLandingIn(landings, i + 1, static_cast<SizeType>(last))) { continue; }
                code[i].Op = global ? OpCode::CallGlobalZero : OpCode::CallLocalZero;
                code[i].A = calleeSlot;
                code[i].B = dstSlot;
                code[i].C = 0;
                for (SizeType k = i + 1; k <= static_cast<SizeType>(last); ++k)
                {
                    removed[k] = 1;
                }
                i = static_cast<SizeType>(last);
            }
        }

        /// <summary>把「局部槽; 常量; 算术」三连融合成 CalcLocalConst（结果压栈）。</summary>
        static void FuseLocalConstExpression(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                             const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 2 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetLocal || code[i + 1].Op != OpCode::Constant)
                {
                    continue;
                }
                const OpCode arithmetic = code[i + 2].Op;
                if (arithmetic != OpCode::Add && arithmetic != OpCode::Sub &&
                    arithmetic != OpCode::Mul && arithmetic != OpCode::Div)
                {
                    continue;
                }
                const Int32 slot = code[i].A;
                const Int32 constantIndex = code[i + 1].A;
                if (slot < 0 || constantIndex < 0 ||
                    static_cast<SizeType>(constantIndex) >= chunk.Constants.Count())
                {
                    continue;
                }
                if (HasLandingIn(landings, i + 1, i + 2)) { continue; }
                code[i].Op = OpCode::CalcLocalConst;
                code[i].A = slot;
                code[i].B = constantIndex;
                code[i].C = static_cast<Int32>(arithmetic);
                removed[i + 1] = 1;
                removed[i + 2] = 1;
                i += 2;
            }
        }

        /// <summary>相邻两对相同纯压栈指令复用为 A B Dup2。</summary>
        static void FuseDupPair(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 3 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (!IsPurePush(code[i]) || !IsPurePush(code[i + 1])) { continue; }
                if (code[i].Op != code[i + 2].Op || code[i].A != code[i + 2].A ||
                    code[i].B != code[i + 2].B || code[i].C != code[i + 2].C)
                {
                    continue;
                }
                if (code[i + 1].Op != code[i + 3].Op || code[i + 1].A != code[i + 3].A ||
                    code[i + 1].B != code[i + 3].B || code[i + 1].C != code[i + 3].C)
                {
                    continue;
                }
                if (HasLandingIn(landings, i + 2, i + 3)) { continue; }
                code[i + 2].Op = OpCode::Dup2;
                code[i + 2].A = 0;
                code[i + 2].B = 0;
                code[i + 2].C = 0;
                removed[i + 3] = 1;
                i += 3;
            }
        }

        /// <summary>融合「Constant; Add; SetIndexDiscard」为 AddIndexConst。</summary>
        static void FuseAddIndexConst(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                      const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 2 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::Constant || code[i + 1].Op != OpCode::Add)
                {
                    continue;
                }
                Int32 last = -1;
                if (code[i + 2].Op == OpCode::SetIndexDiscard)
                {
                    last = static_cast<Int32>(i + 2);
                }
                else if (code[i + 2].Op == OpCode::SetIndex && i + 3 < count &&
                         code[i + 3].Op == OpCode::Pop)
                {
                    last = static_cast<Int32>(i + 3);
                }
                if (last < 0) { continue; }
                const Int32 constantIndex = code[i].A;
                if (constantIndex < 0 ||
                    static_cast<SizeType>(constantIndex) >= chunk.Constants.Count())
                {
                    continue;
                }
                if (HasLandingIn(landings, i + 1, static_cast<SizeType>(last))) { continue; }
                code[i].Op = OpCode::AddIndexConst;
                code[i].A = constantIndex;
                code[i].B = 0;
                code[i].C = 0;
                for (SizeType k = i + 1; k <= static_cast<SizeType>(last); ++k)
                {
                    removed[k] = 1;
                }
                i = static_cast<SizeType>(last);
            }
        }

        /// <summary>融合「AddLocalConst/AddGlobalConst 后接 Jump」为带跳转的累加指令。</summary>
        static void FuseAddConstJump(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                     const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::AddLocalConst &&
                    code[i].Op != OpCode::AddGlobalConst)
                {
                    continue;
                }
                if (code[i + 1].Op != OpCode::Jump) { continue; }
                if (HasLandingIn(landings, i + 1, i + 1)) { continue; }
                const Int32 target = code[i + 1].A;
                if (target < 0) { continue; }
                const bool global = code[i].Op == OpCode::AddGlobalConst;
                const Int32 slot = code[i].A;
                const Int32 constantIndex = code[i].B;
                code[i].Op = global ? OpCode::AddGlobalConstJump : OpCode::AddLocalConstJump;
                code[i].A = target;
                code[i].B = slot;
                code[i].C = constantIndex;
                removed[i + 1] = 1;
                ++i;
            }
        }

        /// <summary>两局部槽算术压栈融合：GetLocal a; GetLocal b; Add|Sub|Mul|Div。</summary>
        static void FuseCalcLocalLocal(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                       const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 2 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetLocal || code[i + 1].Op != OpCode::GetLocal)
                {
                    continue;
                }
                const OpCode arithmetic = code[i + 2].Op;
                if (arithmetic != OpCode::Add && arithmetic != OpCode::Sub &&
                    arithmetic != OpCode::Mul && arithmetic != OpCode::Div)
                {
                    continue;
                }
                if (code[i].A < 0 || code[i + 1].A < 0) { continue; }
                if (HasLandingIn(landings, i + 1, i + 2)) { continue; }
                code[i].Op = OpCode::CalcLocalLocal;
                code[i].B = code[i + 1].A;
                code[i].C = static_cast<Int32>(arithmetic);
                removed[i + 1] = 1;
                removed[i + 2] = 1;
                i += 2;
            }
        }

        /// <summary>算术指令后接写回融合为 LocalBinaryStore / GlobalBinaryStore。</summary>
        static void FuseBinaryStore(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                    const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                const OpCode arithmetic = code[i].Op;
                if (arithmetic != OpCode::Add && arithmetic != OpCode::Sub &&
                    arithmetic != OpCode::Mul && arithmetic != OpCode::Div)
                {
                    continue;
                }
                if (code[i + 1].Op != OpCode::SetLocalDiscard &&
                    code[i + 1].Op != OpCode::SetLocal &&
                    code[i + 1].Op != OpCode::SetGlobalDiscard &&
                    code[i + 1].Op != OpCode::SetGlobal)
                {
                    continue;
                }
                const bool local = code[i + 1].Op == OpCode::SetLocalDiscard ||
                                   code[i + 1].Op == OpCode::SetLocal;
                const bool discard = code[i + 1].Op == OpCode::SetLocalDiscard ||
                                     code[i + 1].Op == OpCode::SetGlobalDiscard;
                Int32 last = static_cast<Int32>(i + 1);
                if (!discard)
                {
                    if (i + 2 >= count || code[i + 2].Op != OpCode::Pop) { continue; }
                    last = static_cast<Int32>(i + 2);
                }
                const Int32 dst = code[i + 1].A;
                if (dst < 0) { continue; }
                if (HasLandingIn(landings, i + 1, static_cast<SizeType>(last))) { continue; }
                code[i].Op = local ? OpCode::LocalBinaryStore : OpCode::GlobalBinaryStore;
                code[i].A = dst;
                code[i].B = static_cast<Int32>(arithmetic);
                code[i].C = 0;
                for (SizeType k = i + 1; k <= static_cast<SizeType>(last); ++k)
                {
                    removed[k] = 1;
                }
                i = static_cast<SizeType>(last);
            }
        }

        /// <summary>融合 GetIndex; AddIndexConst 为 IndexUpdateAdd。</summary>
        static void FuseIndexUpdateAdd(ScriptChunk& chunk, std::vector<UInt8>& removed,
                                       const std::vector<UInt8>& landings)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i + 1 < count; ++i)
            {
                if (removed[i] != 0) { continue; }
                if (code[i].Op != OpCode::GetIndex ||
                    code[i + 1].Op != OpCode::AddIndexConst)
                {
                    continue;
                }
                if (HasLandingIn(landings, i + 1, i + 1)) { continue; }
                const Int32 constantIndex = code[i + 1].A;
                if (constantIndex < 0) { continue; }
                code[i].Op = OpCode::IndexUpdateAdd;
                code[i].A = constantIndex;
                code[i].B = 0;
                code[i].C = 0;
                removed[i + 1] = 1;
                ++i;
            }
        }

        /// <summary>删除被标记的指令，并把所有跳转目标重映射到新下标。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <param name="removed">删除标记。</param>
        static void Compact(ScriptChunk& chunk, const std::vector<UInt8>& removed)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            // map[i] = 第 i 条指令之前保留的指令数，也就是它压缩后的下标。
            // 指向被删除指令的跳转因此自然落到下一条保留指令上。
            std::vector<SizeType> map(count + 1, 0);
            SizeType next = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                map[i] = next;
                if (removed[i] == 0) { ++next; }
            }
            map[count] = next;
            if (next == count) { return; }

            for (SizeType i = 0; i < count; ++i)
            {
                if (removed[i] != 0 ||
                    (!IsJump(code[i].Op) && code[i].Op != OpCode::PushHandler))
                {
                    continue;
                }
                const Int32 target = code[i].A;
                if (target < 0 || static_cast<SizeType>(target) > count) { continue; }
                code[i].A = static_cast<Int32>(map[static_cast<SizeType>(target)]);
            }

            // switch 跳转表的目标存在表里而不是指令 A 中，压缩时同样要重映射。
            for (ScriptSwitchTable& table : chunk.SwitchTables)
            {
                for (Int32& target : table.Targets)
                {
                    if (target >= 0 && static_cast<SizeType>(target) <= count)
                    {
                        target = static_cast<Int32>(map[static_cast<SizeType>(target)]);
                    }
                }
                if (table.DefaultTarget >= 0 &&
                    static_cast<SizeType>(table.DefaultTarget) <= count)
                {
                    table.DefaultTarget =
                        static_cast<Int32>(map[static_cast<SizeType>(table.DefaultTarget)]);
                }
            }

            SizeType write = 0;
            for (SizeType read = 0; read < count; ++read)
            {
                if (removed[read] != 0) { continue; }
                if (write != read) { code[write] = code[read]; }
                ++write;
            }
            code.Resize(write);
        }

        /// <summary>跳过只含 Jump 的跳转链，直接指向最终目标。</summary>
        /// <param name="chunk">字节码块。</param>
        static void ThreadJumps(ScriptChunk& chunk)
        {
            auto& code = chunk.Code;
            const SizeType count = code.Count();
            for (SizeType i = 0; i < count; ++i)
            {
                if (!IsJump(code[i].Op)) { continue; }
                Int32 target = code[i].A;
                Int32 guard = 0;
                while (target >= 0 && static_cast<SizeType>(target) < count &&
                       code[static_cast<SizeType>(target)].Op == OpCode::Jump &&
                       guard < 64)
                {
                    const Int32 next = code[static_cast<SizeType>(target)].A;
                    if (next == target) { break; }
                    target = next;
                    ++guard;
                }
                code[i].A = target;
            }
        }

        /// <summary>把大数值 switch 的键排序去重，供 VM 二分查找。</summary>
        /// <param name="chunk">字节码块。</param>
        /// <remarks>
        /// 线性查找在 case 少时更快，所以阈值取 8。稳定排序 + 保留首个重复键，
        /// 与 JS「第一个匹配的 case 生效」一致；非数值键保持线性查找。
        /// </remarks>
        static void SortSwitchTables(ScriptChunk& chunk)
        {
            for (ScriptSwitchTable& table : chunk.SwitchTables)
            {
                if (table.Keys.size() < 8 ||
                    table.Keys.size() != table.Targets.size())
                {
                    continue;
                }
                bool allNumber = true;
                for (const ScriptValue& key : table.Keys)
                {
                    if (key.Type() != ScriptType::Number)
                    {
                        allNumber = false;
                        break;
                    }
                }
                if (!allNumber) { continue; }

                std::vector<SizeType> order(table.Keys.size());
                for (SizeType i = 0; i < order.size(); ++i) { order[i] = i; }
                std::stable_sort(order.begin(), order.end(),
                    [&table](SizeType left, SizeType right)
                    {
                        return table.Keys[left].AsNumber() < table.Keys[right].AsNumber();
                    });

                std::vector<ScriptValue> keys;
                std::vector<Int32> targets;
                keys.reserve(order.size());
                targets.reserve(order.size());
                for (SizeType index : order)
                {
                    if (!keys.empty() &&
                        keys.back().AsNumber() == table.Keys[index].AsNumber())
                    {
                        continue;
                    }
                    keys.push_back(table.Keys[index]);
                    targets.push_back(table.Targets[index]);
                }
                table.Keys = std::move(keys);
                table.Targets = std::move(targets);
                table.SortedByNumber = true;
            }
        }
    };
}
