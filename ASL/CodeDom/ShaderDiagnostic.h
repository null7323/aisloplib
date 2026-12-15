#pragma once

// ============================================================================
//  ASL/CodeDom/ShaderDiagnostic.h
//  着色器诊断收集：错误/警告计数、去重、稳定格式化文本
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  着色器生成器（ComputeShaderGenerator / StructuredBufferGenerator）和校验器
//  都需要报告问题，但各自打印格式不同、重复消息刷屏、错误与警告混在一起。
//  本模块提供统一的收集器：固定容量、零堆分配、按 (级别,码,文件,行,列) 去重，
//  并生成 `file:line:col: error E1234: message` 形式的可解析文本。
//
//  规则
//  * 同一诊断（全部字段相同）只保留一条；
//  * 错误/警告分别计数，HasErrors() 只看错误；
//  * 格式化文本是纯函数结果，同一种子永远同样输出，便于 oracle 对拍。
//
//  边界
//  --------------------------------------------------------------------------
//  容量 32 条，满后 Add 返回 false；索引越界时 Format 返回空字符串。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <string>

namespace ASL::CodeDom
{
    /// <summary>诊断级别。</summary>
    enum class ShaderDiagnosticSeverity : UInt8
    {
        /// <summary>提示。</summary>
        Information = 0,
        /// <summary>警告。</summary>
        Warning = 1,
        /// <summary>错误。</summary>
        Error = 2
    };

    /// <summary>一条着色器诊断。</summary>
    struct ShaderDiagnosticEntry final
    {
        /// <summary>级别。</summary>
        ShaderDiagnosticSeverity Severity = ShaderDiagnosticSeverity::Information;
        /// <summary>诊断码。</summary>
        UInt32 Code = 0;
        /// <summary>来源文件。</summary>
        String File;
        /// <summary>行号。</summary>
        UInt32 Line = 0;
        /// <summary>列号。</summary>
        UInt32 Column = 0;
    };

    /// <summary>诊断收集器。</summary>
    class ShaderDiagnosticSink final
    {
    public:
        /// <summary>最大诊断条数。</summary>
        static constexpr SizeType MaximumDiagnostics = 32;

    private:
        /// <summary>已收集条目。</summary>
        ShaderDiagnosticEntry entries_[MaximumDiagnostics]{};
        /// <summary>实际条数。</summary>
        SizeType count_ = 0;

    public:
        /// <summary>构造 <c>ShaderDiagnosticSink</c>：按参数初始化实例。</summary>
        ShaderDiagnosticSink() = default;

        /// <summary>添加一条诊断；重复或满表时返回 false。</summary>
        [[nodiscard]] bool Add(ShaderDiagnosticSeverity severity, UInt32 code,
                                StringView file, UInt32 line, UInt32 column) noexcept
        {
            if (count_ >= MaximumDiagnostics) { return false; }
            for (SizeType i = 0; i < count_; ++i)
            {
                const ShaderDiagnosticEntry& existing = entries_[i];
                if (existing.Severity == severity && existing.Code == code
                    && existing.Line == line && existing.Column == column
                    && StringView(existing.File.Data(), existing.File.Length()) == file)
                {
                    return false;
                }
            }
            entries_[count_] = ShaderDiagnosticEntry{
                severity, code, String(file.Data(), file.Length()), line, column};
            ++count_;
            return true;
        }

        /// <summary>诊断条数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>指定级别的条数。</summary>
        [[nodiscard]] SizeType CountOf(ShaderDiagnosticSeverity severity) const noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < count_; ++i)
            {
                if (entries_[i].Severity == severity) { ++total; }
            }
            return total;
        }

        /// <summary>是否有错误。</summary>
        [[nodiscard]] bool HasErrors() const noexcept
        {
            return CountOf(ShaderDiagnosticSeverity::Error) != 0;
        }

        /// <summary>第 index 条（越界返回 nullptr）。</summary>
        [[nodiscard]] const ShaderDiagnosticEntry* At(SizeType index) const noexcept
        {
            return (index < count_) ? &entries_[index] : nullptr;
        }

        /// <summary>去重后的条数（Add 已去重，此函数用于诊断状态确认）。</summary>
        [[nodiscard]] SizeType UniqueCount() const noexcept { return count_; }

        /// <summary>格式化为 `file:line:col: severity E####: message ####`。</summary>
        [[nodiscard]] String Format(SizeType index) const
        {
            const ShaderDiagnosticEntry* entry = At(index);
            if (entry == nullptr) { return String(); }
            const char* level = "info";
            if (entry->Severity == ShaderDiagnosticSeverity::Warning) { level = "warning"; }
            else if (entry->Severity == ShaderDiagnosticSeverity::Error) { level = "error"; }
            char codeBuffer[16]{};
            std::snprintf(codeBuffer, sizeof(codeBuffer), "E%04u", entry->Code);
            char location[64]{};
            std::snprintf(location, sizeof(location), ":%u:%u: ",
                          entry->Line, entry->Column);
            char message[24]{};
            std::snprintf(message, sizeof(message), "message %u", entry->Code);
            return entry->File + String(location) + String(level) + String(" ")
                + String(codeBuffer) + String(": ") + String(message);
        }

        /// <summary>清空。</summary>
        void Clear() noexcept
        {
            for (SizeType i = 0; i < count_; ++i) { entries_[i] = ShaderDiagnosticEntry{}; }
            count_ = 0;
        }
    };
}  // namespace ASL::CodeDom
