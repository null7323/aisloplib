#pragma once

// ============================================================================
//  Bridge/Core/BridgeRegistry.h
//  语言无关函数注册表与异常屏障
//
//  职责
//  --------------------------------------------------------------------------
//  * 以稳定名字登记可供外部语言调用的 C++ 函数，统一收窄到 BridgeValue 签名；
//  * 参数个数、参数类型与资源上限在入口处校验，失败返回 BridgeError 而非异常；
//  * 提供 JSON 文本入口（InvokeJson），便于 Python ctypes / .NET P/Invoke /
//    Node N-API / Lua 等通过 C ABI 以单一签名调用；
//  * 所有 C++ 异常在异常屏障内转换为 BridgeStatus::RuntimeError。
//
//  注意：本注册表不接入 ASL::Scripting 虚拟机；它是外部语言直接调用 ASL
//  能力的低层桥接入口，与脚本引擎完全独立。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"
#include "BridgeError.h"
#include "BridgeValue.h"

#include <exception>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Bridge
{
    /// <summary>函数签名：参数为连续的 BridgeValue 数组，返回 BridgeValue。</summary>
    using BridgeFunction = std::function<BridgeValue(const BridgeValue*, SizeType)>;

    /// <summary>一个已注册函数的元信息，供绑定生成器生成强类型存根。</summary>
    struct BridgeFunctionDescriptor final
    {
        /// <summary>构造空描述符。</summary>
        BridgeFunctionDescriptor() = default;

        /// <summary>构造完整描述符。</summary>
        /// <param name="functionName">函数名。</param>
        /// <param name="minArgs">最少参数个数。</param>
        /// <param name="maxArgs">最多参数个数（0 表示不限制）。</param>
        /// <param name="returnKind">返回值的中立类型。</param>
        /// <param name="summary">一句话说明。</param>
        BridgeFunctionDescriptor(String functionName, SizeType minArgs, SizeType maxArgs,
                                 BridgeValueKind returnKind, String summary)
            : name(std::move(functionName)), minArity(minArgs), maxArity(maxArgs),
              returnType(returnKind), description(std::move(summary))
        {}

        /// <summary>函数名。</summary>
        String name;
        /// <summary>最少参数个数。</summary>
        SizeType minArity = 0;
        /// <summary>最多参数个数（0 表示可变长）。</summary>
        SizeType maxArity = 0;
        /// <summary>返回类型标签。</summary>
        BridgeValueKind returnType = BridgeValueKind::Null;
        /// <summary>参数类型标签列表（可用于生成强类型绑定）。</summary>
        std::vector<BridgeValueKind> parameterTypes;
        /// <summary>函数用途说明。</summary>
        String description;
    };

    /// <summary>单次调用的作用域守卫：限制嵌套深度与累计调用次数。</summary>
    class BridgeCallContext final
    {
    public:
        /// <summary>构造调用上下文。</summary>
        /// <param name="limits">资源上限。</param>
        explicit BridgeCallContext(BridgeLimits limits) noexcept : limits_(limits) {}

        /// <summary>进入一层调用；超过 MaxCallDepth 或总次数上限返回 false。</summary>
        /// <param name="error">输出错误信息。</param>
        /// <returns>允许进入返回 true。</returns>
        [[nodiscard]] bool Enter(BridgeError& error)
        {
            if (depth_ >= limits_.MaxCallDepth || calls_ >= 1000000u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("bridge call depth or call count limit exceeded"),
                                    String("BridgeCallContext"));
                return false;
            }
            ++depth_;
            ++calls_;
            return true;
        }

        /// <summary>离开一层调用。</summary>
        void Leave() noexcept
        {
            if (depth_ > 0) { --depth_; }
        }

        /// <summary>取得当前嵌套深度。</summary>
        /// <returns>深度值。</returns>
        [[nodiscard]] SizeType Depth() const noexcept { return depth_; }

        /// <summary>取得累计调用次数。</summary>
        /// <returns>调用次数。</returns>
        [[nodiscard]] SizeType Calls() const noexcept { return calls_; }

        /// <summary>取得资源上限。</summary>
        /// <returns>上限配置。</returns>
        [[nodiscard]] const BridgeLimits& Limits() const noexcept { return limits_; }

    private:
        /// <summary>资源上限副本。</summary>
        BridgeLimits limits_;
        /// <summary>当前嵌套深度。</summary>
        SizeType depth_ = 0;
        /// <summary>累计调用次数。</summary>
        SizeType calls_ = 0;
    };

    /// <summary>跨语言函数注册表：名称 → 函数 + 元信息 + 异常屏障。</summary>
    class BridgeRegistry final
    {
    public:
        /// <summary>描述符视图别名。</summary>
        using EntryView = const BridgeFunctionDescriptor*;

        /// <summary>注册一个函数。</summary>
        /// <param name="descriptor">函数元信息（含名称与参数约束）。</param>
        /// <param name="function">可调用对象。</param>
        /// <param name="error">输出错误信息（同名冲突时填写）。</param>
        /// <returns>注册成功返回 true。</returns>
        bool Register(const BridgeFunctionDescriptor& descriptor, BridgeFunction function,
                      BridgeError& error)
        {
            if (descriptor.name.IsEmpty() || !function)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("function name is empty or callback is null"),
                                    String("BridgeRegistry"));
                return false;
            }
            const UInt64 hash = HashName(descriptor.name);
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (nameHashes_[i] == hash && entries_[i].descriptor.name == descriptor.name)
                {
                    error = BridgeError(BridgeStatus::AlreadyExists,
                                        String("function already registered: ") + descriptor.name,
                                        String("BridgeRegistry"));
                    return false;
                }
            }
            Entry entry;
            entry.descriptor = descriptor;
            entry.function = std::move(function);
            nameHashes_.push_back(hash);
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>注销函数。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>注销成功返回 true；不存在返回 false。</returns>
        bool Unregister(const String& name)
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (nameHashes_[i] == HashName(name) && entries_[i].descriptor.name == name)
                {
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    nameHashes_.erase(nameHashes_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>判断是否已注册指定函数。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(const String& name) const noexcept
        {
            return FindEntry(name) != nullptr;
        }

        /// <summary>取得已注册函数数量。</summary>
        /// <returns>函数个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>取得函数描述符。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>描述符指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const BridgeFunctionDescriptor* Describe(const String& name) const noexcept
        {
            const Entry* entry = FindEntry(name);
            return entry != nullptr ? &entry->descriptor : nullptr;
        }

        /// <summary>取得全部函数描述符。</summary>
        /// <returns>描述符列表常量引用。</returns>
        [[nodiscard]] const std::vector<EntryView> Descriptors() const
        {
            std::vector<EntryView> views;
            views.reserve(entries_.size());
            for (const Entry& entry : entries_) { views.push_back(&entry.descriptor); }
            return views;
        }

        /// <summary>通过 BridgeValue 参数调用函数（含异常屏障与限额校验）。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="args">参数数组指针（可为 null，此时 count 必须为 0）。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="error">输出错误信息。</param>
        /// <param name="limits">资源上限（默认构造使用 BridgeLimits）。</param>
        /// <returns>函数返回值；失败时返回 Null。</returns>
        [[nodiscard]] BridgeValue Call(const String& name, const BridgeValue* args, SizeType count,
                                       BridgeError& error,
                                       const BridgeLimits& limits = BridgeLimits()) const
        {
            error.Clear();
            if ((args == nullptr && count != 0) || count > limits.MaxEntries)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("invalid argument buffer or argument count"),
                                    String("BridgeRegistry"));
                return BridgeValue::Null();
            }
            const Entry* entry = FindEntry(name);
            if (entry == nullptr)
            {
                error = BridgeError(BridgeStatus::NotFound,
                                    String("function not registered: ") + name,
                                    String("BridgeRegistry"));
                return BridgeValue::Null();
            }
            const BridgeFunctionDescriptor& desc = entry->descriptor;
            if (count < desc.minArity || (desc.maxArity != 0 && count > desc.maxArity))
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("arity mismatch for function: ") + name,
                                    String("BridgeRegistry"));
                return BridgeValue::Null();
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (!args[i].Validate(limits, error)) { return BridgeValue::Null(); }
            }
            BridgeCallContext context(limits);
            if (!context.Enter(error)) { return BridgeValue::Null(); }
            try
            {
                BridgeValue result = entry->function(args, count);
                context.Leave();
                if (!result.Validate(limits, error)) { return BridgeValue::Null(); }
                return result;
            }
            catch (const std::exception& ex)
            {
                context.Leave();
                error = BridgeError(BridgeStatus::RuntimeError,
                                    String(ex.what()), String("BridgeRegistry"));
            }
            catch (...)
            {
                context.Leave();
                error = BridgeError(BridgeStatus::RuntimeError,
                                    String("unknown C++ exception across bridge"),
                                    String("BridgeRegistry"));
            }
            return BridgeValue::Null();
        }

        /// <summary>以 JSON 数组文本调用指定函数并返回 JSON 文本。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="argsJson">JSON 数组文本，如 "[1,2]"。</param>
        /// <param name="error">输出错误信息。</param>
        /// <returns>函数返回值的 JSON 文本；失败时返回空串。</returns>
        [[nodiscard]] String InvokeJson(const String& name, const String& argsJson,
                                        BridgeError& error) const
        {
            Serialization::JsonValue parsed;
            String parseError;
            if (!Serialization::JsonValue::TryParse(argsJson, parsed, &parseError, false))
            {
                error = BridgeError(BridgeStatus::InvalidArgument, parseError,
                                    String("BridgeRegistry"));
                return String();
            }
            if (!parsed.IsArray())
            {
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("arguments must be a JSON array"),
                                    String("BridgeRegistry"));
                return String();
            }
            std::vector<BridgeValue> args;
            args.reserve(parsed.Items().size());
            for (const Serialization::JsonValue& item : parsed.Items())
            {
                args.push_back(BridgeValue::FromJson(item));
            }
            const BridgeValue result = Call(name, args.data(), args.size(), error);
            return error.IsOk() ? result.ToJsonText() : String();
        }

        /// <summary>清空注册表。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            nameHashes_.clear();
        }

    private:
        /// <summary>内部注册表项。</summary>
        struct Entry final
        {
            /// <summary>函数元信息。</summary>
            BridgeFunctionDescriptor descriptor;
            /// <summary>函数实现。</summary>
            BridgeFunction function;
        };

        /// <summary>计算函数名的 64 位 FNV-1a 哈希（查找快速筛选）。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 HashName(const String& name) noexcept
        {
            UInt64 hash = 14695981039346656037ULL;
            const SizeType length = name.Length();
            const char* data = name.Data();
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= static_cast<unsigned char>(data[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>按名字查找内部项。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>项指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const Entry* FindEntry(const String& name) const noexcept
        {
            const UInt64 hash = HashName(name);
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (nameHashes_[i] == hash && entries_[i].descriptor.name == name)
                {
                    return &entries_[i];
                }
            }
            return nullptr;
        }

        /// <summary>注册项列表（保持插入顺序）。</summary>
        std::vector<Entry> entries_;
        /// <summary>与 entries_ 平行的函数名哈希索引。</summary>
        std::vector<UInt64> nameHashes_;
    };
}
