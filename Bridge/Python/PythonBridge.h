#pragma once

// ============================================================================
//  Bridge/Python/PythonBridge.h
//  CPython C API 动态桥接（不依赖 python-dev / 不链接 libpython）
//
//  桥接方式
//  --------------------------------------------------------------------------
//  * 运行时按 ASL_BRIDGE_PYTHON_DLL 环境变量或常见库名动态加载 python3XX.dll /
//    libpython3.X.so，解析稳定 ABI 函数指针；
//  * C++ → Python：PythonRuntime 负责解释器生命周期、GIL 守卫、执行/求值、
//    调用 Python 函数，并在 BridgeValue ↔ PyObject 之间双向编组；
//  * Python → C++：InstallHostModule 通过 PyCFunction_NewEx 在解释器内注册
//    bridge_call(name, args_json) 与 bridge_list()，让 Python 脚本直接调用
//    BridgeRegistry 中登记的 ASL 函数；
//  * 全程不访问 ASL::Scripting 虚拟机，Python 侧对象生命周期由 PyObject 引用
//    计数与 PythonRef RAII 管理。
//
//  安全边界
//  * 所有 PyObject* 操作在 GIL 保护下执行；
//  * 递归深度、容器大小与 JSON 文本长度受 BridgeLimits 约束；
//  * Python 异常经 PyErr_Fetch 转成 BridgeError，不会泄漏到 C++ 调用方。
// ============================================================================

#include "../Core/BridgeDynamicLibrary.h"
#include "../Core/BridgeError.h"
#include "../Core/BridgeRegistry.h"
#include "../Core/BridgeValue.h"

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <cstddef>
#include <cstring>
#include <utility>
#include <vector>

namespace ASL::Bridge::Python
{
    /// <summary>CPython 稳定 ABI 的 PyObject 前向声明。</summary>
    struct PyObjectTag;
    /// <summary>CPython 对象指针类型。</summary>
    using PyObjectRef = PyObjectTag*;
    /// <summary>CPython 线程状态指针类型。</summary>
    using PyThreadStateRef = void*;
    /// <summary>CPython GIL 状态类型。</summary>
    using PyGILState = int;
    /// <summary>CPython PyMethodDef 结构（布局与 CPython 一致）。</summary>
    struct PyMethodDef
    {
        /// <summary>方法名。</summary>
        const char* name;
        /// <summary>方法实现函数指针。</summary>
        PyObjectRef (*method)(PyObjectRef self, PyObjectRef args);
        /// <summary>标志位（METH_VARARGS = 1）。</summary>
        int flags;
        /// <summary>文档字符串。</summary>
        const char* doc;
    };

    /// <summary>按名称动态解析的 CPython C API 函数表。</summary>
    struct PythonApi final
    {
        /// <summary>清空全部函数指针。</summary>
        void Clear() noexcept { std::memset(this, 0, sizeof(*this)); }

        /// <summary>从已加载动态库解析所需符号；缺失任一必要符号返回 false。</summary>
        /// <param name="library">已加载的 CPython 动态库。</param>
        /// <param name="error">输出错误信息。</param>
        /// <returns>解析成功返回 true。</returns>
        bool Resolve(const BridgeDynamicLibrary& library, BridgeError& error)
        {
            Clear();
            auto load = [&](const char* name, void*& target) -> bool
            {
                target = library.ResolveRaw(name, error);
                return target != nullptr;
            };
            bool ok = true;
            ok &= load("Py_InitializeEx", reinterpret_cast<void*&>(initializeEx));
            ok &= load("Py_FinalizeEx", reinterpret_cast<void*&>(finalizeEx));
            ok &= load("Py_IsInitialized", reinterpret_cast<void*&>(isInitialized));
            ok &= load("PyEval_SaveThread", reinterpret_cast<void*&>(saveThread));
            ok &= load("PyEval_RestoreThread", reinterpret_cast<void*&>(restoreThread));
            ok &= load("PyGILState_Ensure", reinterpret_cast<void*&>(gilEnsure));
            ok &= load("PyGILState_Release", reinterpret_cast<void*&>(gilRelease));
            ok &= load("PyRun_SimpleString", reinterpret_cast<void*&>(runSimpleString));
            ok &= load("PyRun_String", reinterpret_cast<void*&>(runString));
            ok &= load("PyImport_AddModule", reinterpret_cast<void*&>(importAddModule));
            ok &= load("PyModule_GetDict", reinterpret_cast<void*&>(moduleGetDict));
            ok &= load("PyModule_New", reinterpret_cast<void*&>(moduleNew));
            ok &= load("PyModule_AddObject", reinterpret_cast<void*&>(moduleAddObject));
            ok &= load("PyCFunction_NewEx", reinterpret_cast<void*&>(cFunctionNewEx));
            ok &= load("PyDict_New", reinterpret_cast<void*&>(dictNew));
            ok &= load("PyDict_SetItemString", reinterpret_cast<void*&>(dictSetItemString));
            ok &= load("PyDict_GetItemString", reinterpret_cast<void*&>(dictGetItemString));
            ok &= load("PyDict_Next", reinterpret_cast<void*&>(dictNext));
            ok &= load("PyList_New", reinterpret_cast<void*&>(listNew));
            ok &= load("PyList_SetItem", reinterpret_cast<void*&>(listSetItem));
            ok &= load("PyList_Size", reinterpret_cast<void*&>(listGetSize));
            ok &= load("PyList_GetItem", reinterpret_cast<void*&>(listGetItem));
            ok &= load("PyTuple_New", reinterpret_cast<void*&>(tupleNew));
            ok &= load("PyTuple_SetItem", reinterpret_cast<void*&>(tupleSetItem));
            ok &= load("PyTuple_Size", reinterpret_cast<void*&>(tupleGetSize));
            ok &= load("PyTuple_GetItem", reinterpret_cast<void*&>(tupleGetItem));
            ok &= load("PyLong_FromLongLong", reinterpret_cast<void*&>(longFromLongLong));
            ok &= load("PyLong_AsLongLong", reinterpret_cast<void*&>(longAsLongLong));
            ok &= load("PyFloat_FromDouble", reinterpret_cast<void*&>(floatFromDouble));
            ok &= load("PyFloat_AsDouble", reinterpret_cast<void*&>(floatAsDouble));
            ok &= load("PyBool_FromLong", reinterpret_cast<void*&>(boolFromLong));
            ok &= load("PyUnicode_FromStringAndSize", reinterpret_cast<void*&>(unicodeFromStringAndSize));
            ok &= load("PyUnicode_AsUTF8AndSize", reinterpret_cast<void*&>(unicodeAsUtf8AndSize));
            ok &= load("PyBytes_FromStringAndSize", reinterpret_cast<void*&>(bytesFromStringAndSize));
            ok &= load("PyBytes_AsStringAndSize", reinterpret_cast<void*&>(bytesAsStringAndSize));
            ok &= load("PyObject_GetAttrString", reinterpret_cast<void*&>(objectGetAttrString));
            ok &= load("PyObject_CallObject", reinterpret_cast<void*&>(objectCallObject));
            ok &= load("PyObject_Str", reinterpret_cast<void*&>(objectStr));
            ok &= load("PyErr_Occurred", reinterpret_cast<void*&>(errOccurred));
            ok &= load("PyErr_Fetch", reinterpret_cast<void*&>(errFetch));
            ok &= load("PyErr_Clear", reinterpret_cast<void*&>(errClear));
            ok &= load("PyErr_SetString", reinterpret_cast<void*&>(errSetString));
            ok &= load("PyExc_RuntimeError", reinterpret_cast<void*&>(excRuntimeError));
            ok &= load("Py_IncRef", reinterpret_cast<void*&>(incRef));
            ok &= load("Py_DecRef", reinterpret_cast<void*&>(decRef));
            ok &= load("_Py_NoneStruct", reinterpret_cast<void*&>(noneStruct));
            ok &= load("_Py_TrueStruct", reinterpret_cast<void*&>(trueStruct));
            ok &= load("_Py_FalseStruct", reinterpret_cast<void*&>(falseStruct));
            if (!ok)
            {
                Clear();
                return false;
            }
            return true;
        }

        /// <summary>解释器是否可用。</summary>
        /// <returns>必要符号全部解析返回 true。</returns>
        [[nodiscard]] bool Ready() const noexcept { return initializeEx != nullptr; }

        /// <summary>初始化解释器。</summary>
        /// <param name="initsigs">是否安装信号处理器。</param>
        int (*initializeEx)(int) = nullptr;
        /// <summary>终止解释器。</summary>
        int (*finalizeEx)() = nullptr;
        /// <summary>查询解释器是否已初始化。</summary>
        int (*isInitialized)() = nullptr;
        /// <summary>保存当前线程状态并释放 GIL。</summary>
        PyThreadStateRef (*saveThread)() = nullptr;
        /// <summary>恢复线程状态并持有 GIL。</summary>
        void (*restoreThread)(PyThreadStateRef) = nullptr;
        /// <summary>获取 GIL。</summary>
        PyGILState (*gilEnsure)() = nullptr;
        /// <summary>释放 GIL。</summary>
        void (*gilRelease)(PyGILState) = nullptr;
        /// <summary>执行 Python 源码文本。</summary>
        int (*runSimpleString)(const char*) = nullptr;
        /// <summary>以 eval/file 模式运行源码并返回对象。</summary>
        PyObjectRef (*runString)(const char*, int, PyObjectRef, PyObjectRef) = nullptr;
        /// <summary>获取内建模块（返回借用引用）。</summary>
        PyObjectRef (*importAddModule)(const char*) = nullptr;
        /// <summary>获取模块字典（返回借用引用）。</summary>
        PyObjectRef (*moduleGetDict)(PyObjectRef) = nullptr;
        /// <summary>创建模块对象。</summary>
        PyObjectRef (*moduleNew)(const char*) = nullptr;
        /// <summary>向模块添加对象（转移引用）。</summary>
        int (*moduleAddObject)(PyObjectRef, const char*, PyObjectRef) = nullptr;
        /// <summary>创建 C 函数对象。</summary>
        PyObjectRef (*cFunctionNewEx)(PyMethodDef*, PyObjectRef, PyObjectRef) = nullptr;
        /// <summary>创建字典。</summary>
        PyObjectRef (*dictNew)() = nullptr;
        /// <summary>设置字典字符串键。</summary>
        int (*dictSetItemString)(PyObjectRef, const char*, PyObjectRef) = nullptr;
        /// <summary>读取字典字符串键（借用引用）。</summary>
        PyObjectRef (*dictGetItemString)(PyObjectRef, const char*) = nullptr;
        /// <summary>遍历字典。</summary>
        int (*dictNext)(PyObjectRef, std::ptrdiff_t*, PyObjectRef*, PyObjectRef*) = nullptr;
        /// <summary>创建列表。</summary>
        PyObjectRef (*listNew)(std::ptrdiff_t) = nullptr;
        /// <summary>设置列表元素（转移引用）。</summary>
        int (*listSetItem)(PyObjectRef, std::ptrdiff_t, PyObjectRef) = nullptr;
        /// <summary>列表长度函数。</summary>
        std::ptrdiff_t (*listGetSize)(PyObjectRef) = nullptr;
        /// <summary>列表元素函数（借用引用）。</summary>
        PyObjectRef (*listGetItem)(PyObjectRef, std::ptrdiff_t) = nullptr;
        /// <summary>创建元组。</summary>
        PyObjectRef (*tupleNew)(std::ptrdiff_t) = nullptr;
        /// <summary>设置元组元素（转移引用）。</summary>
        int (*tupleSetItem)(PyObjectRef, std::ptrdiff_t, PyObjectRef) = nullptr;
        /// <summary>元组长度函数。</summary>
        std::ptrdiff_t (*tupleGetSize)(PyObjectRef) = nullptr;
        /// <summary>元组元素函数（借用引用）。</summary>
        PyObjectRef (*tupleGetItem)(PyObjectRef, std::ptrdiff_t) = nullptr;
        /// <summary>从 Int64 创建整数对象。</summary>
        PyObjectRef (*longFromLongLong)(long long) = nullptr;
        /// <summary>把整数对象转为 Int64。</summary>
        long long (*longAsLongLong)(PyObjectRef) = nullptr;
        /// <summary>从浮点创建 Float 对象。</summary>
        PyObjectRef (*floatFromDouble)(double) = nullptr;
        /// <summary>把数值对象转为 double。</summary>
        double (*floatAsDouble)(PyObjectRef) = nullptr;
        /// <summary>从 long 创建布尔对象。</summary>
        PyObjectRef (*boolFromLong)(long) = nullptr;
        /// <summary>从 UTF-8 字节创建字符串对象。</summary>
        PyObjectRef (*unicodeFromStringAndSize)(const char*, std::ptrdiff_t) = nullptr;
        /// <summary>取字符串 UTF-8 指针与长度。</summary>
        const char* (*unicodeAsUtf8AndSize)(PyObjectRef, std::ptrdiff_t*) = nullptr;
        /// <summary>从字节序列创建 bytes 对象。</summary>
        PyObjectRef (*bytesFromStringAndSize)(const char*, std::ptrdiff_t) = nullptr;
        /// <summary>取 bytes 数据指针与长度。</summary>
        int (*bytesAsStringAndSize)(PyObjectRef, char**, std::ptrdiff_t*) = nullptr;
        /// <summary>读取属性。</summary>
        PyObjectRef (*objectGetAttrString)(PyObjectRef, const char*) = nullptr;
        /// <summary>调用可调用对象。</summary>
        PyObjectRef (*objectCallObject)(PyObjectRef, PyObjectRef) = nullptr;
        /// <summary>取对象的 str 表示。</summary>
        PyObjectRef (*objectStr)(PyObjectRef) = nullptr;
        /// <summary>查询当前异常。</summary>
        PyObjectRef (*errOccurred)() = nullptr;
        /// <summary>取出并清空当前异常。</summary>
        void (*errFetch)(PyObjectRef*, PyObjectRef*, PyObjectRef*) = nullptr;
        /// <summary>清空当前异常。</summary>
        void (*errClear)() = nullptr;
        /// <summary>设置 Python 异常。</summary>
        void (*errSetString)(PyObjectRef, const char*) = nullptr;
        /// <summary>PyExc_RuntimeError 对象地址。</summary>
        PyObjectRef excRuntimeError = nullptr;
        /// <summary>增加引用计数。</summary>
        void (*incRef)(PyObjectRef) = nullptr;
        /// <summary>减少引用计数。</summary>
        void (*decRef)(PyObjectRef) = nullptr;
        /// <summary>Py_None 全局对象地址。</summary>
        PyObjectRef noneStruct = nullptr;
        /// <summary>Py_True 全局对象地址。</summary>
        PyObjectRef trueStruct = nullptr;
        /// <summary>Py_False 全局对象地址。</summary>
        PyObjectRef falseStruct = nullptr;
    };

    /// <summary>把 Python 异常转换为 BridgeError（调用时须持有 GIL）。</summary>
    class PythonErrorMapper final
    {
    public:
        /// <summary>构造错误映射器。</summary>
        /// <param name="api">CPython API 表。</param>
        explicit PythonErrorMapper(const PythonApi& api) noexcept : api_(&api) {}

        /// <summary>读取并清空 Python 异常，写入 BridgeError。</summary>
        /// <param name="error">输出错误。</param>
        /// <param name="context">发生错误的操作名。</param>
        /// <returns>存在异常返回 true。</returns>
        bool Consume(BridgeError& error, const char* context) const
        {
            if (api_->errOccurred == nullptr || api_->errOccurred() == nullptr) { return false; }
            PyObjectRef type = nullptr;
            PyObjectRef value = nullptr;
            PyObjectRef traceback = nullptr;
            api_->errFetch(&type, &value, &traceback);
            String message(context);
            if (value != nullptr && api_->objectStr != nullptr)
            {
                PyObjectRef text = api_->objectStr(value);
                if (text != nullptr)
                {
                    std::ptrdiff_t length = 0;
                    const char* utf8 = api_->unicodeAsUtf8AndSize(text, &length);
                    if (utf8 != nullptr)
                    {
                        message += String(": ");
                        message += String(utf8, static_cast<SizeType>(length));
                    }
                    api_->decRef(text);
                }
            }
            if (type != nullptr && api_->objectStr != nullptr)
            {
                PyObjectRef text = api_->objectStr(type);
                if (text != nullptr)
                {
                    std::ptrdiff_t length = 0;
                    const char* utf8 = api_->unicodeAsUtf8AndSize(text, &length);
                    if (utf8 != nullptr)
                    {
                        message += String(" (");
                        message += String(utf8, static_cast<SizeType>(length));
                        message += String(")");
                    }
                    api_->decRef(text);
                }
            }
            api_->decRef(type);
            api_->decRef(value);
            api_->decRef(traceback);
            error = BridgeError(BridgeStatus::RuntimeError, message, String("Python"));
            return true;
        }

    private:
        /// <summary>API 表指针。</summary>
        const PythonApi* api_;
    };

    /// <summary> PyObject* 引用计数守卫（须在 GIL 保护下使用）。</summary>
    class PythonRef final
    {
    public:
        /// <summary>构造空引用。</summary>
        PythonRef() noexcept = default;

        /// <summary>构造持有引用的守卫（取得一个新引用所有权）。</summary>
        /// <param name="api">API 表。</param>
        /// <param name="object">新引用对象，可为 nullptr。</param>
        PythonRef(const PythonApi& api, PyObjectRef object) noexcept
            : api_(&api), object_(object) {}

        /// <summary>析构时释放引用。</summary>
        ~PythonRef() { Reset(); }

        /// <summary>禁止拷贝。</summary>
        PythonRef(const PythonRef&) = delete;

        /// <summary>禁止拷贝赋值。</summary>
        PythonRef& operator=(const PythonRef&) = delete;

        /// <summary>移动构造并转移所有权。</summary>
        /// <param name="other">被移动的守卫。</param>
        PythonRef(PythonRef&& other) noexcept
            : api_(other.api_), object_(other.object_)
        {
            other.object_ = nullptr;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">被移动的守卫。</param>
        /// <returns>当前守卫引用。</returns>
        PythonRef& operator=(PythonRef&& other) noexcept
        {
            if (this != &other)
            {
                Reset();
                api_ = other.api_;
                object_ = other.object_;
                other.object_ = nullptr;
            }
            return *this;
        }

        /// <summary>取得原始对象指针。</summary>
        /// <returns>PyObject* 指针。</returns>
        [[nodiscard]] PyObjectRef Get() const noexcept { return object_; }

        /// <summary>判断是否非空。</summary>
        /// <returns>对象指针非 nullptr 返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return object_ != nullptr; }

        /// <summary>释放当前持有引用。</summary>
        void Reset() noexcept
        {
            if (object_ != nullptr && api_ != nullptr && api_->decRef != nullptr)
            {
                api_->decRef(object_);
            }
            object_ = nullptr;
        }

    private:
        /// <summary>API 表指针。</summary>
        const PythonApi* api_ = nullptr;
        /// <summary>持有的对象指针。</summary>
        PyObjectRef object_ = nullptr;
    };

    /// <summary>CPython GIL 作用域守卫。</summary>
    class PythonGilGuard final
    {
    public:
        /// <summary>构造并获取 GIL。</summary>
        /// <param name="api">已解析的 API 表。</param>
        explicit PythonGilGuard(const PythonApi& api) noexcept
            : api_(&api), state_(api.gilEnsure != nullptr ? api.gilEnsure() : 0)
        {}

        /// <summary>析构时释放 GIL。</summary>
        ~PythonGilGuard()
        {
            if (api_->gilRelease != nullptr) { api_->gilRelease(state_); }
        }

        /// <summary>禁止拷贝。</summary>
        PythonGilGuard(const PythonGilGuard&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        PythonGilGuard& operator=(const PythonGilGuard&) = delete;

    private:
        /// <summary>API 表指针。</summary>
        const PythonApi* api_;
        /// <summary>GIL 状态。</summary>
        PyGILState state_;
    };

    /// <summary>CPython 运行时：动态加载、双向编组与注册表导出。</summary>
    class PythonRuntime final
    {
    public:
        /// <summary>构造未初始化的运行时。</summary>
        PythonRuntime() = default;

        /// <summary>析构时终止解释器并卸载动态库。</summary>
        ~PythonRuntime() { Shutdown(); }

        /// <summary>禁止拷贝。</summary>
        PythonRuntime(const PythonRuntime&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        PythonRuntime& operator=(const PythonRuntime&) = delete;

        /// <summary>加载 CPython 动态库并初始化解释器（释放主线程 GIL）。</summary>
        /// <param name="error">输出错误信息。</param>
        /// <returns>成功返回 true。</returns>
        bool Initialize(BridgeError& error)
        {
            if (initialized_) { return true; }
            std::vector<String> candidates;
            const char* envDll = std::getenv("ASL_BRIDGE_PYTHON_DLL");
            if (envDll != nullptr && envDll[0] != '\0') { candidates.emplace_back(envDll); }
            candidates.emplace_back("python313.dll");
            candidates.emplace_back("python312.dll");
            candidates.emplace_back("python311.dll");
            candidates.emplace_back("python310.dll");
            candidates.emplace_back("libpython3.13.so");
            candidates.emplace_back("libpython3.12.so");
            candidates.emplace_back("libpython3.11.so");
            bool loaded = false;
            for (const String& name : candidates)
            {
                if (library_.Open(name, error))
                {
                    loaded = true;
                    break;
                }
            }
            if (!loaded) { return false; }
            if (!api_.Resolve(library_, error))
            {
                library_.Close();
                return false;
            }
            if (api_.isInitialized() == 0)
            {
                api_.initializeEx(0);
                mainThreadState_ = api_.saveThread();
            }
            else
            {
                mainThreadState_ = nullptr;
            }
            initialized_ = true;
            return true;
        }

        /// <summary>终止解释器并卸载库。</summary>
        void Shutdown()
        {
            if (!initialized_) { return; }
            if (mainThreadState_ != nullptr)
            {
                api_.restoreThread(mainThreadState_);
                mainThreadState_ = nullptr;
                (void)api_.finalizeEx();
            }
            api_.Clear();
            library_.Close();
            initialized_ = false;
        }

        /// <summary>判断是否已初始化。</summary>
        /// <returns>已就绪返回 true。</returns>
        [[nodiscard]] bool IsInitialized() const noexcept { return initialized_; }

        /// <summary>取得动态解析的 API 表。</summary>
        /// <returns>API 表常量引用。</returns>
        [[nodiscard]] const PythonApi& Api() const noexcept { return api_; }

        /// <summary>取得资源上限配置。</summary>
        /// <returns>当前上限。</returns>
        [[nodiscard]] const BridgeLimits& Limits() const noexcept { return limits_; }

        /// <summary>设置资源上限。</summary>
        /// <param name="limits">新上限。</param>
        void SetLimits(const BridgeLimits& limits) noexcept { limits_ = limits; }

        /// <summary>执行 Python 源码语句。</summary>
        /// <param name="source">UTF-8 Python 源码。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        bool Exec(const String& source, BridgeError& error)
        {
            if (!EnsureReady(error)) { return false; }
            PythonGilGuard guard(api_);
            PyObjectRef mainModule = api_.importAddModule("__main__");
            if (mainModule == nullptr)
            {
                error = BridgeError(BridgeStatus::RuntimeError,
                                    String("cannot access __main__ module"), String("Python"));
                return false;
            }
            PyObjectRef globals = api_.moduleGetDict(mainModule);
            // Py_file_input = 257；使用 runString 而非 runSimpleString，
            // 以便异常保留在 PyErr 状态中供 PythonErrorMapper 读取。
            PythonRef result(api_, api_.runString(source.CStr(), 257, globals, globals));
            if (!result.IsValid())
            {
                PythonErrorMapper mapper(api_);
                mapper.Consume(error, "Python exec failed");
                return false;
            }
            return true;
        }

        /// <summary>求值 Python 表达式并转换为 BridgeValue。</summary>
        /// <param name="expression">UTF-8 表达式。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        bool Eval(const String& expression, BridgeValue& output, BridgeError& error)
        {
            if (!EnsureReady(error)) { return false; }
            PythonGilGuard guard(api_);
            PyObjectRef mainModule = api_.importAddModule("__main__");
            if (mainModule == nullptr)
            {
                error = BridgeError(BridgeStatus::RuntimeError,
                                    String("cannot access __main__ module"), String("Python"));
                return false;
            }
            PyObjectRef globals = api_.moduleGetDict(mainModule);
            PythonRef result(api_, api_.runString(expression.CStr(), 258, globals, globals));
            if (!result.IsValid())
            {
                PythonErrorMapper mapper(api_);
                mapper.Consume(error, "Python eval failed");
                return false;
            }
            return FromPyObject(result.Get(), output, error);
        }

        /// <summary>调用 Python 可调用对象（按模块与属性名解析）。</summary>
        /// <param name="moduleName">模块名；"__main__" 表示当前主模块。</param>
        /// <param name="functionName">函数名。</param>
        /// <param name="args">BridgeValue 参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        bool Call(const String& moduleName, const String& functionName,
                  const BridgeValue* args, SizeType count, BridgeValue& output,
                  BridgeError& error)
        {
            if (!EnsureReady(error)) { return false; }
            if ((args == nullptr && count != 0) || count > limits_.MaxEntries)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("invalid Python call arguments"),
                                    String("Python"));
                return false;
            }
            PythonGilGuard guard(api_);
            PyObjectRef module = api_.importAddModule(moduleName.CStr());
            if (module == nullptr)
            {
                PythonErrorMapper mapper(api_);
                mapper.Consume(error, "cannot resolve Python module");
                return false;
            }
            PythonRef callable(api_, api_.objectGetAttrString(module, functionName.CStr()));
            if (!callable.IsValid())
            {
                PythonErrorMapper mapper(api_);
                mapper.Consume(error, "cannot resolve Python function");
                return false;
            }
            PythonRef tuple(api_, api_.tupleNew(static_cast<std::ptrdiff_t>(count)));
            if (!tuple.IsValid())
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("cannot allocate argument tuple"), String("Python"));
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                PythonRef item = ToPyObject(args[i], error);
                if (!item.IsValid()) { return false; }
                api_.tupleSetItem(tuple.Get(), static_cast<std::ptrdiff_t>(i), item.Get());
                item.Reset();  // 所有权已转移给 tuple
            }
            PythonRef result(api_, api_.objectCallObject(callable.Get(), tuple.Get()));
            if (!result.IsValid())
            {
                PythonErrorMapper mapper(api_);
                mapper.Consume(error, "Python call failed");
                return false;
            }
            return FromPyObject(result.Get(), output, error);
        }

        /// <summary>把 PyObject 编组为 BridgeValue（须持有 GIL）。</summary>
        /// <param name="object">源 PyObject。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>转换成功返回 true。</returns>
        bool FromPyObject(PyObjectRef object, BridgeValue& output, BridgeError& error) const
        {
            return FromPyObjectImpl(object, output, error, 0);
        }

        /// <summary>把 BridgeValue 编组为新建引用的 PyObject（须持有 GIL）。</summary>
        /// <param name="value">源中立值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>新引用 PyObject；失败时返回空 PythonRef。</returns>
        [[nodiscard]] PythonRef ToPyObject(const BridgeValue& value, BridgeError& error) const
        {
            if (!value.Validate(limits_, error)) { return PythonRef(); }
            return ToPyObjectImpl(value, error, 0);
        }

        /// <summary>在 __main__ 中安装桥接模块，使 Python 可调用 BridgeRegistry 函数。</summary>
        /// <param name="registry">要导出的 C++ 函数注册表（须比解释器活得久）。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>安装成功返回 true。</returns>
        bool InstallHostModule(const BridgeRegistry& registry, BridgeError& error)
        {
            if (!EnsureReady(error)) { return false; }
            hostBinding_.registry = &registry;
            hostBinding_.limits = limits_;
            PythonGilGuard guard(api_);
            PyObjectRef mainModule = api_.importAddModule("__main__");
            if (mainModule == nullptr)
            {
                error = BridgeError(BridgeStatus::RuntimeError,
                                    String("cannot access __main__ module"), String("Python"));
                return false;
            }
            hostBinding_.self = this;
            hostBinding_.methods[0] = PyMethodDef{ "bridge_call", &PythonRuntime::HostCallTrampoline, 1,
                                                    "Call a registered ASL function with JSON args" };
            hostBinding_.methods[1] = PyMethodDef{ "bridge_list", &PythonRuntime::HostListTrampoline, 1,
                                                    "List registered ASL functions as JSON" };
            hostBinding_.methods[2] = PyMethodDef{ nullptr, nullptr, 0, nullptr };
            PythonRef callable(api_, api_.cFunctionNewEx(&hostBinding_.methods[0], static_cast<PyObjectRef>(hostBinding_.self), nullptr));
            PythonRef listable(api_, api_.cFunctionNewEx(&hostBinding_.methods[1], static_cast<PyObjectRef>(hostBinding_.self), nullptr));
            if (!callable.IsValid() || !listable.IsValid())
            {
                error = BridgeError(BridgeStatus::RuntimeError,
                                    String("failed to create Python C function wrappers"),
                                    String("Python"));
                return false;
            }
            PyObjectRef globals = api_.moduleGetDict(mainModule);
            if (api_.dictSetItemString(globals, "bridge_call", callable.Get()) != 0 ||
                api_.dictSetItemString(globals, "bridge_list", listable.Get()) != 0)
            {
                PythonErrorMapper mapper(api_);
                mapper.Consume(error, "failed to install bridge functions");
                return false;
            }
            return true;
        }

    private:
        /// <summary>宿主函数导出绑定（PyCFunction 的 self 指针）。</summary>
        struct HostBinding final
        {
            /// <summary>注册表的非拥有指针。</summary>
            const BridgeRegistry* registry = nullptr;
            /// <summary>宿主运行时指针（作为 Python self 传递）。</summary>
            void* self = nullptr;
            /// <summary>调用上限。</summary>
            BridgeLimits limits;
            /// <summary>PyMethodDef 表（需长期存活）。</summary>
            PyMethodDef methods[3]{};
        };

        /// <summary>检查运行时是否已就绪。</summary>
        /// <param name="error">输出错误。</param>
        /// <returns>就绪返回 true。</returns>
        [[nodiscard]] bool EnsureReady(BridgeError& error) const
        {
            if (initialized_ && api_.Ready()) { return true; }
            error = BridgeError(BridgeStatus::Unsupported,
                                String("Python runtime is not initialized"), String("Python"));
            return false;
        }

        /// <summary>PyCFunction 回调：Python → BridgeRegistry::InvokeJson。</summary>
        /// <param name="self">HostBinding 指针。</param>
        /// <param name="args">Python 参数元组。</param>
        /// <returns>JSON 结果字符串或抛 Python RuntimeError。</returns>
        static PyObjectRef HostCallTrampoline(PyObjectRef self, PyObjectRef args)
        {
            auto* runtime = reinterpret_cast<PythonRuntime*>(self);
            const HostBinding& binding = runtime->hostBinding_;
            const PythonApi& api = runtime->api_;
            if (api.tupleGetSize(args) != 2)
            {
                api.errClear();
                return nullptr;
            }
            const char* nameUtf8 = api.unicodeAsUtf8AndSize(api.tupleGetItem(args, 0), nullptr);
            std::ptrdiff_t argsLength = 0;
            const char* argsUtf8 = api.unicodeAsUtf8AndSize(api.tupleGetItem(args, 1), &argsLength);
            if (nameUtf8 == nullptr || argsUtf8 == nullptr) { return nullptr; }
            BridgeError error;
            const String result = binding.registry->InvokeJson(
                String(nameUtf8), String(argsUtf8, static_cast<SizeType>(argsLength)), error);
            if (!error.IsOk())
            {
                const String formatted = error.Format();
                api.errSetString(api.excRuntimeError, formatted.CStr());
                return nullptr;
            }
            return api.unicodeFromStringAndSize(result.Data(), result.Length());
        }

        /// <summary>PyCFunction 回调：列出注册函数名与元信息。</summary>
        /// <param name="self">HostBinding 指针。</param>
        /// <param name="args">Python 参数元组。</param>
        /// <returns>JSON 数组文本。</returns>
        static PyObjectRef HostListTrampoline(PyObjectRef self, PyObjectRef args)
        {
            (void)args;
            auto* runtime = reinterpret_cast<PythonRuntime*>(self);
            const HostBinding& binding = runtime->hostBinding_;
            Serialization::JsonValue array = Serialization::JsonValue::MakeArray();
            for (const auto descriptor : binding.registry->Descriptors())
            {
                Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                entry.Set(String("name"), Serialization::JsonValue(descriptor->name));
                entry.Set(String("minArity"),
                          Serialization::JsonValue(static_cast<Int64>(descriptor->minArity)));
                array.Add(std::move(entry));
            }
            const String text = array.ToText(false);
            return runtime->api_.unicodeFromStringAndSize(text.Data(), text.Length());
        }

        /// <summary>递归把 PyObject 转为 BridgeValue。</summary>
        /// <param name="object">源对象。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <param name="depth">当前深度。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] bool FromPyObjectImpl(PyObjectRef object, BridgeValue& output,
                                            BridgeError& error, SizeType depth) const
        {
            if (depth > limits_.MaxDepth)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("Python object nesting exceeds MaxDepth"),
                                    String("Python"));
                return false;
            }
            if (object == nullptr || object == api_.noneStruct)
            {
                output = BridgeValue::Null();
                return true;
            }
            if (object == api_.trueStruct || object == api_.falseStruct)
            {
                output = BridgeValue::Boolean(object == api_.trueStruct);
                return true;
            }
            if (api_.unicodeAsUtf8AndSize != nullptr)
            {
                std::ptrdiff_t length = 0;
                const char* utf8 = api_.unicodeAsUtf8AndSize(object, &length);
                if (utf8 != nullptr)
                {
                    output = BridgeValue::Text(String(utf8, static_cast<SizeType>(length)));
                    return true;
                }
                api_.errClear();
            }
            // 类型判断按「先精确后通用」：bool/int/float/bytes/list/tuple/dict。
            if (api_.longAsLongLong != nullptr)
            {
                api_.errClear();
                const long long value = api_.longAsLongLong(object);
                if (api_.errOccurred() == nullptr)
                {
                    output = BridgeValue::Integer(static_cast<Int64>(value));
                    return true;
                }
                api_.errClear();
            }
            if (api_.floatAsDouble != nullptr)
            {
                api_.errClear();
                const double value = api_.floatAsDouble(object);
                if (api_.errOccurred() == nullptr)
                {
                    output = BridgeValue::Float(value);
                    return true;
                }
                api_.errClear();
            }
            api_.errClear();
            char* bytesData = nullptr;
            std::ptrdiff_t bytesLength = 0;
            if (api_.bytesAsStringAndSize(object, &bytesData, &bytesLength) == 0 &&
                api_.errOccurred() == nullptr)
            {
                output = BridgeValue::Binary(reinterpret_cast<const UInt8*>(bytesData),
                                             static_cast<SizeType>(bytesLength));
                return true;
            }
            api_.errClear();
            api_.errClear();
            const std::ptrdiff_t listSize = api_.listGetSize(object);
            const std::ptrdiff_t tupleSize = api_.tupleGetSize(object);
            if (listSize >= 0 || tupleSize >= 0)
            {
                const std::ptrdiff_t size = listSize >= 0 ? listSize : tupleSize;
                if (size > static_cast<std::ptrdiff_t>(limits_.MaxEntries))
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("Python sequence exceeds MaxEntries"),
                                        String("Python"));
                    return false;
                }
                BridgeValue::ArrayStorage items;
                items.reserve(static_cast<SizeType>(size));
                for (std::ptrdiff_t i = 0; i < size; ++i)
                {
                    BridgeValue item;
                    PyObjectRef element = listSize >= 0
                        ? api_.listGetItem(object, i) : api_.tupleGetItem(object, i);
                    if (!FromPyObjectImpl(element, item, error, depth + 1)) { return false; }
                    items.push_back(std::move(item));
                }
                output = BridgeValue(std::move(items));
                return true;
            }
            api_.errClear();
            api_.errClear();
            std::ptrdiff_t position = 0;
            PyObjectRef key = nullptr;
            PyObjectRef value = nullptr;
            BridgeValue dict = BridgeValue::Object();
            while (api_.dictNext(object, &position, &key, &value) != 0)
            {
                std::ptrdiff_t keyLength = 0;
                const char* keyUtf8 = api_.unicodeAsUtf8AndSize(key, &keyLength);
                if (keyUtf8 == nullptr)
                {
                    PythonRef text(api_, api_.objectStr(key));
                    keyUtf8 = api_.unicodeAsUtf8AndSize(text.Get(), &keyLength);
                    if (keyUtf8 == nullptr) { continue; }
                }
                BridgeValue mapped;
                if (!FromPyObjectImpl(value, mapped, error, depth + 1)) { return false; }
                dict.Set(String(keyUtf8, static_cast<SizeType>(keyLength)), std::move(mapped));
            }
            if (dict.IsObject())
            {
                output = std::move(dict);
                return true;
            }
            PythonRef text(api_, api_.objectStr(object));
            std::ptrdiff_t length = 0;
            const char* utf8 = api_.unicodeAsUtf8AndSize(text.Get(), &length);
            output = BridgeValue::Text(utf8 != nullptr
                ? String(utf8, static_cast<SizeType>(length)) : String("<python object>"));
            return true;
        }

        /// <summary>递归把 BridgeValue 转为新建引用的 PyObject。</summary>
        /// <param name="value">源中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <param name="depth">当前深度。</param>
        /// <returns>新引用 PyObject；失败返回空 PythonRef。</returns>
        [[nodiscard]] PythonRef ToPyObjectImpl(const BridgeValue& value, BridgeError& error,
                                               SizeType depth) const
        {
            if (depth > limits_.MaxDepth)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("bridge value nesting exceeds MaxDepth"),
                                    String("Python"));
                return PythonRef();
            }
            switch (value.Kind())
            {
            case BridgeValueKind::Null:
                api_.incRef(api_.noneStruct);
                return PythonRef(api_, api_.noneStruct);
            case BridgeValueKind::Boolean:
                return PythonRef(api_, api_.boolFromLong(value.AsBoolean() ? 1 : 0));
            case BridgeValueKind::Integer:
            {
                return PythonRef(api_, api_.longFromLongLong(value.AsInteger()));
            }
            case BridgeValueKind::Float:
                return PythonRef(api_, api_.floatFromDouble(value.AsFloat()));
            case BridgeValueKind::Handle:
                return PythonRef(api_, api_.longFromLongLong(static_cast<long long>(value.AsHandle())));
            case BridgeValueKind::String:
                return PythonRef(api_, api_.unicodeFromStringAndSize(
                    value.AsString().Data(), static_cast<std::ptrdiff_t>(value.AsString().Length())));
            case BridgeValueKind::Bytes:
                return PythonRef(api_, api_.bytesFromStringAndSize(
                    reinterpret_cast<const char*>(value.AsBytes().data()),
                    static_cast<std::ptrdiff_t>(value.AsBytes().size())));
            case BridgeValueKind::Array:
            {
                const auto& items = value.AsArray();
                PythonRef list(api_, api_.listNew(static_cast<std::ptrdiff_t>(items.size())));
                if (!list.IsValid()) { return PythonRef(); }
                for (SizeType i = 0; i < items.size(); ++i)
                {
                    PythonRef item = ToPyObjectImpl(items[i], error, depth + 1);
                    if (!item.IsValid()) { return PythonRef(); }
                    api_.listSetItem(list.Get(), static_cast<std::ptrdiff_t>(i), item.Get());
                    item.Reset();
                }
                return list;
            }
            case BridgeValueKind::Object:
            {
                PythonRef dict(api_, api_.dictNew());
                if (!dict.IsValid()) { return PythonRef(); }
                for (const auto& member : value.AsObject())
                {
                    PythonRef item = ToPyObjectImpl(member.Second, error, depth + 1);
                    if (!item.IsValid()) { return PythonRef(); }
                    if (api_.dictSetItemString(dict.Get(), member.First.CStr(), item.Get()) != 0)
                    {
                        return PythonRef();
                    }
                }
                return dict;
            }
            default:
                return PythonRef();
            }
        }

        /// <summary>动态库持有者。</summary>
        BridgeDynamicLibrary library_;
        /// <summary>已解析的 CPython API。</summary>
        PythonApi api_;
        /// <summary>主线程保存的 ThreadState。</summary>
        PyThreadStateRef mainThreadState_ = nullptr;
        /// <summary>是否已初始化。</summary>
        bool initialized_ = false;
        /// <summary>资源上限。</summary>
        BridgeLimits limits_;
        /// <summary>宿主导出绑定（稳定地址，供 PyCFunction self 使用）。</summary>
        HostBinding hostBinding_;
    };
}
