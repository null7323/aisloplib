#pragma once

// ============================================================================
//  Bridge/Node/NodeBridge.h
//  Node.js N-API（Node-API）动态桥接
//
//  桥接方式
//  --------------------------------------------------------------------------
//  * 动态解析 node.exe / node.dll 导出的稳定 N-API 符号（napi_*）；
//  * NodeNapiApi 把 napi_value ↔ BridgeValue 双向编组，支持 null/bool/int64/
//    double/string/array/object；
//  * NodeAddonBridge 提供标准 N-API 插件入口向导出的 C ABI 函数注册
//    bridge_call(name, argsJson) 与 bridge_list()，JS 侧可直接调用注册表中的
//    ASL 函数；
//  * 全程不依赖 ASL::Scripting 主库虚拟机。
// ============================================================================

#include "../Core/BridgeDynamicLibrary.h"
#include "../Core/BridgeError.h"
#include "../Core/BridgeRegistry.h"
#include "../Core/BridgeValue.h"

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <utility>

namespace ASL::Bridge::Node
{
    /// <summary>N-API 不透明环境指针。</summary>
    struct napi_env_tag;
    /// <summary>N-API 环境句柄。</summary>
    using NapiEnv = napi_env_tag*;
    /// <summary>N-API 值句柄（不透明指针）。</summary>
    using NapiValue = void*;
    /// <summary>N-API 状态码（与 node_api.h 一致）。</summary>
    enum NapiStatus : Int32
    {
        /// <summary>成功。</summary>
        NapiOk = 0,
        /// <summary>类型不匹配。</summary>
        NapiInvalidType = 6,
        /// <summary>JavaScript 抛出异常。</summary>
        NapiPendingException = 10,
        /// <summary>端点已销毁。</summary>
        NapiInvalidEnv = 9
    };

    /// <summary>N-API 模块注册结构（与 napi_module 布局一致）。</summary>
    struct NapiModule final
    {
        /// <summary>ABI 版本，固定 1。</summary>
        int version = 1;
        /// <summary>保留字段。</summary>
        int flags = 0;
        /// <summary>模块初始化函数。</summary>
        NapiValue (*init)(NapiEnv, NapiValue) = nullptr;
        /// <summary>模块文件名。</summary>
        const char* filename = nullptr;
        /// <summary>模块导出对象句柄地址。</summary>
        void* moduleHandle = nullptr;
    };

    /// <summary>按名称动态解析的 N-API 函数表。</summary>
    struct NodeNapiApi final
    {
        /// <summary>清空全部函数指针。</summary>
        void Clear() noexcept { std::memset(this, 0, sizeof(*this)); }

        /// <summary>从已加载的 Node 动态库解析 N-API 符号。</summary>
        /// <param name="library">已加载库。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        bool Resolve(const BridgeDynamicLibrary& library, BridgeError& error)
        {
            Clear();
            auto load = [&](const char* name, void*& target) -> bool
            {
                target = library.ResolveRaw(name, error);
                return target != nullptr;
            };
            bool ok = true;
            ok &= load("napi_get_version", reinterpret_cast<void*&>(getVersion));
            ok &= load("napi_get_null", reinterpret_cast<void*&>(getNull));
            ok &= load("napi_get_boolean", reinterpret_cast<void*&>(getBoolean));
            ok &= load("napi_create_int64", reinterpret_cast<void*&>(createInt64));
            ok &= load("napi_create_double", reinterpret_cast<void*&>(createDouble));
            ok &= load("napi_create_string_utf8", reinterpret_cast<void*&>(createStringUtf8));
            ok &= load("napi_get_value_int64", reinterpret_cast<void*&>(getValueInt64));
            ok &= load("napi_get_value_double", reinterpret_cast<void*&>(getValueDouble));
            ok &= load("napi_get_value_bool", reinterpret_cast<void*&>(getValueBool));
            ok &= load("napi_get_value_string_utf8", reinterpret_cast<void*&>(getValueStringUtf8));
            ok &= load("napi_create_array", reinterpret_cast<void*&>(createArray));
            ok &= load("napi_get_array_length", reinterpret_cast<void*&>(getArrayLength));
            ok &= load("napi_get_element", reinterpret_cast<void*&>(getElement));
            ok &= load("napi_set_element", reinterpret_cast<void*&>(setElement));
            ok &= load("napi_create_object", reinterpret_cast<void*&>(createObject));
            ok &= load("napi_set_named_property", reinterpret_cast<void*&>(setNamedProperty));
            ok &= load("napi_get_named_property", reinterpret_cast<void*&>(getNamedProperty));
            ok &= load("napi_get_property_names", reinterpret_cast<void*&>(getPropertyNames));
            ok &= load("napi_is_exception_pending", reinterpret_cast<void*&>(isExceptionPending));
            ok &= load("napi_get_and_clear_last_exception", reinterpret_cast<void*&>(getAndClearLastException));
            ok &= load("napi_throw_error", reinterpret_cast<void*&>(throwError));
            ok &= load("napi_get_cb_info", reinterpret_cast<void*&>(getCbInfo));
            ok &= load("napi_create_function", reinterpret_cast<void*&>(createFunction));
            ok &= load("napi_module_register", reinterpret_cast<void*&>(moduleRegister));
            if (!ok) { Clear(); return false; }
            return true;
        }

        /// <summary>API 是否就绪。</summary>
        /// <returns>getVersion 非空返回 true。</returns>
        [[nodiscard]] bool Ready() const noexcept { return getVersion != nullptr; }

        /// <summary>查询 N-API 版本。</summary>
        Int32 (*getVersion)(NapiEnv, Int32*) = nullptr;
        /// <summary>取 null。</summary>
        Int32 (*getNull)(NapiEnv, NapiValue*) = nullptr;
        /// <summary>取布尔。</summary>
        Int32 (*getBoolean)(NapiEnv, bool, NapiValue*) = nullptr;
        /// <summary>创建整数。</summary>
        Int32 (*createInt64)(NapiEnv, Int64, NapiValue*) = nullptr;
        /// <summary>创建浮点。</summary>
        Int32 (*createDouble)(NapiEnv, double, NapiValue*) = nullptr;
        /// <summary>创建 UTF-8 字符串。</summary>
        Int32 (*createStringUtf8)(NapiEnv, const char*, std::size_t, NapiValue*) = nullptr;
        /// <summary>读取整数。</summary>
        Int32 (*getValueInt64)(NapiEnv, NapiValue, Int64*) = nullptr;
        /// <summary>读取浮点。</summary>
        Int32 (*getValueDouble)(NapiEnv, NapiValue, double*) = nullptr;
        /// <summary>读取布尔。</summary>
        Int32 (*getValueBool)(NapiEnv, NapiValue, bool*) = nullptr;
        /// <summary>读取 UTF-8 字符串。</summary>
        Int32 (*getValueStringUtf8)(NapiEnv, NapiValue, char*, std::size_t, std::size_t*) = nullptr;
        /// <summary>创建数组。</summary>
        Int32 (*createArray)(NapiEnv, NapiValue*) = nullptr;
        /// <summary>取数组长度。</summary>
        Int32 (*getArrayLength)(NapiEnv, NapiValue, UInt32*) = nullptr;
        /// <summary>读取数组元素。</summary>
        Int32 (*getElement)(NapiEnv, NapiValue, UInt32, NapiValue*) = nullptr;
        /// <summary>写入数组元素。</summary>
        Int32 (*setElement)(NapiEnv, NapiValue, UInt32, NapiValue) = nullptr;
        /// <summary>创建对象。</summary>
        Int32 (*createObject)(NapiEnv, NapiValue*) = nullptr;
        /// <summary>设置对象属性。</summary>
        Int32 (*setNamedProperty)(NapiEnv, NapiValue, const char*, NapiValue) = nullptr;
        /// <summary>读取对象属性。</summary>
        Int32 (*getNamedProperty)(NapiEnv, NapiValue, const char*, NapiValue*) = nullptr;
        /// <summary>取得属性名数组。</summary>
        Int32 (*getPropertyNames)(NapiEnv, NapiValue, NapiValue*) = nullptr;
        /// <summary>查询是否存在待处理异常。</summary>
        Int32 (*isExceptionPending)(NapiEnv, bool*) = nullptr;
        /// <summary>取出并清空异常。</summary>
        Int32 (*getAndClearLastException)(NapiEnv, NapiValue*) = nullptr;
        /// <summary>抛出 Error。</summary>
        Int32 (*throwError)(NapiEnv, const char*, const char*) = nullptr;
        /// <summary>读取回调参数。</summary>
        Int32 (*getCbInfo)(NapiEnv, NapiValue, std::size_t*, NapiValue*, void**, std::size_t*) = nullptr;
        /// <summary>创建 JS 函数。</summary>
        Int32 (*createFunction)(NapiEnv, const char*, std::size_t,
                                NapiValue (*)(NapiEnv, NapiValue), void*, NapiValue*) = nullptr;
        /// <summary>注册插件模块。</summary>
        void (*moduleRegister)(NapiModule*) = nullptr;
    };

    /// <summary>N-API 值 ↔ BridgeValue 编组器。</summary>
    class NodeValueMarshaller final
    {
    public:
        /// <summary>构造编组器。</summary>
        /// <param name="api">N-API 函数表。</param>
        /// <param name="env">N-API 环境。</param>
        NodeValueMarshaller(const NodeNapiApi& api, NapiEnv env) noexcept
            : api_(&api), env_(env) {}

        /// <summary>把 N-API 值转为 BridgeValue。</summary>
        /// <param name="value">JS 值。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool ToBridge(NapiValue value, BridgeValue& output,
                                    BridgeError& error) const
        {
            return ToBridgeImpl(value, output, error, 0);
        }

        /// <summary>把 BridgeValue 转为 N-API 值。</summary>
        /// <param name="value">源中立值。</param>
        /// <param name="output">输出 JS 值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool FromBridge(const BridgeValue& value, NapiValue& output,
                                      BridgeError& error) const
        {
            return FromBridgeImpl(value, output, error, 0);
        }

        /// <summary>判定两个 N-API 值是否严格相等（用于键类型判断）。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] bool SameValue(NapiValue left, NapiValue right) const noexcept
        {
            return left == right;
        }

    private:
        /// <summary>递归转换 JS 值。</summary>
        /// <param name="value">JS 值。</param>
        /// <param name="output">输出。</param>
        /// <param name="error">错误输出。</param>
        /// <param name="depth">递归深度。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool ToBridgeImpl(NapiValue value, BridgeValue& output,
                                        BridgeError& error, SizeType depth) const
        {
            if (depth > 32) { return Fail(error, "N-API nesting limit exceeded"); }
            if (value == nullptr) { output = BridgeValue::Null(); return true; }
            Int64 intValue = 0;
            if (api_->getValueInt64(env_, value, &intValue) == NapiOk)
            {
                output = BridgeValue::Integer(intValue);
                return true;
            }
            ClearPending();
            double doubleValue = 0.0;
            if (api_->getValueDouble(env_, value, &doubleValue) == NapiOk)
            {
                output = BridgeValue::Float(doubleValue);
                return true;
            }
            ClearPending();
            bool boolValue = false;
            if (api_->getValueBool(env_, value, &boolValue) == NapiOk)
            {
                output = BridgeValue::Boolean(boolValue);
                return true;
            }
            ClearPending();
            std::size_t length = 0;
            if (api_->getValueStringUtf8(env_, value, nullptr, 0, &length) == NapiOk)
            {
                String text;
                text.Resize(static_cast<SizeType>(length));
                if (length != 0)
                {
                    std::size_t written = 0;
                    if (api_->getValueStringUtf8(env_, value, text.MutableData(), length + 1u,
                                                 &written) != NapiOk)
                    {
                        ClearPending();
                        return Fail(error, "N-API string read failed");
                    }
                    text.Resize(static_cast<SizeType>(written));
                }
                output = BridgeValue::Text(std::move(text));
                return true;
            }
            ClearPending();
            UInt32 arrayLength = 0;
            if (api_->getArrayLength(env_, value, &arrayLength) == NapiOk)
            {
                BridgeValue::ArrayStorage items;
                items.reserve(arrayLength);
                for (UInt32 i = 0; i < arrayLength; ++i)
                {
                    NapiValue element = nullptr;
                    if (api_->getElement(env_, value, i, &element) != NapiOk)
                    {
                        ClearPending();
                        return Fail(error, "N-API array element read failed");
                    }
                    BridgeValue mapped;
                    if (!ToBridgeImpl(element, mapped, error, depth + 1)) { return false; }
                    items.push_back(std::move(mapped));
                }
                output = BridgeValue(std::move(items));
                return true;
            }
            ClearPending();
            NapiValue keys = nullptr;
            if (api_->getPropertyNames(env_, value, &keys) == NapiOk)
            {
                UInt32 keyCount = 0;
                if (api_->getArrayLength(env_, keys, &keyCount) == NapiOk)
                {
                    BridgeValue object = BridgeValue::Object();
                    for (UInt32 i = 0; i < keyCount; ++i)
                    {
                        NapiValue key = nullptr;
                        NapiValue item = nullptr;
                        if (api_->getElement(env_, keys, i, &key) != NapiOk) { continue; }
                        std::size_t keyLength = 0;
                        if (api_->getValueStringUtf8(env_, key, nullptr, 0, &keyLength) != NapiOk)
                        {
                            ClearPending();
                            continue;
                        }
                        String keyName;
                        keyName.Resize(static_cast<SizeType>(keyLength));
                        std::size_t written = 0;
                        if (api_->getValueStringUtf8(env_, key, keyName.MutableData(), keyLength + 1u,
                                                     &written) != NapiOk)
                        {
                            ClearPending();
                            continue;
                        }
                        keyName.Resize(static_cast<SizeType>(written));
                        if (api_->getNamedProperty(env_, value, keyName.CStr(), &item) != NapiOk)
                        {
                            ClearPending();
                            continue;
                        }
                        BridgeValue mapped;
                        if (!ToBridgeImpl(item, mapped, error, depth + 1)) { return false; }
                        object.Set(std::move(keyName), std::move(mapped));
                    }
                    if (object.IsObject()) { output = std::move(object); return true; }
                }
            }
            ClearPending();
            output = BridgeValue::Null();
            return true;
        }

        /// <summary>递归转换中立值。</summary>
        /// <param name="value">源中立值。</param>
        /// <param name="output">输出 JS 值。</param>
        /// <param name="error">错误输出。</param>
        /// <param name="depth">递归深度。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool FromBridgeImpl(const BridgeValue& value, NapiValue& output,
                                          BridgeError& error, SizeType depth) const
        {
            if (depth > 32) { return Fail(error, "bridge value nesting limit exceeded"); }
            output = nullptr;
            Int32 status = NapiOk;
            switch (value.Kind())
            {
            case BridgeValueKind::Null:
                status = api_->getNull(env_, &output); break;
            case BridgeValueKind::Boolean:
                status = api_->getBoolean(env_, value.AsBoolean(), &output); break;
            case BridgeValueKind::Integer:
            case BridgeValueKind::Handle:
                status = api_->createInt64(env_, static_cast<Int64>(
                    value.IsHandle() ? static_cast<UInt64>(value.AsHandle()) : value.AsInteger()),
                    &output);
                break;
            case BridgeValueKind::Float:
                status = api_->createDouble(env_, value.AsFloat(), &output); break;
            case BridgeValueKind::String:
                status = api_->createStringUtf8(env_, value.AsString().Data(),
                                                value.AsString().Length(), &output);
                break;
            case BridgeValueKind::Bytes:
                status = api_->createStringUtf8(env_,
                    reinterpret_cast<const char*>(value.AsBytes().data()),
                    value.AsBytes().size(), &output);
                break;
            case BridgeValueKind::Array:
            {
                status = api_->createArray(env_, &output);
                if (status != NapiOk) { break; }
                const auto& items = value.AsArray();
                for (SizeType i = 0; i < items.size(); ++i)
                {
                    NapiValue element = nullptr;
                    if (!FromBridgeImpl(items[i], element, error, depth + 1)) { return false; }
                    status = api_->setElement(env_, output, static_cast<UInt32>(i), element);
                    if (status != NapiOk) { break; }
                }
                break;
            }
            case BridgeValueKind::Object:
            {
                status = api_->createObject(env_, &output);
                if (status != NapiOk) { break; }
                for (const auto& member : value.AsObject())
                {
                    NapiValue element = nullptr;
                    if (!FromBridgeImpl(member.Second, element, error, depth + 1)) { return false; }
                    status = api_->setNamedProperty(env_, output, member.First.CStr(), element);
                    if (status != NapiOk) { break; }
                }
                break;
            }
            default: break;
            }
            if (status != NapiOk) { return Fail(error, "N-API value creation failed"); }
            return true;
        }

        /// <summary>清空 Node 待处理异常。</summary>
        void ClearPending() const noexcept
        {
            bool pending = false;
            if (api_->isExceptionPending(env_, &pending) == NapiOk && pending)
            {
                NapiValue ignored = nullptr;
                api_->getAndClearLastException(env_, &ignored);
            }
        }

        /// <summary>构造错误并返回 false。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">描述。</param>
        /// <returns>恒为 false。</returns>
        static bool Fail(BridgeError& error, const char* message)
        {
            error = BridgeError(BridgeStatus::RuntimeError, String(message), String("Node"));
            return false;
        }

        /// <summary>N-API 表指针。</summary>
        const NodeNapiApi* api_;
        /// <summary>N-API 环境。</summary>
        NapiEnv env_;
    };

    /// <summary>N-API 插件桥：把 BridgeRegistry 导出为 JS 函数 bridge_call/bridge_list。</summary>
    class NodeAddonBridge final
    {
    public:
        /// <summary>设置要导出的注册表。</summary>
        /// <param name="registry">注册表引用（须比插件活得久）。</param>
        void Bind(BridgeRegistry& registry) noexcept { registry_ = &registry; }

        /// <summary>取得绑定的注册表。</summary>
        /// <returns>注册表指针。</returns>
        [[nodiscard]] BridgeRegistry* Registry() const noexcept { return registry_; }

        /// <summary>生成 N-API 插件初始化函数，供 napi_module_register 使用。</summary>
        /// <param name="api">已解析的 N-API 函数表。</param>
        /// <param name="exports">输出模块导出对象。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool CreateExports(const NodeNapiApi& api, NapiEnv env,
                                         NapiValue& exports, BridgeError& error)
        {
            if (!api.Ready() || registry_ == nullptr)
            {
                error = BridgeError(BridgeStatus::Unsupported,
                                    String("N-API is unavailable or registry is unbound"),
                                    String("Node"));
                return false;
            }
            api_ = api;
            Current() = this;
            NapiValue callFn = nullptr;
            NapiValue listFn = nullptr;
            if (api.createFunction(env, "bridge_call", 11, &NodeAddonBridge::CallTrampoline,
                                   this, &callFn) != NapiOk ||
                api.createFunction(env, "bridge_list", 11, &NodeAddonBridge::ListTrampoline,
                                   this, &listFn) != NapiOk)
            {
                error = BridgeError(BridgeStatus::RuntimeError,
                                    String("failed to create N-API functions"), String("Node"));
                return false;
            }
            if (api.setNamedProperty(env, exports, "bridge_call", callFn) != NapiOk ||
                api.setNamedProperty(env, exports, "bridge_list", listFn) != NapiOk)
            {
                error = BridgeError(BridgeStatus::RuntimeError,
                                    String("failed to attach N-API exports"), String("Node"));
                return false;
            }
            return true;
        }

    private:
        /// <summary>N-API 回调：bridge_call(name, argsJson)。</summary>
        /// <param name="env">N-API 环境。</param>
        /// <param name="info">回调信息。</param>
        /// <returns>JSON 结果字符串。</returns>
        static NapiValue CallTrampoline(NapiEnv env, NapiValue info)
        {
            auto* bridge = reinterpret_cast<NodeAddonBridge*>(NodeAddonBridge::Current());
            if (bridge == nullptr || bridge->registry_ == nullptr) { return nullptr; }
            NodeNapiApi& api = bridge->api_;
            const NodeValueMarshaller marshaller(api, env);
            std::size_t argc = 0;
            NapiValue argv[2] = {nullptr, nullptr};
            if (api.getCbInfo(env, info, &argc, argv, nullptr, nullptr) != NapiOk || argc < 2)
            {
                api.throwError(env, "InvalidArgument", "bridge_call expects (name, argsJson)");
                return nullptr;
            }
            BridgeValue nameValue;
            BridgeValue argsValue;
            BridgeError error;
            if (!marshaller.ToBridge(argv[0], nameValue, error) ||
                !marshaller.ToBridge(argv[1], argsValue, error))
            {
                api.throwError(env, "TypeMismatch", "bridge_call expects string arguments");
                return nullptr;
            }
            const String result = bridge->registry_->InvokeJson(
                nameValue.AsString(), argsValue.AsString(), error);
            if (!error.IsOk())
            {
                api.throwError(env, "RuntimeError", error.Format().CStr());
                return nullptr;
            }
            NapiValue output = nullptr;
            marshaller.FromBridge(BridgeValue::Text(result), output, error);
            return output;
        }

        /// <summary>N-API 回调：bridge_list()。</summary>
        /// <param name="env">N-API 环境。</param>
        /// <param name="info">回调信息。</param>
        /// <returns>JSON 数组文本。</returns>
        static NapiValue ListTrampoline(NapiEnv env, NapiValue info)
        {
            (void)info;
            auto* bridge = reinterpret_cast<NodeAddonBridge*>(NodeAddonBridge::Current());
            if (bridge == nullptr || bridge->registry_ == nullptr) { return nullptr; }
            Serialization::JsonValue array = Serialization::JsonValue::MakeArray();
            for (const auto descriptor : bridge->registry_->Descriptors())
            {
                array.Add(Serialization::JsonValue(descriptor->name));
            }
            NodeNapiApi& api = bridge->api_;
            const NodeValueMarshaller marshaller(api, env);
            BridgeError error;
            NapiValue output = nullptr;
            marshaller.FromBridge(BridgeValue::Text(array.ToText(false)), output, error);
            return output;
        }

        /// <summary>当前插件桥实例（由 CreateExports 设置）。</summary>
        /// <returns>实例指针引用。</returns>
        static NodeAddonBridge*& Current()
        {
            static thread_local NodeAddonBridge* current = nullptr;
            return current;
        }

        /// <summary>已绑定的注册表。</summary>
        BridgeRegistry* registry_ = nullptr;
        /// <summary>N-API 函数表副本。</summary>
        NodeNapiApi api_;
    };
}
