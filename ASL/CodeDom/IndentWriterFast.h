// ============================================================================
//  ASL/CodeDom/IndentWriterFast.h
//  缩进感知代码写出器：层级栈 + 预计算缩进前缀 + 预留缓冲
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码生成器反复手写 "生成 indent*level 个空格再拼内容" 容易出错且每次
//  重复拷贝缩进单元。本文件维护缩进层级与按层级缓存的缩进字符串，Push/Pop
//  调整块层级，AppendLine 写出 "当前缩进 + 文本 + 换行"，空文本只写换行；
//  Raw 直接追加不缩进行，整体缓冲一次预留，适合输出 C/Go/Rust 等块结构代码。
// ============================================================================
#ifndef ASL_CODEDOM_INDENTWRITERFAST_H
#define ASL_CODEDOM_INDENTWRITERFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>带缩进层级的文本构建器。</summary>
    class IndentWriterFast final
    {
    public:
        /// <summary>构造写入器并设置每级缩进单元。</summary>
        /// <param name="indentUnit">每级缩进内容，默认 4 个空格。</param>
        explicit IndentWriterFast(StringView indentUnit = StringView("    "))
            : unit_(indentUnit)
        {
            output_.Reserve(256);
        }

        /// <summary>进入更深的缩进层级。</summary>
        void Push() noexcept { ++level_; }

        /// <summary>退回上一级缩进（层级不会小于 0）。</summary>
        void Pop() noexcept
        {
            if (level_ > 0) { --level_; }
        }

        /// <summary>当前缩进层级。</summary>
        /// <returns>非负层级值。</returns>
        [[nodiscard]] UInt32 Level() const noexcept { return level_; }

        /// <summary>直接设置缩进层级。</summary>
        /// <param name="level">新的层级值。</param>
        void SetLevel(UInt32 level) noexcept { level_ = level; }

        /// <summary>按当前层级写出一行（空文本仅输出换行）。</summary>
        /// <param name="text">行内容（不含换行）。</param>
        void Line(StringView text)
        {
            if (!text.IsEmpty())
            {
                AppendIndent();
                output_.Append(text);
            }
            output_.PushBack('\n');
        }

        /// <summary>不缩进地追加原始片段（用于已有排版的片段或多行文本）。</summary>
        /// <param name="text">原始文本。</param>
        void Raw(StringView text)
        {
            output_.Append(text);
        }

        /// <summary>追加空白行（一个换行）。</summary>
        void Blank() { output_.PushBack('\n'); }

        /// <summary>清空内容与缩进层级（保留缩进单元设置）。</summary>
        void Clear() noexcept
        {
            output_.Clear();
            level_ = 0;
        }

        /// <summary>当前输出内容只读引用。</summary>
        /// <returns>已写文本。</returns>
        [[nodiscard]] const String& Text() const noexcept { return output_; }

        /// <summary>当前输出字节长度。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType Size() const noexcept { return output_.Length(); }

    private:
        void AppendIndent()
        {
            for (UInt32 i = 0; i < level_; ++i)
            {
                output_.Append(unit_);
            }
        }

        StringView unit_;
        String output_;
        UInt32 level_ = 0;
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_INDENTWRITERFAST_H
