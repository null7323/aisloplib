#pragma once

// ============================================================================
//  Bridge/DotNet/DotNetBridge.h
//  .NET 宿主桥接（hostfxr 动态加载 + NativeAOT 函数指针导出 + C# P/Invoke 绑定）
//
//  桥接方式
//  --------------------------------------------------------------------------
//  * .NET 7+ 推荐通过 NativeAOT 导出 `[UnmanagedCallersOnly]` 函数，签名为
//    `int32(const char* argsJson, char** outJson)`；DotNetFunction 直接调用该
//    函数指针，并由 ASLBridge_FreeString 风格释放返回文本；
//  * 若要嵌入 CoreCLR，DotNetHost 按 hostfxr.dll / libhostfxr.so 动态解析
//    hostfxr_initialize_for_runtime_config、hostfxr_get_runtime_delegate、
//    hostfxr_close，再加载程序集并取函数指针；
//  * CSharpBindingEmitter 从 BridgeRegistry 描述符生成 C# P/Invoke 与强类型
//    封装源码，供托管侧直接调用 ASL 导出的 C ABI。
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

namespace ASL::Bridge::DotNet
{
    /// <summary>NativeAOT 导出的 JSON 调用签名（返回 0 表示成功）。</summary>
    using ManagedJsonExport = std::int32_t (*)(const char* argsJson, char** outJson);

    /// <summary>把 managed 导出函数释放的 JSON 文本释放掉的签名。</summary>
    using ManagedFreeExport = void (*)(char*);

    /// <summary>hostfxr 初始化函数签名。</summary>
    using HostFxrInitialize = std::int32_t (*)(const char*, void*, void*, void**);
    /// <summary>hostfxr 获取运行时委托签名。</summary>
    using HostFxrGetDelegate = std::int32_t (*)(void*, std::int32_t, void**);
    /// <summary>hostfxr 关闭签名。</summary>
    using HostFxrClose = void (*)(void*);
    /// <summary>load_assembly_and_get_function_pointer 委托签名。</summary>
    using LoadAssemblyAndGetFunctionPointer = std::int32_t (*)(
        const char*, const char*, const char*, const char*, void*, void**);

    /// <summary>动态解析的 hostfxr API 表。</summary>
    struct DotNetHostApi final
    {
        /// <summary>清空全部函数指针。</summary>
        void Clear() noexcept { std::memset(this, 0, sizeof(*this)); }

        /// <summary>从 hostfxr 动态库解析符号。</summary>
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
            ok &= load("hostfxr_initialize_for_runtime_config",
                       reinterpret_cast<void*&>(initializeForRuntimeConfig));
            ok &= load("hostfxr_get_runtime_delegate",
                       reinterpret_cast<void*&>(getRuntimeDelegate));
            ok &= load("hostfxr_close", reinterpret_cast<void*&>(close));
            if (!ok) { Clear(); return false; }
            return true;
        }

        /// <summary>初始化上下文。</summary>
        HostFxrInitialize initializeForRuntimeConfig = nullptr;
        /// <summary>获取运行时委托。</summary>
        HostFxrGetDelegate getRuntimeDelegate = nullptr;
        /// <summary>关闭上下文。</summary>
        HostFxrClose close = nullptr;
    };

    /// <summary>调用 NativeAOT 导出函数的安全封装。</summary>
    class DotNetFunction final
    {
    public:
        /// <summary>包装托管导出函数与配套释放函数。</summary>
        /// <param name="invoke">JSON 调用入口。</param>
        /// <param name="freeText">返回文本释放函数（可为 nullptr，此时使用 std::free）。</param>
        DotNetFunction(ManagedJsonExport invoke, ManagedFreeExport freeText = nullptr) noexcept
            : invoke_(invoke), free_(freeText) {}

        /// <summary>判断是否可调用。</summary>
        /// <returns>入口非空返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return invoke_ != nullptr; }

        /// <summary>以 BridgeValue 参数调用托管函数。</summary>
        /// <param name="args">参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool Call(const BridgeValue* args, SizeType count,
                                BridgeValue& output, BridgeError& error) const
        {
            if (invoke_ == nullptr)
            {
                error = BridgeError(BridgeStatus::Unsupported,
                                    String("managed export is null"), String("DotNet"));
                return false;
            }
            BridgeValue::ArrayStorage values;
            if (args != nullptr) { values.assign(args, args + count); }
            const String input = BridgeValue(std::move(values)).ToJsonText();
            char* outJson = nullptr;
            const std::int32_t status = invoke_(input.CStr(), &outJson);
            if (status != 0)
            {
                StringBuilder message;
                message.Append("managed export returned status ");
                message.Append(static_cast<Int64>(status));
                error = BridgeError(BridgeStatus::RuntimeError, message.ToStringMove(),
                                    String("DotNet"));
                if (outJson != nullptr) { Release(outJson); }
                return false;
            }
            if (outJson == nullptr)
            {
                output = BridgeValue::Null();
                return true;
            }
            const bool ok = BridgeValue::FromJsonText(String(outJson), output, error);
            Release(outJson);
            return ok;
        }

    private:
        /// <summary>按托管侧约定释放文本。</summary>
        /// <param name="text">托管侧分配的字符串。</param>
        void Release(char* text) const noexcept
        {
            if (free_ != nullptr) { free_(text); }
            else { std::free(text); }
        }

        /// <summary>JSON 调用入口。</summary>
        ManagedJsonExport invoke_;
        /// <summary>配套释放入口。</summary>
        ManagedFreeExport free_;
    };

    /// <summary>.NET hostfxr 宿主加载器（用于嵌入 CoreCLR 取委托）。</summary>
    class DotNetHost final
    {
    public:
        /// <summary>析构时关闭 hostfxr 上下文。</summary>
        ~DotNetHost() { Shutdown(); }

        /// <summary>禁止拷贝。</summary>
        DotNetHost(const DotNetHost&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        DotNetHost& operator=(const DotNetHost&) = delete;

        /// <summary>加载 hostfxr 并按 runtimeconfig.json 初始化运行时。</summary>
        /// <param name="runtimeConfigPath">runtimeconfig.json 路径。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        bool Initialize(const String& runtimeConfigPath, BridgeError& error)
        {
            if (context_ != nullptr) { return true; }
            std::vector<String> candidates;
            const char* envDll = std::getenv("ASL_BRIDGE_DOTNET_HOSTFXR");
            if (envDll != nullptr && envDll[0] != '\0') { candidates.emplace_back(envDll); }
            candidates.emplace_back("hostfxr.dll");
            candidates.emplace_back("libhostfxr.so");
            bool loaded = false;
            for (const String& name : candidates)
            {
                if (library_.Open(name, error)) { loaded = true; break; }
            }
            if (!loaded) { return false; }
            if (!api_.Resolve(library_, error)) { library_.Close(); return false; }
            const std::int32_t rc = api_.initializeForRuntimeConfig(
                runtimeConfigPath.CStr(), nullptr, nullptr, &context_);
            if (rc != 0 || context_ == nullptr)
            {
                StringBuilder message;
                message.Append("hostfxr_initialize_for_runtime_config failed: ");
                message.Append(static_cast<Int64>(rc));
                error = BridgeError(BridgeStatus::RuntimeError, message.ToStringMove(),
                                    String("DotNet"));
                library_.Close();
                api_.Clear();
                return false;
            }
            return true;
        }

        /// <summary>关闭运行时上下文。</summary>
        void Shutdown()
        {
            if (context_ != nullptr && api_.close != nullptr)
            {
                api_.close(context_);
                context_ = nullptr;
            }
            api_.Clear();
            library_.Close();
        }

        /// <summary>取得 load_assembly_and_get_function_pointer 委托。</summary>
        /// <param name="error">输出错误。</param>
        /// <returns>委托函数指针；失败返回 nullptr。</returns>
        [[nodiscard]] LoadAssemblyAndGetFunctionPointer GetAssemblyLoader(BridgeError& error)
        {
            if (context_ == nullptr)
            {
                error = BridgeError(BridgeStatus::Unsupported,
                                    String(".NET host is not initialized"), String("DotNet"));
                return nullptr;
            }
            void* delegate = nullptr;
            // hdt_load_assembly_and_get_function_pointer = 7
            const std::int32_t rc = api_.getRuntimeDelegate(context_, 7, &delegate);
            if (rc != 0 || delegate == nullptr)
            {
                error = BridgeError(BridgeStatus::RuntimeError,
                                    String("hostfxr_get_runtime_delegate failed"), String("DotNet"));
                return nullptr;
            }
            LoadAssemblyAndGetFunctionPointer result = nullptr;
            std::memcpy(&result, &delegate, sizeof(result));
            return result;
        }

    private:
        /// <summary>hostfxr 库。</summary>
        BridgeDynamicLibrary library_;
        /// <summary>hostfxr API。</summary>
        DotNetHostApi api_;
        /// <summary>hostfxr 上下文。</summary>
        void* context_ = nullptr;
    };

    /// <summary>从函数注册表生成 C# P/Invoke 与调用封装源码。</summary>
    class CSharpBindingEmitter final
    {
    public:
        /// <summary>生成完整 C# 源文件文本。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <param name="className">生成的静态类名。</param>
        /// <returns>UTF-8 C# 源码。</returns>
        [[nodiscard]] static String Emit(const BridgeRegistry& registry,
                                         const String& className = String("AslBridge"))
        {
            StringBuilder b;
            b.Append("// Generated by ASL::Bridge::DotNet::CSharpBindingEmitter\n");
            b.Append("using System;\nusing System.Runtime.InteropServices;\n\n");
            b.Append("public static class ");
            b.Append(className);
            b.Append("\n{\n");
            b.Append("    private const string LibraryName = \"asl_bridge\";\n");
            b.Append("    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]\n");
            b.Append("    private static extern int ASLBridge_CallJson(IntPtr runtime, string name, string argsJson, out IntPtr result);\n");
            b.Append("    [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]\n");
            b.Append("    private static extern void ASLBridge_FreeString(IntPtr text);\n\n");
            b.Append("    private static readonly IntPtr Runtime = IntPtr.Zero;\n\n");
            for (const auto descriptor : registry.Descriptors())
            {
                b.Append("    /// <summary>");
                b.Append(descriptor->description.IsEmpty() ? descriptor->name : descriptor->description);
                b.Append("</summary>\n");
                b.Append("    public static string ");
                b.Append(descriptor->name);
                b.Append("(string argsJson)\n    {\n");
                b.Append("        int status = ASLBridge_CallJson(Runtime, \"");
                b.Append(descriptor->name);
                b.Append("\", argsJson, out IntPtr result);\n");
                b.Append("        if (status != 0) { throw new InvalidOperationException(\"ASL bridge status \" + status); }\n");
                b.Append("        try { return Marshal.PtrToStringUTF8(result) ?? \"null\"; }\n");
                b.Append("        finally { ASLBridge_FreeString(result); }\n");
                b.Append("    }\n\n");
            }
            b.Append("}\n");
            return b.ToStringMove();
        }
    };
}
