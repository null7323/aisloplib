#pragma once

// ============================================================================
//  Bridge/Lua/LuaBridge.h
//  Lua 5.4 C API 动态桥接（lua54.dll / liblua5.4.so）
//
//  桥接方式
//  --------------------------------------------------------------------------
//  * 动态加载 Lua 共享库，不要求链接 lua54.lib；
//  * C++ → Lua：LuaRuntime 管理 lua_State，执行脚本、求值、调用 Lua 函数，
//    在 BridgeValue ↔ Lua 栈值之间双向编组；
//  * Lua → C++：InstallHostFunctions 向 Lua 全局表注册 bridge_call / bridge_list
//    C 闭包，Lua 脚本可直接调用 BridgeRegistry 中登记的 ASL 函数；
//  * 不触碰 ASL::Scripting 主库虚拟机。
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
#include <vector>

namespace ASL::Bridge::Lua
{
    /// <summary>Lua 虚拟机状态不透明指针。</summary>
    struct lua_StateTag;
    /// <summary>Lua 状态指针。</summary>
    using LuaState = lua_StateTag*;
    /// <summary>Lua C 闭包签名。</summary>
    using LuaCFunction = int (*)(LuaState);

    /// <summary>Lua 5.4 基础类型常量（与 lua.h 一致）。</summary>
    enum LuaTypeCode : Int32
    {
        /// <summary>nil 类型。</summary>
        LuaTypeNil = 0,
        /// <summary>布尔类型。</summary>
        LuaTypeBoolean = 1,
        /// <summary>轻量用户数据。</summary>
        LuaTypeLightUserdata = 2,
        /// <summary>数值类型（Lua 5.4 统一为 number）。</summary>
        LuaTypeNumber = 3,
        /// <summary>字符串类型。</summary>
        LuaTypeString = 4,
        /// <summary>表类型。</summary>
        LuaTypeTable = 5,
        /// <summary>函数类型。</summary>
        LuaTypeFunction = 6,
        /// <summary>完整用户数据。</summary>
        LuaTypeUserdata = 7,
        /// <summary>线程类型。</summary>
        LuaTypeThread = 8
    };

    /// <summary>动态解析的 Lua 5.4 C API 函数表。</summary>
    struct LuaApi final
    {
        /// <summary>清空全部函数指针。</summary>
        void Clear() noexcept { std::memset(this, 0, sizeof(*this)); }

        /// <summary>从动态库解析所需符号。</summary>
        /// <param name="library">已加载的 Lua 动态库。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>全部符号解析成功返回 true。</returns>
        bool Resolve(const BridgeDynamicLibrary& library, BridgeError& error)
        {
            Clear();
            auto load = [&](const char* name, void*& target) -> bool
            {
                target = library.ResolveRaw(name, error);
                return target != nullptr;
            };
            bool ok = true;
            ok &= load("luaL_newstate", reinterpret_cast<void*&>(newState));
            ok &= load("lua_close", reinterpret_cast<void*&>(close));
            ok &= load("luaL_openlibs", reinterpret_cast<void*&>(openLibs));
            ok &= load("luaL_loadstring", reinterpret_cast<void*&>(loadString));
            ok &= load("lua_pcallk", reinterpret_cast<void*&>(pcallk));
            ok &= load("lua_getglobal", reinterpret_cast<void*&>(getGlobal));
            ok &= load("lua_setglobal", reinterpret_cast<void*&>(setGlobal));
            ok &= load("lua_pushnil", reinterpret_cast<void*&>(pushNil));
            ok &= load("lua_pushboolean", reinterpret_cast<void*&>(pushBoolean));
            ok &= load("lua_pushinteger", reinterpret_cast<void*&>(pushInteger));
            ok &= load("lua_pushnumber", reinterpret_cast<void*&>(pushNumber));
            ok &= load("lua_pushlstring", reinterpret_cast<void*&>(pushLString));
            ok &= load("lua_createtable", reinterpret_cast<void*&>(createTable));
            ok &= load("lua_rawseti", reinterpret_cast<void*&>(rawSetI));
            ok &= load("lua_rawset", reinterpret_cast<void*&>(rawSet));
            ok &= load("lua_rawgeti", reinterpret_cast<void*&>(rawGetI));
            ok &= load("lua_rawget", reinterpret_cast<void*&>(rawGet));
            ok &= load("lua_pushvalue", reinterpret_cast<void*&>(pushValue));
            ok &= 
            ok &= load("lua_settop", reinterpret_cast<void*&>(setTop));
            ok &= load("lua_gettop", reinterpret_cast<void*&>(getTop));
            ok &= load("lua_type", reinterpret_cast<void*&>(type));
            ok &= load("lua_toboolean", reinterpret_cast<void*&>(toBoolean));
            ok &= load("lua_tointegerx", reinterpret_cast<void*&>(toIntegerX));
            ok &= load("lua_tonumberx", reinterpret_cast<void*&>(toNumberX));
            ok &= load("lua_tolstring", reinterpret_cast<void*&>(toLString));
            ok &= load("lua_rawlen", reinterpret_cast<void*&>(rawLen));
            ok &= load("lua_next", reinterpret_cast<void*&>(next));
            ok &= load("lua_pushcclosure", reinterpret_cast<void*&>(pushCClosure));
            ok &= load("lua_typename", reinterpret_cast<void*&>(typeName));
            if (!ok) { Clear(); return false; }
            return true;
        }

        /// <summary>弹出 n 个栈值（等价于 lua_pop 宏）。</summary>
        /// <param name="state">Lua 状态机。</param>
        /// <param name="count">要弹出的元素个数。</param>
        void Pop(LuaState state, int count) const noexcept
        {
            setTop(state, -count - 1);
        }

        /// <summary>API 是否就绪。</summary>
        /// <returns>newState 非空返回 true。</returns>
        [[nodiscard]] bool Ready() const noexcept { return newState != nullptr; }

        /// <summary>创建状态机。</summary>
        LuaState (*newState)() = nullptr;
        /// <summary>关闭状态机。</summary>
        void (*close)(LuaState) = nullptr;
        /// <summary>加载标准库。</summary>
        void (*openLibs)(LuaState) = nullptr;
        /// <summary>加载源码字符串为函数。</summary>
        int (*loadString)(LuaState, const char*) = nullptr;
        /// <summary>保护调用（Lua 5.4 导出 lua_pcallk，第 4/5 参数为 continuation 与上下文）。</summary>
        int (*pcallk)(LuaState, int, int, int, void*, void*) = nullptr;
        /// <summary>读取全局变量。</summary>
        void (*getGlobal)(LuaState, const char*) = nullptr;
        /// <summary>设置全局变量。</summary>
        void (*setGlobal)(LuaState, const char*) = nullptr;
        /// <summary>压入 nil。</summary>
        void (*pushNil)(LuaState) = nullptr;
        /// <summary>压入布尔。</summary>
        void (*pushBoolean)(LuaState, int) = nullptr;
        /// <summary>压入整数。</summary>
        void (*pushInteger)(LuaState, long long) = nullptr;
        /// <summary>压入浮点。</summary>
        void (*pushNumber)(LuaState, double) = nullptr;
        /// <summary>压入定长字符串。</summary>
        const char* (*pushLString)(LuaState, const char*, std::size_t) = nullptr;
        /// <summary>创建表。</summary>
        void (*createTable)(LuaState, int, int) = nullptr;
        /// <summary>按整数键写表。</summary>
        void (*rawSetI)(LuaState, int, long long) = nullptr;
        /// <summary>按键写表（弹出键和值）。</summary>
        void (*rawSet)(LuaState, int) = nullptr;
        /// <summary>按整数键读表。</summary>
        void (*rawGetI)(LuaState, int, long long) = nullptr;
        /// <summary>按键读表（弹出键、压入值）。</summary>
        void (*rawGet)(LuaState, int) = nullptr;
        /// <summary>复制栈顶值。</summary>
        void (*pushValue)(LuaState, int) = nullptr;
        /// <summary>设置栈高度。</summary>
        void (*setTop)(LuaState, int) = nullptr;
        /// <summary>取栈高度。</summary>
        int (*getTop)(LuaState) = nullptr;
        /// <summary>取栈值类型。</summary>
        int (*type)(LuaState, int) = nullptr;
        /// <summary>转为布尔。</summary>
        int (*toBoolean)(LuaState, int) = nullptr;
        /// <summary>转为整数（带成功标记）。</summary>
        long long (*toIntegerX)(LuaState, int, int*) = nullptr;
        /// <summary>转为浮点（带成功标记）。</summary>
        double (*toNumberX)(LuaState, int, int*) = nullptr;
        /// <summary>转为定长字符串。</summary>
        const char* (*toLString)(LuaState, int, std::size_t*) = nullptr;
        /// <summary>取表/字符串长度。</summary>
        std::size_t (*rawLen)(LuaState, int) = nullptr;
        /// <summary>遍历表。</summary>
        int (*next)(LuaState, int) = nullptr;
        /// <summary>压入 C 闭包。</summary>
        void (*pushCClosure)(LuaState, LuaCFunction, int) = nullptr;
        /// <summary>类型名。</summary>
        const char* (*typeName)(LuaState, int) = nullptr;
    };

    /// <summary>Lua 运行时：动态加载、双向编组与宿主函数导出。</summary>
    class LuaRuntime final
    {
    public:
        /// <summary>构造未初始化的运行时。</summary>
        LuaRuntime() = default;

        /// <summary>析构时关闭 Lua 状态机并卸载库。</summary>
        ~LuaRuntime() { Shutdown(); }

        /// <summary>禁止拷贝。</summary>
        LuaRuntime(const LuaRuntime&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        LuaRuntime& operator=(const LuaRuntime&) = delete;

        /// <summary>加载 Lua 动态库并创建状态机。</summary>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        bool Initialize(BridgeError& error)
        {
            if (state_ != nullptr) { return true; }
            std::vector<String> candidates;
            const char* envDll = std::getenv("ASL_BRIDGE_LUA_DLL");
            if (envDll != nullptr && envDll[0] != '\0') { candidates.emplace_back(envDll); }
            candidates.emplace_back("lua54.dll");
            candidates.emplace_back("lua53.dll");
            candidates.emplace_back("liblua5.4.so");
            candidates.emplace_back("liblua5.3.so");
            bool loaded = false;
            for (const String& name : candidates)
            {
                if (library_.Open(name, error)) { loaded = true; break; }
            }
            if (!loaded) { return false; }
            if (!api_.Resolve(library_, error))
            {
                library_.Close();
                return false;
            }
            state_ = api_.newState();
            if (state_ == nullptr)
            {
                error = BridgeError(BridgeStatus::RuntimeError,
                                    String("luaL_newstate failed"), String("Lua"));
                library_.Close();
                api_.Clear();
                return false;
            }
            api_.openLibs(state_);
            return true;
        }

        /// <summary>关闭状态机并卸载动态库。</summary>
        void Shutdown()
        {
            if (state_ != nullptr)
            {
                api_.close(state_);
                state_ = nullptr;
            }
            api_.Clear();
            library_.Close();
            if (LuaHostRuntime() == this) { LuaHostRuntime() = nullptr; }
        }

        /// <summary>判断是否已初始化。</summary>
        /// <returns>状态机非空返回 true。</returns>
        [[nodiscard]] bool IsInitialized() const noexcept { return state_ != nullptr; }

        /// <summary>取得 Lua 状态机指针。</summary>
        /// <returns>LuaState 指针。</returns>
        [[nodiscard]] LuaState State() const noexcept { return state_; }

        /// <summary>取得资源上限。</summary>
        /// <returns>上限配置。</returns>
        [[nodiscard]] const BridgeLimits& Limits() const noexcept { return limits_; }

        /// <summary>设置资源上限。</summary>
        /// <param name="limits">新上限。</param>
        void SetLimits(const BridgeLimits& limits) noexcept { limits_ = limits; }

        /// <summary>执行 Lua 源码语句。</summary>
        /// <param name="source">UTF-8 Lua 源码。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        bool Exec(const String& source, BridgeError& error)
        {
            if (!EnsureReady(error)) { return false; }
            const int top = api_.getTop(state_);
            const int loadStatus = api_.loadString(state_, source.CStr());
            if (loadStatus != 0)
            {
                CaptureError(error, "Lua load failed");
                api_.setTop(state_, top);
                return false;
            }
            const int callStatus = api_.pcallk(state_, 0, 0, 0, nullptr, nullptr);
            if (callStatus != 0)
            {
                CaptureError(error, "Lua exec failed");
                api_.setTop(state_, top);
                return false;
            }
            api_.setTop(state_, top);
            return true;
        }

        /// <summary>求值 Lua 表达式（包装为 return 表达式）。</summary>
        /// <param name="expression">Lua 表达式。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        bool Eval(const String& expression, BridgeValue& output, BridgeError& error)
        {
            const String wrapped = String("return ") + expression;
            if (!EnsureReady(error)) { return false; }
            const int top = api_.getTop(state_);
            if (api_.loadString(state_, wrapped.CStr()) != 0)
            {
                CaptureError(error, "Lua eval load failed");
                api_.setTop(state_, top);
                return false;
            }
            if (api_.pcallk(state_, 0, 1, 0, nullptr, nullptr) != 0)
            {
                CaptureError(error, "Lua eval failed");
                api_.setTop(state_, top);
                return false;
            }
            const bool ok = FromStack(-1, output, error, 0);
            api_.setTop(state_, top);
            return ok;
        }

        /// <summary>调用 Lua 全局函数。</summary>
        /// <param name="functionName">全局函数名。</param>
        /// <param name="args">BridgeValue 参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        bool Call(const String& functionName, const BridgeValue* args, SizeType count,
                  BridgeValue& output, BridgeError& error)
        {
            if (!EnsureReady(error)) { return false; }
            if ((args == nullptr && count != 0) || count > limits_.MaxEntries)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("invalid Lua call arguments"), String("Lua"));
                return false;
            }
            const int top = api_.getTop(state_);
            api_.getGlobal(state_, functionName.CStr());
            if (api_.type(state_, -1) != LuaTypeFunction)
            {
                error = BridgeError(BridgeStatus::NotFound,
                                    String("Lua function not found: ") + functionName,
                                    String("Lua"));
                api_.setTop(state_, top);
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (!PushValue(args[i], error, 0))
                {
                    api_.setTop(state_, top);
                    return false;
                }
            }
            if (api_.pcallk(state_, static_cast<int>(count), 1, 0, nullptr, nullptr) != 0)
            {
                CaptureError(error, "Lua call failed");
                api_.setTop(state_, top);
                return false;
            }
            const bool ok = FromStack(-1, output, error, 0);
            api_.setTop(state_, top);
            return ok;
        }

        /// <summary>把 Lua 栈顶值编组为 BridgeValue。</summary>
        /// <param name="index">栈下标（支持负数）。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>转换成功返回 true。</returns>
        bool FromStack(int index, BridgeValue& output, BridgeError& error) const
        {
            return FromStack(index, output, error, 0);
        }

        /// <summary>把 BridgeValue 压入 Lua 栈。</summary>
        /// <param name="value">源中立值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>压栈成功返回 true。</returns>
        bool PushValue(const BridgeValue& value, BridgeError& error) const
        {
            return PushValue(value, error, 0);
        }

        /// <summary>向 Lua 全局表安装 bridge_call / bridge_list（Lua 可直接调用 ASL 函数）。</summary>
        /// <param name="registry">要导出的函数注册表（须比运行时活得久）。</param>
        /// <returns>安装成功返回 true。</returns>
        bool InstallHostFunctions(const BridgeRegistry& registry)
        {
            if (state_ == nullptr) { return false; }
            hostRegistry_ = &registry;
            LuaHostRuntime() = this;
            api_.pushCClosure(state_, &LuaRuntime::HostCallClosure, 0);
            api_.setGlobal(state_, "bridge_call");
            api_.pushCClosure(state_, &LuaRuntime::HostListClosure, 0);
            api_.setGlobal(state_, "bridge_list");
            return true;
        }

    private:
        /// <summary>读取并清空 Lua 栈顶错误字符串。</summary>
        /// <param name="error">输出错误。</param>
        /// <param name="context">操作描述。</param>
        void CaptureError(BridgeError& error, const char* context) const
        {
            std::size_t length = 0;
            const char* text = api_.toLString(state_, -1, &length);
            error = BridgeError(BridgeStatus::RuntimeError,
                                String(context) + (text != nullptr
                                    ? (String(": ") + String(text, static_cast<SizeType>(length)))
                                    : String()),
                                String("Lua"));
        }

        /// <summary>检查状态机是否就绪。</summary>
        /// <param name="error">输出错误。</param>
        /// <returns>就绪返回 true。</returns>
        [[nodiscard]] bool EnsureReady(BridgeError& error) const
        {
            if (state_ != nullptr && api_.Ready()) { return true; }
            error = BridgeError(BridgeStatus::Unsupported,
                                String("Lua runtime is not initialized"), String("Lua"));
            return false;
        }

        /// <summary>递归从 Lua 栈读取值。</summary>
        /// <param name="index">栈下标。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">输出错误。</param>
        /// <param name="depth">递归深度。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool FromStack(int index, BridgeValue& output, BridgeError& error,
                                     SizeType depth) const
        {
            if (depth > limits_.MaxDepth)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("Lua value nesting exceeds MaxDepth"), String("Lua"));
                return false;
            }
            const int type = api_.type(state_, index);
            switch (type)
            {
            case LuaTypeNil:
                output = BridgeValue::Null();
                return true;
            case LuaTypeBoolean:
                output = BridgeValue::Boolean(api_.toBoolean(state_, index) != 0);
                return true;
            case LuaTypeNumber:
            {
                int isNum = 0;
                const double number = api_.toNumberX(state_, index, &isNum);
                if (isNum != 0 && number == static_cast<double>(static_cast<long long>(number)) &&
                    number >= -9223372036854775808.0 && number < 9223372036854775808.0)
                {
                    output = BridgeValue::Integer(static_cast<Int64>(number));
                }
                else
                {
                    output = BridgeValue::Float(number);
                }
                return true;
            }
            case LuaTypeString:
            {
                std::size_t length = 0;
                const char* text = api_.toLString(state_, index, &length);
                output = BridgeValue::Text(text != nullptr
                    ? String(text, static_cast<SizeType>(length)) : String());
                return true;
            }
            case LuaTypeTable:
            {
                const int absoluteIndex = index < 0 ? api_.getTop(state_) + index + 1 : index;
                const std::size_t arrayLength = api_.rawLen(state_, absoluteIndex);
                if (arrayLength > limits_.MaxEntries)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("Lua table exceeds MaxEntries"), String("Lua"));
                    return false;
                }
                BridgeValue array = BridgeValue::Array();
                for (std::size_t i = 1; i <= arrayLength; ++i)
                {
                    api_.rawGetI(state_, absoluteIndex, static_cast<long long>(i));
                    BridgeValue item;
                    if (!FromStack(-1, item, error, depth + 1)) { api_.Pop(state_, 1); return false; }
                    api_.Pop(state_, 1);
                    array.Push(std::move(item));
                }
                // 用 lua_next 检查非连续整数键与字符串键，放入对象成员
                api_.pushNil(state_);
                BridgeValue object = BridgeValue::Object();
                SizeType entries = 0;
                while (api_.next(state_, absoluteIndex) != 0)
                {
                    if (++entries > limits_.MaxEntries)
                    {
                        error = BridgeError(BridgeStatus::LimitExceeded,
                                            String("Lua table exceeds MaxEntries"), String("Lua"));
                        api_.Pop(state_, 2);
                        return false;
                    }
                    int isInteger = 0;
                    const long long key = api_.toIntegerX(state_, -2, &isInteger);
                    const bool sequential = isInteger != 0 && key >= 1 &&
                        static_cast<std::size_t>(key) <= arrayLength;
                    if (!sequential)
                    {
                        std::size_t length = 0;
                        const char* text = api_.toLString(state_, -2, &length);
                        String keyName;
                        if (text != nullptr)
                        {
                            keyName = String(text, static_cast<SizeType>(length));
                        }
                        else
                        {
                            keyName = String("[key]");
                        }
                        BridgeValue mapped;
                        if (!FromStack(-1, mapped, error, depth + 1))
                        {
                            api_.Pop(state_, 2);
                            return false;
                        }
                        object.Set(std::move(keyName), std::move(mapped));
                    }
                    api_.Pop(state_, 1);  // 只弹出 value，保留 key 供下一轮 next
                }
                if (object.IsObject() && !object.AsObject().empty())
                {
                    output = std::move(object);
                }
                else
                {
                    output = std::move(array);
                }
                return true;
            }
            default:
                output = BridgeValue::Null();
                return true;
            }
        }

        /// <summary>递归把 BridgeValue 压入 Lua 栈。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">输出错误。</param>
        /// <param name="depth">递归深度。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool PushValue(const BridgeValue& value, BridgeError& error,
                                     SizeType depth) const
        {
            if (depth > limits_.MaxDepth)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("bridge value nesting exceeds MaxDepth"), String("Lua"));
                return false;
            }
            switch (value.Kind())
            {
            case BridgeValueKind::Null:
                api_.pushNil(state_);
                return true;
            case BridgeValueKind::Boolean:
                api_.pushBoolean(state_, value.AsBoolean() ? 1 : 0);
                return true;
            case BridgeValueKind::Integer:
                api_.pushInteger(state_, static_cast<long long>(value.AsInteger()));
                return true;
            case BridgeValueKind::Handle:
                api_.pushInteger(state_, static_cast<long long>(value.AsHandle()));
                return true;
            case BridgeValueKind::Float:
                api_.pushNumber(state_, value.AsFloat());
                return true;
            case BridgeValueKind::String:
                api_.pushLString(state_, value.AsString().Data(),
                                 static_cast<std::size_t>(value.AsString().Length()));
                return true;
            case BridgeValueKind::Bytes:
                api_.pushLString(state_, reinterpret_cast<const char*>(value.AsBytes().data()),
                                 value.AsBytes().size());
                return true;
            case BridgeValueKind::Array:
            {
                const auto& items = value.AsArray();
                if (items.size() > limits_.MaxEntries)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("array exceeds MaxEntries"), String("Lua"));
                    return false;
                }
                api_.createTable(state_, static_cast<int>(items.size()), 0);
                for (SizeType i = 0; i < items.size(); ++i)
                {
                    if (!PushValue(items[i], error, depth + 1)) { return false; }
                    api_.rawSetI(state_, -2, static_cast<long long>(i + 1));
                }
                return true;
            }
            case BridgeValueKind::Object:
            {
                const auto& members = value.AsObject();
                if (members.size() > limits_.MaxEntries)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("object exceeds MaxEntries"), String("Lua"));
                    return false;
                }
                api_.createTable(state_, 0, static_cast<int>(members.size()));
                for (const auto& member : members)
                {
                    if (!PushValue(member.Second, error, depth + 1)) { return false; }
                    api_.pushLString(state_, member.First.Data(),
                                     static_cast<std::size_t>(member.First.Length()));
                    api_.rawSet(state_, -3);
                }
                return true;
            }
            default:
                api_.pushNil(state_);
                return true;
            }
        }

        /// <summary>Lua C 闭包：bridge_call(name, args_json) → JSON 结果。</summary>
        /// <param name="state">Lua 状态机。</param>
        /// <returns>Lua 返回值个数。</returns>
        static int HostCallClosure(LuaState state)
        {
            auto* runtime = reinterpret_cast<LuaRuntime*>(LuaHostRuntime());
            if (runtime == nullptr || runtime->state_ != state || runtime->hostRegistry_ == nullptr)
            {
                return 0;
            }
            const LuaApi& api = runtime->api_;
            std::size_t nameLength = 0;
            std::size_t argsLength = 0;
            const char* name = api.toLString(state, 1, &nameLength);
            const char* args = api.toLString(state, 2, &argsLength);
            if (name == nullptr || args == nullptr)
            {
                api.pushNil(state);
                api.pushLString(state, "bridge_call expects (name, args_json)", 39);
                return 2;
            }
            BridgeError error;
            const String result = runtime->hostRegistry_->InvokeJson(
                String(name, static_cast<SizeType>(nameLength)),
                String(args, static_cast<SizeType>(argsLength)), error);
            if (!error.IsOk())
            {
                api.pushNil(state);
                const String formatted = error.Format();
                api.pushLString(state, formatted.Data(), static_cast<std::size_t>(formatted.Length()));
                return 2;
            }
            api.pushLString(state, result.Data(), static_cast<std::size_t>(result.Length()));
            return 1;
        }

        /// <summary>Lua C 闭包：bridge_list() → JSON 函数清单。</summary>
        /// <param name="state">Lua 状态机。</param>
        /// <returns>Lua 返回值个数。</returns>
        static int HostListClosure(LuaState state)
        {
            auto* runtime = reinterpret_cast<LuaRuntime*>(LuaHostRuntime());
            if (runtime == nullptr || runtime->state_ != state || runtime->hostRegistry_ == nullptr)
            {
                return 0;
            }
            Serialization::JsonValue array = Serialization::JsonValue::MakeArray();
            for (const auto descriptor : runtime->hostRegistry_->Descriptors())
            {
                array.Add(Serialization::JsonValue(descriptor->name));
            }
            const String text = array.ToText(false);
            runtime->api_.pushLString(state, text.Data(), static_cast<std::size_t>(text.Length()));
            return 1;
        }

        /// <summary>返回当前线程安装的 Lua 宿主运行时（由 InstallHostFunctions 设置）。</summary>
        /// <returns>运行时指针。</returns>
        static void*& LuaHostRuntime()
        {
            static thread_local void* current = nullptr;
            return current;
        }

        /// <summary>Lua 动态库。</summary>
        BridgeDynamicLibrary library_;
        /// <summary>解析后的 Lua API。</summary>
        LuaApi api_;
        /// <summary>Lua 状态机。</summary>
        LuaState state_ = nullptr;
        /// <summary>导出到 Lua 的注册表指针。</summary>
        const BridgeRegistry* hostRegistry_ = nullptr;
        /// <summary>资源上限。</summary>
        BridgeLimits limits_;
    };
}
