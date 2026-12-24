#pragma once

// ============================================================================
//  ASL/Dynamic/DynamicDispatch.h
//  Dynamic 命名空间 —— 值操作、方法分发、点路径属性包与强类型绑定
//
//  与 ExpandoObject.h 的分工
//  --------------------------------------------------------------------------
//  * ExpandoObject.h 提供"字符串键 -> DynamicValue"的扁平成员对象
//    （DynamicObject / ExpandoObject / DynamicObjectExtensions），带索引器与
//    .NET 风格的 TryGetMember / TrySetMember / TryInvokeMember。
//  * 本头不重复上述成员对象，而是补齐它不做的事：
//      1. DynamicValueOps  —— JsonValue 的静态转换 / 深拷贝 / 判等工具；
//      2. DynamicInvoker   —— 按名字注册并分发可调用处理器；
//      3. DynamicPropertyBag —— 以 JsonObject 为存储的"a.b.c"点路径包；
//      4. DynamicBinder     —— 把点路径字段绑到强类型 getter/setter。
//
//  设计约束
//  --------------------------------------------------------------------------
//  * header-only、PascalCase、无 RTTI（绑定走 Delegate + 编译期类型分派）。
//  * 除 JSON 解析（已捕获异常）外，公开 API 不向外抛异常：
//    失败一律通过 bool / 输出参数 / 错误串表达，且失败时不改动输出状态。
// ============================================================================

#include "ExpandoObject.h"

#include "../Core/Delegate.h"
#include "../Collections/Dictionary.h"

#include <exception>
#include <type_traits>
#include <utility>

namespace ASL::Dynamic
{
    // ========================================================================
    //  DynamicValueOps —— DynamicValue(= JsonValue) 的静态工具
    // ========================================================================
    /// <summary>对 <see cref="DynamicValue"/> 做类型探测、转换、克隆与判等的纯静态工具；不引入新的值类型。</summary>
    class DynamicValueOps final
    {
    public:
        /// <summary>判断值是否为 JSON null。</summary>
        /// <param name="value">待检查的值。</param>
        /// <returns>类型为 Null 时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsNull(const DynamicValue& value) noexcept
        {
            return value.IsNull();
        }

        /// <summary>把 JSON number 读为 64 位有符号整数。</summary>
        /// <param name="value">来源值；仅 Number 类型可转换。</param>
        /// <param name="out">输出：成功时写入整数位模式，或由浮点向零截断的结果。</param>
        /// <returns>类型为 Number 时返回 <c>true</c>；否则返回 <c>false</c> 且不修改 <c>out</c>。</returns>
        [[nodiscard]] static bool TryGetInt64(const DynamicValue& value, Int64& out) noexcept
        {
            if (!value.IsNumber())
            {
                return false;
            }
            out = value.AsInteger();
            return true;
        }

        /// <summary>把 JSON number 读为双精度浮点。</summary>
        /// <param name="value">来源值；仅 Number 类型可转换。</param>
        /// <param name="out">输出：成功时写入数值的浮点视图。</param>
        /// <returns>类型为 Number 时返回 <c>true</c>；否则返回 <c>false</c> 且不修改 <c>out</c>。</returns>
        [[nodiscard]] static bool TryGetDouble(const DynamicValue& value, double& out) noexcept
        {
            if (!value.IsNumber())
            {
                return false;
            }
            out = value.AsNumber();
            return true;
        }

        /// <summary>把 JSON string 读为 <see cref="String"/>。</summary>
        /// <param name="value">来源值；仅 String 类型可转换，不做数字到文本的隐式转换。</param>
        /// <param name="out">输出：成功时写入字符串内容。</param>
        /// <returns>类型为 String 时返回 <c>true</c>；否则返回 <c>false</c> 且不修改 <c>out</c>。</returns>
        [[nodiscard]] static bool TryGetString(const DynamicValue& value, String& out)
        {
            if (!value.IsString())
            {
                return false;
            }
            out = value.AsString();
            return true;
        }

        /// <summary>把 JSON boolean 读为 <c>bool</c>。</summary>
        /// <param name="value">来源值；仅 Boolean 类型可转换，不使用 <see cref="AsBool"/> 的真值规则。</param>
        /// <param name="out">输出：成功时写入布尔值。</param>
        /// <returns>类型为 Boolean 时返回 <c>true</c>；否则返回 <c>false</c> 且不修改 <c>out</c>。</returns>
        [[nodiscard]] static bool TryGetBool(const DynamicValue& value, bool& out) noexcept
        {
            if (!value.IsBoolean())
            {
                return false;
            }
            out = value.AsBoolean();
            return true;
        }

        /// <summary>按脚本语言的真值规则求布尔：null、false、数值 0、空串为假，其余（含数组/对象）为真。</summary>
        /// <param name="value">待求值的值。</param>
        /// <returns>假值集合之外返回 <c>true</c>。</returns>
        [[nodiscard]] static bool AsBool(const DynamicValue& value) noexcept
        {
            if (value.IsNull())
            {
                return false;
            }
            switch (value.Type())
            {
            case Serialization::JsonType::Boolean:
                return value.AsBoolean();
            case Serialization::JsonType::Number:
                return value.IsIntegerValue()
                    ? value.AsUnsignedInteger() != 0
                    : value.AsNumber() != 0.0;
            case Serialization::JsonType::String:
                return !value.AsString().IsEmpty();
            default:
                // Array / Object / 未知类型：真值与容器内容无关，一律为真。
                return true;
            }
        }

        /// <summary>深拷贝一个值：数组/对象容器及其所有后代都不与原值共享。</summary>
        /// <param name="value">源值。</param>
        /// <returns>与 <c>value</c> 等价但容器完全独立的新值。</returns>
        /// <remarks>
        /// JsonValue 的拷贝构造调用 CopyFrom，对每个非空容器执行 <c>new ArrayStorage(*other)</c>
        /// 或 <c>new ObjectStorage(*other)</c>；List 的元素拷贝又走 JsonValue 拷贝构造，
        /// 于是递归完成整棵树的复制。因此 JsonValue 的值语义本身就是深拷贝，
        /// <c>return value;</c> 触发的正是这条路径，无需再手工递归克隆。
        /// </remarks>
        [[nodiscard]] static DynamicValue Clone(const DynamicValue& value)
        {
            return value;
        }

        /// <summary>生成适合日志与 UI 展示的文本。</summary>
        /// <param name="value">待展示的值。</param>
        /// <returns>String 类型直接返回其内容（不带引号）；其余类型返回紧凑 JSON 文本。</returns>
        [[nodiscard]] static String ToDisplayString(const DynamicValue& value)
        {
            return value.IsString() ? value.AsString() : value.ToText();
        }

        /// <summary>按 JSON 值语义递归判等：类型须一致，对象按键集合与对应值比较（与成员顺序无关）。</summary>
        /// <param name="left">左侧值。</param>
        /// <param name="right">右侧值。</param>
        /// <returns>两值结构及内容相同时返回 <c>true</c>。</returns>
        /// <remarks>数字比较：两者均为整数时按位模式及有无符号标记比较，否则按浮点视图比较，故 <c>2</c> 与 <c>2.0</c> 相等。</remarks>
        [[nodiscard]] static bool Equals(const DynamicValue& left, const DynamicValue& right)
        {
            return EqualsImpl(left, right);
        }

    private:
        /// <summary>判等递归体；由公开的 <see cref="Equals"/> 调用。</summary>
        /// <param name="left">左侧值。</param>
        /// <param name="right">右侧值。</param>
        /// <returns>相等返回 <c>true</c>。</returns>
        [[nodiscard]] static bool EqualsImpl(const DynamicValue& left, const DynamicValue& right)
        {
            if (left.Type() != right.Type())
            {
                return false;
            }
            switch (left.Type())
            {
            case Serialization::JsonType::Null:
                return true;
            case Serialization::JsonType::Boolean:
                return left.AsBoolean() == right.AsBoolean();
            case Serialization::JsonType::Number:
                if (left.IsIntegerValue() && right.IsIntegerValue())
                {
                    return left.IsUnsignedValue() == right.IsUnsignedValue() &&
                           left.AsUnsignedInteger() == right.AsUnsignedInteger();
                }
                return left.AsNumber() == right.AsNumber();
            case Serialization::JsonType::String:
                return left.AsString() == right.AsString();
            case Serialization::JsonType::Array:
            {
                if (left.Count() != right.Count())
                {
                    return false;
                }
                for (SizeType i = 0; i < left.Count(); ++i)
                {
                    if (!EqualsImpl(left.Items()[i], right.Items()[i]))
                    {
                        return false;
                    }
                }
                return true;
            }
            case Serialization::JsonType::Object:
            {
                if (left.Count() != right.Count())
                {
                    return false;
                }
                for (const Serialization::JsonValue::Member& member : left.Members())
                {
                    const DynamicValue* counterpart = right.Find(member.First.CStr());
                    if (counterpart == nullptr || !EqualsImpl(member.Second, *counterpart))
                    {
                        return false;
                    }
                }
                return true;
            }
            default:
                return false;
            }
        }
    };

    // ========================================================================
    //  DynamicInvoker —— 按名字分发处理器
    // ========================================================================
    /// <summary>名称到处理器的注册表；只负责分发，不校验参数的个数与类型（由处理器自行校验）。</summary>
    class DynamicInvoker final
    {
    public:
        /// <summary>处理器签名：接收参数列表，返回 <see cref="DynamicValue"/>。</summary>
        using Handler = Delegate<DynamicValue(const Collections::List<DynamicValue>&)>;

        /// <summary>注册处理器；同名重复注册直接覆盖旧处理器，不报错也不保留旧值。</summary>
        /// <param name="name">处理器名称，区分大小写。</param>
        /// <param name="handler">要登记的处理器，可为空；空处理器注册后视为不可调用。</param>
        void Register(const String& name, Handler handler)
        {
            handlers.SetItem(name, std::move(handler));
        }

        /// <summary>按名称调用处理器；未注册、已注销、处理器为空或处理器抛异常时返回 <c>false</c>。</summary>
        /// <param name="name">要调用的名称。</param>
        /// <param name="args">原样转发给处理器的参数列表。</param>
        /// <param name="result">输出：仅处理器成功返回时写入，其余情况保持不变。</param>
        /// <returns>成功分发并拿到返回值时为 <c>true</c>。</returns>
        /// <remarks>异常在此转为 <c>false</c>，保证本方法不向外抛异常；参数校验完全交给处理器。</remarks>
        [[nodiscard]] bool TryInvoke(const String& name,
                                     const Collections::List<DynamicValue>& args,
                                     DynamicValue& result) const
        {
            const Handler* handler = handlers.TryGetValue(name);
            if (handler == nullptr || handler->IsEmpty())
            {
                return false;
            }
            try
            {
                result = (*handler)(args);
                return true;
            }
            catch (...)
            {
                return false;
            }
        }

        /// <summary>判断名称是否已注册（含注册了空处理器的情况）。</summary>
        /// <param name="name">要查询的名称。</param>
        /// <returns>名称存在返回 <c>true</c>。</returns>
        [[nodiscard]] bool Contains(const String& name) const noexcept
        {
            return handlers.ContainsKey(name);
        }

        /// <summary>返回当前已注册的名称快照，顺序由内部哈希表决定。</summary>
        /// <returns>名称列表；无注册项时为空列表。</returns>
        [[nodiscard]] Collections::List<String> Names() const
        {
            return handlers.Keys();
        }

        /// <summary>注销名称；名称不存在时静默返回，不改变注册表。</summary>
        /// <param name="name">要注销的名称。</param>
        void Unregister(const String& name)
        {
            (void)handlers.Remove(name);
        }

    private:
        /// <summary>名称到处理器的映射；处理器按值持有，调用方无需保证其生命周期。</summary>
        Collections::Dictionary<String, Handler> handlers;
    };

    // ========================================================================
    //  DynamicPropertyBag —— 点路径属性包
    // ========================================================================
    /// <summary>以 JSON object 为存储的键值包，支持 <c>"a.b.c"</c> 形式的分层点路径。</summary>
    class DynamicPropertyBag final
    {
    public:
        /// <summary>构造一个根节点为空对象、且未绑定任何 <see cref="DynamicInvoker"/> 的属性包。</summary>
        DynamicPropertyBag()
            : root(Serialization::JsonValue::MakeObject())
        {
        }

        /// <summary>按点路径写入值；缺失的中间层自动创建为空对象，已存在的对象层直接复用。</summary>
        /// <param name="path">点分隔路径，如 <c>"a.b.c"</c>；每段须非空且不含空段。</param>
        /// <param name="value">要写入叶子位置的值，按深拷贝保存。</param>
        /// <returns>路径合法且可写入时返回 <c>true</c>。</returns>
        /// <remarks>
        /// 写入前先在根节点的克隆上完整走通整条路径，全部成功才提交回根节点。
        /// 因此空段（<c>"a..b"</c>、首尾的点）、非对象中间层、空路径等任何失败
        /// 都不会留下部分写入，原状态保持不变。
        /// </remarks>
        bool Set(const String& path, const DynamicValue& value)
        {
            Collections::List<String> parts;
            if (!SplitPath(path, parts))
            {
                return false;
            }
            DynamicValue working = root;
            if (!SetAt(working, parts, 0, value))
            {
                return false;
            }
            root = std::move(working);
            return true;
        }

        /// <summary>读取点路径对应的值。</summary>
        /// <param name="path">点分隔路径。</param>
        /// <param name="out">输出：仅路径完整存在时写入，否则保持不变。</param>
        /// <returns>所有段都存在且中间层均为对象时返回 <c>true</c>。</returns>
        [[nodiscard]] bool TryGet(const String& path, DynamicValue& out) const
        {
            Collections::List<String> parts;
            if (!SplitPath(path, parts))
            {
                return false;
            }
            const DynamicValue* found = FindPath(parts);
            if (found == nullptr)
            {
                return false;
            }
            out = *found;
            return true;
        }

        /// <summary>判断点路径是否存在（叶子的值即使是 JSON null 也算存在）。</summary>
        /// <param name="path">点分隔路径。</param>
        /// <returns>路径可完整解析时返回 <c>true</c>。</returns>
        [[nodiscard]] bool Contains(const String& path) const
        {
            Collections::List<String> parts;
            if (!SplitPath(path, parts))
            {
                return false;
            }
            return FindPath(parts) != nullptr;
        }

        /// <summary>删除点路径对应的叶子成员；中间层对象保留，不做空对象清理。</summary>
        /// <param name="path">点分隔路径。</param>
        /// <returns>路径合法且叶子确实被删除时返回 <c>true</c>；失败时不修改任何状态。</returns>
        bool Remove(const String& path)
        {
            Collections::List<String> parts;
            if (!SplitPath(path, parts))
            {
                return false;
            }
            DynamicValue working = root;
            if (!RemoveAt(working, parts, 0))
            {
                return false;
            }
            root = std::move(working);
            return true;
        }

        /// <summary>绑定一个可选的调用器；本类只保存裸指针，不拥有其生命周期。</summary>
        /// <param name="invoker">调用器指针，<c>nullptr</c> 表示解除绑定。</param>
        /// <remarks>调用方必须保证指针在本对象使用期间有效；由 <see cref="FromJson"/> 重载数据时绑定保持不变。</remarks>
        void SetInvoker(const DynamicInvoker* invoker) noexcept
        {
            this->invoker = invoker;
        }

        /// <summary>把调用请求转发给已绑定的 <see cref="DynamicInvoker"/>。</summary>
        /// <param name="name">处理器名称。</param>
        /// <param name="args">转发给处理器的参数列表。</param>
        /// <param name="out">输出：仅成功时写入。</param>
        /// <returns>未绑定调用器或调用器未成功处理时返回 <c>false</c>。</returns>
        [[nodiscard]] bool TryCall(const String& name,
                                   const Collections::List<DynamicValue>& args,
                                   DynamicValue& out) const
        {
            return invoker != nullptr && invoker->TryInvoke(name, args, out);
        }

        /// <summary>把整棵属性树序列化为紧凑 JSON 文本。</summary>
        /// <returns>根节点对象对应的 JSON 文本。</returns>
        [[nodiscard]] String ToJson() const
        {
            return root.ToText();
        }

        /// <summary>从 JSON 文本整体替换属性树；根节点必须是 object。</summary>
        /// <param name="json">待解析的 JSON 文本。</param>
        /// <param name="out">输出：成功时写入新的属性包；失败时保持不变。</param>
        /// <param name="error">输出：失败原因；成功时为空串。</param>
        /// <returns>解析成功且根节点为对象时返回 <c>true</c>。</returns>
        /// <remarks>JsonValue 的解析失败本身不抛异常；这里仍捕获所有异常以满足本头"不向外抛异常"的约束。</remarks>
        [[nodiscard]] static bool FromJson(const String& json, DynamicPropertyBag& out, String& error)
        {
            error.Clear();
            try
            {
                DynamicValue parsed;
                if (!DynamicValue::TryParse(json, parsed, &error))
                {
                    return false;
                }
                if (!parsed.IsObject())
                {
                    error = String("JSON root must be an object");
                    return false;
                }
                out.root = std::move(parsed);
                return true;
            }
            catch (const Runtime::Exception& exception)
            {
                error = exception.Message();
                return false;
            }
            catch (const std::exception& exception)
            {
                error = String(exception.what());
                return false;
            }
            catch (...)
            {
                error = String("Unknown error while parsing JSON");
                return false;
            }
        }

    private:
        /// <summary>把路径拆成非空段；出现空段或空路径时返回 <c>false</c>。</summary>
        /// <param name="path">原始点路径。</param>
        /// <param name="parts">输出：拆分后的段列表，调用方复用时先清空。</param>
        /// <returns>路径合法时返回 <c>true</c>。</returns>
        [[nodiscard]] static bool SplitPath(const String& path, Collections::List<String>& parts)
        {
            parts.Clear();
            parts.Reserve(path.Length());
            SizeType start = 0;
            for (;;)
            {
                const SizeType dot = path.IndexOf('.', start);
                if (dot == InvalidIndex)
                {
                    if (start >= path.Length())
                    {
                        return false;   // 空路径或以点结尾（尾部空段）
                    }
                    parts.PushBack(path.SubString(start, path.Length() - start));
                    break;
                }
                if (dot == start)
                {
                    return false;       // 连续两个点形成空段
                }
                parts.PushBack(path.SubString(start, dot - start));
                start = dot + 1;
            }
            return parts.Count() != 0;
        }

        /// <summary>沿段列表只读遍历，任一段缺失或中间层非对象即返回 <c>nullptr</c>。</summary>
        /// <param name="parts">已拆分的路径段。</param>
        /// <returns>叶子节点的指针；其生命周期与当前属性包相同。</returns>
        [[nodiscard]] const DynamicValue* FindPath(const Collections::List<String>& parts) const
        {
            const DynamicValue* node = &root;
            const SizeType partsCount = parts.Count();
            for (SizeType i = 0; i < partsCount; ++i)
            {
                if (!node->IsObject())
                {
                    return nullptr;
                }
                node = node->Find(parts[i].CStr());
                if (node == nullptr)
                {
                    return nullptr;
                }
            }
            return node;
        }

        /// <summary>在节点中递归写入；遇到非对象中间层立即失败，不修改传入节点。</summary>
        /// <param name="node">当前对象节点，调用时保证为 Object。</param>
        /// <param name="parts">已拆分的路径段。</param>
        /// <param name="index">当前处理的段下标。</param>
        /// <param name="value">最终写入叶子的值。</param>
        /// <returns>写入成功返回 <c>true</c>。</returns>
        static bool SetAt(DynamicValue& node, const Collections::List<String>& parts,
                          SizeType index, const DynamicValue& value)
        {
            if (!node.IsObject())
            {
                return false;
            }
            const String& key = parts[index];
            if (index + 1 == parts.Count())
            {
                node.Set(key, value);
                return true;
            }
            DynamicValue child;
            const DynamicValue* existing = node.Find(key.CStr());
            if (existing != nullptr)
            {
                if (!existing->IsObject())
                {
                    return false;
                }
                // JsonValue 只有 const Find；先深拷贝子树，改完再整体写回父节点。
                child = *existing;
            }
            else
            {
                child = DynamicValue::MakeObject();
            }
            if (!SetAt(child, parts, index + 1, value))
            {
                return false;
            }
            node.Set(key, child);
            return true;
        }

        /// <summary>在节点中递归删除叶子；失败时不修改传入节点。</summary>
        /// <param name="node">当前对象节点，调用时保证为 Object。</param>
        /// <param name="parts">已拆分的路径段。</param>
        /// <param name="index">当前处理的段下标。</param>
        /// <returns>叶子被删除返回 <c>true</c>。</returns>
        static bool RemoveAt(DynamicValue& node, const Collections::List<String>& parts,
                             SizeType index)
        {
            if (!node.IsObject())
            {
                return false;
            }
            const String& key = parts[index];
            if (index + 1 == parts.Count())
            {
                return node.Remove(key.CStr());
            }
            const DynamicValue* existing = node.Find(key.CStr());
            if (existing == nullptr || !existing->IsObject())
            {
                return false;
            }
            DynamicValue child = *existing;
            if (!RemoveAt(child, parts, index + 1))
            {
                return false;
            }
            node.Set(key, child);
            return true;
        }

        /// <summary>根节点，始终是 JSON object；由构造函数与 <see cref="FromJson"/> 共同维护。</summary>
        Serialization::JsonValue root;
        /// <summary>可选的外部调用器弱引用；不参与所有权，也不随 JSON 重载而改变。</summary>
        const DynamicInvoker* invoker = nullptr;
    };

    // ========================================================================
    //  DynamicBinder —— 点路径字段与强类型 getter/setter 的绑定
    // ========================================================================
    /// <summary>把属性包的字段绑定到强类型委托；通过 Delegate 与编译期类型分派实现，不使用 RTTI。</summary>
    class DynamicBinder final
    {
    public:
        /// <summary>绑定到指定属性包；本类只保存引用，调用方需保证属性包活过本对象。</summary>
        /// <param name="bag">被读写的属性包。</param>
        explicit DynamicBinder(DynamicPropertyBag& bag) noexcept
            : bag(&bag)
        {
        }

        /// <summary>注册或替换一个路径的 getter/setter；同一路径重复绑定覆盖旧条目。</summary>
        /// <param name="path">属性包中的点路径。</param>
        /// <param name="getter">读取强类型值的委托。</param>
        /// <param name="setter">写入强类型值的委托。</param>
        /// <typeparam name="T">
        /// 支持 <see cref="String"/>、<c>bool</c>、整型与浮点型；
        /// 转换分别走 DynamicValueOps 的 TryGetString / TryGetBool / TryGetInt64 / TryGetDouble。
        /// </typeparam>
        /// <remarks>Pull 从属性包读出并调用 setter；Push 调用 getter 并写回属性包。</remarks>
        template <typename T>
        void Bind(const String& path, Delegate<T()> getter, Delegate<void(T)> setter)
        {
            using ValueType = std::remove_cv_t<T>;
            static_assert(Supported<ValueType>, "DynamicBinder: unsupported binding type");

            Binding binding;
            binding.FromValue = [setter = std::move(setter)](const DynamicValue& value) -> bool
            {
                ValueType converted{};
                if (!ConvertFrom(value, converted))
                {
                    return false;
                }
                setter(converted);
                return true;
            };
            binding.ToValue = [getter = std::move(getter)]() -> DynamicValue
            {
                return ConvertTo(getter());
            };
            bindings.SetItem(path, std::move(binding));
        }

        /// <summary>从属性包读取字段、转换类型并调用 setter。</summary>
        /// <param name="path">已绑定的点路径。</param>
        /// <returns>字段存在、类型转换成功且 setter 正常返回时为 <c>true</c>；否则为 <c>false</c> 且属性包不变。</returns>
        /// <remarks>未绑定、路径不存在、类型不符或委托抛异常均返回 <c>false</c>；异常被吞掉以满足不抛异常约束。</remarks>
        bool Pull(const String& path)
        {
            const Binding* binding = bindings.TryGetValue(path);
            if (bag == nullptr || binding == nullptr || binding->FromValue.IsEmpty())
            {
                return false;
            }
            DynamicValue value;
            if (!bag->TryGet(path, value))
            {
                return false;
            }
            try
            {
                return binding->FromValue(value);
            }
            catch (...)
            {
                return false;
            }
        }

        /// <summary>调用 getter、把强类型值转换为 DynamicValue 并写回属性包。</summary>
        /// <param name="path">已绑定的点路径。</param>
        /// <returns>getter 正常返回且点路径可写入时为 <c>true</c>；否则为 <c>false</c>。</returns>
        /// <remarks>getter 抛异常或路径非法时返回 <c>false</c>，不向外抛异常。</remarks>
        bool Push(const String& path)
        {
            const Binding* binding = bindings.TryGetValue(path);
            if (bag == nullptr || binding == nullptr || binding->ToValue.IsEmpty())
            {
                return false;
            }
            try
            {
                return bag->Set(path, binding->ToValue());
            }
            catch (...)
            {
                return false;
            }
        }

        /// <summary>返回当前已注册的绑定数量。</summary>
        /// <returns>绑定条目数；无绑定时返回 0。</returns>
        [[nodiscard]] SizeType BoundCount() const noexcept
        {
            return bindings.Count();
        }

    private:
        /// <summary>类型擦除后的绑定条目：两个委托分别承担"值到 setter"和"getter 到值"。</summary>
        struct Binding
        {
            /// <summary>从 DynamicValue 转换并写入 setter；返回转换是否成功。</summary>
            Delegate<bool(const DynamicValue&)> FromValue;
            /// <summary>调用 getter 并生成对应的 DynamicValue。</summary>
            Delegate<DynamicValue()> ToValue;
        };

        /// <summary>编译期判定绑定类型是否受支持。</summary>
        /// <typeparam name="U">去掉 cv 限定后的绑定类型。</typeparam>
        template <typename U>
        static constexpr bool Supported =
            std::is_same_v<U, String> || std::is_same_v<U, bool> ||
            std::is_integral_v<U> || std::is_floating_point_v<U>;

        /// <summary>把 DynamicValue 按绑定类型适配到强类型输出。</summary>
        /// <param name="value">来源值。</param>
        /// <param name="out">输出：成功时写入转换结果。</param>
        /// <returns>类型匹配时返回 <c>true</c>，否则返回 <c>false</c> 且不修改 <c>out</c>。</returns>
        template <typename U>
        static bool ConvertFrom(const DynamicValue& value, U& out)
        {
            if constexpr (std::is_same_v<U, String>)
            {
                return DynamicValueOps::TryGetString(value, out);
            }
            else if constexpr (std::is_same_v<U, bool>)
            {
                return DynamicValueOps::TryGetBool(value, out);
            }
            else if constexpr (std::is_integral_v<U>)
            {
                Int64 integer = 0;
                if (!DynamicValueOps::TryGetInt64(value, integer))
                {
                    return false;
                }
                out = static_cast<U>(integer);
                return true;
            }
            else
            {
                double number = 0.0;
                if (!DynamicValueOps::TryGetDouble(value, number))
                {
                    return false;
                }
                out = static_cast<U>(number);
                return true;
            }
        }

        /// <summary>把强类型值适配为 DynamicValue。</summary>
        /// <param name="value">getter 的返回值。</param>
        /// <returns>对应的 JSON 值；整型按位模式保存，浮点保留原始精度。</returns>
        template <typename U>
        static DynamicValue ConvertTo(U value)
        {
            if constexpr (std::is_same_v<U, String>)
            {
                return DynamicValue(value);
            }
            else if constexpr (std::is_same_v<U, bool>)
            {
                return DynamicValue(value);
            }
            else if constexpr (std::is_integral_v<U>)
            {
                if constexpr (std::is_same_v<U, UInt64>)
                {
                    return DynamicValue(value);   // 保留完整 64 位无符号精度
                }
                else
                {
                    return DynamicValue(static_cast<Int64>(value));
                }
            }
            else
            {
                return DynamicValue(static_cast<double>(value));
            }
        }

        /// <summary>被绑定的属性包弱引用（裸指针、不拥有）。</summary>
        DynamicPropertyBag* bag;
        /// <summary>路径到类型擦除绑定的映射。</summary>
        Collections::Dictionary<String, Binding> bindings;
    };
}  // namespace ASL::Dynamic
