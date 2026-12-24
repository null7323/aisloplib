// ============================================================================
//  ASL/Formats/PdfWriter.h
//  最小 PDF 1.4 生成器：多页 + 标准 Type1 字体文本 + 直线/矩形。
//
//  支持范围：
//    * 页面（默认 A4，595×842 点）、每页独立内容流；
//    * 文本：Helvetica 字体、逐行定位、自动换行（调用方自行换行）；
//    * 图形：直线、矩形（描边/填充）；
//    * 正确的 xref/trailer/startxref，可直接用阅读器打开或打印。
//  不支持：嵌入字体、压缩流、图片、表单、加密、书签。
// ============================================================================
#ifndef ASL_FORMATS_PDFWRITER_H
#define ASL_FORMATS_PDFWRITER_H

#include "../Core/Types.h"
#include "../String.h"

#include <vector>

namespace ASL::Formats
{
    /// <summary>文本绘制选项（PDF 坐标：原点在左下角，单位点）。</summary>
    struct PdfTextOptions
    {
        /// <summary>字体大小（点）。</summary>
        Float64 FontSize = 12.0;
        /// <summary>首行基线 X 坐标。</summary>
        Float64 X = 50.0;
        /// <summary>首行基线 Y 坐标。</summary>
        Float64 Y = 780.0;
        /// <summary>行距（字号的倍数）。</summary>
        Float64 LineSpacing = 1.4;
    };

    /// <summary>PDF 文档构建器（内存中生成，Build 返回完整文件文本）。</summary>
    class PdfWriter
    {
    public:
        /// <summary>清空全部页面。</summary>
        void Clear()
        {
            pages_.clear();
        }

        /// <summary>新增一页。</summary>
        /// <param name="width">页宽（点）。</param>
        /// <param name="height">页高（点）。</param>
        void AddPage(Float64 width = 595.0, Float64 height = 842.0)
        {
            Page page;
            page.Width = width > 0.0 ? width : 595.0;
            page.Height = height > 0.0 ? height : 842.0;
            pages_.push_back(page);
        }

        /// <summary>页面数量。</summary>
        /// <returns>页数。</returns>
        [[nodiscard]] Int32 PageCount() const noexcept
        {
            return static_cast<Int32>(pages_.size());
        }

        /// <summary>向最后一页追加文本（按 '\n' 分行）。</summary>
        /// <param name="text">文本（ASCII；非可打印字符替换为 '?'）。</param>
        /// <param name="options">位置与字号。</param>
        /// <returns>成功（存在页面）返回 true。</returns>
        bool AddText(StringView text, const PdfTextOptions& options = {})
        {
            if (pages_.empty()) { return false; }
            Page& page = pages_.back();
            page.Content.Append("BT\n");
            page.Content.Append("/F1 ");
            AppendFloat(page.Content, options.FontSize, 2);
            page.Content.Append(" Tf\n");
            Float64 y = options.Y;
            const Float64 step = options.FontSize * (options.LineSpacing > 0.0
                                                         ? options.LineSpacing
                                                         : 1.4);
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text.Data()[end] != '\n') { ++end; }
                page.Content.Append("1 0 0 1 ");
                AppendFloat(page.Content, options.X, 2);
                page.Content.Append(" ");
                AppendFloat(page.Content, y, 2);
                page.Content.Append(" Tm\n(");
                page.Content.Append(EscapeText(StringView(text.Data() + start, end - start)));
                page.Content.Append(") Tj\n");
                y -= step;
                if (end >= text.Length()) { break; }
                start = end + 1;
            }
            page.Content.Append("ET\n");
            return true;
        }

        /// <summary>向最后一页追加直线。</summary>
        /// <param name="x1">起点 X。</param>
        /// <param name="y1">起点 Y。</param>
        /// <param name="x2">终点 X。</param>
        /// <param name="y2">终点 Y。</param>
        /// <param name="lineWidth">线宽（点）。</param>
        /// <returns>成功（存在页面）返回 true。</returns>
        bool AddLine(Float64 x1, Float64 y1, Float64 x2, Float64 y2,
                     Float64 lineWidth = 1.0)
        {
            if (pages_.empty()) { return false; }
            Page& page = pages_.back();
            page.Content.Append("q\n");
            AppendFloat(page.Content, lineWidth, 2);
            page.Content.Append(" w\n");
            AppendFloat(page.Content, x1, 2);
            page.Content.Append(" ");
            AppendFloat(page.Content, y1, 2);
            page.Content.Append(" m\n");
            AppendFloat(page.Content, x2, 2);
            page.Content.Append(" ");
            AppendFloat(page.Content, y2, 2);
            page.Content.Append(" l\nS\nQ\n");
            return true;
        }

        /// <summary>向最后一页追加矩形。</summary>
        /// <param name="x">左下角 X。</param>
        /// <param name="y">左下角 Y。</param>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        /// <param name="fill">true = 填充，false = 描边。</param>
        /// <returns>成功（存在页面）返回 true。</returns>
        bool AddRectangle(Float64 x, Float64 y, Float64 width, Float64 height,
                          bool fill = false)
        {
            if (pages_.empty()) { return false; }
            Page& page = pages_.back();
            page.Content.Append("q\n");
            AppendFloat(page.Content, x, 2);
            page.Content.Append(" ");
            AppendFloat(page.Content, y, 2);
            page.Content.Append(" ");
            AppendFloat(page.Content, width, 2);
            page.Content.Append(" ");
            AppendFloat(page.Content, height, 2);
            page.Content.Append(fill ? " re\nf\nQ\n" : " re\nS\nQ\n");
            return true;
        }

        /// <summary>生成 PDF 文件内容。</summary>
        /// <returns>完整 PDF 文本（含 xref/trailer/EOF）。</returns>
        [[nodiscard]] String Build() const
        {
            String pdf;
            pdf.Append("%PDF-1.4\n");
            pdf.PushBack('%');
            pdf.PushBack(static_cast<char>(0xE2));
            pdf.PushBack(static_cast<char>(0xE3));
            pdf.PushBack(static_cast<char>(0xCF));
            pdf.PushBack(static_cast<char>(0xD3));
            pdf.PushBack('\n');
            std::vector<Int32> offsets;
            // 1：目录；2：页面树；3：字体
            offsets.push_back(static_cast<Int32>(pdf.Length()));
            pdf.Append("1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n");
            offsets.push_back(static_cast<Int32>(pdf.Length()));
            pdf.Append("2 0 obj\n<< /Type /Pages /Kids [");
            const SizeType pages_Size = pages_.size();
            for (SizeType index = 0; index < pages_Size; ++index)
            {
                if (index > 0) { pdf.Append(" "); }
                AppendInt(pdf, static_cast<Int32>(4 + index * 2));
                pdf.Append(" 0 R");
            }
            pdf.Append("] /Count ");
            AppendInt(pdf, PageCount());
            pdf.Append(" >>\nendobj\n");
            offsets.push_back(static_cast<Int32>(pdf.Length()));
            pdf.Append("3 0 obj\n<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>\nendobj\n");
            for (SizeType index = 0; index < pages_.size(); ++index)
            {
                const Page& page = pages_[index];
                const Int32 pageObject = static_cast<Int32>(4 + index * 2);
                const Int32 contentObject = pageObject + 1;
                offsets.push_back(static_cast<Int32>(pdf.Length()));
                AppendInt(pdf, pageObject);
                pdf.Append(" 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 ");
                AppendFloat(pdf, page.Width, 2);
                pdf.Append(" ");
                AppendFloat(pdf, page.Height, 2);
                pdf.Append("] /Resources << /Font << /F1 3 0 R >> >> /Contents ");
                AppendInt(pdf, contentObject);
                pdf.Append(" 0 R >>\nendobj\n");
                offsets.push_back(static_cast<Int32>(pdf.Length()));
                AppendInt(pdf, contentObject);
                pdf.Append(" 0 obj\n<< /Length ");
                AppendInt(pdf, static_cast<Int32>(page.Content.Length()));
                pdf.Append(" >>\nstream\n");
                pdf.Append(page.Content);
                pdf.Append("endstream\nendobj\n");
            }
            const Int32 xrefOffset = static_cast<Int32>(pdf.Length());
            pdf.Append("xref\n0 ");
            AppendInt(pdf, static_cast<Int32>(offsets.size()) + 1);
            pdf.Append("\n0000000000 65535 f \n");
            for (const Int32 offset : offsets)
            {
                AppendPaddedOffset(pdf, offset);
                pdf.Append(" 00000 n \n");
            }
            pdf.Append("trailer\n<< /Size ");
            AppendInt(pdf, static_cast<Int32>(offsets.size()) + 1);
            pdf.Append(" /Root 1 0 R >>\nstartxref\n");
            AppendInt(pdf, xrefOffset);
            pdf.Append("\n%%EOF\n");
            return pdf;
        }

        /// <summary>转义 PDF 字面量字符串（\\ ( ) 与不可打印字符）。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>可直接放进 (...) 的字符串。</returns>
        [[nodiscard]] static String EscapeText(StringView text)
        {
            String result;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char c = text.Data()[index];
                if (c == '(' || c == ')' || c == '\\')
                {
                    result.PushBack('\\');
                    result.PushBack(c);
                }
                else if (c < 32 || c > 126)
                {
                    result.PushBack('?');
                }
                else
                {
                    result.PushBack(c);
                }
            }
            return result;
        }

    private:
        /// <summary>单页：尺寸与内容流。</summary>
        struct Page
        {
            /// <summary>页宽（点）。</summary>
            Float64 Width = 595.0;
            /// <summary>页高（点）。</summary>
            Float64 Height = 842.0;
            /// <summary>内容流（PDF 操作符文本）。</summary>
            String Content;
        };

        /// <summary>追加整数。</summary>
        /// <param name="out">输出。</param>
        /// <param name="value">整数。</param>
        static void AppendInt(String& out, Int32 value)
        {
            if (value == 0) { out.PushBack('0'); return; }
            if (value < 0) { out.PushBack('-'); value = -value; }
            char digits[12] = {};
            Int32 count = 0;
            while (value > 0 && count < 11)
            {
                digits[count++] = static_cast<char>('0' + value % 10);
                value /= 10;
            }
            while (count > 0) { out.PushBack(digits[--count]); }
        }

        /// <summary>追加定点小数（保留 decimals 位，去掉尾随 0）。</summary>
        /// <param name="out">输出。</param>
        /// <param name="value">数值。</param>
        /// <param name="decimals">小数位数。</param>
        static void AppendFloat(String& out, Float64 value, Int32 decimals)
        {
            if (value < 0.0)
            {
                out.PushBack('-');
                value = -value;
            }
            const Int32 places = decimals < 0 ? 0 : (decimals > 6 ? 6 : decimals);
            Int64 scale = 1;
            for (Int32 i = 0; i < places; ++i) { scale *= 10; }
            const Int64 scaled = static_cast<Int64>(value * static_cast<Float64>(scale) + 0.5);
            const Int64 integerPart = scaled / scale;
            Int64 fraction = scaled % scale;
            AppendInt(out, static_cast<Int32>(integerPart));
            if (places == 0 || fraction == 0) { return; }
            char digits[8] = {};
            for (Int32 i = places - 1; i >= 0; --i)
            {
                digits[i] = static_cast<char>('0' + static_cast<char>(fraction % 10));
                fraction /= 10;
            }
            Int32 length = places;
            while (length > 0 && digits[length - 1] == '0') { --length; }
            if (length == 0) { return; }
            out.PushBack('.');
            out.Append(digits, static_cast<SizeType>(length));
        }

        /// <summary>追加 10 位零填充的 xref 偏移。</summary>
        /// <param name="out">输出。</param>
        /// <param name="offset">字节偏移。</param>
        static void AppendPaddedOffset(String& out, Int32 offset)
        {
            char buffer[11] = {};
            for (Int32 index = 9; index >= 0; --index)
            {
                buffer[index] = static_cast<char>('0' + offset % 10);
                offset /= 10;
            }
            out.Append(buffer, 10);
        }

        /// <summary>全部页面。</summary>
        std::vector<Page> pages_;
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_PDFWRITER_H
