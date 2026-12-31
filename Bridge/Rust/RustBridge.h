#pragma once

// ============================================================================
//  Bridge/Rust/RustBridge.h
//  Rust FFI 桥接（ABI 类型映射 + extern "C" 绑定生成 + cdylib 动态加载）
//
//  约定
//  --------------------------------------------------------------------------
//  * Rust 侧导出 `#[no_mangle] pub extern "C" fn asl_call(args_json: *const c_char,
//    out_json: *mut *mut c_char) -> i32`；字符串用 CString::into_raw 交出所有权，
//    C++ 侧通过配套 `asl_free` 函数释放；
//  * RustAbiMapper 把 BridgeValueKind 映射到 Rust FFI 类型；
//  * RustBindingEmitter 从 BridgeRegistry 生成强类型 Rust 调用封装源码。
// ============================================================================

#include "../Core/BridgeDynamicLibrary.h"
#include "../Core/BridgeError.h"
#include "../Core/BridgeRegistry.h"
#include "../Core/BridgeValue.h"

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <cstddef>
#include <utility>

namespace ASL::Bridge::Rust
{
    /// <summary>Rust cdylib 导出的 JSON 调用签名。</summary>
    using RustJsonExport = std::int32_t (*)(const char* argsJson, char** outJson);
    /// <summary>Rust cdylib 导出的字符串释放签名。</summary>
    using RustFreeExport = void (*)(char*);

    /// <summary>中立值类型到 Rust FFI 类型的静态映射。</summary>
    class RustAbiMapper final
    {
    public:
        /// <summary>取得类型对应的 Rust 表示名。</summary>
        /// <param name="kind">BridgeValueKind。</param>
        /// <returns>Rust 类型文本。</returns>
        [[nodiscard]] static const char* RustType(BridgeValueKind kind) noexcept
        {
            switch (kind)
            {
            case BridgeValueKind::Null:    return "()";
            case BridgeValueKind::Boolean: return "bool";
            case BridgeValueKind::Integer: return "i64";
            case BridgeValueKind::Float:   return "f64";
            case BridgeValueKind::String:  return "String";
            case BridgeValueKind::Bytes:   return "Vec<u8>";
            case BridgeValueKind::Array:   return "Vec<serde_json::Value>";
            case BridgeValueKind::Object:  return "serde_json::Map<String, serde_json::Value>";
            case BridgeValueKind::Handle:  return "u64";
            default:                       return "serde_json::Value";
            }
        }

        /// <summary>取得类型对应的 C ABI 表示名。</summary>
        /// <param name="kind">BridgeValueKind。</param>
        /// <returns>C 类型文本。</returns>
        [[nodiscard]] static const char* CAbiType(BridgeValueKind kind) noexcept
        {
            switch (kind)
            {
            case BridgeValueKind::Boolean: return "int32_t";
            case BridgeValueKind::Integer: return "int64_t";
            case BridgeValueKind::Float:   return "double";
            case BridgeValueKind::Handle:  return "uint64_t";
            case BridgeValueKind::String:
            case BridgeValueKind::Bytes:   return "const char*";
            default:                       return "const char*";
            }
        }
    };

    /// <summary>调用 Rust cdylib 导出函数的安全封装。</summary>
    class RustFunction final
    {
    public:
        /// <summary>包装导出函数指针。</summary>
        /// <param name="invoke">JSON 调用入口。</param>
        /// <param name="freeText">Rust 侧释放入口。</param>
        RustFunction(RustJsonExport invoke, RustFreeExport freeText = nullptr) noexcept
            : invoke_(invoke), free_(freeText) {}

        /// <summary>判断是否可调用。</summary>
        /// <returns>入口非空返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return invoke_ != nullptr; }

        /// <summary>以 BridgeValue 参数调用 Rust 函数。</summary>
        /// <param name="args">参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool Call(const BridgeValue* args, SizeType count,
                                BridgeValue& output, BridgeError& error) const
        {
            if (invoke_ == nullptr)
            {
                error = BridgeError(BridgeStatus::Unsupported,
                                    String("Rust export is null"), String("Rust"));
                return false;
            }
            BridgeValue::ArrayStorage values;
            if (args != nullptr) { values.assign(args, args + count); }
            const String input = BridgeValue(std::move(values)).ToJsonText();
            char* outJson = nullptr;
            const std::int32_t status = invoke_(input.CStr(), &outJson);
            if (status != 0)
            {
                error = BridgeError(BridgeStatus::RuntimeError,
                                    String("Rust export returned non-zero status"), String("Rust"));
                if (outJson != nullptr) { Release(outJson); }
                return false;
            }
            if (outJson == nullptr) { output = BridgeValue::Null(); return true; }
            const bool ok = BridgeValue::FromJsonText(String(outJson), output, error);
            Release(outJson);
            return ok;
        }

    private:
        /// <summary>释放 Rust 侧字符串。</summary>
        /// <param name="text">字符串指针。</param>
        void Release(char* text) const noexcept
        {
            if (free_ != nullptr) { free_(text); }
        }

        /// <summary>JSON 调用入口。</summary>
        RustJsonExport invoke_;
        /// <summary>字符串释放入口。</summary>
        RustFreeExport free_;
    };

    /// <summary>从 BridgeRegistry 生成 Rust extern "C" 绑定源码。</summary>
    class RustBindingEmitter final
    {
    public:
        /// <summary>生成 Rust 源文件文本。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>UTF-8 Rust 源码。</returns>
        [[nodiscard]] static String Emit(const BridgeRegistry& registry)
        {
            StringBuilder b;
            b.Append("// Generated by ASL::Bridge::Rust::RustBindingEmitter\n");
            b.Append("use std::ffi::{CStr, CString};\nuse std::os::raw::{c_char, c_int};\n\n");
            b.Append("extern \"C\" {\n");
            b.Append("    fn ASLBridge_CallJson(runtime: *mut std::ffi::c_void, name: *const c_char, args_json: *const c_char, out_json: *mut *mut c_char) -> c_int;\n");
            b.Append("    fn ASLBridge_FreeString(text: *mut c_char);\n");
            b.Append("}\n\n");
            for (const auto descriptor : registry.Descriptors())
            {
                b.Append("/// ");
                b.Append(descriptor->description.IsEmpty() ? descriptor->name : descriptor->description);
                b.Append("\npub fn call_");
                b.Append(descriptor->name);
                b.Append("(args_json: &str) -> Result<String, c_int> {\n");
                b.Append("    let name = CString::new(\"");
                b.Append(descriptor->name);
                b.Append("\").unwrap();\n");
                b.Append("    let args = CString::new(args_json).unwrap();\n");
                b.Append("    let mut out: *mut c_char = std::ptr::null_mut();\n");
                b.Append("    let status = unsafe { ASLBridge_CallJson(std::ptr::null_mut(), name.as_ptr(), args.as_ptr(), &mut out) };\n");
                b.Append("    if status != 0 { return Err(status); }\n");
                b.Append("    let text = unsafe { CStr::from_ptr(out) }.to_string_lossy().into_owned();\n");
                b.Append("    unsafe { ASLBridge_FreeString(out); }\n");
                b.Append("    Ok(text)\n}\n\n");
            }
            return b.ToStringMove();
        }
    };
}
