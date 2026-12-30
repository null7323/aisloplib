#pragma once

// ============================================================================
//  ASL/Scripting/Bytecode.h
//  脚本引擎的指令集、编译产物与 Chunk 构造器
//
//  设计取舍
//  --------------------------------------------------------------------------
//    * 指令用「操作码 + 两个 Int32 操作数」的定长结构，牺牲一点内存换取
//      跳转回填、常量索引、局部变量槽都无需变长编码，header-only 实现更可靠；
//    * 顶层脚本与每个函数各占一个 ScriptChunk；MakeFunction 在运行时按
//      chunk 下标注册函数值，因此编译产物可以缓存、在多个 Runtime 上复用；
//    * ChunkBuilder 统一提供常量池、跳转回填与局部变量作用域，
//      JavaScript / TypeScript 与 Lua 两个前端共用同一套发射逻辑。
// ============================================================================

#include "NameTable.h"
#include "ScriptValue.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>字节码操作码。</summary>
    enum class OpCode : UInt8
    {
        /// <summary>压入常量（A 为常量下标）。</summary>
        Constant = 0,
        /// <summary>压入 undefined。</summary>
        Undefined,
        /// <summary>压入 null。</summary>
        Null,
        /// <summary>压入 true。</summary>
        True,
        /// <summary>压入 false。</summary>
        False,
        /// <summary>复制栈顶值。</summary>
        Dup,
        /// <summary>弹出栈顶。</summary>
        Pop,
        /// <summary>读全局（A 为名字常量下标）。</summary>
        GetGlobal,
        /// <summary>写全局（A 为名字常量下标，保留值）。</summary>
        SetGlobal,
        /// <summary>写全局并弹出值（后缀更新用）。</summary>
        SetGlobalDiscard,
        /// <summary>读局部槽（A 为槽号）。</summary>
        GetLocal,
        /// <summary>读闭包捕获槽（A 为闭包环境槽号）。</summary>
        GetCapture,
        /// <summary>读当前调用的逃逸局部槽（A 为局部环境槽号）。</summary>
        GetLocalCapture,
        /// <summary>写闭包捕获槽（A 为闭包环境槽号，保留值）。</summary>
        SetCapture,
        /// <summary>写当前调用的逃逸局部槽（A 为局部环境槽号，保留值）。</summary>
        SetLocalCapture,
        /// <summary>写闭包捕获槽并弹出值。</summary>
        SetCaptureDiscard,
        /// <summary>写当前调用的逃逸局部槽并弹出值。</summary>
        SetLocalCaptureDiscard,
        /// <summary>写局部槽（A 为槽号，保留值）。</summary>
        SetLocal,
        /// <summary>写局部槽并弹出值（后缀更新用）。</summary>
        SetLocalDiscard,
        /// <summary>
        /// 局部槽自增/自减（A 为槽号，B 为增量，负值表示减），不改变操作数栈。
        /// </summary>
        /// <remarks>
        /// 由优化器把 `GetLocal a; Constant 1; Add|Sub; SetLocalDiscard a`
        /// 这段四连融合而来，是循环增量最常见的形态。B&gt;0 走 Add 语义
        /// （字符串左值按拼接处理），B&lt;0 走减法语义，与原地字节码完全等价。
        /// </remarks>
        IncLocal,
        /// <summary>
        /// 属性自增/自减（A 为名字 ID，B 低位为方向、次低位为前后缀）。
        /// </summary>
        /// <remarks>
        /// 栈上只需要 target：`o.x++` 编译成 GetLocal o; IncField，读取、加减、
        /// 写回合并成一条。B 的 bit0 为 1 表示自减，bit1 为 1 表示后缀
        /// （返回旧值）。语义按 JS：先 ToNumber 再加一，结果写回属性。
        /// </remarks>
        IncField,
        /// <summary>属性自增并丢弃结果（语句级 `o.x++`）。</summary>
        IncFieldDiscard,
        /// <summary>
        /// 下标自增/自减（B 低位为方向、次低位为前后缀）。
        /// </summary>
        /// <remarks>
        /// 栈上需要 target 与 index：`a[i]++` 编译成 GetLocal a; GetLocal i; IncIndex。
        /// 编码与语义同 IncField，且 target / index 只求值一次。
        /// </remarks>
        IncIndex,
        /// <summary>下标自增并丢弃结果（语句级 `a[i]++`）。</summary>
        IncIndexDiscard,
        /// <summary>
        /// 局部槽算术写回：dst = lhs + rhs（A 为目标槽，B 打包两个源槽）。
        /// </summary>
        /// <remarks>
        /// B 的低 16 位是 rhs、高 16 位是 lhs，因此要求三个槽号都小于 65536。
        /// 由优化器把 `GetLocal lhs; GetLocal rhs; Add; SetLocalDiscard dst`
        /// 融合而来，覆盖 `s += i` / `c = a + b` 这类循环累加，不改变操作数栈。
        /// </remarks>
        AddLocalLocal,
        /// <summary>局部槽算术写回：dst = lhs - rhs。</summary>
        SubLocalLocal,
        /// <summary>局部槽算术写回：dst = lhs * rhs。</summary>
        MulLocalLocal,
        /// <summary>
        /// 局部槽与常量比较并压入布尔结果。
        /// </summary>
        /// <remarks>
        /// A 为槽号，B 的 bit4..31 为常量下标、bit0..3 为比较种类
        /// （0 Less / 1 LessEqual / 2 Greater / 3 GreaterEqual /
        ///   4 Equal / 5 NotEqual / 6 StrictEqual / 7 StrictNotEqual）。
        /// 由优化器把 `GetLocal a; Constant c; Less` 三连融合而来，
        /// 循环条件因此从四条指令降到两条。
        /// </remarks>
        CompareLocalConst,
        /// <summary>局部槽与常量取模（A 为槽号，B 为常量下标），栈净效果为压入结果。</summary>
        /// <remarks>
        /// 由优化器把 `GetLocal a; Constant c; Mod` 三连融合而来，是
        /// `a[i % 4]` 这类下标计算的常见形态；语义复用 VM 的 ModuloValues。
        /// </remarks>
        ModLocalConst,
        /// <summary>
        /// 常量 case 跳转表分派（A 为 chunk.SwitchTables 的下标）。
        /// </summary>
        /// <remarks>
        /// 所有 case 都是编译期常量时，用一次表查找替代顺序比较链；
        /// 目标 IP 存在表里，压缩指令时必须一并重映射。
        /// </remarks>
        SwitchJump,
        /// <summary>
        /// for...of 循环边界检查（A 为退出跳转目标，B 高 16 位为索引槽、低 16 位为数组槽）。
        /// </summary>
        /// <remarks>
        /// 把 `GetLocal index; GetLocal array; GetField length; Less; JumpIfFalse`
        /// 五连合成一条；仍然**每轮读取 length**，因此循环体内修改数组时
        /// 语义不变，只是少 4 次 dispatch 与 4 次栈操作。
        /// </remarks>
        JumpIfIndexBeyondLength,
        /// <summary>读属性（A 为名字常量下标）。</summary>
        GetField,
        /// <summary>读属性但保留 target（复合赋值写回时还要用）。</summary>
        GetFieldKeep,
        /// <summary>写属性（A 为名字常量下标，栈为 target,value）。</summary>
        SetField,
        /// <summary>写属性并丢弃赋值结果（语句级 `o.x = v`）。</summary>
        SetFieldDiscard,
        /// <summary>读下标（栈为 target,index）。</summary>
        GetIndex,
        /// <summary>读下标但保留 target 与 index（复合赋值写回时还要用）。</summary>
        GetIndexKeep,
        /// <summary>局部槽下标取值：dst = array[index]。</summary>
        /// <remarks>
        /// A 为目标槽，B 高 16 位为数组槽、低 16 位为索引槽。由优化器把
        /// `GetLocal array; GetLocal index; GetIndex; SetLocalDiscard dst` 四连
        /// 融合而来：直接读写局部窗口，不经过操作数栈。for...of 的每轮取值
        /// 因此少 3 次 dispatch 与 3 次栈操作；取值语义完全复用 runtime.GetIndex。
        /// </remarks>
        GetIndexLocalLocal,
        /// <summary>写下标（栈为 target,index,value）。</summary>
        SetIndex,
        /// <summary>写下标并丢弃赋值结果（语句级 `a[i] = v`）。</summary>
        SetIndexDiscard,
        /// <summary>删除属性（A 为名字常量下标，栈为 target，结果压入布尔）。</summary>
        DeleteField,
        /// <summary>删除下标（栈为 target,index，结果压入布尔；数组置为 undefined）。</summary>
        DeleteIndex,
        /// <summary>属性存在判定（栈为 target,key，结果压入布尔）。</summary>
        HasProperty,
        /// <summary>加法 / 字符串连接。</summary>
        Add,
        /// <summary>减法。</summary>
        Sub,
        /// <summary>乘法。</summary>
        Mul,
        /// <summary>除法。</summary>
        Div,
        /// <summary>取余。</summary>
        Mod,
        /// <summary>Lua 向下取整除法。</summary>
        FloorDiv,
        /// <summary>幂运算（右操作数为指数）。</summary>
        Pow,
        /// <summary>按位与（两侧先按 ToInt32 截断）。</summary>
        BitAnd,
        /// <summary>按位或。</summary>
        BitOr,
        /// <summary>按位异或。</summary>
        BitXor,
        /// <summary>左移（移位量按 32 取模）。</summary>
        ShiftLeft,
        /// <summary>算术右移（保留符号位）。</summary>
        ShiftRight,
        /// <summary>无符号右移（按 ToUint32 处理左侧）。</summary>
        ShiftRightUnsigned,
        /// <summary>按位取反（ToInt32 后 ~）。</summary>
        BitNot,
        /// <summary>数值取负。</summary>
        Neg,
        /// <summary>逻辑非。</summary>
        Not,
        /// <summary>字符串连接（Lua 的 ..）。</summary>
        Concat,
        /// <summary>取长度（Lua 的 # / JS 的 length）。</summary>
        Length,
        /// <summary>typeof。</summary>
        Typeof,
        /// <summary>宽松相等（==）。</summary>
        Equal,
        /// <summary>宽松不等（!=）。</summary>
        NotEqual,
        /// <summary>严格相等（=== / Lua ==）。</summary>
        StrictEqual,
        /// <summary>严格不等（!== / Lua ~=）。</summary>
        StrictNotEqual,
        /// <summary>小于。</summary>
        Less,
        /// <summary>小于等于。</summary>
        LessEqual,
        /// <summary>大于。</summary>
        Greater,
        /// <summary>大于等于。</summary>
        GreaterEqual,
        /// <summary>无条件跳转（A 为目标指令下标）。</summary>
        Jump,
        /// <summary>弹栈判假则跳转。</summary>
        JumpIfFalse,
        /// <summary>保栈判假则跳转（&amp;&amp; 短路用）。</summary>
        JumpIfFalseKeep,
        /// <summary>保栈判真则跳转（|| 短路用）。</summary>
        JumpIfTrueKeep,
        /// <summary>栈顶非 null / undefined 时跳转并保留值（?? 与 ?. 用）。</summary>
        JumpIfNotNullishKeep,
        /// <summary>构造数组（A 为元素个数）。</summary>
        MakeArray,
        /// <summary>构造对象（A 为键值对个数，栈上按 key,value 排列）。</summary>
        MakeObject,
        /// <summary>
        /// 构造具名对象（A 为键值对个数，B 为名字 ID 表在常量池的下标）。
        /// </summary>
        /// <remarks>
        /// 对象字面量 `{a: 1, b: 2}` 的键在编译期就已知，因此可以把键驻留成
        /// 名字 ID 一并放进常量池（每个 ID 用一个数值常量承载），运行时按
        /// 整数比较建字段，既不用构造临时 String 键，也不用做字符串比较。
        /// 键 ID 在栈上的布局是 value0, value1, ...（不再压 key）。
        /// </remarks>
        MakeObjectNamed,
        /// <summary>按 chunk 下标注册并压入函数值（A 为下标）。</summary>
        MakeFunction,
        /// <summary>调用（A 为实参个数）。</summary>
        Call,
        /// <summary>
        /// 方法调用（A 为显式实参个数）。
        /// 栈布局为 receiver, callee, arg0..argN-1；执行时把 receiver 插到
        /// 实参列表首位后按 Call(A+1) 调用，用于 Lua 的 obj:method(args)。
        /// </summary>
        CallMethod,
        /// <summary>返回当前帧。</summary>
        Return,
        /// <summary>枚举键：弹出值，压入键名数组（对象字段名 / 数组下标文本）。</summary>
        ObjectKeys,
        /// <summary>抛出异常（弹出栈顶值）。</summary>
        Throw,
        /// <summary>压入异常处理器（A 为 catch 入口指令下标）。</summary>
        PushHandler,
        /// <summary>弹出最近压入的异常处理器。</summary>
        PopHandler,
        /// <summary>局部槽加常量：A 为槽号（同时是目标与左值），B 为常量下标。</summary>
        /// <remarks>
        /// 由优化器把 `GetLocal a; Constant c; Add; SetLocalDiscard a` 融合而来，
        /// 保留 Add 的字符串左值拼接语义；字符串缓冲唯一持有时原地追加。
        /// </remarks>
        AddLocalConst,
        /// <summary>全局槽加局部槽：A 为全局槽（目标与左值），B 为局部槽号。</summary>
        AddGlobalLocal,
        /// <summary>全局槽加全局槽：A 为目标/左值全局槽，B 为右值全局槽。</summary>
        AddGlobalGlobal,
        /// <summary>全局槽加常量：A 为全局槽（目标与左值），B 为常量下标。</summary>
        AddGlobalConst,
        /// <summary>局部槽下标取值写入全局槽：A 为目标全局槽，B 高 16 位为数组槽、低 16 位为索引槽。</summary>
        GetIndexLocalToGlobal,
        /// <summary>局部槽取模后写入局部槽：A 为目标槽，B 为源槽，C 为常量下标。</summary>
        ModLocalToLocal,
        /// <summary>对象字段加常量写回：A 为对象所在全局槽，B 为字段名 ID，C 为常量下标。</summary>
        AddFieldGlobalConst,
        /// <summary>局部槽与常量比较为假时跳转：A 为跳转目标，B 为局部槽，C 为打包的常量下标与比较种类。</summary>
        JumpIfLocalCompareFalse,
        /// <summary>全局槽与常量比较为假时跳转：A 为跳转目标，B 为全局槽，C 为打包的常量下标与比较种类。</summary>
        JumpIfGlobalCompareFalse,
        /// <summary>栈顶两个值比较为假时跳转：A 为跳转目标，B 为比较操作码。</summary>
        JumpIfCompareFalse,
        /// <summary>局部槽自增后无条件跳转：A 为跳转目标，B 为局部槽，C 为增量。</summary>
        IncLocalJump,
        /// <summary>局部槽与常量算术运算并压入结果：A 为局部槽，B 为常量下标，C 为运算操作码。</summary>
        CalcLocalConst,
        /// <summary>复制栈顶两个值：... x y → ... x y x y。</summary>
        Dup2,
        /// <summary>下标元素加常量写回：栈为 target,index,value；A 为常量下标。</summary>
        AddIndexConst,
        /// <summary>局部槽加常量后无条件跳转：A 为跳转目标，B 为局部槽，C 为常量下标。</summary>
        AddLocalConstJump,
        /// <summary>全局槽加常量后无条件跳转：A 为跳转目标，B 为全局槽，C 为常量下标。</summary>
        AddGlobalConstJump,
        /// <summary>零参全局函数调用并把结果写入全局槽：A 为被调全局槽，B 为目标全局槽。</summary>
        CallGlobalZero,
        /// <summary>零参局部函数调用并把结果写入局部槽：A 为被调局部槽，B 为目标局部槽（调用者窗口）。</summary>
        CallLocalZero,
        /// <summary>两局部槽算术并压入结果：A 为左槽，B 为右槽，C 为运算操作码。</summary>
        CalcLocalLocal,
        /// <summary>算术结果写入局部槽：A 为局部槽，B 为运算操作码；栈顶两值出栈。</summary>
        LocalBinaryStore,
        /// <summary>算术结果写入全局槽：A 为全局槽，B 为运算操作码；栈顶两值出栈。</summary>
        GlobalBinaryStore,
        /// <summary>复合下标更新：栈为 t1,i1,t2,i2；A 为常量下标；t1[i1] = t2[i2] + const。</summary>
        IndexUpdateAdd,
        /// <summary>停机。</summary>
        Halt,
    };

    /// <summary>一条定长指令。</summary>
    struct Instruction final
    {
        /// <summary>操作码。</summary>
        OpCode Op = OpCode::Halt;
        /// <summary>主操作数（常量下标 / 跳转目标 / 槽号 / 个数）。</summary>
        Int32 A = 0;
        /// <summary>备用操作数。</summary>
        Int32 B = 0;
        /// <summary>第三操作数（融合指令的常量下标 / 比较种类 / 增量等）。</summary>
        Int32 C = 0;
    };

    // ScriptCapture 定义位于 ScriptValue.h（ScriptRuntime::FunctionInfo 持有它）

    /// <summary>常量 case 的跳转表。</summary>
    struct ScriptSwitchTable final
    {
        /// <summary>判别值所在的局部槽。</summary>
        UInt32 SubjectSlot = 0;
        /// <summary>case 常量（与 Targets 一一对应）。</summary>
        std::vector<ScriptValue> Keys;
        /// <summary>命中后跳转的指令下标。</summary>
        std::vector<Int32> Targets;
        /// <summary>无命中时的跳转目标。</summary>
        Int32 DefaultTarget = -1;
        /// <summary>Keys 是否全为数值且已按升序排序（可用二分查找）。</summary>
        bool SortedByNumber = false;
    };

    /// <summary>一段字节码（顶层脚本或一个函数体）。</summary>
    struct ScriptChunk final
    {
        /// <summary>名字（顶层为 &lt;main&gt;）。</summary>
        String Name;
        /// <summary>常量池。</summary>
        Collections::List<ScriptValue> Constants;
        /// <summary>指令流。</summary>
        Collections::List<Instruction> Code;
        /// <summary>形参个数。</summary>
        UInt32 ParameterCount = 0;
        /// <summary>局部槽总数。</summary>
        UInt32 LocalCount = 0;
        /// <summary>闭包环境中捕获变量的数量。</summary>
        UInt32 CaptureCount = 0;
        /// <summary>字段 <c>LocalEnvironmentCount</c>：保存所属类型的状态。</summary>
        UInt32 LocalEnvironmentCount = 0;
        /// <summary>被闭包捕获的局部槽到环境槽的映射，-1 表示未提升。</summary>
        std::vector<Int32> LocalCaptureSlots;
        /// <summary>
        /// 对象字面量的键 ID 表集合。
        /// </summary>
        /// <remarks>
        /// 每个对象字面量占一段连续的 ID，`MakeObjectNamed` 的 B 操作数是
        /// 段起点。键在编译期就确定，运行时不构造字符串也不做名字比较。
        /// </remarks>
        std::vector<UInt32> ObjectKeys;
        /// <summary>字段 <c>Captures</c>：保存所属类型的状态。</summary>
        std::vector<ScriptCapture> Captures;
        /// <summary>switch 跳转表（下标由 SwitchJump 的 A 引用）。</summary>
        std::vector<ScriptSwitchTable> SwitchTables;
    };

    /// <summary>编译 / 运行诊断。</summary>
    struct ScriptDiagnostic final
    {
        /// <summary>行号（1 基）。</summary>
        Int32 Line = 1;
        /// <summary>列号（1 基）。</summary>
        Int32 Column = 1;
        /// <summary>消息。</summary>
        String Message;
    };

    /// <summary>编译产物：可缓存、可重复执行。</summary>
    struct ScriptModule final
    {
        /// <summary>字节码块（下标 0 为顶层）。</summary>
        Collections::List<ScriptChunk> Chunks;
        /// <summary>是否编译成功。</summary>
        bool Success = false;
        /// <summary>是否使用 Lua 运行时语义（真值、取模、整除）。</summary>
        bool LuaSemantics = false;
        /// <summary>诊断列表。</summary>
        Collections::List<ScriptDiagnostic> Diagnostics;
        /// <summary>模块级名字驻留表（指令里的名字 ID 指向这里）。</summary>
        ScriptNameTable Names;
    };

    /// <summary>Chunk 构造器：常量池、跳转回填、局部变量作用域。</summary>
    class ChunkBuilder final
    {
    private:
        ScriptChunk& chunk;
        ScriptNameTable* names = nullptr;
        std::vector<std::string> locals;
        std::vector<Int32> localSlots;
        std::vector<SizeType> scopeStarts;
        Int32 nextLocalSlot = 0;

    public:
        /// <summary>绑定到目标 chunk。</summary>
        /// <param name="target">目标字节码块。</param>
        explicit ChunkBuilder(ScriptChunk& target, ScriptNameTable* moduleNames)
            : chunk(target), names(moduleNames) {}

        /// <summary>目标 chunk。</summary>
        /// <returns>字节码块引用。</returns>
        [[nodiscard]] ScriptChunk& Chunk() const noexcept { return chunk; }

        /// <summary>追加一条指令。</summary>
        /// <param name="op">操作码。</param>
        /// <param name="a">主操作数。</param>
        /// <param name="b">备用操作数。</param>
        /// <returns>指令下标。</returns>
        SizeType Emit(OpCode op, Int32 a = 0, Int32 b = 0)
        {
            chunk.Code.push_back(Instruction{op, a, b});
            return chunk.Code.size() - 1;
        }

        /// <summary>加入常量（相同类型与值复用已有下标）。</summary>
        /// <param name="value">常量值。</param>
        /// <returns>常量下标。</returns>
        /// <remarks>
        /// 去重有两个作用：常量池不会因为同一个字面量反复出现而膨胀；
        /// 更重要的是让「相同的常量」在字节码里具有相同操作数，优化器才能
        /// 判定两段子序列完全一致（例如 `a[i % 4] = a[i % 4] + 1` 里的两处 i%4）。
        /// 数组 / 对象 / 函数常量带句柄，不参与去重。
        /// </remarks>
        Int32 AddConstant(const ScriptValue& value)
        {
            for (SizeType i = 0; i < chunk.Constants.size(); ++i)
            {
                if (SameConstant(chunk.Constants[i], value)) { return static_cast<Int32>(i); }
            }
            chunk.Constants.push_back(value);
            return static_cast<Int32>(chunk.Constants.size() - 1);
        }

        /// <summary>两个常量是否可视为同一项。</summary>
        /// <param name="left">左常量。</param>
        /// <param name="right">右常量。</param>
        /// <returns>类型与值都相同时 true。</returns>
        [[nodiscard]] static bool SameConstant(const ScriptValue& left,
                                               const ScriptValue& right) noexcept
        {
            if (left.Type() != right.Type()) { return false; }
            switch (left.Type())
            {
            case ScriptType::Undefined:
            case ScriptType::Null:
                return true;
            case ScriptType::Boolean:
                return left.AsBoolean() == right.AsBoolean();
            case ScriptType::Number:
            {
                // 按位比较：区分 +0 / -0（1/+0 与 1/-0 结果不同），
                // 同时让 NaN 常量也能复用已有项。
                const Float64 a = left.AsNumber();
                const Float64 b = right.AsNumber();
                return std::memcmp(&a, &b, sizeof(Float64)) == 0;
            }
            case ScriptType::String:
                return left.AsString() == right.AsString();
            default:
                return false;
            }
        }

        /// <summary>加入名字字符串常量。</summary>
        /// <param name="name">名字。</param>
        /// <returns>常量下标。</returns>
        Int32 AddName(const std::string& name)
        {
            // 名字不再进常量池：驻留成 ID，运行时按 ID 直接索引全局槽 / 字段表
            return names == nullptr ? 0 : static_cast<Int32>(names->Intern(name));
        }

        /// <summary>把名字驻留成 ID（供对象字面量的键使用）。</summary>
        /// <param name="name">键名。</param>
        /// <returns>名字 ID。</returns>
        UInt32 InternName(const std::string& name)
        {
            return names == nullptr ? 0u : names->Intern(name);
        }

        /// <summary>把一组键 ID 追加到 chunk 的键表，返回起始下标。</summary>
        /// <param name="keys">键 ID 列表。</param>
        /// <returns>起始下标；空列表返回 0。</returns>
        Int32 AppendObjectKeys(const std::vector<UInt32>& keys)
        {
            if (keys.empty()) { return 0; }
            const Int32 at = static_cast<Int32>(chunk.ObjectKeys.size());
            chunk.ObjectKeys.insert(chunk.ObjectKeys.end(), keys.begin(), keys.end());
            return at;
        }

        /// <summary>当前指令数（回填目标用）。</summary>
        /// <returns>下一条指令的下标。</returns>
        [[nodiscard]] Int32 Offset() const noexcept
        {
            return static_cast<Int32>(chunk.Code.size());
        }

        /// <summary>发射占位跳转指令。</summary>
        /// <param name="op">跳转操作码。</param>
        /// <returns>待回填的指令下标。</returns>
        Int32 EmitJump(OpCode op) { return static_cast<Int32>(Emit(op, -1, 0)); }

        /// <summary>回填跳转目标。</summary>
        /// <param name="instruction">占位指令下标。</param>
        /// <param name="target">目标指令下标，默认当前位置。</param>
        void Patch(Int32 instruction, Int32 target = -1)
        {
            if (instruction < 0 || instruction >= static_cast<Int32>(chunk.Code.size()))
            {
                return;
            }
            chunk.Code[static_cast<SizeType>(instruction)].A =
                target < 0 ? Offset() : target;
        }

        /// <summary>进入作用域。</summary>
        /// <summary>当前作用域嵌套深度（0 = 顶层）。</summary>
        [[nodiscard]] SizeType ScopeDepth() const noexcept { return scopeStarts.size(); }

        /// <summary>函数 <c>BeginScope</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void BeginScope() { scopeStarts.push_back(locals.size()); }

        /// <summary>退出作用域（槽不复用，保证调试期下标稳定）。</summary>
        void EndScope()
        {
            if (scopeStarts.empty()) { return; }
            locals.resize(scopeStarts.back());
            scopeStarts.pop_back();
        }

        /// <summary>声明局部变量。</summary>
        /// <param name="name">变量名。</param>
        /// <returns>局部槽号。</returns>
        Int32 DeclareLocal(const std::string& name)
        {
            const Int32 slot = static_cast<Int32>(locals.size());
            locals.push_back(name);
            chunk.LocalCount = (std::max)(chunk.LocalCount,
                                          static_cast<UInt32>(locals.size()));
            return slot;
        }

        /// <summary>解析局部变量。</summary>
        /// <param name="name">变量名。</param>
        /// <returns>局部槽号；未声明返回 -1。</returns>
        [[nodiscard]] Int32 ResolveLocal(const std::string& name) const noexcept
        {
            for (SizeType i = locals.size(); i > 0; --i)
            {
                if (locals[i - 1] == name) { return static_cast<Int32>(i - 1); }
            }
            return -1;
        }

        /// <summary>预留局部槽（函数参数）。</summary>
        /// <param name="count">槽数。</param>
        void ReserveLocals(UInt32 count)
        {
            chunk.LocalCount = (std::max)(chunk.LocalCount, count);
        }

        public:
        /// <summary>以 2 为底的对数近似（位提取 + 3 项 atanh 级数，相对误差约 1e-6）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>log2(x)；x 非正返回 -1e300。</returns>
        [[nodiscard]] static double ApproxLog2(double x) noexcept
        {
            if (!(x > 0.0)) { return -1.0e300; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = x;
            const int exponent = static_cast<int>((value.asBits >> 52) & 0x7FFull) - 1023;
            value.asBits = (value.asBits & 0x000FFFFFFFFFFFFFull) | (1023ull << 52);
            const double mantissa = value.asDouble;
            const double s = (mantissa - 1.0) / (mantissa + 1.0);
            const double s2 = s * s;
            return static_cast<double>(exponent) + 2.8853900817779268 * s * (1.0 + s2 / 3.0 + s2 * s2 / 5.0);
        }

        /// <summary>2 的 x 次幂近似（就近指数归约 + 3 阶多项式，相对误差约 1e-5）。</summary>
        /// <param name="x">指数。</param>
        /// <returns>2^x；溢出返回极大值，下溢返回 0。</returns>
        [[nodiscard]] static double ApproxExp2(double x) noexcept
        {
            if (x > 1023.0) { return 1.0e308; }
            if (x < -1074.0) { return 0.0; }
            const double kd = x >= 0.0
                ? static_cast<double>(static_cast<long long>(x + 0.5))
                : static_cast<double>(static_cast<long long>(x - 0.5));
            const double r = x - kd;
            const double poly = 1.0 + r * (0.6931471805599453 +
                                          r * (0.2402265069591007 + r * 0.05550410866482158));
            const int k = static_cast<int>(kd);
            if (k > 1023) { return 1.0e308; }
            if (k < -1074) { return 0.0; }
            union { double asDouble; UInt64 asBits; } power;
            power.asBits = static_cast<UInt64>(k + 1023) << 52;
            return poly * power.asDouble;
        }

        /// <summary>魔数初值 + 一次牛顿迭代的倒数平方根近似（相对误差约 1e-3）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>1/sqrt(x)；x 非正返回 0。</returns>
        [[nodiscard]] static double ApproxInvSqrt(double x) noexcept
        {
            if (!(x > 0.0)) { return 0.0; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = x;
            value.asBits = 0x5FE6EB50C7B537A9ull - (value.asBits >> 1);
            const double guess = value.asDouble;
            return guess * (1.5 - 0.5 * x * guess * guess);
        }

        /// <summary>基于倒数平方根的平方根近似（相对误差约 2e-3）。</summary>
        /// <param name="x">非负数。</param>
        /// <returns>sqrt(x)；x 非正返回 0。</returns>
        [[nodiscard]] static double ApproxSqrt(double x) noexcept
        {
            return x > 0.0 ? x * ApproxInvSqrt(x) : 0.0;
        }

        /// <summary>无开方的二维欧氏范数近似（较大分量乘二次多项式，误差约 2%）。</summary>
        /// <param name="a">第一分量。</param>
        /// <param name="b">第二分量。</param>
        /// <returns>近似 sqrt(a*a + b*b)。</returns>
        [[nodiscard]] static double ApproxHypot(double a, double b) noexcept
        {
            double hi = a > b ? a : b;
            double lo = a > b ? b : a;
            if (hi < 0.0) { hi = -hi; }
            if (lo < 0.0) { lo = -lo; }
            if (hi == 0.0) { return 0.0; }
            const double t = lo / hi;
            return hi * (1.0 + 0.41421356 * t * t);
        }

    };
    /// <summary>把函数体 chunk 包成共享所有权（供 FunctionInfo::Body 使用）。</summary>
    /// <param name="body">函数体。</param>
    /// <returns>共享指针；拷贝一次 chunk，之后多次调用共享同一份。</returns>
    [[nodiscard]] inline Memory::SharedPointer<const ScriptChunk> ShareChunk(
        const ScriptChunk& body)
    {
        return Memory::MakeShared<ScriptChunk>(body);
    }

}  // namespace ASL::Scripting
