#pragma once

// ============================================================================
//  Bridge/Java/JavaBridge.h
//  JVM JNI 动态桥接（jvm.dll / libjvm.so）
//
//  桥接方式
//  --------------------------------------------------------------------------
//  * 动态加载 JVM 共享库并解析 JNI_CreateJavaVM / JNI_GetCreatedJavaVMs；
//  * JniBridge 负责本地线程附着、类查找、方法调用与 jstring ↔ BridgeValue 编组；
//  * JavaBindingEmitter 依据 BridgeRegistry 生成 Java 侧 JNA 接口源码；
//  * 不依赖 ASL::Scripting 主库虚拟机，也不要求编译期安装 JDK 头文件。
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

namespace ASL::Bridge::Java
{
    /// <summary>JNI 不透明类型别名（布局与 jni.h 一致）。</summary>
    struct JvmTag;
    /// <summary>JavaVM 指针。</summary>
    using JvmHandle = JvmTag*;
    /// <summary>JNIEnv 指针。</summary>
    using JniEnvHandle = void*;
    /// <summary>JNI 对象引用（局部或全局）。</summary>
    using JObject = void*;
    /// <summary>JNI 类引用。</summary>
    using JClass = JObject;
    /// <summary>JNI 字符串引用。</summary>
    using JString = JObject;
    /// <summary>JNI 方法 ID。</summary>
    using JMethodId = void*;
    /// <summary>JNI 布尔类型。</summary>
    using JBoolean = unsigned char;

    /// <summary>JNI 调用接口函数表布局（与 JNINativeInterface_ 前部兼容）。</summary>
    struct JniFunctions final
    {
        /// <summary>保留槽。</summary>
        void* reserved0[4];
        /// <summary>查找类。</summary>
        JClass (*findClass)(JniEnvHandle, const char*);
        /// <summary>从 UTF-8 创建字符串。</summary>
        JString (*newStringUTF)(JniEnvHandle, const char*);
        /// <summary>取字符串 UTF-8 长度。</summary>
        UInt32 (*getStringUTFLength)(JniEnvHandle, JString);
        /// <summary>取字符串 UTF-8 字符。</summary>
        const char* (*getStringUTFChars)(JniEnvHandle, JString, JBoolean*);
        /// <summary>释放 UTF-8 字符。</summary>
        void (*releaseStringUTFChars)(JniEnvHandle, JString, const char*);
        /// <summary>调用静态 void 方法。</summary>
        void (*callStaticVoidMethodV)(JniEnvHandle, JClass, JMethodId, void*);
        /// <summary>调用静态对象方法（varargs 版）。</summary>
        JObject (*callStaticObjectMethod)(JniEnvHandle, JClass, JMethodId, ...);
        /// <summary>查找静态方法。</summary>
        JMethodId (*getStaticMethodID)(JniEnvHandle, JClass, const char*, const char*);
        /// <summary>查找实例方法。</summary>
        JMethodId (*getMethodID)(JniEnvHandle, JClass, const char*, const char*);
        /// <summary>创建字符串对象。</summary>
        JObject (*newObjectV)(JniEnvHandle, JClass, JMethodId, void*);
        /// <summary>删除局部引用。</summary>
        void (*deleteLocalRef)(JniEnvHandle, JObject);
        /// <summary>检查是否抛出异常。</summary>
        JBoolean (*exceptionCheck)(JniEnvHandle);
        /// <summary>清空异常。</summary>
        void (*exceptionClear)(JniEnvHandle);
        /// <summary>描述异常。</summary>
        void (*exceptionDescribe)(JniEnvHandle);
    };

    /// <summary>JVM 接口函数表布局（与 JNIInvokeInterface_ 一致）。</summary>
    struct JvmFunctions final
    {
        /// <summary>保留槽。</summary>
        void* reserved0[3];
        /// <summary>销毁 JVM。</summary>
        Int32 (*destroyJavaVM)(JvmHandle);
        /// <summary>附着当前线程。</summary>
        Int32 (*attachCurrentThread)(JvmHandle, void**, void*);
        /// <summary>分离当前线程。</summary>
        Int32 (*detachCurrentThread)(JvmHandle);
        /// <summary>取得 JNIEnv。</summary>
        Int32 (*getEnv)(JvmHandle, void**, Int32);
        /// <summary>附着为守护线程。</summary>
        Int32 (*attachCurrentThreadAsDaemon)(JvmHandle, void**, void*);
    };

    /// <summary>动态解析的 JNI 入口。</summary>
    struct JniApi final
    {
        /// <summary>清空函数指针。</summary>
        void Clear() noexcept { std::memset(this, 0, sizeof(*this)); }

        /// <summary>从 jvm 动态库解析创建入口。</summary>
        /// <param name="library">已加载库。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        bool Resolve(const BridgeDynamicLibrary& library, BridgeError& error)
        {
            Clear();
            void* create = library.ResolveRaw("JNI_CreateJavaVM", error);
            if (create == nullptr) { return false; }
            std::memcpy(&createJavaVm, &create, sizeof(createJavaVm));
            return true;
        }

        /// <summary>入口是否就绪。</summary>
        /// <returns>createJavaVm 非空返回 true。</returns>
        [[nodiscard]] bool Ready() const noexcept { return createJavaVm != nullptr; }

        /// <summary>创建 JVM 的函数指针。</summary>
        Int32 (*createJavaVm)(JvmHandle*, void**, void*) = nullptr;
    };

    /// <summary>JVM 宿主与 JNI 调用桥。</summary>
    class JniBridge final
    {
    public:
        /// <summary>析构时销毁 JVM 并卸载库。</summary>
        ~JniBridge() { Shutdown(); }

        /// <summary>禁止拷贝。</summary>
        JniBridge(const JniBridge&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        JniBridge& operator=(const JniBridge&) = delete;

        /// <summary>动态加载 JVM 并创建虚拟机。</summary>
        /// <param name="classPath">classpath 选项文本（如 "-Djava.class.path=."）。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        bool Initialize(const String& classPath, BridgeError& error)
        {
            if (jvm_ != nullptr) { return true; }
            std::vector<String> candidates;
            const char* envDll = std::getenv("ASL_BRIDGE_JVM_DLL");
            if (envDll != nullptr && envDll[0] != '\0') { candidates.emplace_back(envDll); }
            candidates.emplace_back("jvm.dll");
            candidates.emplace_back("libjvm.so");
            bool loaded = false;
            for (const String& name : candidates)
            {
                if (library_.Open(name, error)) { loaded = true; break; }
            }
            if (!loaded) { return false; }
            if (!api_.Resolve(library_, error)) { library_.Close(); return false; }
            struct VanillaInitArgs
            {
                void* reserved;
                void* properties;
                void* unused;
                const char* options[2];
                Int32 optionCount;
            };
            VanillaInitArgs args{};
            args.options[0] = classPath.CStr();
            args.optionCount = classPath.IsEmpty() ? 0 : 1;
            void* env = nullptr;
            const Int32 rc = api_.createJavaVm(&jvm_, &env, &args);
            if (rc != 0 || jvm_ == nullptr)
            {
                error = BridgeError(BridgeStatus::RuntimeError,
                                    String("JNI_CreateJavaVM failed"), String("Java"));
                library_.Close();
                api_.Clear();
                return false;
            }
            env_ = env;
            std::memcpy(&functions_, *reinterpret_cast<JniFunctions**>(env), sizeof(functions_));
            std::memcpy(&jvmFunctions_, *reinterpret_cast<JvmFunctions**>(jvm_), sizeof(jvmFunctions_));
            return true;
        }

        /// <summary>销毁 JVM 并卸载库。</summary>
        void Shutdown()
        {
            if (jvm_ != nullptr && jvmFunctions_.destroyJavaVM != nullptr)
            {
                (void)jvmFunctions_.destroyJavaVM(jvm_);
                jvm_ = nullptr;
                env_ = nullptr;
            }
            functions_ = JniFunctions{};
            jvmFunctions_ = JvmFunctions{};
            api_.Clear();
            library_.Close();
        }

        /// <summary>判断是否已初始化。</summary>
        /// <returns>JVM 句柄非空返回 true。</returns>
        [[nodiscard]] bool IsInitialized() const noexcept { return jvm_ != nullptr; }

        /// <summary>调用 Java 静态方法（参数为字符串，返回字符串）。</summary>
        /// <param name="className">完整类名（斜杠分隔，如 "java/lang/String"）。</param>
        /// <param name="methodName">方法名。</param>
        /// <param name="signature">JNI 方法签名。</param>
        /// <param name="argument">UTF-8 字符串参数。</param>
        /// <param name="output">输出字符串。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool CallStaticString(const String& className, const String& methodName,
                                            const String& signature, const String& argument,
                                            String& output, BridgeError& error)
        {
            if (env_ == nullptr || functions_.findClass == nullptr)
            {
                error = BridgeError(BridgeStatus::Unsupported,
                                    String("JVM is not initialized"), String("Java"));
                return false;
            }
            JClass cls = functions_.findClass(env_, className.CStr());
            if (cls == nullptr)
            {
                ConsumeException(error, "JNI class not found");
                return false;
            }
            JMethodId method = functions_.getStaticMethodID(
                env_, cls, methodName.CStr(), signature.CStr());
            if (method == nullptr)
            {
                functions_.deleteLocalRef(env_, cls);
                ConsumeException(error, "JNI static method not found");
                return false;
            }
            JString arg = functions_.newStringUTF(env_, argument.CStr());
            JObject result = functions_.callStaticObjectMethod(env_, cls, method, arg);
            functions_.deleteLocalRef(env_, arg);
            functions_.deleteLocalRef(env_, cls);
            if (result == nullptr || functions_.exceptionCheck(env_) != 0)
            {
                ConsumeException(error, "JNI static call failed");
                return false;
            }
            const char* utf8 = functions_.getStringUTFChars(
                env_, static_cast<JString>(result), nullptr);
            if (utf8 == nullptr)
            {
                functions_.deleteLocalRef(env_, result);
                ConsumeException(error, "JNI string read failed");
                return false;
            }
            output = String(utf8);
            functions_.releaseStringUTFChars(env_, static_cast<JString>(result), utf8);
            functions_.deleteLocalRef(env_, result);
            return true;
        }

        /// <summary>把 BridgeValue 编组为 Java 字符串（JSON 文本）。</summary>
        /// <param name="value">源中立值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>新建 JNI 局部字符串引用。</returns>
        [[nodiscard]] JString ToJString(const BridgeValue& value, BridgeError& error) const
        {
            if (env_ == nullptr)
            {
                error = BridgeError(BridgeStatus::Unsupported,
                                    String("JVM is not initialized"), String("Java"));
                return nullptr;
            }
            return functions_.newStringUTF(env_, value.ToJsonText().CStr());
        }

        /// <summary>把 Java 字符串（JSON 文本）编组为 BridgeValue。</summary>
        /// <param name="text">JNI 字符串引用。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool FromJString(JString text, BridgeValue& output, BridgeError& error) const
        {
            if (text == nullptr)
            {
                output = BridgeValue::Null();
                return true;
            }
            const char* utf8 = functions_.getStringUTFChars(env_, text, nullptr);
            if (utf8 == nullptr)
            {
                ConsumeException(error, "JNI string read failed");
                return false;
            }
            const bool ok = BridgeValue::FromJsonText(String(utf8), output, error);
            functions_.releaseStringUTFChars(env_, text, utf8);
            return ok;
        }

    private:
        /// <summary>读取并清空 JNI 异常。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="context">操作上下文。</param>
        void ConsumeException(BridgeError& error, const char* context) const
        {
            String message(context);
            if (functions_.exceptionCheck != nullptr && functions_.exceptionCheck(env_) != 0)
            {
                message += String(" (Java exception pending)");
                functions_.exceptionClear(env_);
            }
            error = BridgeError(BridgeStatus::RuntimeError, message, String("Java"));
        }

        /// <summary>JVM 动态库。</summary>
        BridgeDynamicLibrary library_;
        /// <summary>JNI 入口。</summary>
        JniApi api_;
        /// <summary>JVM 句柄。</summary>
        JvmHandle jvm_ = nullptr;
        /// <summary>当前线程 JNIEnv。</summary>
        JniEnvHandle env_ = nullptr;
        /// <summary>JNI 函数表。</summary>
        JniFunctions functions_{};
        /// <summary>JVM 函数表。</summary>
        JvmFunctions jvmFunctions_{};
    };

    /// <summary>从 BridgeRegistry 生成 Java JNA 接口源码。</summary>
    class JavaBindingEmitter final
    {
    public:
        /// <summary>生成 Java 接口源码。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <param name="packageName">包名。</param>
        /// <returns>UTF-8 Java 源码。</returns>
        [[nodiscard]] static String Emit(const BridgeRegistry& registry,
                                         const String& packageName = String("asl.bridge"))
        {
            StringBuilder b;
            b.Append("// Generated by ASL::Bridge::Java::JavaBindingEmitter\n");
            b.Append("package ");
            b.Append(packageName);
            b.Append(";\n\n");
            b.Append("import com.sun.jna.Library;\nimport com.sun.jna.Native;\n");
            b.Append("import com.sun.jna.Pointer;\n\n");
            b.Append("public interface AslBridge extends Library {\n");
            b.Append("    AslBridge INSTANCE = Native.load(\"asl_bridge\", AslBridge.class);\n");
            b.Append("    int ASLBridge_CallJson(Pointer runtime, String name, String argsJson, Pointer[] outJson);\n");
            b.Append("    void ASLBridge_FreeString(Pointer text);\n\n");
            for (const auto descriptor : registry.Descriptors())
            {
                b.Append("    // ");
                b.Append(descriptor->name);
                b.Append(": ");
                b.Append(descriptor->description.IsEmpty() ? String("ASL bridge function")
                                                          : descriptor->description);
                b.Append("\n");
            }
            b.Append("}\n");
            return b.ToStringMove();
        }
    };
}
