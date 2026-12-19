#pragma once

// ============================================================================
//  ASL/Scripting/ScriptSourceMap.h
//  脚本源码行列索引 —— 偏移量 ↔ 行/列换算、行切片、摘录与指示符生成
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  编译器诊断只带 1 基行列号，而宿主编辑器 / CLI 需要把偏移量、光标位置与
//  错误信息对齐。每次从偏移量线性扫描换行符在长脚本上代价明显；这里在构造
//  时建立一次行起始表，之后换算为 O(log 行数) 二分，且不复制源码。
//
//  行尾规则
//  --------------------------------------------------------------------------
//  支持 LF、CRLF 与单独 CR 三种行结束符；行文本不包含行结束符本身。末尾换行
//  会额外产生一个空行（与常见编辑器一致）。
//
//  生命周期
//  --------------------------------------------------------------------------
//  持有的是源码视图，源码缓冲区必须比本对象活得久；重建索引调用 Rebuild。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <algorithm>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>脚本源码行列索引：把字节偏移换算为 1 基行列并提供摘录文本。</summary>
    class ScriptSourceMap final
    {
    public:
        /// <summary>1 基行列坐标。</summary>
        struct Position final
        {
            /// <summary>行号（1 基）。</summary>
            Int32 Line = 1;
            /// <summary>列号（1 基，按字节计）。</summary>
            Int32 Column = 1;

            /// <summary>比较两个坐标是否相同。</summary>
            /// <param name="other">右侧坐标。</param>
            /// <returns>行列均相等时返回 true。</returns>
            [[nodiscard]] bool operator==(const Position& other) const noexcept
            {
                return Line == other.Line && Column == other.Column;
            }

            /// <summary>比较两个坐标是否不同。</summary>
            /// <param name="other">右侧坐标。</param>
            /// <returns>任一分量不同时返回 true。</returns>
            [[nodiscard]] bool operator!=(const Position& other) const noexcept
            {
                return !(*this == other);
            }
        };

        /// <summary>构造空索引（仅一个空行）。</summary>
        ScriptSourceMap() noexcept
        {
            lineStarts_.push_back(0);
        }

        /// <summary>按源码构造并建立行起始表。</summary>
        /// <param name="source">源码视图；对象只保存视图不复制内容。</param>
        explicit ScriptSourceMap(StringView source)
        {
            Rebuild(source);
        }

        /// <summary>重新绑定源码并重建行索引。</summary>
        /// <param name="source">新的源码视图。</param>
        void Rebuild(StringView source) noexcept
        {
            source_ = source;
            lineStarts_.clear();
            lineStarts_.push_back(0);
            const SizeType length = source_.Length();
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = source_[i];
                if (ch == '\r')
                {
                    if (i + 1 < length && source_[i + 1] == '\n') { ++i; }
                    lineStarts_.push_back(i + 1);
                }
                else if (ch == '\n')
                {
                    lineStarts_.push_back(i + 1);
                }
            }
        }

        /// <summary>取绑定的源码视图。</summary>
        /// <returns>源码视图。</returns>
        [[nodiscard]] StringView Source() const noexcept { return source_; }

        /// <summary>取源码字节长度。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType SourceLength() const noexcept { return source_.Length(); }

        /// <summary>取行数（含末尾换行产生的空行）。</summary>
        /// <returns>行数，至少为 1。</returns>
        [[nodiscard]] SizeType LineCount() const noexcept { return lineStarts_.size(); }

        /// <summary>取指定行首的字节偏移。</summary>
        /// <param name="line">行号（1 基）；越界时钳制到合法范围。</param>
        /// <returns>行首偏移。</returns>
        [[nodiscard]] SizeType LineStart(Int32 line) const noexcept
        {
            const SizeType index = static_cast<SizeType>(ClampLine(line) - 1);
            return lineStarts_[index];
        }

        /// <summary>取指定行文本（不含行结束符）。</summary>
        /// <param name="line">行号（1 基）；越界时钳制到合法范围。</param>
        /// <returns>指向源码内部的行文本视图。</returns>
        [[nodiscard]] StringView Line(Int32 line) const noexcept
        {
            const SizeType index = static_cast<SizeType>(ClampLine(line) - 1);
            const SizeType start = lineStarts_[index];
            const SizeType end = LineContentEnd(index);
            return StringView(source_.Data() + start, end - start);
        }

        /// <summary>取指定行的字节长度（不含行结束符）。</summary>
        /// <param name="line">行号（1 基）；越界时钳制到合法范围。</param>
        /// <returns>字节长度。</returns>
        [[nodiscard]] SizeType LineLength(Int32 line) const noexcept
        {
            const SizeType index = static_cast<SizeType>(ClampLine(line) - 1);
            return LineContentEnd(index) - lineStarts_[index];
        }

        /// <summary>把字节偏移换算为行列坐标。</summary>
        /// <param name="offset">字节偏移；超出范围时钳制到源码末尾。</param>
        /// <returns>1 基行列坐标。</returns>
        [[nodiscard]] Position PositionAt(SizeType offset) const noexcept
        {
            const SizeType clamped = offset > source_.Length() ? source_.Length() : offset;
            const auto it = std::upper_bound(lineStarts_.begin(), lineStarts_.end(), clamped);
            const SizeType index = static_cast<SizeType>(it - lineStarts_.begin()) - 1;
            Position position;
            position.Line = static_cast<Int32>(index) + 1;
            position.Column = static_cast<Int32>(clamped - lineStarts_[index]) + 1;
            return position;
        }

        /// <summary>把行列坐标换算为字节偏移。</summary>
        /// <param name="line">行号（1 基）；越界返回 InvalidIndex。</param>
        /// <param name="column">列号（1 基）；小于 1 按 1 处理，超过行尾钳制到行尾。</param>
        /// <returns>字节偏移；行号无效时返回 InvalidIndex。</returns>
        [[nodiscard]] SizeType OffsetOf(Int32 line, Int32 column) const noexcept
        {
            if (line < 1 || static_cast<SizeType>(line) > lineStarts_.size())
            {
                return InvalidIndex;
            }
            const SizeType index = static_cast<SizeType>(line - 1);
            const SizeType start = lineStarts_[index];
            const SizeType length = LineContentEnd(index) - start;
            SizeType wanted = column < 1 ? 0 : static_cast<SizeType>(column - 1);
            if (wanted > length) { wanted = length; }
            return start + wanted;
        }

        /// <summary>截取源码区间。</summary>
        /// <param name="start">起始偏移；超出末尾时返回空视图。</param>
        /// <param name="length">期望长度；越过末尾自动截短。</param>
        /// <returns>区间视图。</returns>
        [[nodiscard]] StringView Slice(SizeType start, SizeType length) const noexcept
        {
            if (start >= source_.Length()) { return StringView(); }
            const SizeType remain = source_.Length() - start;
            const SizeType take = length > remain ? remain : length;
            return StringView(source_.Data() + start, take);
        }

        /// <summary>取某行围绕指定列的摘录文本，过长时以 "..." 截断。</summary>
        /// <param name="line">行号（1 基）；越界时钳制。</param>
        /// <param name="column">列号（1 基）；越界时钳制到行尾。</param>
        /// <param name="context">列两侧保留的最大字符数。</param>
        /// <returns>摘录文本。</returns>
        [[nodiscard]] String Excerpt(Int32 line, Int32 column, SizeType context = 40) const
        {
            String excerpt;
            SizeType padding = 0;
            BuildExcerpt(ClampLine(line), column, context, excerpt, padding);
            return excerpt;
        }

        /// <summary>生成与 <see cref="Excerpt"/> 对齐的脱字符指示行。</summary>
        /// <param name="line">行号（1 基）；越界时钳制。</param>
        /// <param name="column">列号（1 基）；越界时钳制到行尾。</param>
        /// <param name="context">列两侧保留的最大字符数，需与摘录调用一致。</param>
        /// <returns>由空格与 '^' 组成的指示行。</returns>
        [[nodiscard]] String CaretLine(Int32 line, Int32 column, SizeType context = 40) const
        {
            String excerpt;
            SizeType padding = 0;
            BuildExcerpt(ClampLine(line), column, context, excerpt, padding);
            return String(padding, ' ') + String("^");
        }

        /// <summary>生成完整诊断片段："line L, column C: 消息" + 摘录 + 指示行。</summary>
        /// <param name="line">行号（1 基）；越界时钳制。</param>
        /// <param name="column">列号（1 基）；越界时钳制到行尾。</param>
        /// <param name="message">诊断消息。</param>
        /// <param name="context">列两侧保留的最大字符数。</param>
        /// <returns>多行诊断文本（不含末尾换行）。</returns>
        [[nodiscard]] String Format(Int32 line, Int32 column, StringView message,
                                    SizeType context = 40) const
        {
            const Int32 safeLine = ClampLine(line);
            String output("line ");
            AppendInt(output, safeLine);
            output.Append(String(", column "));
            Int32 safeColumn = column;
            if (safeColumn < 1) { safeColumn = 1; }
            AppendInt(output, safeColumn);
            output.Append(String(": "));
            output.Append(message);
            output.PushBack('\n');
            String excerpt;
            SizeType padding = 0;
            BuildExcerpt(safeLine, safeColumn, context, excerpt, padding);
            output.Append(excerpt);
            output.PushBack('\n');
            output.Append(String(padding, ' '));
            output.PushBack('^');
            return output;
        }

    private:
        /// <summary>行起始偏移表（首项恒为 0）。</summary>
        std::vector<SizeType> lineStarts_;
        /// <summary>绑定的源码视图（不拥有）。</summary>
        StringView source_;

        /// <summary>把行号钳制到 [1, 行数]。</summary>
        /// <param name="line">输入行号。</param>
        /// <returns>合法行号。</returns>
        [[nodiscard]] Int32 ClampLine(Int32 line) const noexcept
        {
            if (line < 1) { return 1; }
            if (static_cast<SizeType>(line) > lineStarts_.size())
            {
                return static_cast<Int32>(lineStarts_.size());
            }
            return line;
        }

        /// <summary>计算指定行内容结束偏移（去掉 LF/CRLF/CR）。</summary>
        /// <param name="index">行下标（0 基）。</param>
        /// <returns>不含行结束符的结束偏移。</returns>
        [[nodiscard]] SizeType LineContentEnd(SizeType index) const noexcept
        {
            const SizeType length = source_.Length();
            SizeType end = index + 1 < lineStarts_.size() ? lineStarts_[index + 1] : length;
            if (end > length) { end = length; }
            if (end > lineStarts_[index] && source_[end - 1] == '\n')
            {
                --end;
                if (end > lineStarts_[index] && source_[end - 1] == '\r') { --end; }
            }
            else if (end > lineStarts_[index] && source_[end - 1] == '\r')
            {
                --end;
            }
            return end;
        }

        /// <summary>构造摘录文本与脱字符左侧空格数。</summary>
        /// <param name="line">已钳制的合法行号。</param>
        /// <param name="column">列号（1 基）。</param>
        /// <param name="context">两侧保留字符数。</param>
        /// <param name="excerpt">输出：摘录文本。</param>
        /// <param name="padding">输出：脱字符前的空格数。</param>
        void BuildExcerpt(Int32 line, Int32 column, SizeType context,
                          String& excerpt, SizeType& padding) const
        {
            const StringView text = Line(line);
            Int32 safeColumn = column < 1 ? 1 : column;
            const Int32 maxColumn = static_cast<Int32>(text.Length()) + 1;
            if (safeColumn > maxColumn) { safeColumn = maxColumn; }
            const SizeType caret = static_cast<SizeType>(safeColumn - 1);
            SizeType begin = 0;
            SizeType end = text.Length();
            bool clippedLeft = false;
            bool clippedRight = false;
            if (context > 0)
            {
                if (caret > context)
                {
                    begin = caret - context;
                    clippedLeft = true;
                }
                if (end > begin + context * 2 + 1)
                {
                    end = begin + context * 2 + 1;
                    if (end > text.Length()) { end = text.Length(); }
                    clippedRight = true;
                }
            }
            excerpt.Clear();
            padding = 0;
            if (clippedLeft)
            {
                excerpt.Append(String("..."));
                padding += 3;
            }
            excerpt.Append(text.SubView(begin, end - begin));
            padding += caret - begin;
            if (clippedRight)
            {
                excerpt.Append(String("..."));
            }
        }

        /// <summary>向文本追加十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">非负整数。</param>
        static void AppendInt(String& output, Int32 value)
        {
            char buffer[16];
            int count = 0;
            Int32 current = value;
            do
            {
                buffer[count++] = static_cast<char>('0' + current % 10);
                current /= 10;
            } while (current > 0);
            while (count > 0) { output.PushBack(buffer[--count]); }
        }
    };
}  // namespace ASL::Scripting
