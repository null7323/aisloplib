#pragma once

// ============================================================================
//  ASL/Text/AnsiText.h
//  ANSI / VT100 转义序列感知的文本处理
//
//  为什么需要
//  --------------------------------------------------------------------------
//    Extension/Text/TextWrap.h 的头注释明确写着「不处理 ANSI 颜色转义」：把带
//    \x1b[31m 的日志直接按字节数排版，列宽会多算 5 个字符，表格必然错位；
//    直接按 DisplayWidth 截断又可能在颜色未复位处切断，让后续终端输出全变红。
//    本模块补齐这一层：识别 CSI / OSC / 单字符 Fe 序列，宽度计算忽略它们，
//    截断时保留样式并在必要时补 \x1b[0m。
//
//  支持的序列
//  --------------------------------------------------------------------------
//    CSI   ESC [ 参数/中间字节(0x20..0x3F)* 最终字节(0x40..0x7E)
//          —— 含 SGR(\x1b[31m)、光标移动、清屏等
//    OSC   ESC ] ... BEL 或 ESC \   —— 含超链接、窗口标题
//    Fe    ESC + 0x40..0x5F        —— 单字符转义
//    孤立 ESC 按长度 1 剥离（终端上不可见）
//
//  语义约定
//  --------------------------------------------------------------------------
//    * 所有序列宽度为 0；可见字符宽度沿用 CharWidth（CJK / Emoji 记 2 列）；
//    * Truncate 不切断 UTF-8 码点；放不下的宽字符整体丢弃；
//    * Truncate 默认在样式仍处于激活状态时追加 \x1b[0m，避免污染后续输出；
//    * Pad 按「可见宽度」补空格，与 DisplayWidth::Pad 的对齐规则一致。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "DisplayWidth.h"
#include "GraphemeClusters.h"

#include <string>

namespace ASL::Text
{
    /// <summary>ANSI 转义序列感知的文本工具。</summary>
    class AnsiText final
    {
    private:
        /// <summary>扫描到的一条转义序列信息。</summary>
        struct AnsiSequence
        {
            /// <summary>序列字节长度；0 表示当前位置不是转义序列。</summary>
            SizeType Length = 0;
            /// <summary>是否为 SGR（CSI ... m）。</summary>
            bool IsSgr = false;
            /// <summary>SGR 是否为复位（\x1b[m / \x1b[0m / \x1b[0;0m）。</summary>
            bool IsReset = false;
        };

        /// <summary>识别 index 处的一条 ANSI 序列。</summary>
        /// <param name="data">字节串。</param>
        /// <param name="length">字节串长度。</param>
        /// <param name="index">当前下标。</param>
        /// <returns>序列信息。</returns>
        [[nodiscard]] static AnsiSequence Scan(const char* data, SizeType length,
                                               SizeType index) noexcept
        {
            AnsiSequence result;
            if (data[index] != '\x1B') { return result; }
            if (index + 1 >= length)
            {
                result.Length = 1;      // 孤立 ESC：剥离，不参与宽度
                return result;
            }
            const unsigned char second = static_cast<unsigned char>(data[index + 1]);
            if (second == '[')
            {
                SizeType position = index + 2;
                while (position < length)
                {
                    const unsigned char c = static_cast<unsigned char>(data[position]);
                    if (c >= 0x20 && c <= 0x3F)
                    {
                        ++position;
                        continue;
                    }
                    if (c >= 0x40 && c <= 0x7E)
                    {
                        result.Length = position - index + 1;
                        if (c == 'm')
                        {
                            result.IsSgr = true;
                            result.IsReset = true;
                            for (SizeType i = index + 2; i < position; ++i)
                            {
                                const char parameter = data[i];
                                if (parameter != '0' && parameter != ';')
                                {
                                    result.IsReset = false;
                                    break;
                                }
                            }
                        }
                        return result;
                    }
                    break;
                }
                result.Length = length - index;   // 截断的 CSI：全部剥离
                return result;
            }
            if (second == ']')
            {
                SizeType position = index + 2;
                while (position < length)
                {
                    const unsigned char c = static_cast<unsigned char>(data[position]);
                    if (c == 0x07) { result.Length = position - index + 1; return result; }
                    if (c == 0x1B && position + 1 < length && data[position + 1] == '\\')
                    {
                        result.Length = position - index + 2;
                        return result;
                    }
                    ++position;
                }
                result.Length = length - index;
                return result;
            }
            if (second >= 0x40 && second <= 0x5F)
            {
                result.Length = 2;
                return result;
            }
            result.Length = 1;
            return result;
        }

        /// <summary>把字节串转成 String（空串不触碰空指针）。</summary>
        /// <param name="text">字节串。</param>
        /// <returns>字符串。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return text.empty()
                 ? String()
                 : String(text.data(), static_cast<SizeType>(text.size()));
        }

    public:
        /// <summary>文本是否含 ANSI 转义序列。</summary>
        /// <param name="text">文本。</param>
        /// <returns>含任一条序列时 true。</returns>
        [[nodiscard]] static bool ContainsAnsi(const String& text) noexcept
        {
            const SizeType length = text.Length();
            const char* data = text.Data();
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] == '\x1B' && Scan(data, length, i).Length > 0) { return true; }
            }
            return false;
        }

        /// <summary>剥离全部 ANSI 序列，只留可见文本。</summary>
        /// <param name="text">文本。</param>
        /// <returns>纯文本。</returns>
        [[nodiscard]] static String Strip(const String& text)
        {
            const SizeType length = text.Length();
            const char* data = text.Data();
            std::string output;
            output.reserve(length);
            SizeType index = 0;
            while (index < length)
            {
                const AnsiSequence sequence = Scan(data, length, index);
                if (sequence.Length > 0)
                {
                    index += sequence.Length;
                    continue;
                }
                output.push_back(data[index]);
                ++index;
            }
            return MakeString(output);
        }

        /// <summary>按终端显示列计算可见宽度（忽略所有 ANSI 序列）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>列数。</returns>
        [[nodiscard]] static SizeType VisibleWidth(const String& text)
        {
            const SizeType length = text.Length();
            const char* data = text.Data();
            // 先剥掉 ANSI 序列，再按字素簇计宽；ANSI 序列视为簇边界
            std::string visible;
            visible.reserve(length);
            SizeType index = 0;
            while (index < length)
            {
                const AnsiSequence sequence = Scan(data, length, index);
                if (sequence.Length > 0)
                {
                    index += sequence.Length;
                    continue;
                }
                visible.push_back(data[index]);
                ++index;
            }
            return GraphemeClusters::WidthOf(visible.data(),
                                             static_cast<SizeType>(visible.size()));
        }

        /// <summary>按可见宽度截断（保留遇到的 ANSI 序列，不切断 UTF-8 码点）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="maxWidth">最大可见列数。</param>
        /// <param name="restoreStyle">截断时若样式仍激活，是否追加 \x1b[0m。</param>
        /// <returns>截断后的文本。</returns>
        [[nodiscard]] static String Truncate(const String& text, SizeType maxWidth,
                                             bool restoreStyle = true)
        {
            const SizeType length = text.Length();
            const char* data = text.Data();
            std::string output;
            output.reserve(length);
            SizeType index = 0;
            SizeType width = 0;
            bool styleActive = false;
            while (index < length)
            {
                const AnsiSequence sequence = Scan(data, length, index);
                if (sequence.Length > 0)
                {
                    output.append(data + index, sequence.Length);
                    if (sequence.IsSgr) { styleActive = !sequence.IsReset; }
                    index += sequence.Length;
                    continue;
                }
                // 连续可见区间内按字素簇前进，保证 ZWJ Emoji 不被切断
                SizeType spanEnd = index;
                while (spanEnd < length && data[spanEnd] != '\x1B') { ++spanEnd; }
                const Collections::List<GraphemeCluster> clusters =
                    GraphemeClusters::Segment(data + index, spanEnd - index);
                bool stopped = false;
                for (SizeType i = 0; i < clusters.Count(); ++i)
                {
                    const GraphemeCluster& cluster = clusters[i];
                    if (width + cluster.Width > maxWidth) { stopped = true; break; }
                    output.append(data + index + cluster.ByteStart,
                                  cluster.ByteEnd - cluster.ByteStart);
                    width += cluster.Width;
                }
                if (stopped) { break; }
                index = spanEnd;
            }
            if (restoreStyle && styleActive) { output += "\x1b[0m"; }
            return MakeString(output);
        }

        /// <summary>按可见宽度补齐到指定列数（不改变已有 ANSI 样式）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="width">目标列数。</param>
        /// <param name="alignment">对齐方式。</param>
        /// <returns>补齐后的文本；原文本已够宽时原样返回。</returns>
        [[nodiscard]] static String Pad(const String& text, SizeType width,
                                        WidthAlignment alignment = WidthAlignment::Left)
        {
            const SizeType current = VisibleWidth(text);
            if (current >= width) { return text; }
            const SizeType padding = width - current;
            const SizeType left = alignment == WidthAlignment::Right ? padding
                                : alignment == WidthAlignment::Center ? padding / 2
                                : 0;
            std::string output(static_cast<size_t>(left), ' ');
            if (text.Length() > 0)
            {
                output.append(text.Data(), text.Length());
            }
            output.append(static_cast<size_t>(padding - left), ' ');
            return MakeString(output);
        }
    };
}
