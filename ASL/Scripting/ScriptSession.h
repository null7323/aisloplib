#pragma once

// ============================================================================
//  ASL/Scripting/ScriptSession.h
//  命名脚本会话 —— 维护多份已编译模块，支持按名重跑与跨模块函数调用
//
//  用途
//  --------------------------------------------------------------------------
//  宿主应用可以把若干段脚本按名字装入同一会话：库脚本先定义函数，入口脚本
//  再调用它们；会话保留唯一 ScriptEngine，全局状态在模块之间共享。模块编译
//  成功后常驻内存，可反复 Execute / Call 而不重新编译。
//
//  失败语义
//  --------------------------------------------------------------------------
//  * Load 编译失败时返回 false，不注册也不覆盖同名模块，error 给出首条诊断；
//  * Execute / Call 遇到未注册名字返回 false 并在 error 说明；
//  * Remove 仅移除指定名字，成功移除返回 true。
// ============================================================================

#include "BytecodeDiff.h"
#include "ScriptEngine.h"

#include <memory>

namespace ASL::Scripting
{
    /// <summary>命名脚本模块会话。</summary>
    class ScriptSession final
    {
    public:
        /// <summary>构造会话并创建内部脚本引擎。</summary>
        ScriptSession()
            : engine_(new ScriptEngine())
        {
        }

        /// <summary>取底层脚本引擎（可注册宿主函数或宿主全局）。</summary>
        /// <returns>脚本引擎引用。</returns>
        [[nodiscard]] ScriptEngine& Engine() noexcept { return *engine_; }

        /// <summary>取底层脚本引擎（只读）。</summary>
        /// <returns>脚本引擎常量引用。</returns>
        [[nodiscard]] const ScriptEngine& Engine() const noexcept { return *engine_; }

        /// <summary>装入并编译一个命名脚本；编译失败时不注册。</summary>
        /// <param name="name">模块名。</param>
        /// <param name="source">脚本源码。</param>
        /// <param name="language">语言前端。</param>
        /// <param name="error">可选输出：失败原因。</param>
        /// <returns>编译并注册成功返回 true。</returns>
        bool Load(const String& name, StringView source,
                  ScriptLanguage language = ScriptLanguage::JavaScript,
                  String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            ScriptModule compiled = engine_->Compile(language, source);
            if (!compiled.Success)
            {
                if (error != nullptr) { *error = FirstDiagnostic(compiled); }
                return false;
            }
            Entry entry;
            entry.Name = name;
            entry.Language = language;
            entry.Module = std::move(compiled);
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Name == name)
                {
                    entries_[i] = std::move(entry);
                    return true;
                }
            }
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>执行已注册模块。</summary>
        /// <param name="name">模块名。</param>
        /// <param name="result">输出：执行结果。</param>
        /// <param name="error">可选输出：模块不存在时的错误。</param>
        /// <returns>执行成功返回 true。</returns>
        bool Execute(const String& name, ScriptResult& result, String* error = nullptr)
        {
            const Entry* entry = Find(name);
            if (entry == nullptr)
            {
                result = ScriptResult();
                if (error != nullptr) { *error = MissingMessage(name); }
                return false;
            }
            return engine_->Execute(entry->Module, result);
        }

        /// <summary>按模块名与函数名调用脚本函数。</summary>
        /// <param name="moduleName">模块名。</param>
        /// <param name="functionName">全局函数名。</param>
        /// <param name="arguments">实参数组。</param>
        /// <param name="result">输出：调用结果。</param>
        /// <param name="error">可选输出：模块不存在时的错误。</param>
        /// <returns>调用成功返回 true。</returns>
        bool Call(const String& moduleName, StringView functionName,
                  const Collections::List<ScriptValue>& arguments,
                  ScriptResult& result, String* error = nullptr)
        {
            const Entry* entry = Find(moduleName);
            if (entry == nullptr)
            {
                result = ScriptResult();
                if (error != nullptr) { *error = MissingMessage(moduleName); }
                return false;
            }
            std::vector<ScriptValue> values;
            values.reserve(arguments.Count());
            for (SizeType i = 0; i < arguments.Count(); ++i)
            {
                values.push_back(arguments[i]);
            }
            return engine_->InvokeByName(entry->Module, functionName, values, result);
        }

        /// <summary>判断是否存在指定名字的模块。</summary>
        /// <param name="name">模块名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Has(const String& name) const noexcept
        {
            return Find(name) != nullptr;
        }

        /// <summary>移除指定名字的模块。</summary>
        /// <param name="name">模块名。</param>
        /// <returns>找到并移除返回 true。</returns>
        bool Remove(const String& name)
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Name == name)
                {
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>按注册顺序列出全部模块名。</summary>
        /// <returns>模块名列表。</returns>
        [[nodiscard]] Collections::List<String> Names() const
        {
            Collections::List<String> names;
            for (const Entry& entry : entries_) { names.PushBack(entry.Name); }
            return names;
        }

        /// <summary>取已注册模块的编译产物。</summary>
        /// <param name="name">模块名。</param>
        /// <returns>模块指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const ScriptModule* Module(const String& name) const noexcept
        {
            const Entry* entry = Find(name);
            return entry == nullptr ? nullptr : &entry->Module;
        }

        /// <summary>取已注册模块数量。</summary>
        /// <returns>模块数。</returns>
        [[nodiscard]] SizeType ModuleCount() const noexcept { return entries_.size(); }

        /// <summary>清空全部模块并重建空白引擎。</summary>
        void Reset()
        {
            entries_.clear();
            engine_.reset(new ScriptEngine());
        }

        /// <summary>生成模块的紧凑规模描述。</summary>
        /// <param name="module">编译产物。</param>
        /// <returns>形如 "chunks=1 instructions=12 constants=3 names=5" 的文本。</returns>
        [[nodiscard]] static String Describe(const ScriptModule& module)
        {
            SizeType instructions = 0;
            SizeType constants = 0;
            for (SizeType i = 0; i < module.Chunks.Count(); ++i)
            {
                instructions += module.Chunks[i].Code.Count();
                constants += module.Chunks[i].Constants.Count();
            }
            String text("chunks=");
            AppendSize(text, module.Chunks.Count());
            text.Append(String(" instructions="));
            AppendSize(text, instructions);
            text.Append(String(" constants="));
            AppendSize(text, constants);
            text.Append(String(" names="));
            AppendSize(text, module.Names.Count());
            return text;
        }

    private:
        /// <summary>会话条目：模块名 + 语言 + 编译产物。</summary>
        struct Entry final
        {
            /// <summary>模块名。</summary>
            String Name;
            /// <summary>语言前端。</summary>
            ScriptLanguage Language = ScriptLanguage::JavaScript;
            /// <summary>编译产物。</summary>
            ScriptModule Module;
        };

        /// <summary>内部引擎。</summary>
        std::unique_ptr<ScriptEngine> engine_;
        /// <summary>已注册模块（按注册顺序）。</summary>
        std::vector<Entry> entries_;

        /// <summary>按名查找条目。</summary>
        /// <param name="name">模块名。</param>
        /// <returns>命中条目指针，否则 nullptr。</returns>
        [[nodiscard]] const Entry* Find(const String& name) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.Name == name) { return &entry; }
            }
            return nullptr;
        }

        /// <summary>构造模块缺失错误消息。</summary>
        /// <param name="name">模块名。</param>
        /// <returns>可读错误文本。</returns>
        [[nodiscard]] static String MissingMessage(const String& name)
        {
            String text("script module not found: ");
            text.Append(name);
            return text;
        }

        /// <summary>提取首条编译诊断。</summary>
        /// <param name="module">编译产物。</param>
        /// <returns>错误描述。</returns>
        [[nodiscard]] static String FirstDiagnostic(const ScriptModule& module)
        {
            if (module.Diagnostics.IsEmpty()) { return String("compile failed"); }
            const ScriptDiagnostic& first = module.Diagnostics.Front();
            String text("compile error at ");
            AppendSize(text, static_cast<SizeType>(first.Line));
            text.PushBack(':');
            AppendSize(text, static_cast<SizeType>(first.Column));
            text.Append(String(": "));
            text.Append(first.Message);
            return text;
        }

        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendSize(String& output, SizeType value)
        {
            char buffer[24];
            int count = 0;
            SizeType current = value;
            do
            {
                buffer[count++] = static_cast<char>('0' + current % 10);
                current /= 10;
            } while (current > 0);
            while (count > 0) { output.PushBack(buffer[--count]); }
        }
    };
}  // namespace ASL::Scripting
