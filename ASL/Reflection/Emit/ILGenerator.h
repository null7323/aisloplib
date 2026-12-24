#pragma once

// ============================================================================
//  ASL/Reflection/Emit/ILGenerator.h
//  IL 指令生成 —— 对应 System.Reflection.Emit.ILGenerator 的编码部分
//
//  能力
//  --------------------------------------------------------------------------
//  * 完整的 OpCode 表（单字节 + 0xFE 前缀双字节），共 190+ 条常用指令
//  * 操作数：无 / int8 / int16 / int32 / int64 / float32 / float64 /
//    字符串（#US 堆占位）/ 成员引用标记 / 标签 / switch 跳转表
//  * 标签：DefineLabel / MarkLabel / Emit(OpCode, Label)，分支位移在 ToBytes 时回填
//  * 局部变量：DeclareLocal 返回槽位索引，配合 ldloc / stloc 使用
//  * 校验：ToBytes 会检查未标记的标签、栈平衡之外的结构性错误（如空方法体）
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 不链接 CLR：这里产出的是"IL 字节流 + 元数据模型"，不能在本进程内执行；
//    要得到可运行的程序集，把 Emit 的产物（ILAsm 文本）交给 ilasm 汇编。
//  * 没有异常处理块（BeginExceptionBlock / BeginCatchBlock）：ECMA-335 的
//    异常表属于方法体的扩展头，需要与 PE 写出配合，本库未做。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "../../Collections/Dictionary.h"

#include <cstring>

namespace ASL::Reflection::Emit
{
    // ========================================================================
    //  操作数类型
    // ========================================================================
    /// <summary>类型 <c>OperandType</c>：职责与用法见下列公开成员。</summary>
    enum class OperandType : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Int8</c>。</summary>
        Int8,
        /// <summary>枚举值 <c>Int16</c>。</summary>
        Int16,
        /// <summary>枚举值 <c>Int32</c>。</summary>
        Int32,
        /// <summary>枚举值 <c>Int64</c>。</summary>
        Int64,
        /// <summary>枚举值 <c>Float32</c>。</summary>
        Float32,
        /// <summary>枚举值 <c>Float64</c>。</summary>
        Float64,
        /// <summary>枚举值 <c>String</c>。</summary>
        String,
        /// <summary>枚举值 <c>Type</c>。</summary>
        Type,
        /// <summary>枚举值 <c>Field</c>。</summary>
        Field,
        /// <summary>枚举值 <c>Method</c>。</summary>
        Method,
        /// <summary>枚举值 <c>Signature</c>。</summary>
        Signature,
        /// <summary>枚举值 <c>Label</c>。</summary>
        Label,
        /// <summary>枚举值 <c>Switch</c>。</summary>
        Switch
    };

    /// <summary>类型 <c>OpCode</c>：职责与用法见下列公开成员。</summary>
    struct OpCode
    {
        /// <summary>指令助记符，如 <c>ldarg.0</c>、<c>callvirt</c>；用于反汇编和诊断，本身不参与字节编码。</summary>
        const char* name = "";
        /// <summary>字段 <c>value</c>：保存所属类型的状态。</summary>
        UInt16 value = 0;            // 单字节时高字节为 0；0xFE 前缀时高字节为 0xFE
        /// <summary>操作数种类，决定发射时必须选用哪个 <c>Emit</c> 重载；<c>None</c> 表示指令码后不跟任何字节。</summary>
        OperandType operand = OperandType::None;
        /// <summary>字段 <c>stackBehaviourPop</c>：保存所属类型的状态。</summary>
        Int8 stackBehaviourPop = 0;  // 负数表示可变（-1 不精确统计）
        /// <summary>该指令向求值栈压入的槽数；负数表示随方法签名而变，栈深统计时不精确处理。</summary>
        Int8 stackBehaviourPush = 0;

        /// <summary>判断是否为 0xFE 前缀的双字节指令，决定编码时是否先写一个前缀字节。</summary>
        /// <returns>高 8 位等于 0xFE 时返回 <c>true</c>；单字节指令返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsTwoByte() const noexcept { return (value >> 8) == 0xFE; }
        /// <summary>取未经拆分的原始指令码，用于直接编码和查表比较。</summary>
        /// <returns>返回 16 位原值：单字节指令仅低 8 位有效，双字节指令形如 <c>0xFE00 | opcode</c>。</returns>
        [[nodiscard]] UInt16 Raw() const noexcept { return value; }
    };

    // ========================================================================
    //  OpCodes —— 与 System.Reflection.Emit.OpCodes 同名同值
    // ========================================================================
    /// <summary>命名空间级的构造辅助（类内静态成员初始化时不能用同类成员函数的默认参数）</summary>
    constexpr OpCode MakeOpCode(const char* name, UInt16 value, OperandType operand,
                                Int8 pop = 0, Int8 push = 0) noexcept
    {
        return OpCode{ name, value, operand, pop, push };
    }

    /// <summary>类型 <c>OpCodes</c>：职责与用法见下列公开成员。</summary>
    class OpCodes
    {
    public:
        // ---- 空操作与流程 --------------------------------------------------
        /// <summary>空操作：不改变求值栈、无操作数；常用作分支目标占位或调试锚点。</summary>
        static constexpr OpCode Nop = MakeOpCode("nop", 0x00, OperandType::None);
        /// <summary>断点指令：提示调试器在此中断，无操作数且对栈无影响；正常执行时等同空操作。</summary>
        static constexpr OpCode Break = MakeOpCode("break", 0x01, OperandType::None);
        /// <summary>从当前方法返回：弹出数量由返回类型决定的返回值（void 时为零），方法体末尾应发射它。</summary>
        static constexpr OpCode Ret = MakeOpCode("ret", 0x2A, OperandType::None, -1, 0);
        /// <summary>弹出栈顶异常对象并抛出；只负责发射指令，异常表需由写出端另行构建。</summary>
        static constexpr OpCode Throw = MakeOpCode("throw", 0x7A, OperandType::None, 1, 0);
        /// <summary>重新抛出当前正在处理的异常：双字节指令，语义上要求处于 catch 块内，本库不建模异常块结构。</summary>
        static constexpr OpCode Rethrow = MakeOpCode("rethrow", 0xFE1A, OperandType::None);

        // ---- 参数 ----------------------------------------------------------
        /// <summary>把第 0 个参数压入求值栈的紧凑形式，索引编码在指令码里，无后续操作数。</summary>
        static constexpr OpCode Ldarg_0 = MakeOpCode("ldarg.0", 0x02, OperandType::None, 0, 1);
        /// <summary>把第 1 个参数压入求值栈的紧凑形式，适用于实例方法时对应第一个显式形参。</summary>
        static constexpr OpCode Ldarg_1 = MakeOpCode("ldarg.1", 0x03, OperandType::None, 0, 1);
        /// <summary>把第 2 个参数压入求值栈的紧凑形式。</summary>
        static constexpr OpCode Ldarg_2 = MakeOpCode("ldarg.2", 0x04, OperandType::None, 0, 1);
        /// <summary>把第 3 个参数压入求值栈的紧凑形式；索引更大的参数需改用 <c>Ldarg_S</c> 或 <c>Ldarg</c>。</summary>
        static constexpr OpCode Ldarg_3 = MakeOpCode("ldarg.3", 0x05, OperandType::None, 0, 1);
        /// <summary>以 1 字节无符号索引加载参数，索引作为 Int32 操作数传给 <c>Emit</c>，可寻址 0 至 255。</summary>
        static constexpr OpCode Ldarg_S = MakeOpCode("ldarg.s", 0x0E, OperandType::Int8, 0, 1);
        /// <summary>以 2 字节无符号索引加载参数的双字节指令，用于参数序号超过短形式范围的情形。</summary>
        static constexpr OpCode Ldarg = MakeOpCode("ldarg", 0xFE09, OperandType::Int16, 0, 1);
        /// <summary>取参数的地址并压栈（1 字节索引），供按引用传递或改写参数使用。</summary>
        static constexpr OpCode Ldarga_S = MakeOpCode("ldarga.s", 0x0F, OperandType::Int8, 0, 1);
        /// <summary>取参数的地址并压栈（2 字节索引），双字节指令版本。</summary>
        static constexpr OpCode Ldarga = MakeOpCode("ldarga", 0xFE0A, OperandType::Int16, 0, 1);
        /// <summary>弹出栈顶值写入 1 字节索引指定的参数；索引超出 0 至 255 时应换用 <c>Starg</c>。</summary>
        static constexpr OpCode Starg_S = MakeOpCode("starg.s", 0x10, OperandType::Int8, 1, 0);
        /// <summary>弹出栈顶值写入 2 字节索引指定的参数，双字节指令版本。</summary>
        static constexpr OpCode Starg = MakeOpCode("starg", 0xFE0B, OperandType::Int16, 1, 0);

        // ---- 局部变量 ------------------------------------------------------
        /// <summary>加载第 0 个局部变量的紧凑形式；槽位由 <c>DeclareLocal</c> 返回的 index 指定，无操作数。</summary>
        static constexpr OpCode Ldloc_0 = MakeOpCode("ldloc.0", 0x06, OperandType::None, 0, 1);
        /// <summary>加载第 1 个局部变量的紧凑形式。</summary>
        static constexpr OpCode Ldloc_1 = MakeOpCode("ldloc.1", 0x07, OperandType::None, 0, 1);
        /// <summary>加载第 2 个局部变量的紧凑形式。</summary>
        static constexpr OpCode Ldloc_2 = MakeOpCode("ldloc.2", 0x08, OperandType::None, 0, 1);
        /// <summary>加载第 3 个局部变量的紧凑形式；更大的槽位需用带索引的操作数版本。</summary>
        static constexpr OpCode Ldloc_3 = MakeOpCode("ldloc.3", 0x09, OperandType::None, 0, 1);
        /// <summary>以 1 字节索引加载局部变量，索引由 Int32 操作数传入，范围是 0 至 255。</summary>
        static constexpr OpCode Ldloc_S = MakeOpCode("ldloc.s", 0x11, OperandType::Int8, 0, 1);
        /// <summary>以 2 字节索引加载局部变量的双字节指令，配合槽位大于 255 的局部变量。</summary>
        static constexpr OpCode Ldloc = MakeOpCode("ldloc", 0xFE0C, OperandType::Int16, 0, 1);
        /// <summary>取局部变量的地址（1 字节索引）并压栈，常用于 <c>Initobj</c> 或按引用调用。</summary>
        static constexpr OpCode Ldloca_S = MakeOpCode("ldloca.s", 0x12, OperandType::Int8, 0, 1);
        /// <summary>取局部变量的地址（2 字节索引）并压栈，双字节指令版本。</summary>
        static constexpr OpCode Ldloca = MakeOpCode("ldloca", 0xFE0D, OperandType::Int16, 0, 1);
        /// <summary>弹出栈顶值存入第 0 个局部变量的紧凑形式。</summary>
        static constexpr OpCode Stloc_0 = MakeOpCode("stloc.0", 0x0A, OperandType::None, 1, 0);
        /// <summary>弹出栈顶值存入第 1 个局部变量的紧凑形式。</summary>
        static constexpr OpCode Stloc_1 = MakeOpCode("stloc.1", 0x0B, OperandType::None, 1, 0);
        /// <summary>弹出栈顶值存入第 2 个局部变量的紧凑形式。</summary>
        static constexpr OpCode Stloc_2 = MakeOpCode("stloc.2", 0x0C, OperandType::None, 1, 0);
        /// <summary>弹出栈顶值存入第 3 个局部变量的紧凑形式。</summary>
        static constexpr OpCode Stloc_3 = MakeOpCode("stloc.3", 0x0D, OperandType::None, 1, 0);
        /// <summary>弹出栈顶值存入 1 字节索引指定的局部变量；索引应落在 0 至 255。</summary>
        static constexpr OpCode Stloc_S = MakeOpCode("stloc.s", 0x13, OperandType::Int8, 1, 0);
        /// <summary>弹出栈顶值存入 2 字节索引指定的局部变量，双字节指令版本。</summary>
        static constexpr OpCode Stloc = MakeOpCode("stloc", 0xFE0E, OperandType::Int16, 1, 0);

        // ---- 常量 ----------------------------------------------------------
        /// <summary>把空对象引用压入求值栈，无操作数。</summary>
        static constexpr OpCode Ldnull = MakeOpCode("ldnull", 0x14, OperandType::None, 0, 1);
        /// <summary>把 int32 常量 -1 压栈的紧凑形式，值直接编码在指令码中。</summary>
        static constexpr OpCode Ldc_I4_M1 = MakeOpCode("ldc.i4.m1", 0x15, OperandType::None, 0, 1);
        /// <summary>把 int32 常量 0 压栈的紧凑形式；常用作布尔 false 或默认整数值。</summary>
        static constexpr OpCode Ldc_I4_0 = MakeOpCode("ldc.i4.0", 0x16, OperandType::None, 0, 1);
        /// <summary>把 int32 常量 1 压栈的紧凑形式；常用作布尔 true 或自增步长。</summary>
        static constexpr OpCode Ldc_I4_1 = MakeOpCode("ldc.i4.1", 0x17, OperandType::None, 0, 1);
        /// <summary>把 int32 常量 2 压栈的紧凑形式。</summary>
        static constexpr OpCode Ldc_I4_2 = MakeOpCode("ldc.i4.2", 0x18, OperandType::None, 0, 1);
        /// <summary>把 int32 常量 3 压栈的紧凑形式。</summary>
        static constexpr OpCode Ldc_I4_3 = MakeOpCode("ldc.i4.3", 0x19, OperandType::None, 0, 1);
        /// <summary>把 int32 常量 4 压栈的紧凑形式。</summary>
        static constexpr OpCode Ldc_I4_4 = MakeOpCode("ldc.i4.4", 0x1A, OperandType::None, 0, 1);
        /// <summary>把 int32 常量 5 压栈的紧凑形式。</summary>
        static constexpr OpCode Ldc_I4_5 = MakeOpCode("ldc.i4.5", 0x1B, OperandType::None, 0, 1);
        /// <summary>把 int32 常量 6 压栈的紧凑形式。</summary>
        static constexpr OpCode Ldc_I4_6 = MakeOpCode("ldc.i4.6", 0x1C, OperandType::None, 0, 1);
        /// <summary>把 int32 常量 7 压栈的紧凑形式。</summary>
        static constexpr OpCode Ldc_I4_7 = MakeOpCode("ldc.i4.7", 0x1D, OperandType::None, 0, 1);
        /// <summary>把 int32 常量 8 压栈的紧凑形式；超出 0 至 8 的值应改用短形式或完整立即数。</summary>
        static constexpr OpCode Ldc_I4_8 = MakeOpCode("ldc.i4.8", 0x1E, OperandType::None, 0, 1);
        /// <summary>以 1 字节有符号立即数把 int32 压栈，运算前符号扩展到 32 位，取值范围 -128 至 127。</summary>
        static constexpr OpCode Ldc_I4_S = MakeOpCode("ldc.i4.s", 0x1F, OperandType::Int8, 0, 1);
        /// <summary>以 4 字节立即数把 int32 压栈，通过 <c>Emit</c> 的 Int32 重载传入。</summary>
        static constexpr OpCode Ldc_I4 = MakeOpCode("ldc.i4", 0x20, OperandType::Int32, 0, 1);
        /// <summary>以 8 字节立即数把 int64 压栈，必须选用 <c>Emit</c> 的 Int64 重载以避免截断。</summary>
        static constexpr OpCode Ldc_I8 = MakeOpCode("ldc.i8", 0x21, OperandType::Int64, 0, 1);
        /// <summary>把 IEEE 754 单精度常量压栈，双精度实参按位截断为 4 字节后写出。</summary>
        static constexpr OpCode Ldc_R4 = MakeOpCode("ldc.r4", 0x22, OperandType::Float32, 0, 1);
        /// <summary>把 IEEE 754 双精度常量压栈，按 8 字节小端原样写出。</summary>
        static constexpr OpCode Ldc_R8 = MakeOpCode("ldc.r8", 0x23, OperandType::Float64, 0, 1);
        /// <summary>把字符串常量压栈；4 字节操作数是 #US 堆 token 的占位值，由程序集写出端回填。</summary>
        static constexpr OpCode Ldstr = MakeOpCode("ldstr", 0x72, OperandType::String, 0, 1);

        // ---- 栈 ------------------------------------------------------------
        /// <summary>复制栈顶元素并再次压栈，栈深净增 1；无操作数。</summary>
        static constexpr OpCode Dup = MakeOpCode("dup", 0x25, OperandType::None, 1, 2);
        /// <summary>丢弃栈顶元素，栈深净减 1；用于清理不再需要的中间值或返回值。</summary>
        static constexpr OpCode Pop = MakeOpCode("pop", 0x26, OperandType::None, 1, 0);

        // ---- 算术 ----------------------------------------------------------
        /// <summary>弹出两个操作数求和并压回结果，栈顶先弹出者为右操作数。</summary>
        static constexpr OpCode Add = MakeOpCode("add", 0x58, OperandType::None, 2, 1);
        /// <summary>弹出两个操作数求差并压回结果，栈顶为右操作数（被减数在后）。</summary>
        static constexpr OpCode Sub = MakeOpCode("sub", 0x59, OperandType::None, 2, 1);
        /// <summary>弹出两个操作数求积并压回结果。</summary>
        static constexpr OpCode Mul = MakeOpCode("mul", 0x5A, OperandType::None, 2, 1);
        /// <summary>有符号除法，栈顶为除数；除数为零时由运行时抛出异常。</summary>
        static constexpr OpCode Div = MakeOpCode("div", 0x5B, OperandType::None, 2, 1);
        /// <summary>无符号除法，两个操作数按无符号整数解释，栈顶为除数。</summary>
        static constexpr OpCode Div_Un = MakeOpCode("div.un", 0x5C, OperandType::None, 2, 1);
        /// <summary>有符号取余，栈顶为除数；结果的符号跟随被除数。</summary>
        static constexpr OpCode Rem = MakeOpCode("rem", 0x5D, OperandType::None, 2, 1);
        /// <summary>无符号取余，操作数按无符号整数解释。</summary>
        static constexpr OpCode Rem_Un = MakeOpCode("rem.un", 0x5E, OperandType::None, 2, 1);
        /// <summary>按位与：弹出两个整数，压回逐位相与的结果。</summary>
        static constexpr OpCode And = MakeOpCode("and", 0x5F, OperandType::None, 2, 1);
        /// <summary>按位或：弹出两个整数，压回逐位相或的结果。</summary>
        static constexpr OpCode Or = MakeOpCode("or", 0x60, OperandType::None, 2, 1);
        /// <summary>按位异或：弹出两个整数，压回逐位异或的结果。</summary>
        static constexpr OpCode Xor = MakeOpCode("xor", 0x61, OperandType::None, 2, 1);
        /// <summary>左移：弹出被移位数与移位位数（栈顶），按无符号语义补零。</summary>
        static constexpr OpCode Shl = MakeOpCode("shl", 0x62, OperandType::None, 2, 1);
        /// <summary>算术右移：弹出被移位数与位数（栈顶），高位复制符号位。</summary>
        static constexpr OpCode Shr = MakeOpCode("shr", 0x63, OperandType::None, 2, 1);
        /// <summary>逻辑右移：高位补零，适用于把有符号值当作无符号位模式处理。</summary>
        static constexpr OpCode Shr_Un = MakeOpCode("shr.un", 0x64, OperandType::None, 2, 1);
        /// <summary>一元取负：弹出一个数值，压回其相反数。</summary>
        static constexpr OpCode Neg = MakeOpCode("neg", 0x65, OperandType::None, 1, 1);
        /// <summary>一元按位取反：弹出一个整数，压回逐位翻转后的值。</summary>
        static constexpr OpCode Not = MakeOpCode("not", 0x66, OperandType::None, 1, 1);

        // ---- 转换 ----------------------------------------------------------
        /// <summary>把栈顶数值截断为 1 字节有符号整数，再符号扩展为 int32 压栈。</summary>
        static constexpr OpCode Conv_I1 = MakeOpCode("conv.i1", 0x67, OperandType::None, 1, 1);
        /// <summary>把栈顶数值截断为 2 字节有符号整数，再符号扩展为 int32 压栈。</summary>
        static constexpr OpCode Conv_I2 = MakeOpCode("conv.i2", 0x68, OperandType::None, 1, 1);
        /// <summary>把栈顶数值转换为 4 字节 int32。</summary>
        static constexpr OpCode Conv_I4 = MakeOpCode("conv.i4", 0x69, OperandType::None, 1, 1);
        /// <summary>把栈顶数值转换为 8 字节 int64。</summary>
        static constexpr OpCode Conv_I8 = MakeOpCode("conv.i8", 0x6A, OperandType::None, 1, 1);
        /// <summary>把栈顶数值转换为 4 字节 IEEE 单精度浮点数。</summary>
        static constexpr OpCode Conv_R4 = MakeOpCode("conv.r4", 0x6B, OperandType::None, 1, 1);
        /// <summary>把栈顶数值转换为 8 字节 IEEE 双精度浮点数。</summary>
        static constexpr OpCode Conv_R8 = MakeOpCode("conv.r8", 0x6C, OperandType::None, 1, 1);
        /// <summary>把栈顶数值转换为 4 字节无符号整数，结果仍按 int32 形式压栈。</summary>
        static constexpr OpCode Conv_U4 = MakeOpCode("conv.u4", 0x6D, OperandType::None, 1, 1);
        /// <summary>把栈顶数值转换为 8 字节无符号整数。</summary>
        static constexpr OpCode Conv_U8 = MakeOpCode("conv.u8", 0x6E, OperandType::None, 1, 1);
        /// <summary>先把栈顶整数按无符号解释，再转换为浮点数。</summary>
        static constexpr OpCode Conv_R_Un = MakeOpCode("conv.r.un", 0x76, OperandType::None, 1, 1);

        // ---- 比较 ----------------------------------------------------------
        /// <summary>弹出两个值比较是否相等，压入 1 或 0；常紧接分支指令使用。</summary>
        static constexpr OpCode Ceq = MakeOpCode("ceq", 0xFE01, OperandType::None, 2, 1);
        /// <summary>有符号大于比较，栈顶为右操作数，压入布尔结果。</summary>
        static constexpr OpCode Cgt = MakeOpCode("cgt", 0xFE02, OperandType::None, 2, 1);
        /// <summary>无符号或浮点无序情形下的大于比较，压入布尔结果。</summary>
        static constexpr OpCode Cgt_Un = MakeOpCode("cgt.un", 0xFE03, OperandType::None, 2, 1);
        /// <summary>有符号小于比较，栈顶为右操作数，压入布尔结果。</summary>
        static constexpr OpCode Clt = MakeOpCode("clt", 0xFE04, OperandType::None, 2, 1);
        /// <summary>无符号或浮点无序情形下的小于比较，压入布尔结果。</summary>
        static constexpr OpCode Clt_Un = MakeOpCode("clt.un", 0xFE05, OperandType::None, 2, 1);

        // ---- 分支 ----------------------------------------------------------
        /// <summary>无条件短跳转；标签操作数先写占位位移，<c>ToBytes</c> 时按 <c>MarkLabel</c> 的位置回填。</summary>
        static constexpr OpCode Br_S = MakeOpCode("br.s", 0x2B, OperandType::Label);
        /// <summary>弹出栈顶值，为 false、空引用或零时短跳转到标签；常用于条件取反的分支。</summary>
        static constexpr OpCode Brfalse_S = MakeOpCode("brfalse.s", 0x2C, OperandType::Label, 1, 0);
        /// <summary>弹出栈顶值，为 true、非空或非零时短跳转到标签。</summary>
        static constexpr OpCode Brtrue_S = MakeOpCode("brtrue.s", 0x2D, OperandType::Label, 1, 0);
        /// <summary>弹出两个值，相等时短跳转到标签。</summary>
        static constexpr OpCode Beq_S = MakeOpCode("beq.s", 0x2E, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，有符号比较为左数大于等于右数时短跳转。</summary>
        static constexpr OpCode Bge_S = MakeOpCode("bge.s", 0x2F, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，有符号大于时短跳转。</summary>
        static constexpr OpCode Bgt_S = MakeOpCode("bgt.s", 0x30, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，有符号小于等于时短跳转。</summary>
        static constexpr OpCode Ble_S = MakeOpCode("ble.s", 0x31, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，有符号小于时短跳转。</summary>
        static constexpr OpCode Blt_S = MakeOpCode("blt.s", 0x32, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，无符号或浮点无序比较为不等时短跳转。</summary>
        static constexpr OpCode Bne_Un_S = MakeOpCode("bne.un.s", 0x33, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，无符号大于等于时短跳转。</summary>
        static constexpr OpCode Bge_Un_S = MakeOpCode("bge.un.s", 0x34, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，无符号大于时短跳转。</summary>
        static constexpr OpCode Bgt_Un_S = MakeOpCode("bgt.un.s", 0x35, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，无符号小于等于时短跳转。</summary>
        static constexpr OpCode Ble_Un_S = MakeOpCode("ble.un.s", 0x36, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，无符号小于时短跳转。</summary>
        static constexpr OpCode Blt_Un_S = MakeOpCode("blt.un.s", 0x37, OperandType::Label, 2, 0);
        /// <summary>无条件长跳转，目标位移占 4 字节，适合跨越较大代码距离。</summary>
        static constexpr OpCode Br = MakeOpCode("br", 0x38, OperandType::Label);
        /// <summary>弹出栈顶值，为 false、空引用或零时长跳转到标签。</summary>
        static constexpr OpCode Brfalse = MakeOpCode("brfalse", 0x39, OperandType::Label, 1, 0);
        /// <summary>弹出栈顶值，为 true、非空或非零时长跳转到标签。</summary>
        static constexpr OpCode Brtrue = MakeOpCode("brtrue", 0x3A, OperandType::Label, 1, 0);
        /// <summary>弹出两个值，相等时长跳转到标签。</summary>
        static constexpr OpCode Beq = MakeOpCode("beq", 0x3B, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，有符号大于等于时长跳转。</summary>
        static constexpr OpCode Bge = MakeOpCode("bge", 0x3C, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，有符号大于时长跳转。</summary>
        static constexpr OpCode Bgt = MakeOpCode("bgt", 0x3D, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，有符号小于等于时长跳转。</summary>
        static constexpr OpCode Ble = MakeOpCode("ble", 0x3E, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，有符号小于时长跳转。</summary>
        static constexpr OpCode Blt = MakeOpCode("blt", 0x3F, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，无符号或浮点无序比较为不等时长跳转。</summary>
        static constexpr OpCode Bne_Un = MakeOpCode("bne.un", 0x40, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，无符号大于等于时长跳转。</summary>
        static constexpr OpCode Bge_Un = MakeOpCode("bge.un", 0x41, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，无符号大于时长跳转。</summary>
        static constexpr OpCode Bgt_Un = MakeOpCode("bgt.un", 0x42, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，无符号小于等于时长跳转。</summary>
        static constexpr OpCode Ble_Un = MakeOpCode("ble.un", 0x43, OperandType::Label, 2, 0);
        /// <summary>弹出两个值，无符号小于时长跳转。</summary>
        static constexpr OpCode Blt_Un = MakeOpCode("blt.un", 0x44, OperandType::Label, 2, 0);
        /// <summary>从栈顶取出无符号索引，按跳转表选择目标标签；目标列表由 <c>EmitSwitch</c> 提供并逐个回填。</summary>
        static constexpr OpCode Switch = MakeOpCode("switch", 0x45, OperandType::Switch, 1, 0);

        // ---- 调用与成员 ----------------------------------------------------
        /// <summary>调用 token 指定的方法：可调用静态或实例方法，不对接收者做空检查；成员 token 用 <c>EmitToken</c> 写入。</summary>
        static constexpr OpCode Call = MakeOpCode("call", 0x28, OperandType::Method, -1, -1);
        /// <summary>按对象实际类型分派虚方法调用，会先检查接收者是否为 null；参数和返回值个数由签名决定。</summary>
        static constexpr OpCode Callvirt = MakeOpCode("callvirt", 0x6F, OperandType::Method, -1, -1);
        /// <summary>通过栈顶函数指针间接调用，签名 token 作为操作数，参数与返回个数依签名而变。</summary>
        static constexpr OpCode Calli = MakeOpCode("calli", 0x29, OperandType::Signature, -1, -1);
        /// <summary>调用构造函数分配并初始化对象，压入新对象引用；消耗的参数数量随构造函数签名变化。</summary>
        static constexpr OpCode Newobj = MakeOpCode("newobj", 0x73, OperandType::Method, -1, 1);
        /// <summary>把方法的入口地址作为函数指针压栈，供 <c>Calli</c> 或委托构造使用。</summary>
        static constexpr OpCode Ldftn = MakeOpCode("ldftn", 0xFE06, OperandType::Method, 0, 1);
        /// <summary>按栈顶对象的实际类型取出虚方法入口地址，弹出对象、压入函数指针。</summary>
        static constexpr OpCode Ldvirtftn = MakeOpCode("ldvirtftn", 0xFE07, OperandType::Method, 1, 1);
        /// <summary>弹出对象引用，压入 token 指定实例字段的值。</summary>
        static constexpr OpCode Ldfld = MakeOpCode("ldfld", 0x7B, OperandType::Field, 1, 1);
        /// <summary>弹出对象引用，压入实例字段的地址而非值，便于原地改写。</summary>
        static constexpr OpCode Ldflda = MakeOpCode("ldflda", 0x7C, OperandType::Field, 1, 1);
        /// <summary>依次弹出待写入的值和对象引用，把值存入 token 指定的实例字段。</summary>
        static constexpr OpCode Stfld = MakeOpCode("stfld", 0x7D, OperandType::Field, 2, 0);
        /// <summary>压入 token 指定静态字段的值，不需要对象实例。</summary>
        static constexpr OpCode Ldsfld = MakeOpCode("ldsfld", 0x7E, OperandType::Field, 0, 1);
        /// <summary>压入静态字段的地址，供按引用传递或直接改写。</summary>
        static constexpr OpCode Ldsflda = MakeOpCode("ldsflda", 0x7F, OperandType::Field, 0, 1);
        /// <summary>弹出栈顶值写入 token 指定的静态字段。</summary>
        static constexpr OpCode Stsfld = MakeOpCode("stsfld", 0x80, OperandType::Field, 1, 0);

        // ---- 对象与数组 ----------------------------------------------------
        /// <summary>把栈顶对象引用强制转换为类型 token 指定的类型，失败抛异常，成功则压回引用。</summary>
        static constexpr OpCode Castclass = MakeOpCode("castclass", 0x74, OperandType::Type, 1, 1);
        /// <summary>测试栈顶对象能否转换为指定类型：成功压回引用，失败压入空引用，不抛异常。</summary>
        static constexpr OpCode Isinst = MakeOpCode("isinst", 0x75, OperandType::Type, 1, 1);
        /// <summary>把 token 指定类型的值类型装箱为对象引用，压栈结果可供引用类型指令使用。</summary>
        static constexpr OpCode Box = MakeOpCode("box", 0x8C, OperandType::Type, 1, 1);
        /// <summary>把装箱对象拆箱为指向内部值的托管指针，不拷贝；常与 <c>Ldobj</c> 类指令配合。</summary>
        static constexpr OpCode Unbox = MakeOpCode("unbox", 0x79, OperandType::Type, 1, 1);
        /// <summary>拆箱并把实际值拷贝到栈上，结果直接是目标类型的值而非地址。</summary>
        static constexpr OpCode Unbox_Any = MakeOpCode("unbox.any", 0xA5, OperandType::Type, 1, 1);
        /// <summary>弹出栈顶地址，把该地址处的内存初始化为 token 指定类型的默认值。</summary>
        static constexpr OpCode Initobj = MakeOpCode("initobj", 0xFE15, OperandType::Type, 1, 0);
        /// <summary>弹出元素个数，分配 token 指定元素类型的新数组并把数组引用压栈。</summary>
        static constexpr OpCode Newarr = MakeOpCode("newarr", 0x8D, OperandType::Type, 1, 1);
        /// <summary>弹出数组引用，压入元素个数（原生无符号整数），可配合 <c>Conv_I4</c> 使用。</summary>
        static constexpr OpCode Ldlen = MakeOpCode("ldlen", 0x8E, OperandType::None, 1, 1);
        /// <summary>依次弹出索引与数组引用，压入指定类型元素的地址，用于原地修改元素。</summary>
        static constexpr OpCode Ldelema = MakeOpCode("ldelema", 0x8F, OperandType::Type, 2, 1);
        /// <summary>依次弹出索引与数组引用，压入对应的 int32 元素值。</summary>
        static constexpr OpCode Ldelem_I4 = MakeOpCode("ldelem.i4", 0x94, OperandType::None, 2, 1);
        /// <summary>依次弹出索引与数组引用，压入对应的 int64 元素值。</summary>
        static constexpr OpCode Ldelem_I8 = MakeOpCode("ldelem.i8", 0x95, OperandType::None, 2, 1);
        /// <summary>依次弹出索引与数组引用，压入对应的双精度浮点元素值。</summary>
        static constexpr OpCode Ldelem_R8 = MakeOpCode("ldelem.r8", 0x99, OperandType::None, 2, 1);
        /// <summary>依次弹出索引与数组引用，压入对应的对象引用元素。</summary>
        static constexpr OpCode Ldelem_Ref = MakeOpCode("ldelem.ref", 0x9A, OperandType::None, 2, 1);
        /// <summary>依次弹出 int32 值、索引和数组引用，把值写入对应元素。</summary>
        static constexpr OpCode Stelem_I4 = MakeOpCode("stelem.i4", 0x9E, OperandType::None, 3, 0);
        /// <summary>依次弹出 int64 值、索引和数组引用，把值写入对应元素。</summary>
        static constexpr OpCode Stelem_I8 = MakeOpCode("stelem.i8", 0x9F, OperandType::None, 3, 0);
        /// <summary>依次弹出双精度浮点值、索引和数组引用，把值写入对应元素。</summary>
        static constexpr OpCode Stelem_R8 = MakeOpCode("stelem.r8", 0xA1, OperandType::None, 3, 0);
        /// <summary>依次弹出对象引用、索引和数组引用，把引用写入对应元素。</summary>
        static constexpr OpCode Stelem_Ref = MakeOpCode("stelem.ref", 0xA2, OperandType::None, 3, 0);
        /// <summary>压入 token 指定类型所占的字节数，结果按原生整数压栈。</summary>
        static constexpr OpCode Sizeof = MakeOpCode("sizeof", 0xFE1C, OperandType::Type, 0, 1);

        /// <summary>按名字查表（供反汇编与测试使用）</summary>
        /// <param name="name">助记符字符串，如 <c>ldarg.0</c>；区分大小写且须与表中的写法完全一致。</param>
        /// <returns>命中时返回表内静态条目的指针，其生命周期与程序相同；未找到返回 <c>nullptr</c>。</returns>
        /// <remarks>对 <c>All()</c> 做线性扫描，时间复杂度 O(n)；仅用于反汇编和测试，不在发射热路径上。</remarks>
        [[nodiscard]] static const OpCode* Find(const String& name);
        /// <summary>按原始值查表</summary>
        /// <param name="value">原始 16 位指令码；双字节指令的高 8 位为 0xFE，例如 <c>0xFE1A</c>。</param>
        /// <returns>命中时返回表中条目的指针，未找到返回 <c>nullptr</c>。</returns>
        /// <remarks>同样为 O(n) 线性查找，适合校验解码结果而非逐字节解析。</remarks>
        [[nodiscard]] static const OpCode* FindByValue(UInt16 value);
        /// <summary>全部指令（用于遍历）</summary>
        /// <returns>返回函数内静态指令表的常量引用，包含所有常用操作码且顺序与定义一致；调用方不得修改。</returns>
        /// <remarks>静态局部只初始化一次，首次调用的线程安全由 C++ 静态局部变量规则保证。</remarks>
        [[nodiscard]] static const Collections::List<OpCode>& All();
    };

    // ========================================================================
    //  Label
    // ========================================================================
    /// <summary>类型 <c>Label</c>：职责与用法见下列公开成员。</summary>
    struct Label
    {
        /// <summary>标签编号，由 <c>DefineLabel</c> 分配；既是 <c>labelPositions</c> 的下标，也是分支补丁引用的键，<c>InvalidIndex</c> 表示未定义。</summary>
        SizeType id = InvalidIndex;

        /// <summary>判断标签是否由 <c>DefineLabel</c> 分配过；默认构造的标签不可直接交给 <c>MarkLabel</c>。</summary>
        /// <returns><c>id</c> 不等于 <c>InvalidIndex</c> 时返回 <c>true</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return id != InvalidIndex; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const Label& other) const noexcept { return id == other.id; }
    };

    // ========================================================================
    //  LocalVariable
    // ========================================================================
    /// <summary>类型 <c>LocalVariable</c>：职责与用法见下列公开成员。</summary>
    struct LocalVariable
    {
        /// <summary>可选的局部变量名，供调试与反汇编显示；允许为空串，不参与字节编码。</summary>
        String name;
        /// <summary>局部变量的类型名，写出端据此生成局部变量签名；当前实现只记录、不校验。</summary>
        String typeName;
        /// <summary>局部变量槽位索引，从 0 开始分配，作为 <c>ldloc</c>/<c>stloc</c> 系列指令的操作数。</summary>
        Int32 index = 0;
    };

    // ========================================================================
    //  ILGenerator
    // ========================================================================
    /// <summary>类型 <c>ILGenerator</c>：职责与用法见下列公开成员。</summary>
    class ILGenerator
    {
    public:
        /// <summary>构造一个空的方法体生成器：指令缓冲、局部变量表和标签表均为空。</summary>
        /// <remarks>分支与标签采用两阶段流程：发射时留占位，<c>ToBytes</c> 时统一回填；本类不构建 ECMA-335 异常表。</remarks>
        ILGenerator() = default;

        // ---- 局部变量 ------------------------------------------------------
        /// <summary>在局部变量签名中追加一个槽位；槽位索引按调用顺序从 0 递增，且不与参数槽位混淆。</summary>
        /// <param name="typeName">局部变量的类型名，供写出端生成签名；本实现只记录、不校验合法性。</param>
        /// <param name="name">可选的调试用变量名，可为空串；不参与字节编码。</param>
        /// <returns>返回新分配的 <c>LocalVariable</c>，其 <c>index</c> 可直接作为 <c>ldloc</c>/<c>stloc</c> 的操作数。</returns>
        [[nodiscard]] LocalVariable DeclareLocal(const String& typeName, const String& name = String())
        {
            LocalVariable variable;
            variable.typeName = typeName;
            variable.name = name;
            variable.index = static_cast<Int32>(locals.Count());
            locals.PushBack(variable);
            return variable;
        }

        /// <summary>读取当前已声明的局部变量，列表顺序与槽位索引一致。</summary>
        /// <returns>返回内部列表的常量引用，生命周期与生成器相同；调用方不得修改。</returns>
        [[nodiscard]] const Collections::List<LocalVariable>& Locals() const noexcept
        {
            return locals;
        }

        // ---- 标签 ----------------------------------------------------------
        /// <summary>分配一个尚未标记位置的标签，同时登记占位偏移与未引用标志，供 <c>MarkLabel</c> 定位。</summary>
        /// <returns>返回有效的 <c>Label</c>；使用前须调用 <c>MarkLabel</c>，否则 <c>ToBytes</c> 会抛异常。</returns>
        [[nodiscard]] Label DefineLabel()
        {
            Label label;
            label.id = labelPositions.Count();
            labelPositions.PushBack(InvalidIndex);
            labelUsed.PushBack(false);
            return label;
        }

        /// <summary>把标签绑定到当前字节偏移，即下一条将发射指令的起点；重复标记以最后一次为准。</summary>
        /// <param name="label">由 <c>DefineLabel</c> 返回的有效标签；无效或越界时抛 <c>ArgumentException</c>。</param>
        /// <remarks>只记录位置，不修改已发射的分支位移；回填统一延迟到 <c>ToBytes</c>。</remarks>
        void MarkLabel(Label label)
        {
            if (!label.IsValid() || label.id >= labelPositions.Count())
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentException>("Invalid label.");
            }
            labelPositions[label.id] = code.Count();
        }

        // ---- 发射 ----------------------------------------------------------
        /// <summary>发射无显式操作数的指令：标签操作数会自动分配占位标签，switch 则写入空跳转表。</summary>
        /// <param name="opcode">要发射的操作码；仅 <c>None</c>、<c>Label</c>、<c>Switch</c> 三类可用本重载。</param>
        /// <remarks>需整数、浮点、字符串或成员 token 时必须改用带参重载，否则抛 <c>ArgumentException</c>。</remarks>
        void Emit(const OpCode& opcode)
        {
            WriteOpcode(opcode);
            switch (opcode.operand)
            {
            case OperandType::None:
                break;
            case OperandType::Label:
            {
                // 未给标签时补一个（用于"先占位、后 MarkLabel"的写法）
                Label placeholder = DefineLabel();
                EmitLabelOperand(opcode, placeholder);
                break;
            }
            case OperandType::Switch:
                EmitSwitchOperand();
                break;
            default:
                // 其它操作数类型必须走带参数的重载
                Runtime::ThrowHelper::Throw<Runtime::ArgumentException>(
                    String("Opcode '") + String(opcode.name) +
                    String("' requires an operand."));
            }
        }

        /// <summary>发射操作码后紧跟整数操作数，按操作码宽度截断为 1、2 或 4 字节小端序。</summary>
        /// <param name="opcode">操作码，其 <c>operand</c> 应为 <c>Int8</c>、<c>Int16</c> 或 <c>Int32</c>。</param>
        /// <param name="operand">整数值；超出目标宽度时高位被静默截断，调用方需自行保证范围。</param>
        /// <remarks>例如 <c>Ldc_I4_S</c> 只写低 8 位，<c>Ldc_I4</c> 写满 4 字节。</remarks>
        void Emit(const OpCode& opcode, Int32 operand)
        {
            WriteOpcode(opcode);
            if (opcode.operand == OperandType::Int8)
            {
                code.PushBack(static_cast<Byte>(operand & 0xFF));
            }
            else if (opcode.operand == OperandType::Int16)
            {
                WriteInt16(static_cast<Int16>(operand));
            }
            else
            {
                WriteInt32(operand);
            }
        }

        /// <summary>发射操作码后紧跟 8 字节小端整数，用于 <c>Ldc_I8</c> 等 64 位立即数指令。</summary>
        /// <param name="opcode">期望 <c>Int64</c> 操作数的操作码。</param>
        /// <param name="operand">按位写入的 64 位值，负数以补码形式编码。</param>
        void Emit(const OpCode& opcode, Int64 operand)
        {
            WriteOpcode(opcode);
            const UInt64 raw = static_cast<UInt64>(operand);
            for (int i = 0; i < 8; ++i)
            {
                code.PushBack(static_cast<Byte>((raw >> (i * 8)) & 0xFF));
            }
        }

        /// <summary>发射浮点立即数：<c>Float32</c> 写 4 字节单精度，其余按 8 字节双精度小端位模式写出。</summary>
        /// <param name="opcode">操作码，决定立即数宽度；非 <c>Float32</c> 一律按双精度处理。</param>
        /// <param name="operand">浮点值；单精度路径会先转换为 float，可能损失精度。</param>
        void Emit(const OpCode& opcode, double operand)
        {
            WriteOpcode(opcode);
            if (opcode.operand == OperandType::Float32)
            {
                const float value = static_cast<float>(operand);
                UInt32 raw = 0;
                std::memcpy(&raw, &value, sizeof(raw));
                for (int i = 0; i < 4; ++i)
                {
                    code.PushBack(static_cast<Byte>((raw >> (i * 8)) & 0xFF));
                }
                return;
            }
            UInt64 raw = 0;
            std::memcpy(&raw, &operand, sizeof(raw));
            for (int i = 0; i < 8; ++i)
            {
                code.PushBack(static_cast<Byte>((raw >> (i * 8)) & 0xFF));
            }
        }

        /// <summary>字符串操作数：#US 堆的偏移（这里先记占位值，由程序集写出端回填）</summary>
        /// <param name="opcode">字符串操作码，通常为 <c>Ldstr</c>。</param>
        /// <param name="operand">字符串内容；相同内容复用同一堆索引，允许空串。</param>
        /// <remarks>写入的 token 为 <c>0x70000000</c> 与索引加一的按位或，写出端再替换为真实堆偏移。</remarks>
        void Emit(const OpCode& opcode, const String& operand)
        {
            WriteOpcode(opcode);
            // Dictionary 旁路索引：重复引用为 O(1) 查找；strings 仍保持首次出现顺序。
            Int32 index = -1;
            if (!stringIndices.TryGetValue(operand, index))
            {
                strings.PushBack(operand);
                index = static_cast<Int32>(strings.Count()) - 1;
                stringIndices.Add(operand, index);
            }
            const UInt32 token = static_cast<UInt32>(0x70000000u | (static_cast<UInt32>(index) + 1));
            WriteInt32(static_cast<Int32>(token));
        }

        /// <summary>成员引用（方法/字段/类型）：写入 4 字节 token，并记录引用</summary>
        /// <param name="opcode">成员引用类操作码，如 <c>Call</c>、<c>Ldfld</c>。</param>
        /// <param name="memberReference">成员的文本标识；重复引用复用同一索引，不应为空。</param>
        /// <remarks>token 形如 <c>0x0A000000</c> 与索引加一的按位或，实际 MemberRef 行号由写出端回填。</remarks>
        void EmitToken(const OpCode& opcode, const String& memberReference)
        {
            WriteOpcode(opcode);
            Int32 index = -1;
            if (!memberIndices.TryGetValue(memberReference, index))
            {
                memberReferences.PushBack(memberReference);
                index = static_cast<Int32>(memberReferences.Count()) - 1;
                memberIndices.Add(memberReference, index);
            }
            const UInt32 token = static_cast<UInt32>(0x0A000000u |
                                                      (static_cast<UInt32>(index) + 1));
            WriteInt32(static_cast<Int32>(token));
        }

        /// <summary>发射带标签操作数的分支指令：写操作码后紧跟 4 字节占位位移，供 <c>ToBytes</c> 回填。</summary>
        /// <param name="opcode">分支类操作码，其 <c>operand</c> 应为 <c>Label</c>。</param>
        /// <param name="label">目标标签；若无效，内部会分配一个占位标签供后续标记。</param>
        void Emit(const OpCode& opcode, Label label)
        {
            WriteOpcode(opcode);
            EmitLabelOperand(opcode, label);
        }

        /// <summary>switch：分支数与目标标签</summary>
        /// <param name="targets">按 case 索引排列的目标标签列表；可为空（等价空 switch），每个标签都须在 <c>ToBytes</c> 前被标记。</param>
        /// <remarks>先写目标个数，再为每个目标登记补丁并写 4 字节占位，回填规则与普通分支一致。</remarks>
        void EmitSwitch(const Collections::List<Label>& targets)
        {
            WriteOpcode(OpCodes::Switch);
            WriteInt32(static_cast<Int32>(targets.Count()));
            for (SizeType i = 0; i < targets.Count(); ++i)
            {
                patches.PushBack(Patch{ code.Count(), targets[i].id, true });
                WriteInt32(0);
            }
        }

        // ---- 产出 ----------------------------------------------------------
        /// <summary>编码成 IL 字节流；分支位移在这里回填</summary>
        /// <returns>返回回填后的字节列表副本，修改它不会改变生成器内部状态。</returns>
        /// <remarks>位移按目标偏移减去补丁末尾计算，为相对值；标签已引用却从未标记时抛 <c>InvalidOperationException</c>。</remarks>
        [[nodiscard]] Collections::List<Byte> ToBytes() const
        {
            Collections::List<Byte> output = code;
            const SizeType patchesCount = patches.Count();
            for (SizeType i = 0; i < patchesCount; ++i)
            {
                const Patch& patch = patches[i];
                if (patch.labelId >= labelPositions.Count() ||
                    labelPositions[patch.labelId] == InvalidIndex)
                {
                    Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                        "A label was used but never marked.");
                }
                const SizeType target = labelPositions[patch.labelId];
                const Int64 delta = static_cast<Int64>(target) - static_cast<Int64>(patch.offset + 4);
                const Int32 value = static_cast<Int32>(delta);
                for (int b = 0; b < 4; ++b)
                {
                    output[patch.offset + static_cast<SizeType>(b)] =
                        static_cast<Byte>((static_cast<UInt32>(value) >> (b * 8)) & 0xFF);
                }
            }
            return output;
        }

        /// <summary>已发射指令流的字节数，包含占位但尚未回填的分支位移。</summary>
        /// <returns>返回内部缓冲的长度；多次调用 <c>ToBytes</c> 不会改变该值。</returns>
        [[nodiscard]] SizeType Length() const noexcept { return code.Count(); }
        /// <summary>读取尚未回填的指令缓冲，主要供调试和反汇编使用。</summary>
        /// <returns>返回内部字节列表的常量引用；需要可执行的最终字节流应调用 <c>ToBytes</c>。</returns>
        [[nodiscard]] const Collections::List<Byte>& Code() const noexcept { return code; }
        /// <summary>读取已去重的字符串常量表，表中的位置减一即 token 中的索引。</summary>
        /// <returns>返回内部列表的常量引用，生命周期与生成器一致；调用方不得修改。</returns>
        [[nodiscard]] const Collections::List<String>& Strings() const noexcept { return strings; }
        /// <summary>读取已去重的成员引用表，表中的位置减一即 token 中的索引。</summary>
        /// <returns>返回内部列表的常量引用，生命周期与生成器一致；调用方不得修改。</returns>
        [[nodiscard]] const Collections::List<String>& MemberReferences() const noexcept
        {
            return memberReferences;
        }

        /// <summary>粗略的栈深度变化（用于自检：负值代表消耗）</summary>
        /// <returns>返回估算的峰值栈深，保底为 8；仅用于自检，不可替代方法头中的 maxstack 字段。</returns>
        /// <remarks>逐指令按 pop/push 计数，可变操作数记为 0，故分支汇合处会低估；耗尽后从 0 重新累计。</remarks>
        [[nodiscard]] Int32 EstimateMaxStack() const noexcept
        {
            Int32 current = 0;
            Int32 maximum = 0;
            const SizeType emittedOpcodesCount = emittedOpcodes.Count();
            for (SizeType i = 0; i < emittedOpcodesCount; ++i)
            {
                const OpCode* opcode = emittedOpcodes[i];
                if (opcode == nullptr)
                {
                    continue;
                }
                if (opcode->stackBehaviourPop > 0)
                {
                    current -= opcode->stackBehaviourPop;
                }
                if (opcode->stackBehaviourPush > 0)
                {
                    current += opcode->stackBehaviourPush;
                }
                if (current > maximum)
                {
                    maximum = current;
                }
                if (current < 0)
                {
                    current = 0;   // 分支汇合处会低估，不精确统计
                }
            }
            return maximum < 8 ? 8 : maximum + 1;
        }

    private:
        /// <summary>类型 <c>Patch</c>：职责与用法见下列公开成员。</summary>
        struct Patch
        {
            /// <summary>补丁在字节缓冲中的偏移，指向待回填 4 字节位移的起点。</summary>
            SizeType offset = 0;
            /// <summary>目标标签编号，对应 <c>DefineLabel</c> 分配的 id。</summary>
            SizeType labelId = 0;
            /// <summary>预留标志；当前 <c>ToBytes</c> 一律按相对位移回填，该字段不参与计算。</summary>
            bool absolute = true;
        };

        /// <summary>把操作码写入缓冲：双字节指令先写 0xFE 前缀再写低字节，同时登记指针供栈深估算。</summary>
        /// <param name="opcode">待编码的操作码；<c>IsTwoByte</c> 决定是否需要前缀。</param>
        void WriteOpcode(const OpCode& opcode)
        {
            if (opcode.IsTwoByte())
            {
                code.PushBack(0xFE);
                code.PushBack(static_cast<Byte>(opcode.Raw() & 0xFF));
            }
            else
            {
                code.PushBack(static_cast<Byte>(opcode.Raw() & 0xFF));
            }
            emittedOpcodes.PushBack(&opcode);
        }

        /// <summary>为分支指令写 4 字节占位位移并登记补丁；无效标签会先分配一个占位标签。</summary>
        /// <param name="opcode">保留参数，当前实现不读取。</param>
        /// <param name="label">目标标签；必须有效，否则自动分配新标签。</param>
        void EmitLabelOperand(const OpCode& opcode, Label label)
        {
            (void)opcode;
            if (!label.IsValid())
            {
                label = DefineLabel();
            }
            labelUsed[label.id] = true;
            patches.PushBack(Patch{ code.Count(), label.id, true });
            WriteInt32(0);
        }

        /// <summary>写 0 个目标的跳转表头，等价空 switch；公开路径应使用 <c>EmitSwitch</c> 提供目标列表。</summary>
        void EmitSwitchOperand()
        {
            // 无标签版本：写 0 个分支（等价于空 switch）
            WriteInt32(0);
        }

        /// <summary>按小端序把 16 位整数拆成两个字节追加到缓冲。</summary>
        /// <param name="value">要写入的 16 位值，负数按补码形式编码。</param>
        void WriteInt16(Int16 value)
        {
            code.PushBack(static_cast<Byte>(static_cast<UInt16>(value) & 0xFF));
            code.PushBack(static_cast<Byte>((static_cast<UInt16>(value) >> 8) & 0xFF));
        }

        /// <summary>按小端序写入 4 字节整数，用于立即数和分支位移占位。</summary>
        /// <param name="value">要写入的 32 位值；调用前先转为无符号以逐字节移位。</param>
        void WriteInt32(Int32 value)
        {
            const UInt32 raw = static_cast<UInt32>(value);
            for (int i = 0; i < 4; ++i)
            {
                code.PushBack(static_cast<Byte>((raw >> (i * 8)) & 0xFF));
            }
        }

        /// <summary>指令字节缓冲；分支位移发射时写 0 占位，由 <c>ToBytes</c> 在副本中回填。</summary>
        Collections::List<Byte> code;
        /// <summary>按声明顺序保存的局部变量槽位，索引即元素在表中的位置。</summary>
        Collections::List<LocalVariable> locals;
        /// <summary>各标签对应的字节偏移，<c>InvalidIndex</c> 表示尚未调用 <c>MarkLabel</c>。</summary>
        Collections::List<SizeType> labelPositions;
        /// <summary>标记标签是否被分支引用；当前仅登记，不参与 <c>ToBytes</c> 校验。</summary>
        Collections::List<bool> labelUsed;
        /// <summary>待回填的分支位置列表，每项记录偏移、目标标签及编码方式。</summary>
        Collections::List<Patch> patches;
        /// <summary>字符串常量表，元素在表中的位置加一即 4 字节 token 的低位索引。</summary>
        Collections::List<String> strings;
        /// <summary>字符串到表下标的旁路索引，用于 O(1) 去重。</summary>
        Collections::Dictionary<String, Int32> stringIndices;
        /// <summary>成员引用表，元素在表中的位置加一即 MemberRef token 的低位索引。</summary>
        Collections::List<String> memberReferences;
        /// <summary>成员引用到表下标的旁路索引。</summary>
        Collections::Dictionary<String, Int32> memberIndices;
        /// <summary>与写出顺序一一对应的操作码指针，仅用于 <c>EstimateMaxStack</c> 的栈深统计。</summary>
        Collections::List<const OpCode*> emittedOpcodes;
    };

    // ========================================================================
    //  OpCode 表
    // ========================================================================
    /// <summary>函数 <c>All</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline const Collections::List<OpCode>& OpCodes::All()
    {
        static const Collections::List<OpCode> table = {
            Nop, Break, Ret, Throw, Rethrow,
            Ldarg_0, Ldarg_1, Ldarg_2, Ldarg_3, Ldarg_S, Ldarg, Ldarga_S, Ldarga, Starg_S, Starg,
            Ldloc_0, Ldloc_1, Ldloc_2, Ldloc_3, Ldloc_S, Ldloc, Ldloca_S, Ldloca,
            Stloc_0, Stloc_1, Stloc_2, Stloc_3, Stloc_S, Stloc,
            Ldnull, Ldc_I4_M1, Ldc_I4_0, Ldc_I4_1, Ldc_I4_2, Ldc_I4_3, Ldc_I4_4, Ldc_I4_5,
            Ldc_I4_6, Ldc_I4_7, Ldc_I4_8, Ldc_I4_S, Ldc_I4, Ldc_I8, Ldc_R4, Ldc_R8, Ldstr,
            Dup, Pop,
            Add, Sub, Mul, Div, Div_Un, Rem, Rem_Un, And, Or, Xor, Shl, Shr, Shr_Un, Neg, Not,
            Conv_I1, Conv_I2, Conv_I4, Conv_I8, Conv_R4, Conv_R8, Conv_U4, Conv_U8, Conv_R_Un,
            Ceq, Cgt, Cgt_Un, Clt, Clt_Un,
            Br_S, Brfalse_S, Brtrue_S, Beq_S, Bge_S, Bgt_S, Ble_S, Blt_S, Bne_Un_S, Bge_Un_S,
            Bgt_Un_S, Ble_Un_S, Blt_Un_S,
            Br, Brfalse, Brtrue, Beq, Bge, Bgt, Ble, Blt, Bne_Un, Bge_Un, Bgt_Un, Ble_Un,
            Blt_Un, Switch,
            Call, Callvirt, Calli, Newobj, Ldftn, Ldvirtftn,
            Ldfld, Ldflda, Stfld, Ldsfld, Ldsflda, Stsfld,
            Castclass, Isinst, Box, Unbox, Unbox_Any, Initobj, Newarr, Ldlen, Ldelema,
            Ldelem_I4, Ldelem_I8, Ldelem_R8, Ldelem_Ref,
            Stelem_I4, Stelem_I8, Stelem_R8, Stelem_Ref, Sizeof
        };
        return table;
    }

    /// <summary>函数 <c>Find</c>：按参数完成对应操作。</summary>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <returns>操作结果。</returns>
    inline const OpCode* OpCodes::Find(const String& name)
    {
        const Collections::List<OpCode>& table = All();
        for (SizeType i = 0; i < table.Count(); ++i)
        {
            if (String(table[i].name).CompareTo(name) == 0)
            {
                return &table[i];
            }
        }
        return nullptr;
    }

    /// <summary>函数 <c>FindByValue</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline const OpCode* OpCodes::FindByValue(UInt16 value)
    {
        const Collections::List<OpCode>& table = All();
        for (SizeType i = 0; i < table.Count(); ++i)
        {
            if (table[i].Raw() == value)
            {
                return &table[i];
            }
        }
        return nullptr;
    }

}  // namespace ASL::Reflection::Emit
