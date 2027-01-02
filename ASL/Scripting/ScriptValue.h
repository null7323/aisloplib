#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Scripting/ScriptValue.h
//  脚本值：动态类型、句柄对象池、名字驻留表与运行时（ScriptRuntime）
//
//  ⚠ 重建说明（2026-11-16）：本文件在无人值守扩充期间被一次失败的补丁脚本
//  截断清空（io.open("w") 先截断文件、随后因非法 newline 参数抛异常）。
//  本版本是依据全部消费者（VirtualMachine / JavaScriptCompiler / LuaCompiler
//  / NativeBinding / GraphicsBinding / ScriptEngine / NameTable / Scripting /
//  测试套件 32297 项检查）重建的等价实现：API 形状与原版对齐，
//  语义由测试套件逐项验证。
//
//  值布局
//  --------------------------------------------------------------------------
//    ScriptValue 为 16 字节（1 字节 tag + 8 字节 payload + 尾部对齐），
//    字符串走共享缓冲（ScriptStringBuffer，引用计数），拷贝是位拷贝；
//    操作数栈 / 局部槽每格的内存流量小，栈上读写不走 String 的拷贝构造。
//
//  对象模型
//  --------------------------------------------------------------------------
//    * 数组 / 对象 / 函数 / 环境都驻留在 ScriptRuntime 的句柄池里，
//      ScriptValue 只携带池下标；
//    * BeginExecution 记录执行基线，EndExecution 复位步数预算；
//    * 宿主函数（std::function）与零类型擦除原生函数指针统一进入
//      hostFunctions 池，CallHost 按句柄调用并转发宿主错误。
//
//  标准库（ScriptRuntime::InstallStandardLibrary）
//  --------------------------------------------------------------------------
//  按 **函数式** 形式提供（接收者作为第一个参数）：
//      字符串  split · join · trim · upper · lower · substr · indexOf ·
//              replace · repeat
//      数组    push · pop · shift · slice · reverse · sort · indexOf
//      数值    parseInt · parseFloat · isNaN · isFinite
//      命名空间 Math.{abs,floor,ceil,round,trunc,sign,pow,log,exp,sin,cos,
//                    tan,atan2,hypot,random,PI,E}
//              JSON.{stringify,parse} · Object.{keys,values} · keys
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../Serialization/Json.h"
#include "../String.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>脚本值的动态类型标签。</summary>
    enum class ScriptType : UInt8
    {
        /// <summary>undefined。</summary>
        Undefined = 0,
        /// <summary>null。</summary>
        Null = 1,
        /// <summary>布尔。</summary>
        Boolean = 2,
        /// <summary>双精度数值。</summary>
        Number = 3,
        /// <summary>字符串（共享缓冲）。</summary>
        String = 4,
        /// <summary>数组（句柄池）。</summary>
        Array = 5,
        /// <summary>对象（句柄池）。</summary>
        Object = 6,
        /// <summary>脚本函数（句柄池）。</summary>
        Function = 7,
        /// <summary>宿主 / 原生函数（句柄池）。</summary>
        Native = 8,
    };

    // 前向声明（ScriptChunk 完整定义在 Bytecode.h；此处仅以智能指针引用，
    // Memory::SharedPointer 的控制块删除器是类型擦除的，允许不完整类型）
    class ScriptRuntime;
    struct ScriptChunk;

    /// <summary>闭包捕获描述：函数值创建时从父环境抓取一个单元。</summary>
    struct ScriptCapture final
    {
        /// <summary>字段 <c>NameId</c>：保存所属类型的状态。</summary>
        UInt32 NameId = 0;
        /// <summary>字段 <c>FromLocalEnvironment</c>：保存所属类型的状态。</summary>
        bool FromLocalEnvironment = false;
        /// <summary>字段 <c>ParentSlot</c>：保存所属类型的状态。</summary>
        UInt32 ParentSlot = 0;
    };

    // ========================================================================
    //  ScriptStringBuffer —— 字符串共享缓冲
    // ========================================================================

    /// <summary>字符串共享缓冲：拷贝 ScriptValue 时 AddRef，析构时 Release。</summary>
    class ScriptStringBuffer final
    {
    public:
        /// <summary>构造空缓冲。</summary>
        ScriptStringBuffer() = default;

        /// <summary>从文本构造。</summary>
        /// <param name="text">文本。</param>
        explicit ScriptStringBuffer(const String& text) : value(text) {}

        /// <summary>文本内容。</summary>
        /// <returns>只读文本。</returns>
        [[nodiscard]] const String& Value() const noexcept { return value; }

        /// <summary>引用计数（VM 热路径判断唯一所有权用）。</summary>
        /// <returns>当前引用数。</returns>
        [[nodiscard]] UInt32 ReferenceCount() const noexcept { return references; }

        /// <summary>原地追加文本（仅当缓冲唯一持有时由 VM 调用）。</summary>
        /// <param name="text">追加内容。</param>
        void AppendInPlace(const String& text) { value.Append(text); }

        /// <summary>
        /// 原地重复追加一段字节（JIT 的「追加循环」把 N 轮逐字节追加折叠成一次批量填充）。
        /// </summary>
        /// <param name="data">被重复的字节串。</param>
        /// <param name="length">单轮追加长度（字节）。</param>
        /// <param name="repeat">重复轮数。</param>
        /// <remarks>
        /// 先按 <c>length * repeat</c> 预留容量，再把字节串铺进 256 字节的中继块重复追加，
        /// 因此总工作量是一次扩容加一次线性拷贝，而不是 N 次独立追加。
        /// </remarks>
        void AppendRepeated(const char* data, SizeType length, SizeType repeat)
        {
            if (data == nullptr || length == 0 || repeat == 0)
            {
                return;
            }
            constexpr SizeType RelaySize = 256;
            value.Reserve(value.Length() + length * repeat);
            if (length >= RelaySize)
            {
                for (SizeType round = 0; round < repeat; ++round)
                {
                    value.Append(data, length);
                }
                return;
            }
            // 中继块：把字面量铺满一次，之后的重复直接整块 memcpy。
            char relay[RelaySize];
            const SizeType perRelay = RelaySize / length;
            for (SizeType index = 0; index < perRelay; ++index)
            {
                std::memcpy(relay + index * length, data, length);
            }
            const SizeType relayBytes = perRelay * length;
            SizeType remaining = repeat;
            while (remaining >= perRelay)
            {
                value.Append(relay, relayBytes);
                remaining -= perRelay;
            }
            for (SizeType index = 0; index < remaining; ++index)
            {
                value.Append(data, length);
            }
        }

        /// <summary>增加引用。</summary>
        void AddRef() const noexcept { ++references; }

        /// <summary>减少引用，归零时销毁自身。</summary>
        void Release() const noexcept
        {
            if (--references == 0) { delete this; }
        }

    private:
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        String value;
        /// <summary>保存 <c>references</c> 的状态；类型与取值范围见声明。</summary>
        mutable UInt32 references = 1;
    };

    // ========================================================================
    //  ScriptValue —— 16 字节 tagged union
    // ========================================================================

    /// <summary>脚本值：16 字节 tagged union，标量拷贝是位拷贝。</summary>
    class ScriptValue final
    {
    public:
        /// <summary>无效句柄。</summary>
        static constexpr UInt32 InvalidHandle = 0xFFFFFFFFu;

    private:
        ScriptType type = ScriptType::Undefined;
        /// <summary>类型 <c>Payload</c>：职责与用法见下列公开成员。</summary>
        union Payload
        {
            /// <summary>数值 / 布尔（布尔存 0 或 1）。</summary>
            Float64 number;
            /// <summary>句柄池下标。</summary>
            UInt32 handle;
            /// <summary>字符串缓冲。</summary>
            ScriptStringBuffer* text;
            /// <summary>默认构造。</summary>
            Payload() noexcept : number(0.0) {}
        } payload;

        /// <summary>释放持有的字符串缓冲（若有）。</summary>
        void ReleaseText() noexcept
        {
            if (type == ScriptType::String && payload.text != nullptr)
            {
                payload.text->Release();
                payload.text = nullptr;
            }
        }

        /// <summary>接管一个缓冲指针的引用。</summary>
        /// <param name="buffer">缓冲；可为空。</param>
        void AdoptText(ScriptStringBuffer* buffer) noexcept
        {
            type = ScriptType::String;
            payload.text = buffer;
        }

    public:
        /// <summary>
        /// 原地追加（VM 热路径）：当自身是字符串且缓冲唯一持有时，
        /// 把 other（字符串）直接追加进自己的缓冲，避免 O(n) 拷贝新缓冲。
        /// </summary>
        /// <param name="other">右操作数（仅支持字符串）。</param>
        /// <returns>完成原地追加返回 true；否则调用方回退到常规 Add。</returns>
        bool TryAppendInPlace(const ScriptValue& other)
        {
            if (type != ScriptType::String || payload.text == nullptr)
            {
                return false;
            }
            if (other.type != ScriptType::String || other.payload.text == nullptr)
            {
                return false;
            }
            if (payload.text->ReferenceCount() != 1)
            {
                return false;
            }
            payload.text->AppendInPlace(other.payload.text->Value());
            return true;
        }

        /// <summary>字符串共享缓冲指针（非字符串返回 nullptr；用于写时复制判定）。</summary>
        /// <returns>缓冲指针。</returns>
        [[nodiscard]] ScriptStringBuffer* StringBuffer() const noexcept
        {
            return type == ScriptType::String ? payload.text : nullptr;
        }

        /// <summary>构造 undefined。</summary>
        ScriptValue() = default;

        /// <summary>拷贝构造（字符串共享缓冲）。</summary>
        /// <param name="other">源值。</param>
        ScriptValue(const ScriptValue& other) noexcept
            : type(other.type), payload(other.payload)
        {
            if (type == ScriptType::String && payload.text != nullptr)
            {
                payload.text->AddRef();
            }
        }

        /// <summary>拷贝赋值。</summary>
        /// <param name="other">源值。</param>
        /// <returns>自身。</returns>
        ScriptValue& operator=(const ScriptValue& other) noexcept
        {
            if (this != &other)
            {
                ReleaseText();
                type = other.type;
                payload = other.payload;
                if (type == ScriptType::String && payload.text != nullptr)
                {
                    payload.text->AddRef();
                }
            }
            return *this;
        }

        /// <summary>移动构造（字符串指针直接转移）。</summary>
        /// <param name="other">源值。</param>
        ScriptValue(ScriptValue&& other) noexcept
            : type(other.type), payload(other.payload)
        {
            other.type = ScriptType::Undefined;
            other.payload.number = 0.0;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源值。</param>
        /// <returns>自身。</returns>
        ScriptValue& operator=(ScriptValue&& other) noexcept
        {
            if (this != &other)
            {
                ReleaseText();
                type = other.type;
                payload = other.payload;
                other.type = ScriptType::Undefined;
                other.payload.number = 0.0;
            }
            return *this;
        }

        /// <summary>析构（释放字符串缓冲引用）。</summary>
        ~ScriptValue()
        {
            ReleaseText();
        }

        /// <summary>接管句柄（ScriptRuntime 的池创建路径专用）。</summary>
        /// <param name="targetType">目标类型。</param>
        /// <param name="handle">池下标。</param>
        void HandleAssign(ScriptType targetType, UInt32 handle) noexcept
        {
            type = targetType;
            payload.handle = handle;
        }

        /// <summary>构造 undefined。</summary>
        /// <returns>undefined 值。</returns>
        [[nodiscard]] static ScriptValue Undefined() noexcept { return ScriptValue(); }

        /// <summary>构造 null。</summary>
        /// <returns>null 值。</returns>
        [[nodiscard]] static ScriptValue Null() noexcept
        {
            ScriptValue value;
            value.type = ScriptType::Null;
            return value;
        }

        /// <summary>构造布尔。</summary>
        /// <param name="flag">真值。</param>
        /// <returns>布尔值。</returns>
        [[nodiscard]] static ScriptValue Boolean(bool flag) noexcept
        {
            ScriptValue value;
            value.type = ScriptType::Boolean;
            value.payload.number = flag ? 1.0 : 0.0;
            return value;
        }

        /// <summary>构造数值。</summary>
        /// <param name="number">数值。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static ScriptValue Number(Float64 number) noexcept
        {
            ScriptValue value;
            value.type = ScriptType::Number;
            value.payload.number = number;
            return value;
        }

        /// <summary>构造字符串（新建共享缓冲）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字符串值。</returns>
        [[nodiscard]] static ScriptValue Text(const String& text)
        {
            ScriptValue value;
            value.AdoptText(new ScriptStringBuffer(text));
            return value;
        }

        /// <summary>构造字符串（std::string 重载）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字符串值。</returns>
        [[nodiscard]] static ScriptValue Text(const std::string& text)
        {
            return Text(String(text.data(), static_cast<SizeType>(text.size())));
        }

        /// <summary>类型标签。</summary>
        /// <returns>类型。</returns>
        [[nodiscard]] ScriptType Type() const noexcept { return type; }

        /// <summary>数值载荷。</summary>
        /// <returns>数值。</returns>
        [[nodiscard]] Float64 AsNumber() const noexcept { return payload.number; }

        /// <summary>布尔载荷。</summary>
        /// <returns>真值。</returns>
        [[nodiscard]] bool AsBoolean() const noexcept { return payload.number != 0.0; }

        /// <summary>句柄池下标。</summary>
        /// <returns>句柄。</returns>
        [[nodiscard]] UInt32 HandleValue() const noexcept { return payload.handle; }

        /// <summary>字符串文本。</summary>
        /// <returns>文本（非字符串类型为空）。</returns>
        [[nodiscard]] String AsString() const
        {
            if (type == ScriptType::String && payload.text != nullptr)
            {
                return payload.text->Value();
            }
            return String();
        }

        /// <summary>字符串视图。</summary>
        /// <returns>std::string_view 视图。</returns>
        [[nodiscard]] std::string_view AsStringView() const
        {
            if (type == ScriptType::String && payload.text != nullptr)
            {
                const String& text = payload.text->Value();
                return std::string_view(text.Data(), text.Length());
            }
            return std::string_view();
        }

        /// <summary>长度（字符串 = 字符数；其它 = 0）。</summary>
        /// <returns>长度。</returns>
        [[nodiscard]] SizeType Length() const
        {
            if (type == ScriptType::String && payload.text != nullptr)
            {
                return payload.text->Value().Length();
            }
            return 0;
        }

        /// <summary>类型判定。</summary>
        [[nodiscard]] bool IsUndefined() const noexcept { return type == ScriptType::Undefined; }
        /// <summary>函数 <c>IsNull</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsNull() const noexcept { return type == ScriptType::Null; }
        /// <summary>函数 <c>IsBoolean</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsBoolean() const noexcept { return type == ScriptType::Boolean; }
        /// <summary>函数 <c>IsNumber</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsNumber() const noexcept { return type == ScriptType::Number; }
        /// <summary>函数 <c>IsString</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsString() const noexcept { return type == ScriptType::String; }
        /// <summary>函数 <c>IsArray</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsArray() const noexcept { return type == ScriptType::Array; }
        /// <summary>函数 <c>IsObject</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsObject() const noexcept { return type == ScriptType::Object; }
        /// <summary>函数 <c>IsFunction</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsFunction() const noexcept { return type == ScriptType::Function; }
        /// <summary>函数 <c>IsCallable</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsCallable() const noexcept
        {
            return type == ScriptType::Function || type == ScriptType::Native;
        }
    };

    /// <summary>宿主函数类型：入参视图由 VM 的操作数栈直接提供（不复制）。</summary>
    using HostFunction =
        std::function<ScriptValue(ScriptRuntime&, const ScriptValue*, SizeType)>;

    /// <summary>零类型擦除的原生函数指针（避免 std::function 间接层）。</summary>
    using NativeCallback =
        ScriptValue (*)(ScriptRuntime&, const ScriptValue* arguments, SizeType count,
                        void* context);

    // ========================================================================
    //  ScriptNameTable —— 名字驻留表
    // ========================================================================

    /// <summary>编译期名字驻留表：Intern 给出稳定 id，View 反查文本。</summary>
    class ScriptNameTable final
    {
    public:
        /// <summary>驻留一个名字（已存在则返回原 id）。</summary>
        /// <param name="name">名字。</param>
        /// <returns>稳定 id（0 起）。</returns>
        [[nodiscard]] UInt32 Intern(std::string_view name)
        {
            for (SizeType i = 0; i < entries.size(); ++i)
            {
                if (std::string_view(entries[i]) == name)
                {
                    return static_cast<UInt32>(i);
                }
            }
            entries.emplace_back(name);
            return static_cast<UInt32>(entries.size() - 1);
        }

        /// <summary>反查名字文本。</summary>
        /// <param name="id">驻留 id。</param>
        /// <returns>文本视图；越界为空。</returns>
        [[nodiscard]] std::string_view View(UInt32 id) const
        {
            if (id < entries.size())
            {
                return entries[id];
            }
            return std::string_view();
        }

        /// <summary>驻留名字列表（ScriptGlobals::BindNames 绑定用）。</summary>
        /// <returns>名字数组引用。</returns>
        [[nodiscard]] const std::vector<std::string>& Names() const noexcept
        {
            return entries;
        }

        /// <summary>已驻留名字数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries.size(); }

        /// <summary>是否为空。</summary>
        /// <returns>为空返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return entries.empty(); }

    private:
        /// <summary>字段 <c>entries</c>（id → 名字）。</summary>
        std::vector<std::string> entries;
    };

    // ========================================================================
    //  ScriptGlobals —— 槽式全局表
    // ========================================================================

    /// <summary>
    /// 槽式全局表：编译期用名字表把全局变量解析成槽下标（GetGlobalSlot /
    /// SetGlobalSlot），运行期宿主用名字读写（GetGlobal / SetGlobal）。
    /// </summary>
    class ScriptGlobals final
    {
        static constexpr SizeType MissingDynamicIndex = static_cast<SizeType>(-1);
    public:
        /// <summary>绑定模块名字表（槽下标与名字表下标一一对应）。
        /// **持有副本**：传入的表通常属于临时的编译产物（ScriptModule），
        /// 存指针会在模块销毁后悬垂。同名槽位继承既有值 —— 跨执行的全局
        /// （前一轮脚本定义的函数 / 变量）必须在新模块下继续可见。</summary>
        /// <param name="table">模块的名字表。</param>
        void BindNames(const std::vector<std::string>* table)
        {
            if (table != nullptr)
            {
                boundNames = *table;
                names = &boundNames;
                boundDynamicIndices.assign(boundNames.size(), MissingDynamicIndex);
                for (SizeType slot = 0; slot < boundNames.size(); ++slot)
                {
                    for (SizeType index = 0; index < dynamicNames.size(); ++index)
                    {
                        if (dynamicNames[index] == boundNames[slot])
                        {
                            boundDynamicIndices[slot] = index;
                            break;
                        }
                    }
                }
                // 槽位仅作无名字上下文的兜底；主存储按名字键控
                if (slots.size() < boundNames.size())
                {
                    slots.resize(boundNames.size(), ScriptValue::Undefined());
                }
            }
            else
            {
                boundNames.clear();
                boundDynamicIndices.clear();
                names = nullptr;
            }
        }

        /// <summary>全部槽值（垃圾回收的根遍历用）。</summary>
        /// <returns>槽值数组引用。</returns>
        [[nodiscard]] const std::vector<ScriptValue>& Slots() const noexcept { return slots; }

        /// <summary>按名字键控的全局值（垃圾回收的根遍历用）。</summary>
        /// <returns>名字键控值数组引用。</returns>
        [[nodiscard]] const std::vector<ScriptValue>& DynamicValues() const noexcept
        {
            return dynamicValues;
        }

        /// <summary>读槽（按当前绑定名字表把槽 id 解析成名字，再到名字键控的
        /// 全局存储取值 —— 跨模块 / 跨执行的全局以名字为持久键）。</summary>
        /// <param name="slot">槽下标（模块本地名字 id）。</param>
        /// <returns>值；无法解析为 undefined。</returns>
        [[nodiscard]] ASL_FORCEINLINE ScriptValue GetGlobalSlot(UInt32 slot) const
        {
            if (slot < boundNames.size())
            {
                const SizeType dynamicIndex = boundDynamicIndices[slot];
                if (dynamicIndex != MissingDynamicIndex)
                {
                    return dynamicValues[dynamicIndex];
                }
            }
            if (slot < slots.size())
            {
                return slots[slot];
            }
            return ScriptValue::Undefined();
        }

        /// <summary>写槽（按名字键控；无名字上下文时退回位置槽）。</summary>
        /// <param name="slot">槽下标。</param>
        /// <param name="value">值。</param>
        ASL_FORCEINLINE void SetGlobalSlot(UInt32 slot, const ScriptValue& value)
        {
            if (slot < boundNames.size())
            {
                SizeType& dynamicIndex = boundDynamicIndices[slot];
                if (dynamicIndex == MissingDynamicIndex)
                {
                    dynamicIndex = StoreGlobal(boundNames[slot], value);
                }
                else
                {
                    dynamicValues[dynamicIndex] = value;
                }
                return;
            }
            if (slot >= slots.size())
            {
                slots.resize(static_cast<SizeType>(slot) + 1u, ScriptValue::Undefined());
            }
            slots[slot] = value;
        }

        /// <summary>按槽取得只读引用（VM 热路径）：不创建动态槽，未解析时返回静态 undefined。</summary>
        /// <param name="slot">槽下标。</param>
        /// <returns>值引用。</returns>
        [[nodiscard]] ASL_FORCEINLINE const ScriptValue& SlotRefRead(UInt32 slot) const
        {
            if (slot < boundNames.size())
            {
                const SizeType dynamicIndex = boundDynamicIndices[slot];
                if (dynamicIndex != MissingDynamicIndex)
                {
                    return dynamicValues[dynamicIndex];
                }
            }
            else if (slot < slots.size())
            {
                return slots[slot];
            }
            static const ScriptValue undefined;
            return undefined;
        }

        /// <summary>按槽取得可写引用（VM 热路径）：缺失时按需创建动态槽。</summary>
        /// <param name="slot">槽下标。</param>
        /// <returns>可写值引用。</returns>
        [[nodiscard]] ASL_FORCEINLINE ScriptValue& SlotRef(UInt32 slot)
        {
            if (slot < boundNames.size())
            {
                SizeType& dynamicIndex = boundDynamicIndices[slot];
                if (dynamicIndex == MissingDynamicIndex)
                {
                    dynamicIndex = StoreGlobal(boundNames[slot], ScriptValue::Undefined());
                }
                return dynamicValues[dynamicIndex];
            }
            if (slot >= slots.size())
            {
                slots.resize(static_cast<SizeType>(slot) + 1u, ScriptValue::Undefined());
            }
            return slots[slot];
        }

        /// <summary>全局数量（仅名字键控的动态全局，不含模块局部名）。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType GlobalCount() const noexcept { return dynamicNames.size(); }

        /// <summary>按位置取全局名。</summary>
        /// <param name="index">下标。</param>
        /// <returns>名字视图；越界为空。</returns>
        [[nodiscard]] std::string_view GlobalNameAt(SizeType index) const
        {
            return index < dynamicNames.size() ? std::string_view(dynamicNames[index])
                                               : std::string_view();
        }

        /// <summary>是否存在指定名字的全局。</summary>
        /// <param name="name">名字。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool HasGlobal(std::string_view name) const
        {
            for (const std::string& entry : dynamicNames)
            {
                if (std::string_view(entry) == name) { return true; }
            }
            return false;
        }

        /// <summary>删除指定名字的全局，并修正绑定槽映射。</summary>
        /// <param name="name">名字。</param>
        /// <returns>删除成功返回 true。</returns>
        bool RemoveGlobal(std::string_view name)
        {
            for (SizeType index = 0; index < dynamicNames.size(); ++index)
            {
                if (std::string_view(dynamicNames[index]) != name) { continue; }
                dynamicNames.erase(dynamicNames.begin() + static_cast<std::ptrdiff_t>(index));
                dynamicValues.erase(dynamicValues.begin() + static_cast<std::ptrdiff_t>(index));
                for (SizeType slot = 0; slot < boundDynamicIndices.size(); ++slot)
                {
                    if (boundDynamicIndices[slot] == MissingDynamicIndex) { continue; }
                    if (boundDynamicIndices[slot] == index)
                    {
                        boundDynamicIndices[slot] = MissingDynamicIndex;
                    }
                    else if (boundDynamicIndices[slot] > index)
                    {
                        --boundDynamicIndices[slot];
                    }
                }
                return true;
            }
            return false;
        }

        /// <summary>按名字读全局（宿主路径）。</summary>
        /// <param name="name">名字。</param>
        /// <returns>值；不存在为 undefined。</returns>
        [[nodiscard]] ScriptValue GetGlobal(std::string_view name) const
        {
            const SizeType dynamicNamesSize = dynamicNames.size();
            for (SizeType i = 0; i < dynamicNamesSize; ++i)
            {
                if (std::string_view(dynamicNames[i]) == name)
                {
                    return dynamicValues[i];
                }
            }
            if (names != nullptr)
            {
                for (SizeType i = 0; i < names->size(); ++i)
                {
                    if (std::string_view((*names)[i]) == name && i < slots.size())
                    {
                        return slots[i];
                    }
                }
            }
            return ScriptValue::Undefined();
        }

        /// <summary>按名字写全局（宿主路径；不存在则追加动态槽）。</summary>
        /// <param name="name">名字。</param>
        /// <param name="value">值。</param>
        void SetGlobal(std::string_view name, const ScriptValue& value)
        {
            for (SizeType i = 0; i < dynamicNames.size(); ++i)
            {
                if (std::string_view(dynamicNames[i]) == name)
                {
                    dynamicValues[i] = value;
                    return;
                }
            }
            if (names != nullptr)
            {
                for (SizeType i = 0; i < names->size(); ++i)
                {
                    if (std::string_view((*names)[i]) == name)
                    {
                        boundDynamicIndices[i] = StoreGlobal(name, value);
                        return;
                    }
                }
            }
            StoreGlobal(name, value);
        }

    private:
        /// <summary>名字键控全局存储的直写（不查绑定表，避免递归）。</summary>
        /// <param name="name">名字。</param>
        /// <param name="value">值。</param>
        SizeType StoreGlobal(std::string_view name, const ScriptValue& value)
        {
            for (SizeType i = 0; i < dynamicNames.size(); ++i)
            {
                if (std::string_view(dynamicNames[i]) == name)
                {
                    dynamicValues[i] = value;
                    return i;
                }
            }
            // 注意：name 可能指向 dynamicNames 自身的缓冲，先拷贝再追加
            dynamicNames.push_back(std::string(name));
            dynamicValues.push_back(value);
            return dynamicNames.size() - 1;
        }

    public:

        /// <summary>反查名字表文本（GetFieldById 的热路径用）。</summary>
        /// <param name="id">驻留 id。</param>
        /// <returns>文本视图；越界为空。</returns>
        [[nodiscard]] std::string_view NameOf(UInt32 id) const
        {
            if (names != nullptr && id < names->size())
            {
                return (*names)[id];
            }
            return std::string_view();
        }

    private:
        /// <summary>字段 <c>names</c>（指向 owned 副本 boundNames，或 nullptr）。</summary>
        const std::vector<std::string>* names = nullptr;
        /// <summary>字段 <c>boundNames</c>（BindNames 拷贝的模块名字表，自有存储）。</summary>
        std::vector<std::string> boundNames;
        /// <summary>绑定槽对应的动态全局索引；缺失时为 MissingDynamicIndex。</summary>
        std::vector<SizeType> boundDynamicIndices;
        /// <summary>字段 <c>slots</c>（与 names 对齐的槽）。</summary>
        std::vector<ScriptValue> slots;
        /// <summary>字段 <c>dynamicNames</c>（宿主追加的名字）。</summary>
        std::vector<std::string> dynamicNames;
        /// <summary>字段 <c>dynamicValues</c>（与 dynamicNames 平行）。</summary>
        std::vector<ScriptValue> dynamicValues;
    };

    // ========================================================================
    //  JSON ↔ ScriptValue 转换
    // ========================================================================

    /// <summary>脚本值 → JSON 文档（JSON.stringify 的转换核心）。</summary>
    /// <param name="runtime">运行时（读数组 / 对象池）。</param>
    /// <param name="value">脚本值。</param>
    /// <param name="depth">递归深度（防环）。</param>
    /// <returns>JSON 文档。</returns>
    [[nodiscard]] inline Serialization::JsonValue ScriptValueToJson(
        ScriptRuntime& runtime, const ScriptValue& value, UInt32 depth = 0);

    /// <summary>JSON 文档 → 脚本值（JSON.parse 的转换核心）。</summary>
    /// <param name="runtime">运行时（创建数组 / 对象）。</param>
    /// <param name="value">JSON 值。</param>
    /// <returns>脚本值。</returns>
    [[nodiscard]] inline ScriptValue JsonToScriptValue(ScriptRuntime& runtime,
                                                       const Serialization::JsonValue& value);


    // ========================================================================
    //  ScriptRuntime —— 句柄池 + 运行时
    // ========================================================================

    /// <summary>脚本运行时：句柄池、全局表、宿主函数表与执行预算。</summary>
    class ScriptRuntime final
    {
    public:
        /// <summary>数组池元素。</summary>
        struct ScriptArray final
        {
            /// <summary>元素。</summary>
            std::vector<ScriptValue> Items;
        };

        /// <summary>对象字段。</summary>
        struct ScriptField final
        {
            /// <summary>键（UTF-8）。</summary>
            std::string Key;
            /// <summary>编译期驻留 id（-1 = 无）。</summary>
            Int32 Id = -1;
            /// <summary>值。</summary>
            ScriptValue Value;
        };

        /// <summary>对象池元素。</summary>
        struct ScriptObject final
        {
            /// <summary>字段序列（插入序）。</summary>
            Collections::List<ScriptField> Fields;
            /// <summary>
            /// 最近一次按驻留 id 命中的字段下标与 id（形状缓存，-1 表示无效）。
            /// </summary>
            /// <remarks>
            /// 字段只追加、按 id 查表是脚本对象访问的最热路径；缓存「上一次命中的
            /// (id, 下标)」后，同一形状上的重复访问（`o.x += 1` 之类）由 O(字段数)
            /// 降为 O(1)。删除字段会让后续下标位移，因此在删除时置为失效。
            /// </remarks>
            mutable Int32 CachedFieldId = -1;
            /// <summary>与 CachedFieldId 对应的字段下标。</summary>
            mutable UInt32 CachedFieldIndex = 0;

            /// <summary>按驻留 id 取字段值指针（带最近命中缓存）。</summary>
            /// <param name="id">驻留键 id。</param>
            /// <returns>字段值指针；不存在时返回 nullptr。</returns>
            [[nodiscard]] const ScriptValue* FindById(Int32 id) const noexcept
            {
                if (CachedFieldId == id && CachedFieldIndex < Fields.Count() &&
                    Fields[CachedFieldIndex].Id == id)
                {
                    return &Fields[CachedFieldIndex].Value;
                }
                for (SizeType index = 0; index < Fields.Count(); ++index)
                {
                    if (Fields[index].Id == id)
                    {
                        CachedFieldId = id;
                        CachedFieldIndex = static_cast<UInt32>(index);
                        return &Fields[index].Value;
                    }
                }
                return nullptr;
            }

            /// <summary>按驻留 id 取可写字段指针（热路径原地更新用）。</summary>
            /// <param name="id">驻留键 id。</param>
            /// <returns>字段值指针；不存在时返回 nullptr。</returns>
            [[nodiscard]] ScriptValue* FindById(Int32 id) noexcept
            {
                return const_cast<ScriptValue*>(
                    static_cast<const ScriptObject*>(this)->FindById(id));
            }

            /// <summary>让形状缓存失效（字段删除 / 下标位移后调用）。</summary>
            void InvalidateFieldCache() const noexcept { CachedFieldId = -1; }
        };

        /// <summary>脚本函数池元素。</summary>
        struct FunctionInfo final
        {
            /// <summary>函数名（调试 / 错误信息）。</summary>
            String Name;
            /// <summary>所属 chunk 下标（跨模块调用时可能无效）。</summary>
            UInt32 ChunkIndex = 0;
            /// <summary>所属模块（弱引用，仅用于同模块判定）。</summary>
            const void* OwnerModule = nullptr;
            /// <summary>函数体（跨模块 / 闭包自带函数体）。</summary>
            Memory::SharedPointer<const struct ScriptChunk> Body;
            /// <summary>形参数量。</summary>
            UInt32 ParameterCount = 0;
            /// <summary>捕获描述（与闭包环境单元一一对应）。</summary>
            std::vector<ScriptCapture> Captures;
            /// <summary>闭包环境句柄（InvalidHandle = 无）。</summary>
            UInt32 Environment = InvalidEnvironment;
        };

        /// <summary>无效环境句柄。</summary>
        static constexpr UInt32 InvalidEnvironment = 0xFFFFFFFFu;

        /// <summary>构造（安装标准库）。</summary>
        ScriptRuntime()
        {
            InstallStandardLibrary();
        }

        /// <summary>函数 <c>ScriptRuntime</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ScriptRuntime&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ScriptRuntime(const ScriptRuntime&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ScriptRuntime&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ScriptRuntime& operator=(const ScriptRuntime&) = delete;

        // ---- 执行预算 -------------------------------------------------------

        /// <summary>复位步数计数。</summary>
        void ResetSteps() noexcept { steps = 0; }

        /// <summary>读取已消耗的步数（供嵌套 Invoke 保存外层预算）。</summary>
        /// <returns>步数。</returns>
        [[nodiscard]] SizeType Steps() const noexcept { return steps; }

        /// <summary>恢复步数计数（嵌套 Invoke 返回后恢复外层预算）。</summary>
        /// <param name="value">步数。</param>
        void RestoreSteps(SizeType value) noexcept { steps = value; }

        /// <summary>步数预算推进。</summary>
        /// <returns>未超预算返回 true。</returns>
        [[nodiscard]] bool Tick() noexcept { return ++steps <= maxSteps; }

        /// <summary>
        /// 批量推进步数预算（JIT 循环退出时按实际执行的字节码指令数记账）。
        /// </summary>
        /// <param name="count">本次执行的指令条数。</param>
        /// <returns>累计步数未超上限返回 true。</returns>
        [[nodiscard]] bool AdvanceSteps(SizeType count) noexcept
        {
            steps += count;
            return steps <= maxSteps;
        }

        /// <summary>设置单次执行的最大指令数。</summary>
        /// <param name="limit">上限。</param>
        void SetMaxSteps(SizeType limit) noexcept { maxSteps = limit; }

        /// <summary>读取步数上限。</summary>
        /// <returns>上限。</returns>
        [[nodiscard]] SizeType MaxSteps() const noexcept { return maxSteps; }

        /// <summary>记录执行基线（进入 Execute / Invoke 时调用）。</summary>
        void BeginExecution() noexcept
        {
            arrayBaseline = arrays.size();
            objectBaseline = objects.size();
            functionBaseline = functions.size();
        }

        /// <summary>结束执行（复位步数；可带结果根值）。</summary>
        /// <param name="root">结果根值（保留其字符串缓冲语义）。</param>
        void EndExecution(const ScriptValue* root = nullptr) noexcept
        {
            (void)root;
            steps = 0;
        }

        // ---- 宿主输出与错误 -------------------------------------------------

        /// <summary>输出缓冲（print / io.write 落点）。</summary>
        /// <returns>文本引用。</returns>
        [[nodiscard]] String& Output() noexcept { return output; }

        /// <summary>输出缓冲（只读）。</summary>
        /// <returns>文本引用。</returns>
        [[nodiscard]] const String& Output() const noexcept { return output; }

        /// <summary>清空输出。</summary>
        void ClearOutput() noexcept { output = String(); }

        /// <summary>宿主错误（Native 回调写入，VM 转成脚本错误）。</summary>
        /// <returns>错误文本。</returns>
        [[nodiscard]] const String& HostError() const noexcept { return hostError; }

        /// <summary>写入宿主错误。</summary>
        /// <param name="message">错误文本。</param>
        void SetHostError(const String& message) { hostError = message; }

        /// <summary>写入宿主错误（std::string 重载）。</summary>
        /// <param name="message">错误文本。</param>
        void SetHostError(const std::string& message)
        {
            hostError = String(message.data(), static_cast<SizeType>(message.size()));
        }

        /// <summary>清除宿主错误。</summary>
        void ClearHostError() noexcept { hostError = String(); }

        // ---- 句柄池创建 -----------------------------------------------------

        /// <summary>创建数组（拷贝入参元素）。</summary>
        /// <param name="items">元素指针。</param>
        /// <param name="count">元素数。</param>
        /// <returns>数组值。</returns>
        [[nodiscard]] ScriptValue CreateArray(const ScriptValue* items, SizeType count)
        {
            const UInt32 handle = AllocateArraySlot();
            ScriptArray& array = arrays[handle];
            if (items != nullptr && count != 0)
            {
                array.Items.reserve(count);
                for (SizeType i = 0; i < count; ++i)
                {
                    array.Items.push_back(items[i]);
                }
            }
            ScriptValue value;
            value.HandleAssign(ScriptType::Array, handle);
            return value;
        }

        /// <summary>
        /// 枚举一个值的键：对象按字段插入序返回字段名，数组返回下标文本，
        /// 其他类型返回空数组（for...in 的取键语义）。
        /// </summary>
        /// <param name="value">被枚举的值。</param>
        /// <returns>键名数组。</returns>
        [[nodiscard]] ScriptValue KeysOf(const ScriptValue& value)
        {
            std::vector<ScriptValue> keys;
            if (value.Type() == ScriptType::Object &&
                value.HandleValue() < objects.size())
            {
                const ScriptObject& object = objects[value.HandleValue()];
                keys.reserve(object.Fields.Count());
                for (SizeType i = 0; i < object.Fields.Count(); ++i)
                {
                    keys.push_back(ScriptValue::Text(
                        String(object.Fields[i].Key.c_str(),
                               static_cast<SizeType>(object.Fields[i].Key.size()))));
                }
            }
            else if (value.Type() == ScriptType::Array &&
                     value.HandleValue() < arrays.size())
            {
                const ScriptArray& array = arrays[value.HandleValue()];
                keys.reserve(array.Items.size());
                for (SizeType i = 0; i < array.Items.size(); ++i)
                {
                    const std::string text = std::to_string(i);
                    keys.push_back(ScriptValue::Text(
                        String(text.c_str(), static_cast<SizeType>(text.size()))));
                }
            }
            return CreateArray(keys.data(), keys.size());
        }

        /// <summary>创建空对象。</summary>
        /// <returns>对象值。</returns>
        [[nodiscard]] ScriptValue CreateObject()
        {
            const UInt32 handle = AllocateObjectSlot();
            ScriptValue value;
            value.HandleAssign(ScriptType::Object, handle);
            return value;
        }

        // ====================================================================
        //  垃圾回收（可开关的标记-清除 + 空闲槽复用 + 压缩）
        // ====================================================================

        /// <summary>垃圾回收统计。</summary>
        struct ScriptGcStatistics final
        {
            /// <summary>已完成的回收轮数。</summary>
            UInt64 Collections = 0;
            /// <summary>累计回收的数组槽数量。</summary>
            UInt64 ReclaimedArrays = 0;
            /// <summary>累计回收的对象槽数量。</summary>
            UInt64 ReclaimedObjects = 0;
            /// <summary>累计回收的函数槽数量。</summary>
            UInt64 ReclaimedFunctions = 0;
            /// <summary>累计回收的闭包环境槽数量。</summary>
            UInt64 ReclaimedEnvironments = 0;
            /// <summary>压缩时释放的尾部槽数量。</summary>
            UInt64 TrimmedSlots = 0;
            /// <summary>当前存活的数组数量。</summary>
            SizeType LiveArrays = 0;
            /// <summary>当前存活的对象数量。</summary>
            SizeType LiveObjects = 0;
            /// <summary>当前存活的函数数量。</summary>
            SizeType LiveFunctions = 0;
            /// <summary>当前存活的闭包环境数量。</summary>
            SizeType LiveEnvironments = 0;
            /// <summary>四个池的当前容量合计（压缩后应显著下降）。</summary>
            SizeType PoolCapacity = 0;
        };

        /// <summary>是否启用垃圾回收（默认关闭；关闭时池只追加、行为与旧版一致）。</summary>
        /// <param name="enabled">启用为 true。</param>
        void SetGarbageCollectorEnabled(bool enabled) noexcept { gcEnabled = enabled; }

        /// <summary>垃圾回收是否启用。</summary>
        /// <returns>启用时返回 true。</returns>
        [[nodiscard]] bool GarbageCollectorEnabled() const noexcept { return gcEnabled; }

        /// <summary>设置自动回收阈值（累计分配次数）。</summary>
        /// <param name="allocations">阈值；0 表示不自动回收，只能显式调用。</param>
        void SetGcThreshold(UInt64 allocations) noexcept { gcThreshold = allocations; }

        /// <summary>
        /// 把一个值固定为 GC 根：宿主持有的句柄（回调、绑定对象等）必须固定，
        /// 否则一旦回收，句柄槽会被后续分配复用，宿主侧就会读到不相干的对象。
        /// </summary>
        /// <param name="value">要固定的值（按句柄与类型匹配）。</param>
        void PinValue(const ScriptValue& value) { pinnedRoots.push_back(value); }

        /// <summary>取消固定（按句柄与类型移除一条记录）。</summary>
        /// <param name="value">要取消固定的值。</param>
        void UnpinValue(const ScriptValue& value)
        {
            for (SizeType index = 0; index < pinnedRoots.size(); ++index)
            {
                if (pinnedRoots[index].Type() == value.Type() &&
                    pinnedRoots[index].HandleValue() == value.HandleValue())
                {
                    pinnedRoots.erase(pinnedRoots.begin() + static_cast<std::ptrdiff_t>(index));
                    return;
                }
            }
        }

        /// <summary>已固定的根数量。</summary>
        /// <returns>根数量。</returns>
        [[nodiscard]] SizeType PinnedRootCount() const noexcept { return pinnedRoots.size(); }

        /// <summary>
        /// 注册额外的根访问器：虚拟机用它把操作数栈、帧局部窗口、栈顶缓存等内部根
        /// 交给回收器；访问器内部调用 <see cref="MarkValue"/> 逐个标记。
        /// </summary>
        /// <param name="visitor">访问器函数指针（可为 nullptr 取消注册）。</param>
        /// <param name="context">传给访问器的上下文（通常是虚拟机实例）。</param>
        void SetGcRootVisitor(void (*visitor)(void* context, ScriptRuntime& runtime),
                              void* context) noexcept
        {
            gcRootVisitor = visitor;
            gcRootVisitorContext = context;
        }

        /// <summary>是否已请求回收（分配超过阈值时置位，由虚拟机在安全点触发）。</summary>
        /// <returns>需要回收时返回 true。</returns>
        [[nodiscard]] bool GcPending() const noexcept { return gcEnabled && gcPending; }

        /// <summary>当前根访问器（嵌套执行时由内层保存、退出时恢复，形成根链）。</summary>
        /// <returns>访问器函数指针；未注册时为 nullptr。</returns>
        [[nodiscard]] void (*GcRootVisitorFn() const noexcept)(void*, ScriptRuntime&)
        {
            return gcRootVisitor;
        }

        /// <summary>当前根访问器的上下文。</summary>
        /// <returns>上下文指针。</returns>
        [[nodiscard]] void* GcRootVisitorContext() const noexcept { return gcRootVisitorContext; }

        /// <summary>标记一个值可达的全部堆对象（回收器内部与根访问器使用）。</summary>
        /// <param name="value">根值。</param>
        void MarkValue(const ScriptValue& value)
        {
            markStack.push_back(value);
            DrainMarks();
        }

        /// <summary>
        /// 标记一个闭包环境为根（虚拟机用它保护调用帧正在使用的环境，
        /// 环境句柄并不是 <c>ScriptValue</c>，所以不能走 <see cref="MarkValue"/>）。
        /// </summary>
        /// <param name="environment">环境句柄；无效句柄直接忽略。</param>
        void MarkEnvironment(UInt32 environment)
        {
            if (environment == InvalidEnvironment || environment >= environments.size() ||
                environment >= environmentMarks.size() || environmentMarks[environment] != 0)
            {
                return;
            }
            environmentWork.push_back(environment);
            DrainMarks();
        }

        /// <summary>当前统计快照。</summary>
        /// <returns>统计引用。</returns>
        [[nodiscard]] const ScriptGcStatistics& GcStatistics() const noexcept
        {
            return gcStatistics;
        }

        /// <summary>
        /// 执行一轮标记-清除 + 压缩：标记从根可达的数组 / 对象 / 函数 / 闭包环境，
        /// 未标记的槽被清空并进入空闲链复用，尾部空槽被裁掉，存活数组元素缓冲收缩。
        /// </summary>
        /// <returns>真正执行了回收返回 true（未启用 GC 时返回 false）。</returns>
        bool CollectGarbage()
        {
            if (!gcEnabled)
            {
                return false;
            }
            gcPending = false;
            gcAllocations = 0;
            gcStatistics.LiveArrays = 0;
            gcStatistics.LiveObjects = 0;
            gcStatistics.LiveFunctions = 0;
            gcStatistics.LiveEnvironments = 0;
            arrayMarks.assign(arrays.size(), 0);
            objectMarks.assign(objects.size(), 0);
            functionMarks.assign(functions.size(), 0);
            environmentMarks.assign(environments.size(), 0);
            // 空闲位图与池同步（分配 / 压缩都会维护它，这里只做防御性补齐）
            arrayFree.resize(arrays.size(), 0);
            objectFree.resize(objects.size(), 0);
            functionFree.resize(functions.size(), 0);
            environmentFree.resize(environments.size(), 0);
            markStack.clear();
            environmentWork.clear();
            for (const ScriptValue& root : pinnedRoots) { MarkValue(root); }
            for (const ScriptValue& value : globals.Slots()) { MarkValue(value); }
            for (const ScriptValue& value : globals.DynamicValues()) { MarkValue(value); }
            for (const ScriptValue& value : gcExtraRoots) { MarkValue(value); }
            if (gcRootVisitor != nullptr) { gcRootVisitor(gcRootVisitorContext, *this); }
            DrainMarks();
            // ---- 清扫：未标记的槽清空并进入空闲链 ----
            for (SizeType handle = 0; handle < arrays.size(); ++handle)
            {
                if (arrayMarks[handle] != 0)
                {
                    ++gcStatistics.LiveArrays;
                    // 压缩：存活数组的元素缓冲余量过大时收缩，避免每轮全量重分配。
                    if (arrays[handle].Items.capacity() > arrays[handle].Items.size() * 2 + 8)
                    {
                        arrays[handle].Items.shrink_to_fit();
                    }
                    continue;
                }
                if (arrayFree[handle] != 0)
                {
                    continue;
                }
                arrays[handle] = ScriptArray{};
                arrayFree[handle] = 1;
                freeArrays.push_back(static_cast<UInt32>(handle));
                ++gcStatistics.ReclaimedArrays;
            }
            for (SizeType handle = 0; handle < objects.size(); ++handle)
            {
                if (objectMarks[handle] != 0)
                {
                    ++gcStatistics.LiveObjects;
                    continue;
                }
                if (objectFree[handle] != 0)
                {
                    continue;
                }
                objects[handle] = ScriptObject{};
                objectFree[handle] = 1;
                freeObjects.push_back(static_cast<UInt32>(handle));
                ++gcStatistics.ReclaimedObjects;
            }
            for (SizeType handle = 0; handle < functions.size(); ++handle)
            {
                if (functionMarks[handle] != 0)
                {
                    ++gcStatistics.LiveFunctions;
                    continue;
                }
                if (functionFree[handle] != 0)
                {
                    continue;
                }
                functions[handle] = FunctionInfo{};
                functionFree[handle] = 1;
                freeFunctions.push_back(static_cast<UInt32>(handle));
                ++gcStatistics.ReclaimedFunctions;
            }
            for (SizeType handle = 0; handle < environments.size(); ++handle)
            {
                if (environmentMarks[handle] != 0)
                {
                    ++gcStatistics.LiveEnvironments;
                    if (environments[handle].capacity() > environments[handle].size() * 2 + 8)
                    {
                        environments[handle].shrink_to_fit();
                    }
                    continue;
                }
                if (environmentFree[handle] != 0)
                {
                    continue;
                }
                environments[handle].clear();
                environments[handle].shrink_to_fit();
                environmentFree[handle] = 1;
                freeEnvironments.push_back(static_cast<UInt32>(handle));
                ++gcStatistics.ReclaimedEnvironments;
            }
            // ---- 压缩：裁掉尾部空槽（空闲链里对应下标在分配时校验后跳过） ----
            gcStatistics.TrimmedSlots += TrimPoolTail(arrays, arrayFree, gcTrimBudget);
            gcStatistics.TrimmedSlots += TrimPoolTail(objects, objectFree, gcTrimBudget);
            gcStatistics.TrimmedSlots += TrimPoolTail(functions, functionFree, gcTrimBudget);
            gcStatistics.TrimmedSlots += TrimPoolTail(environments, environmentFree, gcTrimBudget);
            gcStatistics.PoolCapacity = arrays.capacity() + objects.capacity() +
                                        functions.capacity() + environments.capacity();
            ++gcStatistics.Collections;
            // 阈值自适应：下一轮在存活量的 2 倍附近触发，避免抖动。
            if (gcThreshold != 0)
            {
                const UInt64 live = static_cast<UInt64>(gcStatistics.LiveArrays +
                                                       gcStatistics.LiveObjects +
                                                       gcStatistics.LiveFunctions +
                                                       gcStatistics.LiveEnvironments);
                const UInt64 next = live * 2 + 1024;
                gcThreshold = next < gcMinimumThreshold ? gcMinimumThreshold : next;
            }
            return true;
        }

        /// <summary>追加一个额外的临时根（宿主在一次调用期间临时持有的值）。</summary>
        /// <param name="value">值。</param>
        void AddGcRoot(const ScriptValue& value) { gcExtraRoots.push_back(value); }

        /// <summary>清空额外根（通常在返回宿主前清除）。</summary>
        void ClearGcRoots() { gcExtraRoots.clear(); }

        /// <summary>创建带初始字段的对象（对象字面量快路径；键为名字表 id）。</summary>
        /// <param name="keyIds">键的名字表 id 数组。</param>
        /// <param name="values">值。</param>
        /// <param name="pairs">键值对数。</param>
        /// <returns>对象值。</returns>
        [[nodiscard]] ScriptValue CreateNamedObject(const UInt32* keyIds,
                                                    const ScriptValue* values,
                                                    SizeType pairs)
        {
            ScriptValue object = CreateObject();
            ScriptObject& storage = objects[object.HandleValue()];
            for (SizeType i = 0; i < pairs && keyIds != nullptr && values != nullptr; ++i)
            {
                const std::string_view key = globals.NameOf(keyIds[i]);
                // 重复键后者覆盖（JS 对象字面量语义）
                bool overwritten = false;
                for (SizeType j = 0; j < storage.Fields.Count(); ++j)
                {
                    if (std::string_view(storage.Fields[j].Key) == key)
                    {
                        storage.Fields[j].Value = values[i];
                        overwritten = true;
                        break;
                    }
                }
                if (overwritten)
                {
                    continue;
                }
                ScriptField field;
                field.Key.assign(key);
                // 戳上编译期名字 id：跨执行调用闭包时，GetFieldById 用创建时
                // 的模块 id 匹配字段（名字表已随模块销毁，id 匹配不受影响）
                field.Id = static_cast<Int32>(keyIds[i]);
                field.Value = values[i];
                storage.Fields.Add(std::move(field));
            }
            return object;
        }

        /// <summary>
        /// 取「唯一持有」的字符串缓冲（写时复制）：共享时先克隆一份独立文本再返回。
        /// </summary>
        /// <param name="value">字符串槽值；函数返回后它指向可安全原地追加的缓冲。</param>
        /// <returns>可原地追加的缓冲；值不是字符串时返回 nullptr。</returns>
        /// <remarks>
        /// JIT 的「追加循环」（<c>s = s + '字面量'</c>）需要把 N 轮追加折叠成一次批量填充，
        /// 前提是槽里的缓冲只被这一处引用；共享时克隆一次（O(当前长度)）即可，
        /// 之后所有轮次都是原地追加，语义与逐轮拼接完全一致。
        /// </remarks>
        [[nodiscard]] ScriptStringBuffer* UniqueStringBuffer(ScriptValue& value)
        {
            ScriptStringBuffer* buffer = value.StringBuffer();
            if (buffer == nullptr)
            {
                return nullptr;
            }
            if (buffer->ReferenceCount() == 1)
            {
                return buffer;
            }
            value = ScriptValue::Text(buffer->Value());
            return value.StringBuffer();
        }

        /// <summary>创建闭包环境（单元槽）。</summary>
        /// <param name="cells">初始单元。</param>
        /// <returns>环境句柄。</returns>
        [[nodiscard]] UInt32 CreateEnvironment(const std::vector<ScriptValue>& cells)
        {
            const UInt32 handle = AllocateEnvironmentSlot();
            environments[handle] = cells;
            return handle;
        }

        /// <summary>创建全 undefined 的闭包环境。</summary>
        /// <param name="cellCount">单元数量。</param>
        /// <returns>环境句柄。</returns>
        [[nodiscard]] UInt32 CreateEnvironment(SizeType cellCount)
        {
            std::vector<ScriptValue> cells(cellCount, ScriptValue::Undefined());
            return CreateEnvironment(cells);
        }

        /// <summary>读环境单元。</summary>
        /// <param name="environment">环境句柄。</param>
        /// <param name="slot">单元槽。</param>
        /// <returns>值；无效句柄为 undefined。</returns>
        [[nodiscard]] ScriptValue GetCapture(UInt32 environment, UInt32 slot) const
        {
            if (environment < environments.size() &&
                slot < environments[environment].size())
            {
                return environments[environment][slot];
            }
            return ScriptValue::Undefined();
        }

        /// <summary>
        /// 闭包环境的单元数组（JIT 内联闭包体时直接读写数值单元用）。
        /// </summary>
        /// <param name="environment">环境句柄。</param>
        /// <returns>单元数组指针；句柄无效时返回 nullptr。</returns>
        [[nodiscard]] std::vector<ScriptValue>* EnvironmentSlots(UInt32 environment) noexcept
        {
            if (environment >= environments.size()) { return nullptr; }
            return &environments[environment];
        }

        /// <summary>写环境单元。</summary>
        /// <param name="environment">环境句柄。</param>
        /// <param name="slot">单元槽。</param>
        /// <param name="value">值。</param>
        void SetCapture(UInt32 environment, UInt32 slot, const ScriptValue& value)
        {
            if (environment < environments.size())
            {
                if (slot >= environments[environment].size())
                {
                    if (slot > 1000000u)
                    {
                        Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                            String("ScriptRuntime::SetCapture: absurd slot ") +
                            String(std::to_string(slot).c_str()));
                    }
                    environments[environment].resize(static_cast<SizeType>(slot) + 1u,
                                                     ScriptValue::Undefined());
                }
                environments[environment][slot] = value;
            }
        }

        /// <summary>创建脚本函数值。</summary>
        /// <param name="info">函数信息。</param>
        /// <returns>函数值。</returns>
        [[nodiscard]] ScriptValue CreateFunction(const FunctionInfo& info)
        {
            const UInt32 handle = AllocateFunctionSlot();
            functions[handle] = info;
            ScriptValue value;
            value.HandleAssign(ScriptType::Function, handle);
            return value;
        }

        /// <summary>读脚本函数信息。</summary>
        /// <param name="handle">函数句柄。</param>
        /// <returns>信息指针；越界为 nullptr。</returns>
        [[nodiscard]] const FunctionInfo* GetFunction(UInt32 handle) const
        {
            if (handle < functions.size())
            {
                return &functions[handle];
            }
            return nullptr;
        }

        /// <summary>创建宿主函数值（std::function 入池）。</summary>
        /// <param name="function">宿主函数。</param>
        /// <returns>Native 值。</returns>
        [[nodiscard]] ScriptValue CreateHostFunction(HostFunction function)
        {
            const UInt32 handle = static_cast<UInt32>(hostFunctions.size());
            hostFunctions.push_back(std::move(function));
            ScriptValue value;
            value.HandleAssign(ScriptType::Native, handle);
            return value;
        }

        /// <summary>注册全局宿主函数（等价 SetGlobal(name, CreateHostFunction)）。</summary>
        /// <param name="name">脚本可见的名字。</param>
        /// <param name="function">宿主函数。</param>
        void RegisterHost(const std::string& name, HostFunction function)
        {
            globals.SetGlobal(name, CreateHostFunction(std::move(function)));
        }

        /// <summary>注册零类型擦除的原生函数（包一层入池）。</summary>
        /// <param name="name">脚本可见的名字。</param>
        /// <param name="callback">函数指针。</param>
        /// <param name="context">宿主上下文。</param>
        void RegisterNative(const std::string& name, NativeCallback callback,
                            void* context = nullptr)
        {
            RegisterHost(name, [callback, context](ScriptRuntime& runtime,
                                                   const ScriptValue* arguments,
                                                   SizeType count) -> ScriptValue
                         { return callback(runtime, arguments, count, context); });
        }

        /// <summary>调用宿主函数句柄。</summary>
        /// <param name="handle">宿主函数句柄。</param>
        /// <param name="arguments">参数视图。</param>
        /// <param name="argumentCount">参数数。</param>
        /// <returns>返回值；越界句柄为 undefined。</returns>
        [[nodiscard]] ScriptValue CallHost(UInt32 handle, const ScriptValue* arguments,
                                           SizeType argumentCount)
        {
            if (handle < hostFunctions.size())
            {
                return hostFunctions[handle](*this, arguments, argumentCount);
            }
            return ScriptValue::Undefined();
        }

        // ---- 池访问（JSON 转换 / 宿主绑定用） --------------------------------

        /// <summary>数组池。</summary>
        /// <returns>池引用。</returns>
        [[nodiscard]] std::vector<ScriptArray>& Arrays() noexcept { return arrays; }

        /// <summary>数组池（只读）。</summary>
        /// <returns>池引用。</returns>
        [[nodiscard]] const std::vector<ScriptArray>& Arrays() const noexcept
        {
            return arrays;
        }

        /// <summary>对象池。</summary>
        /// <returns>池引用。</returns>
        [[nodiscard]] std::vector<ScriptObject>& Objects() noexcept { return objects; }

        /// <summary>对象池（只读）。</summary>
        /// <returns>池引用。</returns>
        [[nodiscard]] const std::vector<ScriptObject>& Objects() const noexcept
        {
            return objects;
        }

        // ---- 全局 -----------------------------------------------------------

        /// <summary>全局表。</summary>
        /// <returns>全局表引用。</returns>
        [[nodiscard]] ScriptGlobals& Globals() noexcept { return globals; }

        /// <summary>绑定模块名字表。</summary>
        /// <param name="names">模块名字表（名字数组）。</param>
        void BindNames(const std::vector<std::string>* names) { globals.BindNames(names); }

        /// <summary>读全局。</summary>
        /// <param name="name">名字。</param>
        /// <returns>值。</returns>
        [[nodiscard]] ScriptValue GetGlobal(std::string_view name) const
        {
            return globals.GetGlobal(name);
        }

        /// <summary>写全局。</summary>
        /// <param name="name">名字。</param>
        /// <param name="value">值。</param>
        void SetGlobal(std::string_view name, const ScriptValue& value)
        {
            globals.SetGlobal(name, value);
        }

        /// <summary>枚举全局名（含内建函数与脚本全局，按创建顺序）。</summary>
        /// <returns>名字列表。</returns>
        [[nodiscard]] std::vector<String> GlobalNames() const
        {
            std::vector<String> names;
            names.reserve(globals.GlobalCount());
            for (SizeType index = 0; index < globals.GlobalCount(); ++index)
            {
                const std::string_view name = globals.GlobalNameAt(index);
                names.push_back(String(name.data(), name.size()));
            }
            return names;
        }

        /// <summary>是否存在指定全局。</summary>
        /// <param name="name">名字。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool HasGlobal(std::string_view name) const
        {
            return globals.HasGlobal(name);
        }

        /// <summary>删除指定全局。</summary>
        /// <param name="name">名字。</param>
        /// <returns>删除成功返回 true。</returns>
        bool RemoveGlobal(std::string_view name)
        {
            return globals.RemoveGlobal(name);
        }

        /// <summary>读全局槽。</summary>
        /// <param name="slot">槽下标。</param>
        /// <returns>值。</returns>
        [[nodiscard]] ScriptValue GetGlobalSlot(UInt32 slot) const
        {
            return globals.GetGlobalSlot(slot);
        }

        /// <summary>写全局槽。</summary>
        /// <param name="slot">槽下标。</param>
        /// <param name="value">值。</param>
        void SetGlobalSlot(UInt32 slot, const ScriptValue& value)
        {
            globals.SetGlobalSlot(slot, value);
        }

        /// <summary>读全局槽引用（VM 热路径，不复制、不创建动态槽）。</summary>
        /// <param name="slot">槽下标。</param>
        /// <returns>值引用。</returns>
        [[nodiscard]] ASL_FORCEINLINE const ScriptValue& ReadGlobalRef(UInt32 slot) const
        {
            return globals.SlotRefRead(slot);
        }

        /// <summary>写全局槽引用（VM 热路径，缺失时按需创建）。</summary>
        /// <param name="slot">槽下标。</param>
        /// <returns>可写引用。</returns>
        [[nodiscard]] ASL_FORCEINLINE ScriptValue& WriteGlobalRef(UInt32 slot)
        {
            return globals.SlotRef(slot);
        }

        // ---- 属性与下标 -----------------------------------------------------

        /// <summary>读属性（length 特判 + 数组下标名）。</summary>
        /// <param name="target">目标值。</param>
        /// <param name="name">属性名。</param>
        /// <returns>属性值。</returns>
        [[nodiscard]] ScriptValue GetField(const ScriptValue& target,
                                           std::string_view name) const
        {
            if (target.Type() == ScriptType::Object)
            {
                if (target.HandleValue() < objects.size())
                {
                    const ScriptObject& object = objects[target.HandleValue()];
                    for (SizeType i = 0; i < object.Fields.Count(); ++i)
                    {
                        if (std::string_view(object.Fields[i].Key) == name)
                        {
                            return object.Fields[i].Value;
                        }
                    }
                }
                return ScriptValue::Undefined();
            }
            if (name == "length")
            {
                return Length(target);
            }
            if (target.Type() == ScriptType::Array && !name.empty())
            {
                long index = 0;
                const auto parsed =
                    std::from_chars(name.data(), name.data() + name.size(), index);
                if (parsed.ec == std::errc() && parsed.ptr == name.data() + name.size())
                {
                    return GetIndex(target, ScriptValue::Number(static_cast<Float64>(index)));
                }
            }
            return ScriptValue::Undefined();
        }

        /// <summary>
        /// 属性是否存在（<c>key in target</c>）：对象按字段名、数组按下标或
        /// length、字符串按下标或 length；其他类型恒为 false。
        /// </summary>
        /// <param name="target">目标值。</param>
        /// <param name="key">属性名 / 下标。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool HasProperty(const ScriptValue& target,
                                       const ScriptValue& key) const
        {
            const String name = ToStringValue(key);
            const std::string_view view(name.Data(), name.Length());
            if (target.Type() == ScriptType::Object)
            {
                if (target.HandleValue() >= objects.size()) { return false; }
                const ScriptObject& object = objects[target.HandleValue()];
                for (SizeType i = 0; i < object.Fields.Count(); ++i)
                {
                    if (std::string_view(object.Fields[i].Key) == view) { return true; }
                }
                return false;
            }
            if (view == "length")
            {
                return target.Type() == ScriptType::Array ||
                       target.Type() == ScriptType::String;
            }
            if (view.empty()) { return false; }
            long index = 0;
            const auto parsed =
                std::from_chars(view.data(), view.data() + view.size(), index);
            if (parsed.ec != std::errc() || parsed.ptr != view.data() + view.size())
            {
                return false;
            }
            if (index < 0) { return false; }
            if (target.Type() == ScriptType::Array &&
                target.HandleValue() < arrays.size())
            {
                return static_cast<SizeType>(index) <
                       arrays[target.HandleValue()].Items.size();
            }
            if (target.Type() == ScriptType::String)
            {
                return static_cast<SizeType>(index) < target.AsString().Length();
            }
            return false;
        }

        /// <summary>按驻留 id 读属性（VM 热路径）。</summary>
        /// <param name="target">目标值。</param>
        /// <param name="id">名字 id。</param>
        /// <returns>属性值。</returns>
        [[nodiscard]] ScriptValue GetFieldById(const ScriptValue& target, UInt32 id) const
        {
            if (target.Type() == ScriptType::Object && target.HandleValue() < objects.size())
            {
                const ScriptObject& object = objects[target.HandleValue()];
                // 形状缓存命中时（同一字段被反复读）直接返回，跳过线性扫描与名字回退。
                if (const ScriptValue* cached = object.FindById(static_cast<Int32>(id)))
                {
                    return *cached;
                }
                const std::string_view name = globals.NameOf(id);
                for (SizeType i = 0; i < object.Fields.Count(); ++i)
                {
                    if (std::string_view(object.Fields[i].Key) == name)
                    {
                        return object.Fields[i].Value;
                    }
                }
                return ScriptValue::Undefined();
            }
            return GetField(target, globals.NameOf(id));
        }

        /// <summary>写属性。</summary>
        /// <param name="target">目标值。</param>
        /// <param name="name">属性名。</param>
        /// <param name="value">值。</param>
        void SetField(const ScriptValue& target, std::string_view name,
                      const ScriptValue& value)
        {
            if (target.Type() != ScriptType::Object ||
                target.HandleValue() >= objects.size())
            {
                return;
            }
            ScriptObject& object = objects[target.HandleValue()];
            for (SizeType i = 0; i < object.Fields.Count(); ++i)
            {
                if (std::string_view(object.Fields[i].Key) == name)
                {
                    object.Fields[i].Value = value;
                    return;
                }
            }
            ScriptField field;
            field.Key.assign(name);
            field.Value = value;
            object.Fields.Add(std::move(field));
        }

        /// <summary>按驻留 id 写属性（VM 热路径）。</summary>
        /// <param name="target">目标值。</param>
        /// <param name="id">名字 id。</param>
        /// <param name="value">值。</param>
        void SetFieldById(const ScriptValue& target, UInt32 id, const ScriptValue& value)
        {
            if (target.Type() != ScriptType::Object ||
                target.HandleValue() >= objects.size())
            {
                return;
            }
            ScriptObject& object = objects[target.HandleValue()];
            const Int32 key = static_cast<Int32>(id);
            if (ScriptValue* cached = object.FindById(key))
            {
                *cached = value;
                return;
            }
            const std::string_view name = globals.NameOf(id);
            for (SizeType i = 0; i < object.Fields.Count(); ++i)
            {
                if (std::string_view(object.Fields[i].Key) == name)
                {
                    object.Fields[i].Value = value;
                    return;
                }
            }
            ScriptField field;
            field.Key.assign(name);
            field.Id = key;
            field.Value = value;
            object.Fields.Add(std::move(field));
        }

        /// <summary>按驻留 id 查找对象字段的可写指针（热路径原地更新用）。</summary>
        /// <param name="target">目标值。</param>
        /// <param name="id">名字 id。</param>
        /// <returns>字段值指针；目标非对象或字段不存在时返回 nullptr。</returns>
        [[nodiscard]] ScriptValue* FindFieldById(const ScriptValue& target, UInt32 id)
        {
            if (target.Type() != ScriptType::Object || target.HandleValue() >= objects.size())
            {
                return nullptr;
            }
            ScriptObject& object = objects[target.HandleValue()];
            const Int32 key = static_cast<Int32>(id);
            if (ScriptValue* cached = object.FindById(key))
            {
                return cached;
            }
            const std::string_view name = globals.NameOf(id);
            for (SizeType i = 0; i < object.Fields.Count(); ++i)
            {
                if (std::string_view(object.Fields[i].Key) == name)
                {
                    return &object.Fields[i].Value;
                }
            }
            return nullptr;
        }

        /// <summary>删除对象字段（对应 JS 的 delete 运算符）。</summary>
        /// <param name="target">目标值。</param>
        /// <param name="name">字段名。</param>
        /// <returns>目标是对象返回 true（字段不存在也算删除成功）。</returns>
        bool DeleteField(const ScriptValue& target, std::string_view name)
        {
            if (target.Type() != ScriptType::Object ||
                target.HandleValue() >= objects.size())
            {
                return false;
            }
            ScriptObject& object = objects[target.HandleValue()];
            for (SizeType i = 0; i < object.Fields.Count(); ++i)
            {
                if (std::string_view(object.Fields[i].Key) == name)
                {
                    object.Fields.RemoveAt(static_cast<Int32>(i));
                    object.InvalidateFieldCache();
                    return true;
                }
            }
            return true;
        }

        /// <summary>按驻留 id 删除对象字段（VM 热路径）。</summary>
        /// <param name="target">目标值。</param>
        /// <param name="id">名字 id。</param>
        /// <returns>目标是对象返回 true。</returns>
        bool DeleteFieldById(const ScriptValue& target, UInt32 id)
        {
            if (target.Type() != ScriptType::Object ||
                target.HandleValue() >= objects.size())
            {
                return false;
            }
            ScriptObject& object = objects[target.HandleValue()];
            const Int32 key = static_cast<Int32>(id);
            for (SizeType i = 0; i < object.Fields.Count(); ++i)
            {
                if (object.Fields[i].Id == key)
                {
                    object.Fields.RemoveAt(static_cast<Int32>(i));
                    object.InvalidateFieldCache();
                    return true;
                }
            }
            const std::string_view name = globals.NameOf(id);
            for (SizeType i = 0; i < object.Fields.Count(); ++i)
            {
                if (std::string_view(object.Fields[i].Key) == name)
                {
                    object.Fields.RemoveAt(static_cast<Int32>(i));
                    object.InvalidateFieldCache();
                    return true;
                }
            }
            return true;
        }

        /// <summary>删除下标元素：数组置为 undefined，对象按字符串键删字段。</summary>
        /// <param name="target">目标值。</param>
        /// <param name="indexValue">下标值。</param>
        /// <returns>删除成功返回 true。</returns>
        bool DeleteIndex(const ScriptValue& target, const ScriptValue& indexValue)
        {
            if (target.Type() == ScriptType::Array &&
                target.HandleValue() < arrays.size())
            {
                std::vector<ScriptValue>& items = arrays[target.HandleValue()].Items;
                const Float64 index = ToNumber(indexValue);
                if (!std::isfinite(index) || index < 0.0 ||
                    index >= static_cast<Float64>(items.size()))
                {
                    return true;
                }
                items[static_cast<SizeType>(index)] = ScriptValue::Undefined();
                return true;
            }
            if (target.Type() == ScriptType::Object &&
                target.HandleValue() < objects.size())
            {
                String keyStorage;
                std::string_view name;
                if (indexValue.Type() == ScriptType::String)
                {
                    name = indexValue.AsStringView();
                }
                else
                {
                    keyStorage = ToStringValue(indexValue);
                    name = std::string_view(keyStorage.Data(), keyStorage.Length());
                }
                return DeleteField(target, name);
            }
            return false;
        }

        /// <summary>按下标读（数组 / 对象字符串键 / 字符串字符）。</summary>
        /// <param name="target">目标值。</param>
        /// <param name="indexValue">下标值。</param>
        /// <returns>元素值。</returns>
        [[nodiscard]] ScriptValue GetIndex(const ScriptValue& target,
                                           const ScriptValue& indexValue) const
        {
            if (target.Type() == ScriptType::Array &&
                target.HandleValue() < arrays.size())
            {
                const std::vector<ScriptValue>& items =
                    arrays[target.HandleValue()].Items;
                const Float64 index = ToNumber(indexValue);
                // NaN/Inf/超范围浮点转整数是 UB；与 SetIndex 一致先过滤非有限值
                if (!std::isfinite(index) || index < 0.0 ||
                    index >= static_cast<Float64>(items.size()))
                {
                    return ScriptValue::Undefined();
                }
                const SizeType position = static_cast<SizeType>(index);
                return items[position];
            }
            if (target.Type() == ScriptType::Object &&
                target.HandleValue() < objects.size())
            {
                const ScriptObject& object = objects[target.HandleValue()];
                // 字符串键直接取视图，避免每次字段访问都构造临时 String。
                // 非字符串键需要一份存储：临时 String 的 Data() 不能直接包成
                // string_view（会在语句结束悬垂）。
                String keyStorage;
                std::string_view name;
                if (indexValue.Type() == ScriptType::String)
                {
                    name = indexValue.AsStringView();
                }
                else
                {
                    keyStorage = ToStringValue(indexValue);
                    name = std::string_view(keyStorage.Data(), keyStorage.Length());
                }
                for (SizeType i = 0; i < object.Fields.Count(); ++i)
                {
                    if (std::string_view(object.Fields[i].Key) == name)
                    {
                        return object.Fields[i].Value;
                    }
                }
                return ScriptValue::Undefined();
            }
            if (target.Type() == ScriptType::String)
            {
                // 用视图而不是 AsString()：后者每次按下标访问都整串拷贝，
                // 脚本里 `for (...) s[i]` 会退化成 O(n²) 内存拷贝。
                const std::string_view text = target.AsStringView();
                const Float64 index = ToNumber(indexValue);
                // 与数组分支同理：非有限 / 越界索引不得做浮点→整数转换
                if (std::isfinite(index) && index >= 0.0 &&
                    index < static_cast<Float64>(text.size()))
                {
                    const SizeType position = static_cast<SizeType>(index);
                    return ScriptValue::Text(
                        String(text.data() + position, static_cast<SizeType>(1)));
                }
            }
            return ScriptValue::Undefined();
        }

        /// <summary>按下标写（数组自动扩容；对象字符串键）。</summary>
        /// <param name="target">目标值。</param>
        /// <param name="indexValue">下标值。</param>
        /// <param name="value">值。</param>
        void SetIndex(const ScriptValue& target, const ScriptValue& indexValue,
                      const ScriptValue& value)
        {
            if (target.Type() == ScriptType::Array &&
                target.HandleValue() < arrays.size())
            {
                std::vector<ScriptValue>& items = arrays[target.HandleValue()].Items;
                const Float64 index = ToNumber(indexValue);
                // JS 语义：非有限 / 越界下标的写入按普通属性处理（数组不扩容），
                // 这里直接忽略以避免按 inf 分配
                if (index >= 0.0 && std::isfinite(index) &&
                    index < 2147483647.0)
                {
                    const SizeType position = static_cast<SizeType>(index);
                    if (position >= items.size())
                    {
                        items.resize(position + 1u, ScriptValue::Undefined());
                    }
                    items[position] = value;
                }
                return;
            }
            if (target.Type() == ScriptType::Object)
            {
                SetField(target, std::string_view(ToStringValue(indexValue).Data(), ToStringValue(indexValue).Length()), value);
            }
        }

        /// <summary>length 语义（字符串 / 数组 / Lua 表 = 从 1 起连续整数键数）。</summary>
        /// <param name="target">目标值。</param>
        /// <returns>长度值。</returns>
        [[nodiscard]] ScriptValue Length(const ScriptValue& target) const
        {
            if (target.Type() == ScriptType::String)
            {
                return ScriptValue::Number(static_cast<Float64>(target.Length()));
            }
            if (target.Type() == ScriptType::Array &&
                target.HandleValue() < arrays.size())
            {
                return ScriptValue::Number(
                    static_cast<Float64>(arrays[target.HandleValue()].Items.size()));
            }
            if (target.Type() == ScriptType::Object &&
                target.HandleValue() < objects.size())
            {
                // Lua 的 #：从 1 起连续整数键的个数（"1"…"n" 都存在时返回 n）
                const ScriptObject& object = objects[target.HandleValue()];
                const auto hasKey = [&object](SizeType index) -> bool
                {
                    const std::string key = std::to_string(index);
                    for (SizeType i = 0; i < object.Fields.Count(); ++i)
                    {
                        if (object.Fields[i].Key == key) { return true; }
                    }
                    return false;
                };
                SizeType border = 0;
                while (border < 1000000u && hasKey(border + 1u))
                {
                    ++border;
                }
                return ScriptValue::Number(static_cast<Float64>(border));
            }
            return ScriptValue::Undefined();
        }

        // ---- 运算与转换 -----------------------------------------------------

        /// <summary>相等判定（=== / == 共用；deep = 递归比较数组 / 对象）。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <param name="deep">数组 / 对象逐元素比较。</param>
        /// <returns>是否相等。</returns>
        [[nodiscard]] bool Equals(const ScriptValue& left, const ScriptValue& right,
                                  bool deep) const
        {
            const ScriptType type = left.Type();
            if (type != right.Type())
            {
                // undefined == null 宽松相等（JS 语义）
                if ((left.Type() == ScriptType::Undefined &&
                     right.Type() == ScriptType::Null) ||
                    (left.Type() == ScriptType::Null &&
                     right.Type() == ScriptType::Undefined))
                {
                    return true;
                }
                // 非 deep（==）：数值 ↔ 字符串 / 布尔按 ToNumber 强转
                // （JS 宽松相等语义；true == '1' / false == '' 均为真）
                if (!deep)
                {
                    if (type == ScriptType::Boolean ||
                        right.Type() == ScriptType::Boolean ||
                        (type == ScriptType::Number &&
                         right.Type() == ScriptType::String) ||
                        (type == ScriptType::String &&
                         right.Type() == ScriptType::Number))
                    {
                        return ToNumber(left) == ToNumber(right);
                    }
                }
                return false;
            }
            switch (type)
            {
            case ScriptType::Undefined:
            case ScriptType::Null:
                return true;
            case ScriptType::Boolean:
            case ScriptType::Number:
                return left.AsNumber() == right.AsNumber();
            case ScriptType::String:
                return left.AsStringView() == right.AsStringView();
            case ScriptType::Array:
            case ScriptType::Object:
                if (!deep)
                {
                    return left.HandleValue() == right.HandleValue();
                }
                if (left.HandleValue() == right.HandleValue())
                {
                    return true;
                }
                if (type == ScriptType::Array)
                {
                    const std::vector<ScriptValue>& a = arrays[left.HandleValue()].Items;
                    const std::vector<ScriptValue>& b = arrays[right.HandleValue()].Items;
                    if (a.size() != b.size()) { return false; }
                    for (SizeType i = 0; i < a.size(); ++i)
                    {
                        if (!Equals(a[i], b[i], true)) { return false; }
                    }
                    return true;
                }
                {
                    const ScriptObject& a = objects[left.HandleValue()];
                    const ScriptObject& b = objects[right.HandleValue()];
                    if (a.Fields.Count() != b.Fields.Count()) { return false; }
                    for (SizeType i = 0; i < a.Fields.Count(); ++i)
                    {
                        if (a.Fields[i].Key != b.Fields[i].Key) { return false; }
                        if (!Equals(a.Fields[i].Value, b.Fields[i].Value, true))
                        {
                            return false;
                        }
                    }
                    return true;
                }
            default:
                return left.HandleValue() == right.HandleValue();
            }
        }

        /// <summary>加法（数值加 / 字符串拼接；其余按数值）。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] ScriptValue Add(const ScriptValue& left,
                                      const ScriptValue& right) const
        {
            // 快路径：两边都是数字时直接相加。循环累加是脚本里最常见的形态，
            // 这条路径省掉两次 IsString 判定与两次 ToNumber 分派。
            if (left.Type() == ScriptType::Number && right.Type() == ScriptType::Number)
            {
                return ScriptValue::Number(left.AsNumber() + right.AsNumber());
            }
            if (left.IsString() || right.IsString())
            {
                String result = ToStringValue(left);
                result.Append(ToStringValue(right));
                return ScriptValue::Text(result);
            }
            return ScriptValue::Number(ToNumber(left) + ToNumber(right));
        }

        /// <summary>文本化（print / 拼接 / JSON 键）。</summary>
        /// <param name="value">值。</param>
        /// <returns>文本。</returns>
        [[nodiscard]] String ToStringValue(const ScriptValue& value) const
        {
            switch (value.Type())
            {
            case ScriptType::Undefined: return String("undefined");
            case ScriptType::Null:      return String("null");
            case ScriptType::Boolean:   return String(value.AsBoolean() ? "true" : "false");
            case ScriptType::Number:    return FormatNumber(value.AsNumber());
            case ScriptType::String:    return value.AsString();
            case ScriptType::Array:
            {
                String result("[");
                if (value.HandleValue() < arrays.size())
                {
                    const std::vector<ScriptValue>& items = arrays[value.HandleValue()].Items;
                    for (SizeType i = 0; i < items.size(); ++i)
                    {
                        if (i != 0) { result.Append(","); }
                        result.Append(ToStringValue(items[i]));
                    }
                }
                result.Append("]");
                return result;
            }
            case ScriptType::Object:
            {
                String result("{");
                if (value.HandleValue() < objects.size())
                {
                    const ScriptObject& object = objects[value.HandleValue()];
                    for (SizeType i = 0; i < object.Fields.Count(); ++i)
                    {
                        if (i != 0) { result.Append(","); }
                        result.Append(String(object.Fields[i].Key.c_str(),
                                             static_cast<SizeType>(object.Fields[i].Key.size())));
                        result.Append(":");
                        result.Append(ToStringValue(object.Fields[i].Value));
                    }
                }
                result.Append("}");
                return result;
            }
            default: return String("function");
            }
        }

        /// <summary>数值化（静态）。</summary>
        /// <param name="value">值。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static Float64 ToNumber(const ScriptValue& value) noexcept
        {
            switch (value.Type())
            {
            case ScriptType::Undefined: return std::numeric_limits<Float64>::quiet_NaN();
            case ScriptType::Null:      return 0.0;
            case ScriptType::Boolean:   return value.AsBoolean() ? 1.0 : 0.0;
            case ScriptType::Number:    return value.AsNumber();
            case ScriptType::String:
            {
                const String text = value.AsString();
                return std::strtod(text.Trim().CStr(), nullptr);
            }
            default: return std::numeric_limits<Float64>::quiet_NaN();
            }
        }

        /// <summary>JavaScript 真值语义（静态）。</summary>
        /// <param name="value">值。</param>
        /// <returns>真值。</returns>
        [[nodiscard]] static bool JavaScriptTruthy(const ScriptValue& value) noexcept
        {
            switch (value.Type())
            {
            case ScriptType::Undefined:
            case ScriptType::Null:    return false;
            case ScriptType::Boolean: return value.AsBoolean();
            case ScriptType::Number:  return value.AsNumber() != 0.0 &&
                                             !std::isnan(value.AsNumber());
            case ScriptType::String:  return value.Length() != 0;
            default:                  return true;
            }
        }

        /// <summary>Lua 真值语义（只有 nil / false 为假；0 为真）。</summary>
        /// <param name="value">值。</param>
        /// <returns>真值。</returns>
        [[nodiscard]] static bool LuaTruthy(const ScriptValue& value) noexcept
        {
            switch (value.Type())
            {
            case ScriptType::Undefined:
            case ScriptType::Null:    return false;
            case ScriptType::Boolean: return value.AsBoolean();
            default:                  return true;
            }
        }

        /// <summary>数值 → 文本（最短往返表示；整数不带小数点）。</summary>
        /// <param name="number">数值。</param>
        /// <returns>文本。</returns>
        [[nodiscard]] static String FormatNumber(Float64 number)
        {
            if (std::isnan(number)) { return String("NaN"); }
            if (std::isinf(number))
            {
                return String(number > 0.0 ? "Infinity" : "-Infinity");
            }
            if (number == 0.0) { return String("0"); }
            char buffer[64];
            const auto result =
                std::to_chars(buffer, buffer + sizeof(buffer), number);
            if (result.ec == std::errc())
            {
                return String(buffer, static_cast<SizeType>(result.ptr - buffer));
            }
            return String("0");
        }

        /// <summary>安装标准库（构造时调用一次）。</summary>
        void InstallStandardLibrary()
        {
            // ---- 字符串 ---------------------------------------------------------
            SetGlobal("split", CreateHostFunction(NativeSplit));
            SetGlobal("join", CreateHostFunction(NativeJoin));
            SetGlobal("trim", CreateHostFunction(NativeTrim));
            SetGlobal("upper", CreateHostFunction(NativeUpper));
            SetGlobal("lower", CreateHostFunction(NativeLower));
            SetGlobal("substr", CreateHostFunction(NativeSubstr));
            SetGlobal("indexOf", CreateHostFunction(NativeIndexOf));
            SetGlobal("replace", CreateHostFunction(NativeReplace));
            SetGlobal("repeat", CreateHostFunction(NativeRepeat));
            SetGlobal("includes", CreateHostFunction(NativeIncludes));
            SetGlobal("startsWith", CreateHostFunction(NativeStartsWith));
            SetGlobal("endsWith", CreateHostFunction(NativeEndsWith));
            SetGlobal("lastIndexOf", CreateHostFunction(NativeLastIndexOf));
            SetGlobal("padStart", CreateHostFunction(NativePadStart));
            SetGlobal("padEnd", CreateHostFunction(NativePadEnd));
            SetGlobal("trimStart", CreateHostFunction(NativeTrimStart));
            SetGlobal("trimEnd", CreateHostFunction(NativeTrimEnd));
            SetGlobal("substring", CreateHostFunction(NativeSubstring));
            SetGlobal("charAt", CreateHostFunction(NativeCharAt));
            SetGlobal("charCodeAt", CreateHostFunction(NativeCharCodeAt));
            SetGlobal("fromCharCode", CreateHostFunction(NativeFromCharCode));
            SetGlobal("codePointAt", CreateHostFunction(NativeCodePointAt));
            SetGlobal("fromCodePoint", CreateHostFunction(NativeFromCodePoint));
            SetGlobal("replaceAll", CreateHostFunction(NativeReplaceAll));
            SetGlobal("concat", CreateHostFunction(NativeConcat));
            SetGlobal("fill", CreateHostFunction(NativeFill));
            SetGlobal("flat", CreateHostFunction(NativeFlat));

            // ---- 数组 -----------------------------------------------------------
            SetGlobal("push", CreateHostFunction(NativePush));
            SetGlobal("pop", CreateHostFunction(NativePop));
            SetGlobal("shift", CreateHostFunction(NativeShift));
            SetGlobal("slice", CreateHostFunction(NativeSlice));
            SetGlobal("reverse", CreateHostFunction(NativeReverse));
            SetGlobal("sort", CreateHostFunction(NativeSort));

            // ---- 数值转换与判定 --------------------------------------------------
            SetGlobal("str", CreateHostFunction(NativeStr));
            SetGlobal("tostring", CreateHostFunction(NativeStr));
            SetGlobal("sum", CreateHostFunction(NativeSum));
            SetGlobal("min", CreateHostFunction(NativeMin));
            SetGlobal("max", CreateHostFunction(NativeMax));
            SetGlobal("abs", CreateHostFunction(NativeAbs));
            SetGlobal("first", CreateHostFunction(NativeFirst));
            SetGlobal("last", CreateHostFunction(NativeLast));
            SetGlobal("range", CreateHostFunction(NativeRange));
            SetGlobal("tonumber", CreateHostFunction(NativeTonumber));
            SetGlobal("len", CreateHostFunction(NativeLen));
            SetGlobal("print", CreateHostFunction(NativePrint));
            SetGlobal("parseInt", CreateHostFunction(NativeParseInt));
            SetGlobal("parseFloat", CreateHostFunction(NativeParseFloat));
            SetGlobal("isNaN", CreateHostFunction(NativeIsNaN));
            SetGlobal("isFinite", CreateHostFunction(NativeIsFinite));
            SetGlobal("keys", CreateHostFunction(NativeKeys));

            // ---- Python 别名（与 PythonCompiler 前端配套） ----------------------
            SetGlobal("int", CreateHostFunction(NativeTonumber));
            SetGlobal("float", CreateHostFunction(NativeTonumber));
            SetGlobal("bool", CreateHostFunction(NativeBool));
            SetGlobal("sorted", CreateHostFunction(NativeSort));
            SetGlobal("list", CreateHostFunction(NativeArrayFrom));
            SetGlobal("dict", CreateHostFunction(NativeObjectFromEntries));
            SetGlobal("round", CreateHostFunction(NativeMathRound));
            SetGlobal("pow", CreateHostFunction(NativeMathPow));

            // ---- Math 命名空间 ---------------------------------------------------
            ScriptValue math = CreateObject();
            SetField(math, "abs", CreateHostFunction(NativeMathAbs));
            SetField(math, "floor", CreateHostFunction(NativeMathFloor));
            SetField(math, "ceil", CreateHostFunction(NativeMathCeil));
            SetField(math, "round", CreateHostFunction(NativeMathRound));
            SetField(math, "trunc", CreateHostFunction(NativeMathTrunc));
            SetField(math, "sign", CreateHostFunction(NativeMathSign));
            SetField(math, "pow", CreateHostFunction(NativeMathPow));
            SetField(math, "log", CreateHostFunction(NativeMathLog));
            SetField(math, "exp", CreateHostFunction(NativeMathExp));
            SetField(math, "sin", CreateHostFunction(NativeMathSin));
            SetField(math, "cos", CreateHostFunction(NativeMathCos));
            SetField(math, "tan", CreateHostFunction(NativeMathTan));
            SetField(math, "atan2", CreateHostFunction(NativeMathAtan2));
            SetField(math, "hypot", CreateHostFunction(NativeMathHypot));
            SetField(math, "random", CreateHostFunction(NativeMathRandom));
            SetField(math, "sqrt", CreateHostFunction(NativeMathSqrt));
            SetField(math, "PI", ScriptValue::Number(3.14159265358979323846));
            SetField(math, "E", ScriptValue::Number(2.71828182845904523536));
            SetGlobal("Math", math);

            // ---- JSON 命名空间 ---------------------------------------------------
            ScriptValue json = CreateObject();
            SetField(json, "stringify", CreateHostFunction(NativeJsonStringify));
            SetField(json, "parse", CreateHostFunction(NativeJsonParse));
            SetGlobal("JSON", json);

            // ---- Object 命名空间 -------------------------------------------------
            ScriptValue objectNamespace = CreateObject();
            SetField(objectNamespace, "keys", CreateHostFunction(NativeKeys));
            SetField(objectNamespace, "values", CreateHostFunction(NativeValues));
            SetField(objectNamespace, "entries", CreateHostFunction(NativeEntries));
            SetField(objectNamespace, "assign", CreateHostFunction(NativeAssign));
            SetField(objectNamespace, "fromEntries",
                     CreateHostFunction(NativeObjectFromEntries));
            SetField(objectNamespace, "hasOwn", CreateHostFunction(NativeObjectHasOwn));
            SetGlobal("Object", objectNamespace);

            // ---- Array 命名空间 --------------------------------------------------
            ScriptValue arrayNamespace = CreateObject();
            SetField(arrayNamespace, "isArray", CreateHostFunction(NativeIsArray));
            SetField(arrayNamespace, "of", CreateHostFunction(NativeArrayOf));
            SetField(arrayNamespace, "from", CreateHostFunction(NativeArrayFrom));
            SetGlobal("Array", arrayNamespace);

            // ---- Number 命名空间 -------------------------------------------------
            ScriptValue numberNamespace = CreateObject();
            SetField(numberNamespace, "isFinite",
                     CreateHostFunction(NativeNumberIsFinite));
            SetField(numberNamespace, "isNaN",
                     CreateHostFunction(NativeNumberIsNaN));
            SetField(numberNamespace, "isInteger",
                     CreateHostFunction(NativeNumberIsInteger));
            SetField(numberNamespace, "isSafeInteger",
                     CreateHostFunction(NativeNumberIsSafeInteger));
            SetField(numberNamespace, "parseInt", CreateHostFunction(NativeParseInt));
            SetField(numberNamespace, "parseFloat",
                     CreateHostFunction(NativeParseFloat));
            SetGlobal("Number", numberNamespace);
        }

    private:
        /// <summary>随机数引擎访问（Math.random）。</summary>
        /// <returns>引擎引用。</returns>
        [[nodiscard]] std::mt19937& RandomEngine() noexcept { return randomEngine; }

        // 标准库 Native 回调（签名与 NativeCallback 兼容；实现在本文件末尾）
        static ScriptValue NativeSplit(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeJoin(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeTrim(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeUpper(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeLower(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeSubstr(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeIndexOf(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeReplace(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeRepeat(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeIncludes(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeStartsWith(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeEndsWith(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeLastIndexOf(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativePadStart(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativePadEnd(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeTrimStart(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeTrimEnd(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeSubstring(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeCharAt(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeCharCodeAt(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeFromCharCode(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeCodePointAt(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeFromCodePoint(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeReplaceAll(ScriptRuntime&, const ScriptValue*, SizeType);
        /// <summary>按 UTF-8 写入一个码点。</summary>
        static inline void AppendUtf8CodePoint(String& text, UInt32 code);
        /// <summary>从字节下标解码一个 UTF-8 码点。</summary>
        static inline bool DecodeUtf8CodePoint(const String& text, SizeType index, UInt32& code);
        static ScriptValue NativeConcat(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeFill(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeFlat(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativePush(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativePop(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeShift(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeSlice(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeReverse(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeSort(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeStr(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeTonumber(ScriptRuntime&, const ScriptValue*, SizeType);
        /// <summary>Python bool：按真值表转成布尔。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="arguments">调用实参数组。</param>
        /// <param name="count">实参个数。</param>
        /// <returns>布尔结果。</returns>
        static ScriptValue NativeBool(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeSum(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMin(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMax(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeAbs(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeFirst(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeLast(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeRange(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeLen(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativePrint(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeParseInt(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeParseFloat(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeIsNaN(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeIsFinite(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeKeys(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeValues(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeEntries(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeAssign(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeObjectFromEntries(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeObjectHasOwn(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeIsArray(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeArrayOf(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeArrayFrom(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeNumberIsInteger(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeNumberIsSafeInteger(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeNumberIsFinite(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeNumberIsNaN(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathAbs(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathFloor(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathCeil(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathRound(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathTrunc(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathSign(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathPow(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathLog(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathExp(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathSin(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathCos(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathTan(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathAtan2(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathHypot(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathSqrt(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeMathRandom(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeJsonStringify(ScriptRuntime&, const ScriptValue*, SizeType);
        static ScriptValue NativeJsonParse(ScriptRuntime&, const ScriptValue*, SizeType);

        /// <summary>字段 <c>arrays</c>（数组池）。</summary>
        std::vector<ScriptArray> arrays;
        /// <summary>字段 <c>objects</c>（对象池）。</summary>
        std::vector<ScriptObject> objects;
        /// <summary>字段 <c>functions</c>（脚本函数池）。</summary>
        std::vector<FunctionInfo> functions;
        /// <summary>字段 <c>environments</c>（闭包环境池）。</summary>
        std::vector<std::vector<ScriptValue>> environments;
        /// <summary>字段 <c>hostFunctions</c>（宿主函数池）。</summary>
        std::vector<HostFunction> hostFunctions;
        /// <summary>字段 <c>globals</c>（全局表）。</summary>
        ScriptGlobals globals;

        // ------------------------------------------------------------------
        //  垃圾回收内部状态
        // ------------------------------------------------------------------
    public:
        /// <summary>分配一个数组槽（优先复用空闲槽，并按阈值请求回收）。</summary>
        /// <returns>槽下标。</returns>
        [[nodiscard]] UInt32 AllocateArraySlot()
        {
            if (gcEnabled)
            {
                ++gcAllocations;
                RequestCollectionIfNeeded();
            }
            while (!freeArrays.empty())
            {
                const UInt32 handle = freeArrays.back();
                freeArrays.pop_back();
                // 压缩裁掉的尾部槽 / 已被复用的槽会在空闲链里留下失效下标
                if (handle >= arrays.size() || arrayFree[handle] == 0)
                {
                    continue;
                }
                arrayFree[handle] = 0;
                arrays[handle] = ScriptArray{};
                return handle;
            }
            arrays.emplace_back();
            // 位图只在启用回收时维护；中途开启时由 CollectGarbage 补齐。
            if (gcEnabled) { arrayFree.push_back(0); }
            return static_cast<UInt32>(arrays.size() - 1);
        }

        /// <summary>分配一个对象槽（优先复用空闲槽）。</summary>
        /// <returns>槽下标。</returns>
        [[nodiscard]] UInt32 AllocateObjectSlot()
        {
            if (gcEnabled)
            {
                ++gcAllocations;
                RequestCollectionIfNeeded();
            }
            while (!freeObjects.empty())
            {
                const UInt32 handle = freeObjects.back();
                freeObjects.pop_back();
                if (handle >= objects.size() || objectFree[handle] == 0)
                {
                    continue;
                }
                objectFree[handle] = 0;
                objects[handle] = ScriptObject{};
                return handle;
            }
            objects.emplace_back();
            if (gcEnabled) { objectFree.push_back(0); }
            return static_cast<UInt32>(objects.size() - 1);
        }

        /// <summary>分配一个函数槽（优先复用空闲槽）。</summary>
        /// <returns>槽下标。</returns>
        [[nodiscard]] UInt32 AllocateFunctionSlot()
        {
            if (gcEnabled)
            {
                ++gcAllocations;
                RequestCollectionIfNeeded();
            }
            while (!freeFunctions.empty())
            {
                const UInt32 handle = freeFunctions.back();
                freeFunctions.pop_back();
                if (handle >= functions.size() || functionFree[handle] == 0)
                {
                    continue;
                }
                functionFree[handle] = 0;
                functions[handle] = FunctionInfo{};
                return handle;
            }
            functions.emplace_back();
            if (gcEnabled) { functionFree.push_back(0); }
            return static_cast<UInt32>(functions.size() - 1);
        }

        /// <summary>分配一个闭包环境槽（优先复用空闲槽）。</summary>
        /// <returns>槽下标。</returns>
        [[nodiscard]] UInt32 AllocateEnvironmentSlot()
        {
            if (gcEnabled)
            {
                ++gcAllocations;
                RequestCollectionIfNeeded();
            }
            while (!freeEnvironments.empty())
            {
                const UInt32 handle = freeEnvironments.back();
                freeEnvironments.pop_back();
                if (handle >= environments.size() || environmentFree[handle] == 0)
                {
                    continue;
                }
                environmentFree[handle] = 0;
                environments[handle].clear();
                return handle;
            }
            environments.emplace_back();
            if (gcEnabled) { environmentFree.push_back(0); }
            return static_cast<UInt32>(environments.size() - 1);
        }

    private:
        /// <summary>分配计数达阈值时置「待回收」标志（由虚拟机在安全点触发）。</summary>
        void RequestCollectionIfNeeded() noexcept
        {
            if (gcEnabled && gcThreshold != 0 && gcAllocations >= gcThreshold)
            {
                gcPending = true;
            }
        }

        /// <summary>处理标记栈与环境工作栈，直到全部可达对象都被标记。</summary>
        void DrainMarks()
        {
            while (!markStack.empty() || !environmentWork.empty())
            {
                if (!markStack.empty())
                {
                    const ScriptValue current = markStack.back();
                    markStack.pop_back();
                    const UInt32 handle = current.HandleValue();
                    switch (current.Type())
                    {
                    case ScriptType::Array:
                        if (handle >= arrays.size() || arrayMarks[handle] != 0) { break; }
                        arrayMarks[handle] = 1;
                        for (const ScriptValue& item : arrays[handle].Items)
                        {
                            if (item.Type() == ScriptType::Array ||
                                item.Type() == ScriptType::Object ||
                                item.Type() == ScriptType::Function)
                            {
                                markStack.push_back(item);
                            }
                        }
                        break;
                    case ScriptType::Object:
                        if (handle >= objects.size() || objectMarks[handle] != 0) { break; }
                        objectMarks[handle] = 1;
                        for (SizeType index = 0; index < objects[handle].Fields.Count(); ++index)
                        {
                            const ScriptValue& field = objects[handle].Fields[index].Value;
                            if (field.Type() == ScriptType::Array ||
                                field.Type() == ScriptType::Object ||
                                field.Type() == ScriptType::Function)
                            {
                                markStack.push_back(field);
                            }
                        }
                        break;
                    case ScriptType::Function:
                        if (handle >= functions.size() || functionMarks[handle] != 0) { break; }
                        functionMarks[handle] = 1;
                        if (functions[handle].Environment != InvalidEnvironment)
                        {
                            environmentWork.push_back(functions[handle].Environment);
                        }
                        break;
                    default:
                        break;
                    }
                    continue;
                }
                const UInt32 environment = environmentWork.back();
                environmentWork.pop_back();
                if (environment >= environments.size() || environmentMarks[environment] != 0)
                {
                    continue;
                }
                environmentMarks[environment] = 1;
                for (const ScriptValue& cell : environments[environment])
                {
                    if (cell.Type() == ScriptType::Array || cell.Type() == ScriptType::Object ||
                        cell.Type() == ScriptType::Function)
                    {
                        markStack.push_back(cell);
                    }
                }
            }
        }

        /// <summary>裁掉池尾部的空闲槽（压缩），返回裁掉的槽数。</summary>
        /// <typeparam name="Pool">池元素类型。</typeparam>
        /// <param name="pool">池。</param>
        /// <param name="free">与池平行的空闲位图（1 表示槽已释放）。</param>
        /// <param name="trimBudget">本轮最多裁掉的槽数（跨池共享预算）。</param>
        /// <returns>裁掉的槽数。</returns>
        /// <remarks>
        /// 只裁尾部：句柄不重编号，JIT 的原生指针与宿主持有的 <c>ScriptValue</c> 才继续有效。
        /// 被裁掉的槽在空闲链里留下的失效下标由分配路径校验后跳过。
        /// </remarks>
        template <typename Pool>
        static UInt64 TrimPoolTail(Pool& pool, std::vector<UInt8>& free, UInt64& trimBudget)
        {
            UInt64 trimmed = 0;
            while (!pool.empty() && trimBudget > 0 && free.back() != 0)
            {
                pool.pop_back();
                free.pop_back();
                --trimBudget;
                ++trimmed;
            }
            // 元素缓冲一并收缩：压缩的意义在于把峰值容量还给分配器。
            if (pool.capacity() > pool.size() * 2 + 64)
            {
                pool.shrink_to_fit();
            }
            return trimmed;
        }

        /// <summary>字段 <c>gcEnabled</c>（是否启用垃圾回收）。</summary>
        bool gcEnabled = false;
        /// <summary>字段 <c>gcPending</c>（分配超阈值，等待安全点回收）。</summary>
        bool gcPending = false;
        /// <summary>字段 <c>gcAllocations</c>（自上次回收以来的分配次数）。</summary>
        UInt64 gcAllocations = 0;
        /// <summary>字段 <c>gcThreshold</c>（自动回收阈值，0 表示只允许显式回收）。</summary>
        UInt64 gcThreshold = 0;
        /// <summary>字段 <c>gcMinimumThreshold</c>（自适应阈值的下限）。</summary>
        UInt64 gcMinimumThreshold = 4096;
        /// <summary>字段 <c>gcTrimBudget</c>（每轮压缩最多裁掉的尾部槽数）。</summary>
        UInt64 gcTrimBudget = 65536;
        /// <summary>字段 <c>gcStatistics</c>（回收统计）。</summary>
        ScriptGcStatistics gcStatistics;
        /// <summary>字段 <c>freeArrays</c>（数组空闲槽链）。</summary>
        std::vector<UInt32> freeArrays;
        /// <summary>字段 <c>arrayFree</c>（数组空闲位图，与池平行，1 表示已释放）。</summary>
        std::vector<UInt8> arrayFree;
        /// <summary>字段 <c>objectFree</c>（对象空闲位图）。</summary>
        std::vector<UInt8> objectFree;
        /// <summary>字段 <c>functionFree</c>（函数空闲位图）。</summary>
        std::vector<UInt8> functionFree;
        /// <summary>字段 <c>environmentFree</c>（闭包环境空闲位图）。</summary>
        std::vector<UInt8> environmentFree;
        /// <summary>字段 <c>freeObjects</c>（对象空闲槽链）。</summary>
        std::vector<UInt32> freeObjects;
        /// <summary>字段 <c>freeFunctions</c>（函数空闲槽链）。</summary>
        std::vector<UInt32> freeFunctions;
        /// <summary>字段 <c>freeEnvironments</c>（闭包环境空闲槽链）。</summary>
        std::vector<UInt32> freeEnvironments;
        /// <summary>字段 <c>arrayMarks</c>（数组标记位）。</summary>
        std::vector<UInt8> arrayMarks;
        /// <summary>字段 <c>objectMarks</c>（对象标记位）。</summary>
        std::vector<UInt8> objectMarks;
        /// <summary>字段 <c>functionMarks</c>（函数标记位）。</summary>
        std::vector<UInt8> functionMarks;
        /// <summary>字段 <c>environmentMarks</c>（闭包环境标记位）。</summary>
        std::vector<UInt8> environmentMarks;
        /// <summary>字段 <c>markStack</c>（标记工作栈）。</summary>
        std::vector<ScriptValue> markStack;
        /// <summary>字段 <c>environmentWork</c>（环境标记工作栈）。</summary>
        std::vector<UInt32> environmentWork;
        /// <summary>字段 <c>pinnedRoots</c>（宿主固定根）。</summary>
        std::vector<ScriptValue> pinnedRoots;
        /// <summary>字段 <c>gcExtraRoots</c>（临时根）。</summary>
        std::vector<ScriptValue> gcExtraRoots;
        /// <summary>字段 <c>gcRootVisitor</c>（虚拟机内部根访问器）。</summary>
        void (*gcRootVisitor)(void* context, ScriptRuntime& runtime) = nullptr;
        /// <summary>字段 <c>gcRootVisitorContext</c>（根访问器上下文）。</summary>
        void* gcRootVisitorContext = nullptr;

        /// <summary>字段 <c>output</c>（输出缓冲）。</summary>
        String output;
        /// <summary>字段 <c>hostError</c>（宿主错误）。</summary>
        String hostError;
        /// <summary>字段 <c>steps</c>（已执行指令数）。</summary>
        SizeType steps = 0;
        /// <summary>字段 <c>maxSteps</c>（步数上限）。</summary>
        SizeType maxSteps = 1000000;
        /// <summary>字段 <c>arrayBaseline</c> / <c>objectBaseline</c> / <c>functionBaseline</c>。</summary>
        SizeType arrayBaseline = 0;
        SizeType objectBaseline = 0;
        SizeType functionBaseline = 0;
        /// <summary>字段 <c>randomEngine</c>（Math.random 源）。</summary>
        std::mt19937 randomEngine{20261116u};
    };

    // ========================================================================
    //  标准库实现（静态成员函数；签名与 NativeCallback 兼容）
    // ========================================================================

    namespace StdlibDetail
    {
        /// <summary>取数组池元素（类型不符返回 nullptr）。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="value">值。</param>
        /// <returns>元素指针；失败为 nullptr。</returns>
        [[nodiscard]] inline const std::vector<ScriptValue>* ArrayItems(
            const ScriptRuntime& runtime, const ScriptValue& value)
        {
            if (value.Type() == ScriptType::Array &&
                value.HandleValue() < runtime.Arrays().size())
            {
                return &runtime.Arrays()[value.HandleValue()].Items;
            }
            return nullptr;
        }

        /// <summary>取数组池元素（可写）。</summary>
        [[nodiscard]] inline std::vector<ScriptValue>* MutableArrayItems(
            ScriptRuntime& runtime, const ScriptValue& value)
        {
            if (value.Type() == ScriptType::Array &&
                value.HandleValue() < runtime.Arrays().size())
            {
                return &runtime.Arrays()[value.HandleValue()].Items;
            }
            return nullptr;
        }

        /// <summary>参数不足时报错并返回 undefined。</summary>
        [[nodiscard]] inline ScriptValue MissingArgument(ScriptRuntime& runtime,
                                                         const char* name)
        {
            runtime.SetHostError(String(name) + String(": missing argument"));
            return ScriptValue::Undefined();
        }
    }  // namespace StdlibDetail

    /// <summary>split(s, sep)：空分隔符按字符切。</summary>
    inline ScriptValue ScriptRuntime::NativeSplit(ScriptRuntime& runtime,
                                                  const ScriptValue* arguments,
                                                  SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "split"); }
        const String text = arguments[0].AsString();
        const String separator = arguments[1].AsString();
        std::vector<ScriptValue> items;
        if (separator.Length() == 0)
        {
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                items.push_back(ScriptValue::Text(text.SubString(i, 1)));
            }
        }
        else
        {
            SizeType start = 0;
            while (true)
            {
                const SizeType position = text.IndexOf(separator, start);
                if (position == InvalidIndex)
                {
                    items.push_back(ScriptValue::Text(
                        text.SubString(start, text.Length() - start)));
                    break;
                }
                items.push_back(ScriptValue::Text(
                    text.SubString(start, position - start)));
                start = position + separator.Length();
            }
        }
        return runtime.CreateArray(items.data(), items.size());
    }

    /// <summary>join(a, sep)。</summary>
    inline ScriptValue ScriptRuntime::NativeJoin(ScriptRuntime& runtime, 
                                                 const ScriptValue* arguments,
                                                 SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "join"); }
        const std::vector<ScriptValue>* items =
            StdlibDetail::ArrayItems(runtime, arguments[0]);
        if (items == nullptr)
        {
            runtime.SetHostError(String("join: first argument must be an array"));
            return ScriptValue::Undefined();
        }
        const String separator = arguments[1].AsString();
        String result;
        for (SizeType i = 0; i < items->size(); ++i)
        {
            if (i != 0) { result.Append(separator); }
            result.Append(runtime.ToStringValue((*items)[i]));
        }
        return ScriptValue::Text(result);
    }

    /// <summary>trim(s)。</summary>
    inline ScriptValue ScriptRuntime::NativeTrim(ScriptRuntime& runtime, 
                                                 const ScriptValue* arguments,
                                                 SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "trim"); }
        return ScriptValue::Text(arguments[0].AsString().Trim());
    }

    /// <summary>upper(s)。</summary>
    inline ScriptValue ScriptRuntime::NativeUpper(ScriptRuntime& runtime,
                                                  const ScriptValue* arguments,
                                                  SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "upper"); }
        return ScriptValue::Text(arguments[0].AsString().ToUpperInvariant());
    }

    /// <summary>lower(s)。</summary>
    inline ScriptValue ScriptRuntime::NativeLower(ScriptRuntime& runtime,
                                                  const ScriptValue* arguments,
                                                  SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "lower"); }
        return ScriptValue::Text(arguments[0].AsString().ToLowerInvariant());
    }

    /// <summary>substr(s, start[, len])：len 缺省到结尾；负 start 按零处理。</summary>
    inline ScriptValue ScriptRuntime::NativeSubstr(ScriptRuntime& runtime,
                                                   const ScriptValue* arguments,
                                                   SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "substr"); }
        const String text = arguments[0].AsString();
        const Float64 rawStart = ScriptRuntime::ToNumber(arguments[1]);
        const Float64 rawLength =
            count >= 3 ? ScriptRuntime::ToNumber(arguments[2])
                       : static_cast<Float64>(text.Length());
        if (std::isnan(rawStart) || std::isnan(rawLength) ||
            rawStart < 0.0 || rawLength < 0.0)
        {
            return ScriptValue::Text(String());
        }
        const SizeType start =
            static_cast<SizeType>(rawStart > static_cast<Float64>(text.Length())
                                      ? static_cast<Float64>(text.Length())
                                      : rawStart);
        const SizeType length =
            static_cast<SizeType>(rawLength > static_cast<Float64>(text.Length() - start)
                                      ? static_cast<Float64>(text.Length() - start)
                                      : rawLength);
        return ScriptValue::Text(text.SubString(start, length));
    }

    /// <summary>indexOf(容器, 值)：字符串首现位置 / 数组元素下标；无则 -1。</summary>
    inline ScriptValue ScriptRuntime::NativeIndexOf(ScriptRuntime& runtime, 
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "indexOf"); }
        if (arguments[0].Type() == ScriptType::String)
        {
            const String text = arguments[0].AsString();
            const String needle = arguments[1].AsString();
            const SizeType position = text.IndexOf(needle);
            return ScriptValue::Number(position == InvalidIndex
                                           ? -1.0
                                           : static_cast<Float64>(position));
        }
        const std::vector<ScriptValue>* items =
            StdlibDetail::ArrayItems(runtime, arguments[0]);
        if (items == nullptr)
        {
            return ScriptValue::Number(-1.0);
        }
        for (SizeType i = 0; i < items->size(); ++i)
        {
            if (runtime.Equals((*items)[i], arguments[1], true))
            {
                return ScriptValue::Number(static_cast<Float64>(i));
            }
        }
        return ScriptValue::Number(-1.0);
    }

    /// <summary>replace(s, from, to)：替换第一处。</summary>
    inline ScriptValue ScriptRuntime::NativeReplace(ScriptRuntime& runtime, 
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        if (count < 3) { return StdlibDetail::MissingArgument(runtime, "replace"); }
        const String text = arguments[0].AsString();
        const String from = arguments[1].AsString();
        const String to = arguments[2].AsString();
        const SizeType position = text.IndexOf(from);
        if (position == InvalidIndex || from.Length() == 0)
        {
            return ScriptValue::Text(text);
        }
        String result = text.SubString(0, position);
        result.Append(to);
        result.Append(text.SubString(position + from.Length(),
                                     text.Length() - position - from.Length()));
        return ScriptValue::Text(result);
    }

    /// <summary>repeat(s, n)。</summary>
    inline ScriptValue ScriptRuntime::NativeRepeat(ScriptRuntime& runtime,
                                                   const ScriptValue* arguments,
                                                   SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "repeat"); }
        const String text = arguments[0].AsString();
        const Float64 times = ScriptRuntime::ToNumber(arguments[1]);
        if (std::isnan(times) || times <= 0.0)
        {
            return ScriptValue::Text(String());
        }
        String result;
        const SizeType total = static_cast<SizeType>(times);
        for (SizeType i = 0; i < total; ++i)
        {
            result.Append(text);
        }
        return ScriptValue::Text(result);
    }

    /// <summary>includes(s, needle)：字符串包含或数组按严格相等查找。</summary>
    inline ScriptValue ScriptRuntime::NativeIncludes(ScriptRuntime& runtime,
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "includes"); }
        if (arguments[0].Type() == ScriptType::String)
        {
            return ScriptValue::Boolean(
                arguments[0].AsString().IndexOf(runtime.ToStringValue(arguments[1])) != InvalidIndex);
        }
        const std::vector<ScriptValue>* items =
            StdlibDetail::ArrayItems(runtime, arguments[0]);
        if (items == nullptr) { return ScriptValue::Boolean(false); }
        for (const ScriptValue& item : *items)
        {
            if (runtime.Equals(item, arguments[1], true))
            {
                return ScriptValue::Boolean(true);
            }
        }
        return ScriptValue::Boolean(false);
    }

    /// <summary>startsWith(s, prefix)：字符串前缀判定（非字符串为 false）。</summary>
    inline ScriptValue ScriptRuntime::NativeStartsWith(ScriptRuntime& runtime,
                                                       const ScriptValue* arguments,
                                                       SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "startsWith"); }
        if (arguments[0].Type() != ScriptType::String ||
            arguments[1].Type() != ScriptType::String)
        {
            return ScriptValue::Boolean(false);
        }
        return ScriptValue::Boolean(
            arguments[0].AsString().StartsWith(arguments[1].AsString().View()));
    }

    /// <summary>endsWith(s, suffix)：字符串后缀判定（非字符串为 false）。</summary>
    inline ScriptValue ScriptRuntime::NativeEndsWith(ScriptRuntime& runtime,
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "endsWith"); }
        if (arguments[0].Type() != ScriptType::String ||
            arguments[1].Type() != ScriptType::String)
        {
            return ScriptValue::Boolean(false);
        }
        return ScriptValue::Boolean(
            arguments[0].AsString().EndsWith(arguments[1].AsString().View()));
    }

    /// <summary>lastIndexOf(s, needle)：字符串或数组的最后一个匹配下标。</summary>
    inline ScriptValue ScriptRuntime::NativeLastIndexOf(ScriptRuntime& runtime,
                                                        const ScriptValue* arguments,
                                                        SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "lastIndexOf"); }
        if (arguments[0].Type() == ScriptType::String)
        {
            const SizeType position =
                arguments[0].AsString().LastIndexOf(runtime.ToStringValue(arguments[1]));
            return ScriptValue::Number(position == InvalidIndex
                                           ? -1.0
                                           : static_cast<Float64>(position));
        }
        const std::vector<ScriptValue>* items =
            StdlibDetail::ArrayItems(runtime, arguments[0]);
        if (items == nullptr) { return ScriptValue::Number(-1.0); }
        for (SizeType i = items->size(); i > 0; --i)
        {
            if (runtime.Equals((*items)[i - 1], arguments[1], true))
            {
                return ScriptValue::Number(static_cast<Float64>(i - 1));
            }
        }
        return ScriptValue::Number(-1.0);
    }

    /// <summary>把文本用 pad 重复填充到目标长度（padStart 用）。</summary>
    static inline String PadText(const String& text, const String& pad, SizeType target,
                                 bool atStart)
    {
        if (target <= text.Length()) { return text; }
        const String filler = pad.IsEmpty() ? String(" ") : pad;
        String padding;
        const SizeType needed = target - text.Length();
        for (SizeType i = 0; i < needed; ++i)
        {
            padding.Append(filler[i % filler.Length()]);
        }
        String result = atStart ? padding : text;
        result.Append(atStart ? text : padding);
        return result;
    }

    /// <summary>padStart(s, length[, pad])：左侧填充到目标长度。</summary>
    inline ScriptValue ScriptRuntime::NativePadStart(ScriptRuntime& runtime,
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "padStart"); }
        const String text = runtime.ToStringValue(arguments[0]);
        const Float64 target = ScriptRuntime::ToNumber(arguments[1]);
        if (std::isnan(target) || target <= 0.0)
        {
            return ScriptValue::Text(text);
        }
        const String pad = (count >= 3 && arguments[2].Type() == ScriptType::String)
                               ? arguments[2].AsString()
                               : String(" ");
        return ScriptValue::Text(
            PadText(text, pad, static_cast<SizeType>(target), true));
    }

    /// <summary>padEnd(s, length[, pad])：右侧填充到目标长度。</summary>
    inline ScriptValue ScriptRuntime::NativePadEnd(ScriptRuntime& runtime,
                                                   const ScriptValue* arguments,
                                                   SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "padEnd"); }
        const String text = runtime.ToStringValue(arguments[0]);
        const Float64 target = ScriptRuntime::ToNumber(arguments[1]);
        if (std::isnan(target) || target <= 0.0)
        {
            return ScriptValue::Text(text);
        }
        const String pad = (count >= 3 && arguments[2].Type() == ScriptType::String)
                               ? arguments[2].AsString()
                               : String(" ");
        return ScriptValue::Text(
            PadText(text, pad, static_cast<SizeType>(target), false));
    }

    /// <summary>trimStart(s)：去掉前导空白。</summary>
    inline ScriptValue ScriptRuntime::NativeTrimStart(ScriptRuntime& runtime,
                                                      const ScriptValue* arguments,
                                                      SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "trimStart"); }
        const String text = runtime.ToStringValue(arguments[0]);
        return ScriptValue::Text(text.TrimStart());
    }

    /// <summary>trimEnd(s)：去掉尾部空白。</summary>
    inline ScriptValue ScriptRuntime::NativeTrimEnd(ScriptRuntime& runtime,
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "trimEnd"); }
        const String text = runtime.ToStringValue(arguments[0]);
        return ScriptValue::Text(text.TrimEnd());
    }

    /// <summary>substring(s, start[, end])：两端钳制，start 大于 end 时交换。</summary>
    inline ScriptValue ScriptRuntime::NativeSubstring(ScriptRuntime& runtime,
                                                      const ScriptValue* arguments,
                                                      SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "substring"); }
        const String text = runtime.ToStringValue(arguments[0]);
        const SizeType length = text.Length();
        auto clampIndex = [length](Float64 value)
        {
            if (std::isnan(value) || value <= 0.0) { return static_cast<SizeType>(0); }
            if (value >= static_cast<Float64>(length))
            {
                return length;
            }
            return static_cast<SizeType>(value);
        };
        SizeType start = clampIndex(ScriptRuntime::ToNumber(arguments[1]));
        SizeType end = (count >= 3)
                           ? clampIndex(ScriptRuntime::ToNumber(arguments[2]))
                           : length;
        if (start > end)
        {
            const SizeType swap = start;
            start = end;
            end = swap;
        }
        return ScriptValue::Text(text.SubString(start, end - start));
    }

    /// <summary>charAt(s, index)：按字节返回单个字符；越界返回空串。</summary>
    inline ScriptValue ScriptRuntime::NativeCharAt(ScriptRuntime& runtime,
                                                   const ScriptValue* arguments,
                                                   SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "charAt"); }
        const String text = runtime.ToStringValue(arguments[0]);
        const SizeType length = text.Length();
        if (length == 0) { return ScriptValue::Text(String()); }
        const Float64 raw = ScriptRuntime::ToNumber(arguments[1]);
        if (!std::isnan(raw) &&
            (raw < 0.0 || raw >= static_cast<Float64>(length)))
        {
            return ScriptValue::Text(String());
        }
        const SizeType index = std::isnan(raw) ? 0 : static_cast<SizeType>(raw);
        return ScriptValue::Text(text.SubString(index, 1));
    }

    /// <summary>charCodeAt(s, index)：返回字节值；越界返回 NaN。</summary>
    inline ScriptValue ScriptRuntime::NativeCharCodeAt(ScriptRuntime& runtime,
                                                       const ScriptValue* arguments,
                                                       SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "charCodeAt"); }
        const String text = runtime.ToStringValue(arguments[0]);
        const Float64 raw = ScriptRuntime::ToNumber(arguments[1]);
        const Float64 length = static_cast<Float64>(text.Length());
        if (std::isnan(raw) || raw < 0.0 || raw >= length)
        {
            return ScriptValue::Number(std::numeric_limits<Float64>::quiet_NaN());
        }
        const auto byte = static_cast<UInt8>(text[static_cast<SizeType>(raw)]);
        return ScriptValue::Number(static_cast<Float64>(byte));
    }

    /// <summary>fromCharCode(...)：按 UTF-16 码元构造字符串（代理项各自编码）。</summary>
    inline ScriptValue ScriptRuntime::NativeFromCharCode(ScriptRuntime& runtime,
                                                         const ScriptValue* arguments,
                                                         SizeType count)
    {
        (void)runtime;
        String result;
        for (SizeType index = 0; index < count; ++index)
        {
            const Float64 raw = ScriptRuntime::ToNumber(arguments[index]);
            Float64 truncated = std::isnan(raw) ? 0.0 : std::trunc(raw);
            Float64 modulo = std::fmod(truncated, 65536.0);
            if (modulo < 0.0) { modulo += 65536.0; }
            AppendUtf8CodePoint(result, static_cast<UInt32>(modulo));
        }
        return ScriptValue::Text(result);
    }

    /// <summary>codePointAt(s, index)：按 UTF-8 解码一个码点；越界返回 undefined。</summary>
    inline ScriptValue ScriptRuntime::NativeCodePointAt(ScriptRuntime& runtime,
                                                        const ScriptValue* arguments,
                                                        SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "codePointAt"); }
        const String text = runtime.ToStringValue(arguments[0]);
        const Float64 raw = ScriptRuntime::ToNumber(arguments[1]);
        if (std::isnan(raw) || raw < 0.0 ||
            raw >= static_cast<Float64>(text.Length()))
        {
            return ScriptValue::Undefined();
        }
        UInt32 code = 0;
        if (!DecodeUtf8CodePoint(text, static_cast<SizeType>(raw), code))
        {
            return ScriptValue::Undefined();
        }
        return ScriptValue::Number(static_cast<Float64>(code));
    }

    /// <summary>fromCodePoint(...)：按码点构造 UTF-8 文本；非法码点忽略。</summary>
    inline ScriptValue ScriptRuntime::NativeFromCodePoint(ScriptRuntime& runtime,
                                                          const ScriptValue* arguments,
                                                          SizeType count)
    {
        (void)runtime;
        String result;
        for (SizeType index = 0; index < count; ++index)
        {
            const Float64 raw = ScriptRuntime::ToNumber(arguments[index]);
            if (std::isnan(raw) || raw < 0.0 || raw > 1114111.0)
            {
                continue;
            }
            const UInt32 code = static_cast<UInt32>(std::trunc(raw));
            if (code >= 0xD800u && code <= 0xDFFFu) { continue; }
            AppendUtf8CodePoint(result, code);
        }
        return ScriptValue::Text(result);
    }

    /// <summary>replaceAll(s, from, to)：替换全部非重叠出现。</summary>
    inline ScriptValue ScriptRuntime::NativeReplaceAll(ScriptRuntime& runtime,
                                                       const ScriptValue* arguments,
                                                       SizeType count)
    {
        if (count < 3) { return StdlibDetail::MissingArgument(runtime, "replaceAll"); }
        const String text = runtime.ToStringValue(arguments[0]);
        const String from = runtime.ToStringValue(arguments[1]);
        const String to = runtime.ToStringValue(arguments[2]);
        if (from.IsEmpty()) { return ScriptValue::Text(text); }
        String result;
        SizeType cursor = 0;
        for (;;)
        {
            const SizeType position = text.SubView(cursor).IndexOf(from);
            if (position == InvalidIndex)
            {
                result.Append(text.SubString(cursor));
                break;
            }
            const SizeType absolute = cursor + position;
            result.Append(text.SubString(cursor, position));
            result.Append(to);
            cursor = absolute + from.Length();
        }
        return ScriptValue::Text(result);
    }

    /// <summary>按 UTF-8 写入一个码点（非法码点按 U+FFFD 处理）。</summary>
    inline void ScriptRuntime::AppendUtf8CodePoint(String& text, UInt32 code)
    {
        if (code > 0x10FFFFu) { code = 0xFFFDu; }
        if (code <= 0x7Fu)
        {
            text.Append(static_cast<char>(code));
            return;
        }
        if (code <= 0x7FFu)
        {
            const char bytes[2] = {
                static_cast<char>(0xC0u | (code >> 6)),
                static_cast<char>(0x80u | (code & 0x3Fu))};
            text.Append(bytes, 2);
            return;
        }
        if (code <= 0xFFFFu)
        {
            const char bytes[3] = {
                static_cast<char>(0xE0u | (code >> 12)),
                static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)),
                static_cast<char>(0x80u | (code & 0x3Fu))};
            text.Append(bytes, 3);
            return;
        }
        const char bytes[4] = {
            static_cast<char>(0xF0u | (code >> 18)),
            static_cast<char>(0x80u | ((code >> 12) & 0x3Fu)),
            static_cast<char>(0x80u | ((code >> 6) & 0x3Fu)),
            static_cast<char>(0x80u | (code & 0x3Fu))};
        text.Append(bytes, 4);
    }

    /// <summary>从字节下标解码一个 UTF-8 码点（非法序列按单字节处理）。</summary>
    inline bool ScriptRuntime::DecodeUtf8CodePoint(const String& text, SizeType index,
                                                   UInt32& code)
    {
        const SizeType length = text.Length();
        if (index >= length) { return false; }
        const UInt8 first = static_cast<UInt8>(text[index]);
        SizeType width = 1;
        code = first;
        if ((first & 0xE0u) == 0xC0u) { code = first & 0x1Fu; width = 2; }
        else if ((first & 0xF0u) == 0xE0u) { code = first & 0x0Fu; width = 3; }
        else if ((first & 0xF8u) == 0xF0u) { code = first & 0x07u; width = 4; }
        if (index + width > length) { code = first; return true; }
        for (SizeType offset = 1; offset < width; ++offset)
        {
            const UInt8 next = static_cast<UInt8>(text[index + offset]);
            if ((next & 0xC0u) != 0x80u)
            {
                code = first;
                return true;
            }
            code = (code << 6) | (next & 0x3Fu);
        }
        return true;
    }

    /// <summary>concat(...)：数组参数展开、标量直接追加，返回新数组。</summary>
    inline ScriptValue ScriptRuntime::NativeConcat(ScriptRuntime& runtime,
                                                   const ScriptValue* arguments,
                                                   SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "concat"); }
        std::vector<ScriptValue> items;
        for (SizeType i = 0; i < count; ++i)
        {
            const std::vector<ScriptValue>* source =
                StdlibDetail::ArrayItems(runtime, arguments[i]);
            if (source == nullptr)
            {
                items.push_back(arguments[i]);
                continue;
            }
            items.insert(items.end(), source->begin(), source->end());
        }
        return runtime.CreateArray(items.data(), items.size());
    }

    /// <summary>fill(a, value[, start[, end]])：原地填充并返回数组本身。</summary>
    inline ScriptValue ScriptRuntime::NativeFill(ScriptRuntime& runtime,
                                                 const ScriptValue* arguments,
                                                 SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "fill"); }
        std::vector<ScriptValue>* items =
            StdlibDetail::MutableArrayItems(runtime, arguments[0]);
        if (items == nullptr)
        {
            runtime.SetHostError(String("fill: first argument must be an array"));
            return ScriptValue::Undefined();
        }
        const Int64 length = static_cast<Int64>(items->size());
        Int64 start = count >= 3 ? static_cast<Int64>(ScriptRuntime::ToNumber(arguments[2]))
                                 : 0;
        Int64 end = count >= 4 ? static_cast<Int64>(ScriptRuntime::ToNumber(arguments[3]))
                               : length;
        if (start < 0) { start += length; }
        if (end < 0) { end += length; }
        start = start < 0 ? 0 : (start > length ? length : start);
        end = end < 0 ? 0 : (end > length ? length : end);
        for (Int64 i = start; i < end; ++i)
        {
            (*items)[static_cast<SizeType>(i)] = arguments[1];
        }
        return arguments[0];
    }

    /// <summary>把值按剩余深度追加到展平结果。</summary>
    static inline void FlattenInto(ScriptRuntime& runtime, const ScriptValue& value,
                                   Int64 remaining, std::vector<ScriptValue>& items)
    {
        const std::vector<ScriptValue>* source =
            StdlibDetail::ArrayItems(runtime, value);
        if (source == nullptr || remaining <= 0)
        {
            items.push_back(value);
            return;
        }
        for (const ScriptValue& item : *source)
        {
            FlattenInto(runtime, item, remaining - 1, items);
        }
    }

    /// <summary>flat(a[, depth])：按深度展平嵌套数组。</summary>
    inline ScriptValue ScriptRuntime::NativeFlat(ScriptRuntime& runtime,
                                                 const ScriptValue* arguments,
                                                 SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "flat"); }
        Int64 depth = count >= 2 ? static_cast<Int64>(ScriptRuntime::ToNumber(arguments[1]))
                                 : 1;
        if (depth < 0) { depth = 0; }
        std::vector<ScriptValue> items;
        const std::vector<ScriptValue>* root =
            StdlibDetail::ArrayItems(runtime, arguments[0]);
        if (root == nullptr) { return runtime.CreateArray(nullptr, 0); }
        for (const ScriptValue& item : *root)
        {
            FlattenInto(runtime, item, depth, items);
        }
        return runtime.CreateArray(items.data(), items.size());
    }

    /// <summary>push(a, ...)：追加并返回新长度。</summary>
    inline ScriptValue ScriptRuntime::NativePush(ScriptRuntime& runtime, 
                                                 const ScriptValue* arguments,
                                                 SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "push"); }
        std::vector<ScriptValue>* items =
            StdlibDetail::MutableArrayItems(runtime, arguments[0]);
        if (items == nullptr)
        {
            runtime.SetHostError(String("push: first argument must be an array"));
            return ScriptValue::Undefined();
        }
        for (SizeType i = 1; i < count; ++i)
        {
            items->push_back(arguments[i]);
        }
        return ScriptValue::Number(static_cast<Float64>(items->size()));
    }

    /// <summary>pop(a)：弹出尾部元素。</summary>
    inline ScriptValue ScriptRuntime::NativePop(ScriptRuntime& runtime, 
                                                const ScriptValue* arguments,
                                                SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "pop"); }
        std::vector<ScriptValue>* items =
            StdlibDetail::MutableArrayItems(runtime, arguments[0]);
        if (items == nullptr || items->empty())
        {
            return ScriptValue::Undefined();
        }
        ScriptValue popped = items->back();
        items->pop_back();
        return popped;
    }

    /// <summary>shift(a)：弹出头部元素。</summary>
    inline ScriptValue ScriptRuntime::NativeShift(ScriptRuntime& runtime,
                                                  const ScriptValue* arguments,
                                                  SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "shift"); }
        std::vector<ScriptValue>* items =
            StdlibDetail::MutableArrayItems(runtime, arguments[0]);
        if (items == nullptr || items->empty())
        {
            return ScriptValue::Undefined();
        }
        ScriptValue shifted = items->front();
        items->erase(items->begin());
        return shifted;
    }

    /// <summary>slice(a, start[, end])：负下标从尾部计；end 缺省到结尾（不含）。</summary>
    inline ScriptValue ScriptRuntime::NativeSlice(ScriptRuntime& runtime,
                                                  const ScriptValue* arguments,
                                                  SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "slice"); }
        const std::vector<ScriptValue>* items =
            StdlibDetail::ArrayItems(runtime, arguments[0]);
        if (items == nullptr)
        {
            runtime.SetHostError(String("slice: first argument must be an array"));
            return ScriptValue::Undefined();
        }
        const SizeType length = items->size();
        const auto normalize = [length](Float64 raw) -> SizeType
        {
            if (std::isnan(raw)) { return 0u; }
            const Float64 index = raw < 0.0
                                      ? static_cast<Float64>(length) + raw
                                      : raw;
            if (index <= 0.0) { return 0u; }
            return index > static_cast<Float64>(length)
                       ? length
                       : static_cast<SizeType>(index);
        };
        const SizeType start = normalize(ScriptRuntime::ToNumber(arguments[1]));
        const SizeType end = count >= 3
                                 ? normalize(ScriptRuntime::ToNumber(arguments[2]))
                                 : length;
        std::vector<ScriptValue> slice;
        for (SizeType i = start; i < end && i < length; ++i)
        {
            slice.push_back((*items)[i]);
        }
        return runtime.CreateArray(slice.data(), slice.size());
    }

    /// <summary>reverse(a)：原地反转并返回数组。</summary>
    inline ScriptValue ScriptRuntime::NativeReverse(ScriptRuntime& runtime, 
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "reverse"); }
        std::vector<ScriptValue>* items =
            StdlibDetail::MutableArrayItems(runtime, arguments[0]);
        if (items == nullptr)
        {
            runtime.SetHostError(String("reverse: first argument must be an array"));
            return ScriptValue::Undefined();
        }
        std::reverse(items->begin(), items->end());
        return arguments[0];
    }

    /// <summary>sort(a)：按数值升序（非数值按文本）原地排序并返回数组。</summary>
    inline ScriptValue ScriptRuntime::NativeSort(ScriptRuntime& runtime, 
                                                 const ScriptValue* arguments,
                                                 SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "sort"); }
        std::vector<ScriptValue>* items =
            StdlibDetail::MutableArrayItems(runtime, arguments[0]);
        if (items == nullptr)
        {
            runtime.SetHostError(String("sort: first argument must be an array"));
            return ScriptValue::Undefined();
        }
        std::sort(items->begin(), items->end(),
                  [&runtime](const ScriptValue& left, const ScriptValue& right)
                  {
                      if (left.Type() == ScriptType::Number &&
                          right.Type() == ScriptType::Number)
                      {
                          return left.AsNumber() < right.AsNumber();
                      }
                      return runtime.ToStringValue(left) < runtime.ToStringValue(right);
                  });
        return arguments[0];
    }

    /// <summary>str(v)：文本化。</summary>
    inline ScriptValue ScriptRuntime::NativeStr(ScriptRuntime& runtime,
                                                const ScriptValue* arguments,
                                                SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "str"); }
        return ScriptValue::Text(runtime.ToStringValue(arguments[0]));
    }

    /// <summary>tonumber(v)：数值化（NaN 表示不可转换）。</summary>
    inline ScriptValue ScriptRuntime::NativeTonumber(ScriptRuntime&,
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        if (count < 1)
        {
            return ScriptValue::Number(std::numeric_limits<Float64>::quiet_NaN());
        }
        return ScriptValue::Number(ToNumber(arguments[0]));
    }

    /// <summary>bool(v)：按真值表转成布尔。</summary>
    inline ScriptValue ScriptRuntime::NativeBool(ScriptRuntime&,
                                                 const ScriptValue* arguments,
                                                 SizeType count)
    {
        return ScriptValue::Boolean(count >= 1 && LuaTruthy(arguments[0]));
    }

    /// <summary>sum(a)：数组元素数值求和。</summary>
    inline ScriptValue ScriptRuntime::NativeSum(ScriptRuntime& runtime,
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        Float64 total = 0.0;
        if (count >= 1 && arguments[0].Type() == ScriptType::Array &&
            arguments[0].HandleValue() < runtime.Arrays().size())
        {
            for (const ScriptValue& item : runtime.Arrays()[arguments[0].HandleValue()].Items)
            {
                total += ToNumber(item);
            }
        }
        return ScriptValue::Number(total);
    }

    /// <summary>min(a) / min(x, y)：数组最小元素或两值取小。</summary>
    inline ScriptValue ScriptRuntime::NativeMin(ScriptRuntime& runtime,
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        if (count == 0)
        {
            return ScriptValue::Number(std::numeric_limits<Float64>::quiet_NaN());
        }
        if (count == 1 && arguments[0].Type() == ScriptType::Array &&
            arguments[0].HandleValue() < runtime.Arrays().size())
        {
            bool hasValue = false;
            Float64 best = 0.0;
            for (const ScriptValue& item : runtime.Arrays()[arguments[0].HandleValue()].Items)
            {
                const Float64 number = ToNumber(item);
                if (hasValue == false || number < best)
                {
                    best = number;
                    hasValue = true;
                }
            }
            return hasValue ? ScriptValue::Number(best) : ScriptValue::Undefined();
        }
        Float64 best = ToNumber(arguments[0]);
        for (SizeType i = 1; i < count; ++i)
        {
            const Float64 candidate = ToNumber(arguments[i]);
            if (candidate < best) { best = candidate; }
        }
        return ScriptValue::Number(best);
    }

    /// <summary>max(a) / max(x, y)：数组最大元素或两值取大。</summary>
    inline ScriptValue ScriptRuntime::NativeMax(ScriptRuntime& runtime,
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        if (count == 0)
        {
            return ScriptValue::Number(std::numeric_limits<Float64>::quiet_NaN());
        }
        if (count == 1 && arguments[0].Type() == ScriptType::Array &&
            arguments[0].HandleValue() < runtime.Arrays().size())
        {
            bool hasValue = false;
            Float64 best = 0.0;
            for (const ScriptValue& item : runtime.Arrays()[arguments[0].HandleValue()].Items)
            {
                const Float64 number = ToNumber(item);
                if (hasValue == false || number > best)
                {
                    best = number;
                    hasValue = true;
                }
            }
            return hasValue ? ScriptValue::Number(best) : ScriptValue::Undefined();
        }
        Float64 best = ToNumber(arguments[0]);
        for (SizeType i = 1; i < count; ++i)
        {
            const Float64 candidate = ToNumber(arguments[i]);
            if (candidate > best) { best = candidate; }
        }
        return ScriptValue::Number(best);
    }

    /// <summary>abs(x)。</summary>
    inline ScriptValue ScriptRuntime::NativeAbs(ScriptRuntime&,
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        if (count < 1)
        {
            return ScriptValue::Number(std::numeric_limits<Float64>::quiet_NaN());
        }
        return ScriptValue::Number(std::fabs(ToNumber(arguments[0])));
    }

    /// <summary>first(a)：数组首元素（空数组为 undefined）。</summary>
    inline ScriptValue ScriptRuntime::NativeFirst(ScriptRuntime& runtime,
                                                  const ScriptValue* arguments,
                                                  SizeType count)
    {
        if (count >= 1 && arguments[0].Type() == ScriptType::Array &&
            arguments[0].HandleValue() < runtime.Arrays().size())
        {
            const std::vector<ScriptValue>& items = runtime.Arrays()[arguments[0].HandleValue()].Items;
            if (items.empty() == false)
            {
                return items.front();
            }
        }
        return ScriptValue::Undefined();
    }

    /// <summary>last(a)：数组尾元素（空数组为 undefined）。</summary>
    inline ScriptValue ScriptRuntime::NativeLast(ScriptRuntime& runtime,
                                                 const ScriptValue* arguments,
                                                 SizeType count)
    {
        if (count >= 1 && arguments[0].Type() == ScriptType::Array &&
            arguments[0].HandleValue() < runtime.Arrays().size())
        {
            const std::vector<ScriptValue>& items = runtime.Arrays()[arguments[0].HandleValue()].Items;
            if (items.empty() == false)
            {
                return items.back();
            }
        }
        return ScriptValue::Undefined();
    }

    /// <summary>range(n) / range(start, end[, step])：等差整数数组。</summary>
    inline ScriptValue ScriptRuntime::NativeRange(ScriptRuntime& runtime,
                                                  const ScriptValue* arguments,
                                                  SizeType count)
    {
        if (count == 0)
        {
            return runtime.CreateArray(nullptr, 0);
        }
        Float64 start = 0.0;
        Float64 end = 0.0;
        Float64 step = 1.0;
        if (count == 1)
        {
            end = ToNumber(arguments[0]);
        }
        else
        {
            start = ToNumber(arguments[0]);
            end = ToNumber(arguments[1]);
            if (count >= 3)
            {
                step = ToNumber(arguments[2]);
            }
        }
        if (std::isnan(start) || std::isnan(end) || std::isnan(step) ||
            step == 0.0 || (end - start) * step < 0.0)
        {
            return runtime.CreateArray(nullptr, 0);
        }
        std::vector<ScriptValue> items;
        for (Float64 value = start;
             step > 0.0 ? value < end : value > end;
             value += step)
        {
            if (items.size() >= 1000000u)
            {
                break;   // 防 range(0, 1e9) 之类把内存打爆
            }
            items.push_back(ScriptValue::Number(value));
        }
        return runtime.CreateArray(items.data(), items.size());
    }

    /// <summary>len(v)：字符串 / 数组长度。</summary>
    inline ScriptValue ScriptRuntime::NativeLen(ScriptRuntime& runtime,
                                                const ScriptValue* arguments,
                                                SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "len"); }
        return runtime.Length(arguments[0]);
    }

    /// <summary>print(...)：文本化各参数（空格分隔）+ 换行，写入 Output。</summary>
    inline ScriptValue ScriptRuntime::NativePrint(ScriptRuntime& runtime,
                                                  const ScriptValue* arguments,
                                                  SizeType count)
    {
        String line;
        for (SizeType i = 0; i < count; ++i)
        {
            if (i != 0) { line.Append(String(" ")); }
            line.Append(runtime.ToStringValue(arguments[i]));
        }
        line.Append(String("\
\n"));
        runtime.Output().Append(line);
        return ScriptValue::Undefined();
    }

    /// <summary>parseInt(s[, radix])：前缀解析；radix 支持 2..36。</summary>
    inline ScriptValue ScriptRuntime::NativeParseInt(ScriptRuntime& runtime, 
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "parseInt"); }
        const String text = arguments[0].AsString().Trim();
        int radix = 10;
        if (count >= 2)
        {
            const Float64 raw = ScriptRuntime::ToNumber(arguments[1]);
            if (!std::isnan(raw) && raw >= 2.0 && raw <= 36.0)
            {
                radix = static_cast<int>(raw);
            }
        }
        // 前缀符号 + 空白跳过（strtoll 语义）
        const char* begin = text.CStr();
        char* end = nullptr;
        const long long parsed = std::strtoll(begin, &end, radix);
        if (end == begin)
        {
            return ScriptValue::Number(std::numeric_limits<Float64>::quiet_NaN());
        }
        return ScriptValue::Number(static_cast<Float64>(parsed));
    }

    /// <summary>parseFloat(s)：前缀解析浮点。</summary>
    inline ScriptValue ScriptRuntime::NativeParseFloat(ScriptRuntime& runtime,
                                                       const ScriptValue* arguments,
                                                       SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "parseFloat"); }
        const String text = arguments[0].AsString().Trim();
        return ScriptValue::Number(std::strtod(text.CStr(), nullptr));
    }

    /// <summary>isNaN(x)。</summary>
    inline ScriptValue ScriptRuntime::NativeIsNaN(ScriptRuntime& runtime,
                                                  const ScriptValue* arguments,
                                                  SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "isNaN"); }
        const Float64 number = ScriptRuntime::ToNumber(arguments[0]);
        return ScriptValue::Boolean(std::isnan(number));
    }

    /// <summary>isFinite(x)。</summary>
    inline ScriptValue ScriptRuntime::NativeIsFinite(ScriptRuntime& runtime, 
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "isFinite"); }
        const Float64 number = ScriptRuntime::ToNumber(arguments[0]);
        return ScriptValue::Boolean(std::isfinite(number));
    }

    /// <summary>keys(obj) / Object.keys(obj)：插入序键数组。</summary>
    inline ScriptValue ScriptRuntime::NativeKeys(ScriptRuntime& runtime, 
                                                 const ScriptValue* arguments,
                                                 SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "keys"); }
        std::vector<ScriptValue> keys;
        if (arguments[0].Type() == ScriptType::Object &&
            arguments[0].HandleValue() < runtime.Objects().size())
        {
            const ScriptRuntime::ScriptObject& object =
                runtime.Objects()[arguments[0].HandleValue()];
            for (SizeType i = 0; i < object.Fields.Count(); ++i)
            {
                keys.push_back(ScriptValue::Text(String(object.Fields[i].Key.c_str(),
                                                        static_cast<SizeType>(object.Fields[i].Key.size()))));
            }
        }
        return runtime.CreateArray(keys.data(), keys.size());
    }

    /// <summary>Object.values(obj)：插入序值数组。</summary>
    inline ScriptValue ScriptRuntime::NativeValues(ScriptRuntime& runtime,
                                                   const ScriptValue* arguments,
                                                   SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "values"); }
        std::vector<ScriptValue> values;
        if (arguments[0].Type() == ScriptType::Object &&
            arguments[0].HandleValue() < runtime.Objects().size())
        {
            const ScriptRuntime::ScriptObject& object =
                runtime.Objects()[arguments[0].HandleValue()];
            for (SizeType i = 0; i < object.Fields.Count(); ++i)
            {
                values.push_back(object.Fields[i].Value);
            }
        }
        return runtime.CreateArray(values.data(), values.size());
    }

    /// <summary>Object.entries(obj)：插入序 [key, value] 数组。</summary>
    inline ScriptValue ScriptRuntime::NativeEntries(ScriptRuntime& runtime,
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "entries"); }
        std::vector<ScriptValue> entries;
        if (arguments[0].Type() == ScriptType::Object &&
            arguments[0].HandleValue() < runtime.Objects().size())
        {
            const ScriptRuntime::ScriptObject& object =
                runtime.Objects()[arguments[0].HandleValue()];
            for (SizeType i = 0; i < object.Fields.Count(); ++i)
            {
                std::vector<ScriptValue> pair;
                pair.push_back(ScriptValue::Text(String(
                    object.Fields[i].Key.c_str(),
                    static_cast<SizeType>(object.Fields[i].Key.size()))));
                pair.push_back(object.Fields[i].Value);
                entries.push_back(runtime.CreateArray(pair.data(), pair.size()));
            }
        }
        else if (arguments[0].Type() == ScriptType::Array &&
                 arguments[0].HandleValue() < runtime.Arrays().size())
        {
            // CreateArray 会向 arrays 追加元素；先拷贝避免扩容使引用失效
            const std::vector<ScriptValue> items =
                runtime.Arrays()[arguments[0].HandleValue()].Items;
            for (SizeType i = 0; i < items.size(); ++i)
            {
                std::vector<ScriptValue> pair;
                pair.push_back(ScriptValue::Text(FormatNumber(
                    static_cast<Float64>(i))));
                pair.push_back(items[i]);
                entries.push_back(runtime.CreateArray(pair.data(), pair.size()));
            }
        }
        return runtime.CreateArray(entries.data(), entries.size());
    }

    /// <summary>Object.assign(target, ...sources)：浅拷贝字段并返回目标。</summary>
    inline ScriptValue ScriptRuntime::NativeAssign(ScriptRuntime& runtime,
                                                   const ScriptValue* arguments,
                                                   SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "assign"); }
        const ScriptValue target = arguments[0];
        if (target.Type() != ScriptType::Object)
        {
            runtime.SetHostError(String("assign: target must be an object"));
            return ScriptValue::Undefined();
        }
        for (SizeType sourceIndex = 1; sourceIndex < count; ++sourceIndex)
        {
            const ScriptValue& source = arguments[sourceIndex];
            if (source.Type() != ScriptType::Object ||
                source.HandleValue() >= runtime.Objects().size())
            {
                continue;
            }
            // 先快照再写回：target 与 source 相同或写入触发扩容时避免迭代失效
            std::vector<std::pair<std::string, ScriptValue>> fields;
            const ScriptRuntime::ScriptObject& object =
                runtime.Objects()[source.HandleValue()];
            fields.reserve(object.Fields.Count());
            for (SizeType i = 0; i < object.Fields.Count(); ++i)
            {
                fields.emplace_back(object.Fields[i].Key,
                                    object.Fields[i].Value);
            }
            for (const auto& field : fields)
            {
                runtime.SetField(target, std::string_view(field.first),
                                 field.second);
            }
        }
        return target;
    }

    /// <summary>Object.fromEntries(pairs)：键值对数组 → 对象。</summary>
    inline ScriptValue ScriptRuntime::NativeObjectFromEntries(
        ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
    {
        if (count < 1) { return StdlibDetail::MissingArgument(runtime, "fromEntries"); }
        ScriptValue object = runtime.CreateObject();
        const std::vector<ScriptValue>* entries =
            StdlibDetail::ArrayItems(runtime, arguments[0]);
        if (entries == nullptr) { return object; }
        for (const ScriptValue& entry : *entries)
        {
            const std::vector<ScriptValue>* pair =
                StdlibDetail::ArrayItems(runtime, entry);
            if (pair == nullptr || pair->size() < 2) { continue; }
            const String key = runtime.ToStringValue((*pair)[0]);
            runtime.SetField(object,
                             std::string_view(key.Data(), key.Length()), (*pair)[1]);
        }
        return object;
    }

    /// <summary>Object.hasOwn(target, key)：自身属性存在判定。</summary>
    inline ScriptValue ScriptRuntime::NativeObjectHasOwn(
        ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
    {
        if (count < 2) { return StdlibDetail::MissingArgument(runtime, "hasOwn"); }
        return ScriptValue::Boolean(runtime.HasProperty(arguments[0], arguments[1]));
    }

    /// <summary>Array.of(...)：按实参构造数组。</summary>
    inline ScriptValue ScriptRuntime::NativeArrayOf(ScriptRuntime& runtime,
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        return runtime.CreateArray(arguments, count);
    }

    /// <summary>Array.from(value)：复制数组或按字节拆字符串；其他类型返回空数组。</summary>
    inline ScriptValue ScriptRuntime::NativeArrayFrom(ScriptRuntime& runtime,
                                                      const ScriptValue* arguments,
                                                      SizeType count)
    {
        if (count < 1) { return runtime.CreateArray(nullptr, 0); }
        if (arguments[0].Type() == ScriptType::Array)
        {
            const std::vector<ScriptValue>* items =
                StdlibDetail::ArrayItems(runtime, arguments[0]);
            return items == nullptr ? runtime.CreateArray(nullptr, 0)
                                    : runtime.CreateArray(items->data(), items->size());
        }
        if (arguments[0].Type() == ScriptType::String)
        {
            const String text = arguments[0].AsString();
            std::vector<ScriptValue> chars;
            chars.reserve(text.Length());
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                chars.push_back(ScriptValue::Text(text.SubString(index, 1)));
            }
            return runtime.CreateArray(chars.data(), chars.size());
        }
        return runtime.CreateArray(nullptr, 0);
    }

    /// <summary>Number.isInteger(value)：仅 Number 类型且为有限整数。</summary>
    inline ScriptValue ScriptRuntime::NativeNumberIsInteger(
        ScriptRuntime&, const ScriptValue* arguments, SizeType count)
    {
        if (count < 1 || arguments[0].Type() != ScriptType::Number)
        {
            return ScriptValue::Boolean(false);
        }
        const Float64 value = arguments[0].AsNumber();
        return ScriptValue::Boolean(std::isfinite(value) && std::trunc(value) == value);
    }

    /// <summary>Number.isSafeInteger(value)：整数且 |v| ≤ 2^53-1。</summary>
    inline ScriptValue ScriptRuntime::NativeNumberIsSafeInteger(
        ScriptRuntime&, const ScriptValue* arguments, SizeType count)
    {
        if (count < 1 || arguments[0].Type() != ScriptType::Number)
        {
            return ScriptValue::Boolean(false);
        }
        const Float64 value = arguments[0].AsNumber();
        return ScriptValue::Boolean(std::isfinite(value) &&
                                    std::trunc(value) == value &&
                                    std::fabs(value) <= 9007199254740991.0);
    }

    /// <summary>Array.isArray(value)。</summary>
    inline ScriptValue ScriptRuntime::NativeIsArray(ScriptRuntime&,
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        return ScriptValue::Boolean(count >= 1 &&
                                    arguments[0].Type() == ScriptType::Array);
    }

    /// <summary>Number.isFinite(value)：只接受 Number 类型。</summary>
    inline ScriptValue ScriptRuntime::NativeNumberIsFinite(
        ScriptRuntime&, const ScriptValue* arguments, SizeType count)
    {
        return ScriptValue::Boolean(
            count >= 1 && arguments[0].Type() == ScriptType::Number &&
            std::isfinite(arguments[0].AsNumber()));
    }

    /// <summary>Number.isNaN(value)：只接受 Number 类型。</summary>
    inline ScriptValue ScriptRuntime::NativeNumberIsNaN(
        ScriptRuntime&, const ScriptValue* arguments, SizeType count)
    {
        return ScriptValue::Boolean(
            count >= 1 && arguments[0].Type() == ScriptType::Number &&
            std::isnan(arguments[0].AsNumber()));
    }

    // ---- Math 命名空间 -------------------------------------------------------

    /// <summary>读一个数值参数（缺省 NaN）。</summary>
    [[nodiscard]] inline Float64 NumberArgument(const ScriptValue* arguments,
                                               SizeType count, SizeType index)
    {
        return index < count ? ScriptRuntime::ToNumber(arguments[index])
                             : std::numeric_limits<Float64>::quiet_NaN();
    }

    /// <summary>Math.abs：返回第一个参数的双精度绝对值。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>数值结果。</returns>
    inline ScriptValue ScriptRuntime::NativeMathAbs(ScriptRuntime&,
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        return ScriptValue::Number(std::fabs(NumberArgument(arguments, count, 0)));
    }

    /// <summary>Math.floor：向下取整。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>取整后的数值。</returns>
    inline ScriptValue ScriptRuntime::NativeMathFloor(ScriptRuntime&, 
                                                      const ScriptValue* arguments,
                                                      SizeType count)
    {
        return ScriptValue::Number(std::floor(NumberArgument(arguments, count, 0)));
    }

    /// <summary>Math.ceil：向上取整。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>取整后的数值。</returns>
    inline ScriptValue ScriptRuntime::NativeMathCeil(ScriptRuntime&,
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        return ScriptValue::Number(std::ceil(NumberArgument(arguments, count, 0)));
    }

    /// <summary>Math.round：按 JS 语义向 +∞ 取半（round(1.5)=2，round(-1.5)=-1）。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>舍入后的数值。</returns>
    inline ScriptValue ScriptRuntime::NativeMathRound(ScriptRuntime&, 
                                                      const ScriptValue* arguments,
                                                      SizeType count)
    {
        // JS 语义：向 +∞ 取半（round(1.5)=2，round(-1.5)=-1）
        return ScriptValue::Number(std::floor(NumberArgument(arguments, count, 0) + 0.5));
    }

    /// <summary>Math.trunc：截断小数部分。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>截断后的数值。</returns>
    inline ScriptValue ScriptRuntime::NativeMathTrunc(ScriptRuntime&, 
                                                      const ScriptValue* arguments,
                                                      SizeType count)
    {
        return ScriptValue::Number(std::trunc(NumberArgument(arguments, count, 0)));
    }

    /// <summary>Math.sign：返回 -1、0 或 1。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>符号值；NaN 输入返回 0。</returns>
    inline ScriptValue ScriptRuntime::NativeMathSign(ScriptRuntime&,
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        const Float64 value = NumberArgument(arguments, count, 0);
        return ScriptValue::Number(value > 0.0 ? 1.0 : (value < 0.0 ? -1.0 : 0.0));
    }

    /// <summary>Math.pow：计算第一个参数的第二个参数次幂。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>幂运算结果。</returns>
    inline ScriptValue ScriptRuntime::NativeMathPow(ScriptRuntime&,
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        return ScriptValue::Number(std::pow(NumberArgument(arguments, count, 0),
                                            NumberArgument(arguments, count, 1)));
    }

    /// <summary>Math.log：自然对数。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>对数值。</returns>
    inline ScriptValue ScriptRuntime::NativeMathLog(ScriptRuntime&,
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        return ScriptValue::Number(std::log(NumberArgument(arguments, count, 0)));
    }

    /// <summary>Math.exp：自然指数。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>指数值。</returns>
    inline ScriptValue ScriptRuntime::NativeMathExp(ScriptRuntime&,
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        return ScriptValue::Number(std::exp(NumberArgument(arguments, count, 0)));
    }

    /// <summary>Math.sin：正弦（弧度）。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>正弦值。</returns>
    inline ScriptValue ScriptRuntime::NativeMathSin(ScriptRuntime&,
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        return ScriptValue::Number(std::sin(NumberArgument(arguments, count, 0)));
    }

    /// <summary>Math.cos：余弦（弧度）。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>余弦值。</returns>
    inline ScriptValue ScriptRuntime::NativeMathCos(ScriptRuntime&,
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        return ScriptValue::Number(std::cos(NumberArgument(arguments, count, 0)));
    }

    /// <summary>Math.tan：正切（弧度）。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>正切值。</returns>
    inline ScriptValue ScriptRuntime::NativeMathTan(ScriptRuntime&,
                                                    const ScriptValue* arguments,
                                                    SizeType count)
    {
        return ScriptValue::Number(std::tan(NumberArgument(arguments, count, 0)));
    }

    /// <summary>Math.atan2：按 y/x 返回反正切（弧度）。</summary>
    /// <param name="arguments">调用实参数组（y、x）。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>反正切值。</returns>
    inline ScriptValue ScriptRuntime::NativeMathAtan2(ScriptRuntime&, 
                                                      const ScriptValue* arguments,
                                                      SizeType count)
    {
        return ScriptValue::Number(std::atan2(NumberArgument(arguments, count, 0),
                                              NumberArgument(arguments, count, 1)));
    }

    /// <summary>Math.hypot：返回两数平方和的平方根。</summary>
    /// <param name="arguments">调用实参数组（x、y）。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>欧几里得范数。</returns>
    inline ScriptValue ScriptRuntime::NativeMathHypot(ScriptRuntime&, 
                                                      const ScriptValue* arguments,
                                                      SizeType count)
    {
        return ScriptValue::Number(std::hypot(NumberArgument(arguments, count, 0),
                                              NumberArgument(arguments, count, 1)));
    }

    /// <summary>Math.sqrt：平方根。</summary>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>平方根；负数返回 NaN。</returns>
    inline ScriptValue ScriptRuntime::NativeMathSqrt(ScriptRuntime&,
                                                     const ScriptValue* arguments,
                                                     SizeType count)
    {
        return ScriptValue::Number(std::sqrt(NumberArgument(arguments, count, 0)));
    }

    /// <summary>Math.random：返回 [0,1) 之间的均匀随机数。</summary>
    /// <param name="runtime">运行时，提供随机数引擎。</param>
    /// <param name="arg2">未使用。</param>
    /// <param name="arg3">未使用。</param>
    /// <returns>随机数。</returns>
    inline ScriptValue ScriptRuntime::NativeMathRandom(ScriptRuntime& runtime,
                                                       const ScriptValue*,
                                                       SizeType)
    {
        std::uniform_real_distribution<Float64> distribution(0.0, 1.0);
        return ScriptValue::Number(distribution(runtime.RandomEngine()));
    }

    // ---- JSON 命名空间 -------------------------------------------------------

    /// <summary>JSON.stringify：把第一个参数序列化为 JSON 文本；无参数返回 "null"。</summary>
    /// <param name="runtime">运行时。</param>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>JSON 文本。</returns>
    inline ScriptValue ScriptRuntime::NativeJsonStringify(ScriptRuntime& runtime, 
                                                          const ScriptValue* arguments,
                                                          SizeType count)
    {
        if (count < 1)
        {
            return ScriptValue::Text(String("null"));
        }
        const Serialization::JsonValue document = ScriptValueToJson(runtime, arguments[0]);
        return ScriptValue::Text(document.ToText());
    }

    /// <summary>JSON.parse：解析 JSON 文本；缺参或解析失败时设置宿主错误并返回 undefined。</summary>
    /// <param name="runtime">运行时，用于写回错误。</param>
    /// <param name="arguments">调用实参数组。</param>
    /// <param name="count">实参个数。</param>
    /// <returns>解析得到的脚本值。</returns>
    inline ScriptValue ScriptRuntime::NativeJsonParse(ScriptRuntime& runtime, 
                                                      const ScriptValue* arguments,
                                                      SizeType count)
    {
        if (count < 1)
        {
            runtime.SetHostError(String("JSON.parse: missing argument"));
            return ScriptValue::Undefined();
        }
        const String text = arguments[0].AsString();
        Serialization::JsonValue document;
        String error;
        if (!Serialization::JsonValue::TryParse(text, document, &error))
        {
            runtime.SetHostError(String("JSON.parse: ") + error);
            return ScriptValue::Undefined();
        }
        return JsonToScriptValue(runtime, document);
    }
    /// <summary>脚本值 → JSON 文档。</summary>
    [[nodiscard]] inline Serialization::JsonValue ScriptValueToJson(
        ScriptRuntime& runtime, const ScriptValue& value, UInt32 depth)
    {
        if (depth > 32)
        {
            return Serialization::JsonValue();
        }
        switch (value.Type())
        {
        case ScriptType::Boolean:
            return Serialization::JsonValue(value.AsBoolean());
        case ScriptType::Number:
            return Serialization::JsonValue(value.AsNumber());
        case ScriptType::String:
            return Serialization::JsonValue(value.AsString());
        case ScriptType::Array:
        {
            Serialization::JsonValue result = Serialization::JsonValue::MakeArray();
            if (value.HandleValue() < runtime.Arrays().size())
            {
                const std::vector<ScriptValue>& items =
                    runtime.Arrays()[value.HandleValue()].Items;
                for (const ScriptValue& item : items)
                {
                    result.Add(ScriptValueToJson(runtime, item, depth + 1));
                }
            }
            return result;
        }
        case ScriptType::Object:
        {
            Serialization::JsonValue result = Serialization::JsonValue::MakeObject();
            if (value.HandleValue() < runtime.Objects().size())
            {
                const ScriptRuntime::ScriptObject& object =
                    runtime.Objects()[value.HandleValue()];
                for (SizeType i = 0; i < object.Fields.Count(); ++i)
                {
                    const std::string& key = object.Fields[i].Key;
                    result.Set(String(key.data(), key.size()),
                               ScriptValueToJson(runtime, object.Fields[i].Value,
                                                 depth + 1));
                }
            }
            return result;
        }
        default: return Serialization::JsonValue();   // 函数不可序列化，按 JS 语义落成 null
        }
    }

    /// <summary>JSON 文档 → 脚本值。</summary>
    [[nodiscard]] inline ScriptValue JsonToScriptValue(ScriptRuntime& runtime,
                                                       const Serialization::JsonValue& value)
    {
        if (value.IsNull()) { return ScriptValue::Null(); }
        if (value.IsBoolean()) { return ScriptValue::Boolean(value.AsBoolean()); }
        if (value.IsNumber()) { return ScriptValue::Number(value.AsNumber()); }
        if (value.IsString()) { return ScriptValue::Text(value.StringValue()); }
        if (value.IsArray())
        {
            std::vector<ScriptValue> items;
            const Serialization::JsonValue::ArrayStorage& source = value.Items();
            for (SizeType i = 0; i < source.Count(); ++i)
            {
                items.push_back(JsonToScriptValue(runtime, source[i]));
            }
            return runtime.CreateArray(items.data(), items.size());
        }
        if (value.IsObject())
        {
            ScriptValue object = runtime.CreateObject();
            const Serialization::JsonValue::ObjectStorage& members = value.Members();
            for (SizeType i = 0; i < members.Count(); ++i)
            {
                const String& key = members[i].First;
                runtime.SetField(object, std::string_view(key.Data(), key.Length()),
                                 JsonToScriptValue(runtime, members[i].Second));
            }
            return object;
        }
        return ScriptValue::Undefined();
    }


    // ========================================================================
    //  跨文件小助手（Disassembler / 编译器 / VM 共用）
    // ========================================================================

    /// <summary>String → std::string_view（行内使用，不复制）。</summary>
    /// <param name="text">文本。</param>
    /// <returns>视图。</returns>
    [[nodiscard]] inline std::string_view ViewOf(const String& text) noexcept
    {
        return std::string_view(text.Data(), text.Length());
    }

    /// <summary>数值 → 文本（FormatNumber 的自由函数别名）。</summary>
    /// <param name="number">数值。</param>
    /// <returns>文本。</returns>
    [[nodiscard]] inline String FormatNumberValue(Float64 number)
    {
        return ScriptRuntime::FormatNumber(number);
    }

    /// <summary>std::string → ASL::String（诊断 / 错误信息桥接）。</summary>
    /// <param name="text">文本。</param>
    /// <returns>文本。</returns>
    [[nodiscard]] inline String MakeScriptString(const std::string& text)
    {
        return String(text.data(), static_cast<SizeType>(text.size()));
    }
}  // namespace ASL::Scripting
