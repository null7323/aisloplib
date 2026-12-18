// ============================================================================
//  ASL/ReverseEngineering/StringExtractor.h
// 二进制可打印字符串提取（ASCII / UTF-16LE）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  逆向分析的第一步往往是"把二进制里能读的字符串全捞出来"：错误信息、URL、
//  PDB 路径、注册表键、脚本片段。现有 ReverseEngineering/ 只做 PE/ELF 结构解析，
//  没有通用字符串扫描。本文件给出确定性实现：给定字节流与选项，返回 (偏移, 文本)
//  列表，可直接喂给 BytePattern 做特征匹配或写进报告。
//
//  约定
//  --------------------------------------------------------------------------
//  * 可打印字符：ASCII 0x20..0x7E（空格计入，制表/换行不算）；
//  * UTF-16LE：低字节可打印且高字节为 0 才算一个宽字符；
//  * 结果按**文件偏移升序**排列；同偏移时 ASCII 在前、宽字符在后；
//  * TrimSpace 会裁掉首尾空格，偏移与字节长度同步收缩。
// ============================================================================
#ifndef ASL_REVERSEENGINEERING_STRINGEXTRACTOR_H
#define ASL_REVERSEENGINEERING_STRINGEXTRACTOR_H

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::ReverseEngineering
{
    /// <summary>字符串提取选项。</summary>
    struct StringExtractOptions
    {
        /// <summary>最短字符数（小于该长度的连续可打印段会被丢弃）。</summary>
        SizeType MinimumLength = 4;
        /// <summary>是否扫描单字节 ASCII 串。</summary>
        bool Ascii = true;
        /// <summary>是否扫描 UTF-16LE 宽串。</summary>
        bool Utf16Le = false;
        /// <summary>是否裁掉首尾空格。</summary>
        bool TrimSpace = false;
    };

    /// <summary>一个被提取到的字符串。</summary>
    struct ExtractedString
    {
        /// <summary>在输入缓冲区中的字节偏移。</summary>
        SizeType Offset = 0;
        /// <summary>文本内容。</summary>
        String Text;
        /// <summary>是否为 UTF-16LE 宽串。</summary>
        bool Wide = false;
        /// <summary>占用的原始字节数（宽串为字符数 × 2）。</summary>
        SizeType ByteLength = 0;
    };

    /// <summary>二进制字符串提取器。</summary>
    class StringExtractor final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StringExtractor() = delete;

        /// <summary>按选项提取字符串。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="options">提取选项。</param>
        /// <param name="results">输出列表（会先清空）。</param>
        static void Extract(Collections::Span<const Byte> data,
                            const StringExtractOptions& options,
                            Collections::List<ExtractedString>& results)
        {
            results.Clear();
            Collections::List<ExtractedString> ascii;
            if (options.Ascii) { ExtractAscii(data, options, ascii); }
            Collections::List<ExtractedString> wide;
            if (options.Utf16Le) { ExtractUtf16Le(data, options, wide); }
            // 归并：两边都已按偏移升序，这里做一次稳定归并，ASCII 优先
            SizeType asciiIndex = 0;
            SizeType wideIndex = 0;
            while (asciiIndex < ascii.Count() || wideIndex < wide.Count())
            {
                const bool takeAscii = wideIndex >= wide.Count() ||
                                       (asciiIndex < ascii.Count() &&
                                        ascii[asciiIndex].Offset <= wide[wideIndex].Offset);
                if (takeAscii)
                {
                    results.PushBack(ascii[asciiIndex]);
                    ++asciiIndex;
                }
                else
                {
                    results.PushBack(wide[wideIndex]);
                    ++wideIndex;
                }
            }
        }

        /// <summary>按选项提取字符串并返回列表。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="options">提取选项。</param>
        /// <returns>按偏移升序的字符串列表。</returns>
        [[nodiscard]] static Collections::List<ExtractedString> Extract(
            Collections::Span<const Byte> data,
            const StringExtractOptions& options = StringExtractOptions())
        {
            Collections::List<ExtractedString> results;
            Extract(data, options, results);
            return results;
        }

        /// <summary>是否是可打印 ASCII 字符。</summary>
        /// <param name="value">字节值。</param>
        /// <returns>可打印返回 true。</returns>
        [[nodiscard]] static bool IsPrintable(Byte value) noexcept
        {
            return value >= 0x20 && value <= 0x7E;
        }

    private:
        /// <summary>扫描 ASCII 串。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="options">选项。</param>
        /// <param name="results">输出。</param>
        static void ExtractAscii(Collections::Span<const Byte> data,
                                 const StringExtractOptions& options,
                                 Collections::List<ExtractedString>& results)
        {
            SizeType position = 0;
            const SizeType total = data.Count();
            while (position < total)
            {
                if (!IsPrintable(data[position]))
                {
                    ++position;
                    continue;
                }
                const SizeType start = position;
                while (position < total && IsPrintable(data[position])) { ++position; }
                AppendRun(data, start, position, 1, options, false, results);
            }
        }

        /// <summary>扫描 UTF-16LE 宽串。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="options">选项。</param>
        /// <param name="results">输出。</param>
        static void ExtractUtf16Le(Collections::Span<const Byte> data,
                                   const StringExtractOptions& options,
                                   Collections::List<ExtractedString>& results)
        {
            SizeType position = 0;
            const SizeType total = data.Count();
            while (position + 1 < total)
            {
                if (!IsPrintable(data[position]) || data[position + 1] != 0)
                {
                    ++position;
                    continue;
                }
                const SizeType start = position;
                while (position + 1 < total && IsPrintable(data[position]) &&
                       data[position + 1] == 0)
                {
                    position += 2;
                }
                AppendRun(data, start, position, 2, options, true, results);
            }
        }

        /// <summary>把一段连续可打印区间转成结果（可选裁剪空格与最小长度过滤）。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="start">起始偏移（字节）。</param>
        /// <param name="end">结束偏移（字节，不含）。</param>
        /// <param name="stride">1 = ASCII，2 = UTF-16LE。</param>
        /// <param name="options">选项。</param>
        /// <param name="wide">是否宽串。</param>
        /// <param name="results">输出。</param>
        static void AppendRun(Collections::Span<const Byte> data, SizeType start, SizeType end,
                              SizeType stride, const StringExtractOptions& options, bool wide,
                              Collections::List<ExtractedString>& results)
        {
            SizeType first = start;
            SizeType last = end;
            if (options.TrimSpace)
            {
                while (first < last && data[first] == static_cast<Byte>(' '))
                {
                    first += stride;
                }
                while (last > first && data[last - stride] == static_cast<Byte>(' '))
                {
                    last -= stride;
                }
            }
            const SizeType characters = (last - first) / stride;
            if (characters < options.MinimumLength) { return; }
            ExtractedString item;
            item.Offset = first;
            item.Wide = wide;
            item.ByteLength = last - first;
            for (SizeType position = first; position < last; position += stride)
            {
                item.Text.PushBack(static_cast<char>(data[position]));
            }
            results.PushBack(std::move(item));
        }
    };
}  // namespace ASL::ReverseEngineering

#endif  // ASL_REVERSEENGINEERING_STRINGEXTRACTOR_H
