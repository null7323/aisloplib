#pragma once

// ============================================================================
//  ASL/Drawing/TrueType.h
//  TrueType 字体解析与光栅化（对应 System.Drawing 的字体栅格化能力）
//
//  支持
//  --------------------------------------------------------------------------
//  * sfnt 容器（0x00010000 / 'true'）+ 表：head / maxp / hhea / hmtx / cmap / loca / glyf
//  * cmap format 4（BMP）与 format 0；优先 Windows Unicode BMP (3,1)
//  * 简单字形（numberOfContours >= 0）：二次贝塞尔轮廓 → 折线 → 非零环绕填充
//  * 抗锯齿：4 条子扫描线 × 水平分数覆盖
//  * 复合字形（numberOfContours < 0）暂不展开（渲染为空白）
//
//  说明
//  --------------------------------------------------------------------------
//  * 本类只负责"字形 → 覆盖度位图"，颜色合成由 Graphics::DrawString 完成；
//  * 字号单位是像素（em 高度），与 Font 的磅值语义不同。
//
//  用法
//  --------------------------------------------------------------------------
//      auto font = TrueTypeFont::LoadFromFile("C:/Windows/Fonts/segoeui.ttf");
//      graphics.DrawString(*font, String("Hello"), Color::Black, 10, 20);
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Memory/Pointer.h"
#include "../IO/File.h"

#include <cmath>
#include <cstring>

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing
{
    /// <summary>类型 <c>TrueTypeFont</c>：职责与用法见下列公开成员。</summary>
    class TrueTypeFont
    {
    public:
        /// <summary>字形覆盖度位图</summary>
        struct GlyphBitmap
        {
            /// <summary>保存 <c>Width</c> 的状态；类型与取值范围见声明。</summary>
            Int32 Width = 0;
            /// <summary>保存 <c>Height</c> 的状态；类型与取值范围见声明。</summary>
            Int32 Height = 0;
            /// <summary>字段 <c>OffsetX</c>：保存所属类型的状态。</summary>
            Int32 OffsetX = 0;      // 相对笔位置的水平偏移（像素）
            /// <summary>字段 <c>OffsetY</c>：保存所属类型的状态。</summary>
            Int32 OffsetY = 0;      // 相对基线向上为负
            Collections::List<Byte> Coverage;   // Width*Height，0..255
            /// <summary>保存 <c>Advance</c> 的状态；类型与取值范围见声明。</summary>
            Float32 Advance = 0.0f;
        };

        /// <summary>提供 <c>TrueTypeFont</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TrueTypeFont() = default;

        // ---- 加载 ----------------------------------------------------------
        /// <summary>执行 <c>LoadFromFile</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<TrueTypeFont> LoadFromFile(const String& path)
        {
            if (!IO::File::Exists(path))
            {
                return Memory::SharedPointer<TrueTypeFont>();
            }
            return LoadFromMemory(IO::File::ReadAllBytes(path));
        }

        /// <summary>函数 <c>LoadFromMemory</c>：按参数完成对应操作。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Memory::SharedPointer<TrueTypeFont> LoadFromMemory(
            Collections::List<Byte> data)
        {
            Memory::SharedPointer<TrueTypeFont> font = Memory::MakeShared<TrueTypeFont>();
            font->rawData = std::move(data);
            if (!font->Parse())
            {
                return Memory::SharedPointer<TrueTypeFont>();
            }
            return font;
        }

        // ---- 属性 ----------------------------------------------------------
        /// <summary>判断 <c>IsValid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return valid; }
        /// <summary>提供 <c>FamilyName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& FamilyName() const noexcept { return familyName; }
        /// <summary>子家族名（name 表 nameID 2，如 Regular / Bold / Italic）。</summary>
        /// <returns>子家族名；字体未提供时为空串。</returns>
        [[nodiscard]] const String& SubfamilyName() const noexcept { return subfamilyName; }

        /// <summary>是否粗体（子家族名含 bold / black / heavy / semibold）。</summary>
        /// <returns>判定结果。</returns>
        [[nodiscard]] bool IsBoldStyle() const noexcept
        {
            return ContainsIgnoreCase(subfamilyName, "bold") ||
                   ContainsIgnoreCase(subfamilyName, "black") ||
                   ContainsIgnoreCase(subfamilyName, "heavy");
        }

        /// <summary>是否斜体（子家族名含 italic / oblique）。</summary>
        /// <returns>判定结果。</returns>
        [[nodiscard]] bool IsItalicStyle() const noexcept
        {
            return ContainsIgnoreCase(subfamilyName, "italic") ||
                   ContainsIgnoreCase(subfamilyName, "oblique");
        }

        /// <summary>提供 <c>GlyphCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ASL::SizeType GlyphCount() const noexcept { return numGlyphs; }
        /// <summary>提供 <c>UnitsPerEm</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ASL::SizeType UnitsPerEm() const noexcept { return unitsPerEm; }

        /// <summary>字号（像素 em 高度）—— 成员不能叫 Size()，否则会遮蔽 ASL::SizeType 类型名</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Float32 PixelSize() const noexcept { return pixelSize; }
        /// <summary>设置 <c>SetSize</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetSize(Float32 value) noexcept
        {
            pixelSize = value > 0.0f ? value : 1.0f;
        }

        /// <summary>基线到行顶（像素，正数）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Float32 Ascent() const noexcept
        {
            return static_cast<Float32>(ascent) * Scale();
        }

        /// <summary>基线到行底（像素，正数）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Float32 Descent() const noexcept
        {
            return static_cast<Float32>(-descent) * Scale();
        }

        /// <summary>提供 <c>LineHeight</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Float32 LineHeight() const noexcept
        {
            return static_cast<Float32>(ascent - descent + lineGap) * Scale();
        }

        // ---- 度量 ----------------------------------------------------------
        /// <summary>提供 <c>GlyphIndex</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 GlyphIndex(UInt32 codePoint) const
        {
            const UInt32 primary = LookupBmpGlyph(codePoint);
            if (primary != 0 || cmapFormat12 == 0)
            {
                return primary;
            }
            // BMP 子表没命中时再查 format 12：表情符号、CJK 扩展 B 区
            // （U+20000 以上）都只出现在 format 12 的分段表里。
            return LookupFormat12Glyph(codePoint);
        }

        /// <summary>BMP 子表（format 0/4/6）查字形。</summary>
        /// <param name="codePoint">码点。</param>
        /// <returns>字形编号；未命中为 0。</returns>
        [[nodiscard]] UInt32 LookupBmpGlyph(UInt32 codePoint) const
        {
            if (!valid || cmapFormat != 4)
            {
                if (cmapFormat == 0 && codePoint < 256 && cmapOffset + codePoint < rawData.Count())
                {
                    return rawData[cmapOffset + codePoint];
                }
                return 0;
            }
            const ASL::SizeType table = cmapOffset;
            const UInt32 segmentCount = ReadUInt16(table + 6) / 2;
            const ASL::SizeType endCodes = table + 14;
            const ASL::SizeType startCodes = endCodes + segmentCount * 2 + 2;
            const ASL::SizeType idDeltas = startCodes + segmentCount * 2;
            const ASL::SizeType idRangeOffsets = idDeltas + segmentCount * 2;

            UInt32 low = 0;
            UInt32 high = segmentCount;
            while (low < high)
            {
                const UInt32 middle = (low + high) / 2;
                const UInt32 end = ReadUInt16(endCodes + middle * 2);
                if (codePoint > end)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            if (low >= segmentCount)
            {
                return 0;
            }
            const UInt32 start = ReadUInt16(startCodes + low * 2);
            if (codePoint < start)
            {
                return 0;
            }
            const UInt32 delta = ReadUInt16(idDeltas + low * 2);
            const UInt32 rangeOffset = ReadUInt16(idRangeOffsets + low * 2);
            if (rangeOffset == 0)
            {
                return (codePoint + delta) & 0xFFFF;
            }
            const ASL::SizeType glyphAddress = idRangeOffsets + low * 2 + rangeOffset +
                                      (codePoint - start) * 2;
            if (glyphAddress + 2 > rawData.Count())
            {
                return 0;
            }
            const UInt32 glyph = ReadUInt16(glyphAddress);
            return glyph == 0 ? 0 : (glyph + delta) & 0xFFFF;
        }

        /// <summary>format 12（分段覆盖）查字形。</summary>
        /// <param name="codePoint">码点。</param>
        /// <returns>字形编号；未命中为 0。</returns>
        [[nodiscard]] UInt32 LookupFormat12Glyph(UInt32 codePoint) const
        {
            if (!valid || cmapFormat12 == 0)
            {
                return 0;
            }
            const ASL::SizeType table = cmapFormat12;
            if (table + 16 > rawData.Count())
            {
                return 0;
            }
            const UInt32 groupCount = ReadUInt32(table + 12);
            const ASL::SizeType groups = table + 16;
            UInt32 low = 0;
            UInt32 high = groupCount;
            while (low < high)
            {
                const UInt32 middle = (low + high) / 2;
                const ASL::SizeType entry = groups + static_cast<ASL::SizeType>(middle) * 12;
                if (entry + 12 > rawData.Count())
                {
                    return 0;
                }
                const UInt32 start = ReadUInt32(entry);
                const UInt32 end = ReadUInt32(entry + 4);
                if (codePoint < start)
                {
                    high = middle;
                }
                else if (codePoint > end)
                {
                    low = middle + 1;
                }
                else
                {
                    const UInt32 startGlyph = ReadUInt32(entry + 8);
                    return startGlyph + (codePoint - start);
                }
            }
            return 0;
        }

        /// <summary>提供 <c>AdvanceWidth</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="glyphIndex">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Float32 AdvanceWidth(UInt32 glyphIndex) const
        {
            if (!valid || hmtxOffset == 0)
            {
                return 0.0f;
            }
            // 注意 Size 在这里是 Drawing::Size（宽高结构体），要的是 ASL::SizeType
            const UInt32 index = static_cast<UInt32>(glyphIndex < numberOfHMetrics
                                                         ? static_cast<ASL::SizeType>(glyphIndex)
                                                         : numberOfHMetrics - 1);
            const UInt32 advance = ReadUInt16(hmtxOffset + index * 4);
            return static_cast<Float32>(advance) * Scale();
        }

        /// <summary>执行计算并返回结果；复杂度与边界条件见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Float32 MeasureWidth(const String& text) const
        {
            Float32 total = 0.0f;
            for (ASL::SizeType i = 0; i < text.Length(); ++i)
            {
                const UInt32 codePoint = DecodeCodePoint(text, i);
                total += AdvanceWidth(GlyphIndex(codePoint));
            }
            return total;
        }

        // ---- 光栅化 --------------------------------------------------------
        /// <summary>提供 <c>Rasterize</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="glyphIndex">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] GlyphBitmap Rasterize(UInt32 glyphIndex) const
        {
            GlyphBitmap result;
            if (!valid || glyfOffset == 0 || locaOffset == 0)
            {
                return result;
            }
            const UInt32 start = GlyphOffset(glyphIndex);
            const UInt32 end = GlyphOffset(glyphIndex + 1);
            if (end <= start || start >= rawData.Count())
            {
                result.Advance = AdvanceWidth(glyphIndex);
                return result;
            }

            const ASL::SizeType glyphOffset = glyfOffset + start;
            if (glyphOffset + 10 > rawData.Count())
            {
                return result;
            }
            const Int16 contourCount = static_cast<Int16>(ReadUInt16(glyphOffset));
            if (contourCount < 0)
            {
                // 复合字形：暂不展开
                result.Advance = AdvanceWidth(glyphIndex);
                return result;
            }

            // 读取轮廓点
            Collections::List<ASL::SizeType> contourEnds;
            ASL::SizeType cursor = glyphOffset + 10;
            for (Int16 i = 0; i < contourCount; ++i)
            {
                contourEnds.PushBack(ReadUInt16(cursor));
                cursor += 2;
            }
            const UInt16 instructionLength = ReadUInt16(cursor);
            cursor += 2 + instructionLength;

            const ASL::SizeType pointCount = contourEnds.IsEmpty() ? 0 : contourEnds[contourEnds.Count() - 1] + 1;
            Collections::List<Float32> pointX;
            Collections::List<Float32> pointY;
            Collections::List<bool> onCurve;
            pointX.Resize(pointCount, 0.0f);
            pointY.Resize(pointCount, 0.0f);
            onCurve.Resize(pointCount, false);

            Collections::List<Byte> flags;
            flags.Resize(pointCount, static_cast<Byte>(0));
            ASL::SizeType index = 0;
            while (index < pointCount && cursor < rawData.Count())
            {
                const Byte flag = rawData[cursor++];
                flags[index++] = flag;
                if ((flag & 0x08) != 0 && cursor < rawData.Count())
                {
                    Byte repeat = rawData[cursor++];
                    while (repeat > 0 && index < pointCount)
                    {
                        flags[index++] = flag;
                        --repeat;
                    }
                }
            }

            Int32 x = 0;
            for (ASL::SizeType i = 0; i < pointCount; ++i)
            {
                const Byte flag = flags[i];
                if ((flag & 0x02) != 0)
                {
                    const Byte delta = cursor < rawData.Count() ? rawData[cursor++] : 0;
                    x += (flag & 0x10) != 0 ? static_cast<Int32>(delta)
                                            : -static_cast<Int32>(delta);
                }
                else if ((flag & 0x10) == 0)
                {
                    const Int16 delta = static_cast<Int16>(ReadUInt16(cursor));
                    cursor += 2;
                    x += delta;
                }
                pointX[i] = static_cast<Float32>(x);
            }

            Int32 y = 0;
            for (ASL::SizeType i = 0; i < pointCount; ++i)
            {
                const Byte flag = flags[i];
                if ((flag & 0x04) != 0)
                {
                    const Byte delta = cursor < rawData.Count() ? rawData[cursor++] : 0;
                    y += (flag & 0x20) != 0 ? static_cast<Int32>(delta)
                                            : -static_cast<Int32>(delta);
                }
                else if ((flag & 0x20) == 0)
                {
                    const Int16 delta = static_cast<Int16>(ReadUInt16(cursor));
                    cursor += 2;
                    y += delta;
                }
                pointY[i] = static_cast<Float32>(y);
            }
            for (ASL::SizeType i = 0; i < pointCount; ++i)
            {
                onCurve[i] = (flags[i] & 0x01) != 0;
            }

            const Float32 scale = Scale();
            // 字体坐标 y 向上，位图 y 向下：这里只做缩放与翻转，偏移在最后统一平移
            Collections::List<Float32> scaledX;
            Collections::List<Float32> scaledY;
            scaledX.Resize(pointCount, 0.0f);
            scaledY.Resize(pointCount, 0.0f);
            for (ASL::SizeType i = 0; i < pointCount; ++i)
            {
                scaledX[i] = pointX[i] * scale;
                scaledY[i] = -pointY[i] * scale;
            }

            // 展开成折线
            Collections::List<Edge> edges;
            ASL::SizeType contourStart = 0;
            for (ASL::SizeType c = 0; c < contourEnds.Count(); ++c)
            {
                const ASL::SizeType contourEnd = contourEnds[c];
                if (contourEnd < contourStart)
                {
                    contourStart = contourEnd + 1;
                    continue;
                }
                FlattenContour(scaledX, scaledY, onCurve, contourStart, contourEnd, edges);
                contourStart = contourEnd + 1;
            }
            if (edges.IsEmpty())
            {
                result.Advance = AdvanceWidth(glyphIndex);
                return result;
            }

            // 包围盒
            Float32 minX = edges[0].X0;
            Float32 maxX = edges[0].X0;
            Float32 minY = edges[0].Y0;
            Float32 maxY = edges[0].Y0;
            for (ASL::SizeType i = 0; i < edges.Count(); ++i)
            {
                const Edge& edge = edges[i];
                minX = edge.X0 < minX ? edge.X0 : minX;
                maxX = edge.X0 > maxX ? edge.X0 : maxX;
                minY = edge.Y0 < minY ? edge.Y0 : minY;
                maxY = edge.Y0 > maxY ? edge.Y0 : maxY;
                minX = edge.X1 < minX ? edge.X1 : minX;
                maxX = edge.X1 > maxX ? edge.X1 : maxX;
                minY = edge.Y1 < minY ? edge.Y1 : minY;
                maxY = edge.Y1 > maxY ? edge.Y1 : maxY;
            }

            const Int32 left = static_cast<Int32>(std::floor(minX)) - 1;
            const Int32 top = static_cast<Int32>(std::floor(minY)) - 1;
            const Int32 right = static_cast<Int32>(std::ceil(maxX)) + 1;
            const Int32 bottom = static_cast<Int32>(std::ceil(maxY)) + 1;
            const Int32 bitmapWidth = right - left;
            const Int32 bitmapHeight = bottom - top;
            if (bitmapWidth <= 0 || bitmapHeight <= 0)
            {
                return result;
            }

            Collections::List<Float32> coverage;
            coverage.Resize(static_cast<ASL::SizeType>(bitmapWidth) * static_cast<ASL::SizeType>(bitmapHeight), 0.0f);

            struct Crossing
            {
                /// <summary>保存 <c>X</c> 的状态；类型与取值范围见声明。</summary>
                Float32 X;
                /// <summary>保存 <c>Direction</c> 的状态；类型与取值范围见声明。</summary>
                Int32 Direction;
            };

            const Int32 subSamples = 4;
            const Float32 weight = 1.0f / static_cast<Float32>(subSamples);
            Collections::List<Crossing> crossings;
            for (Int32 row = 0; row < bitmapHeight; ++row)
            {
                for (Int32 sub = 0; sub < subSamples; ++sub)
                {
                    const Float32 sampleY = static_cast<Float32>(top + row) +
                                            (static_cast<Float32>(sub) + 0.5f) / static_cast<Float32>(subSamples);
                    crossings.Clear();
                    for (ASL::SizeType e = 0; e < edges.Count(); ++e)
                    {
                        const Edge& edge = edges[e];
                        const Float32 low = edge.Y0 < edge.Y1 ? edge.Y0 : edge.Y1;
                        const Float32 high = edge.Y0 < edge.Y1 ? edge.Y1 : edge.Y0;
                        if (sampleY < low || sampleY >= high || edge.Y0 == edge.Y1)
                        {
                            continue;
                        }
                        const Float32 t = (sampleY - edge.Y0) / (edge.Y1 - edge.Y0);
                        Crossing crossing;
                        crossing.X = edge.X0 + t * (edge.X1 - edge.X0);
                        crossing.Direction = edge.Y1 > edge.Y0 ? 1 : -1;
                        crossings.PushBack(crossing);
                    }
                    if (crossings.IsEmpty())
                    {
                        continue;
                    }
                    // 按 x 排序（插入排序：交叉点通常很少）
                    for (ASL::SizeType i = 1; i < crossings.Count(); ++i)
                    {
                        Crossing current = crossings[i];
                        ASL::SizeType j = i;
                        while (j > 0 && crossings[j - 1].X > current.X)
                        {
                            crossings[j] = crossings[j - 1];
                            --j;
                        }
                        crossings[j] = current;
                    }

                    Int32 winding = 0;
                    Float32 spanStart = 0.0f;
                    for (ASL::SizeType i = 0; i < crossings.Count(); ++i)
                    {
                        const Int32 previous = winding;
                        winding += crossings[i].Direction;
                        if (previous == 0 && winding != 0)
                        {
                            spanStart = crossings[i].X;
                        }
                        else if (previous != 0 && winding == 0)
                        {
                            AddSpan(coverage, bitmapWidth, row, spanStart - static_cast<Float32>(left),
                                    crossings[i].X - static_cast<Float32>(left), weight);
                        }
                    }
                }
            }

            result.Width = bitmapWidth;
            result.Height = bitmapHeight;
            result.OffsetX = left;
            result.OffsetY = top;
            result.Advance = AdvanceWidth(glyphIndex);
            result.Coverage.Resize(coverage.Count(), static_cast<Byte>(0));
            for (ASL::SizeType i = 0; i < coverage.Count(); ++i)
            {
                Float32 value = coverage[i];
                value = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
                result.Coverage[i] = static_cast<Byte>(value * 255.0f + 0.5f);
            }
            return result;
        }

    private:
        /// <summary>类型 <c>Edge</c>：职责与用法见下列公开成员。</summary>
        struct Edge
        {
            /// <summary>保存 <c>X0</c> 的状态；类型与取值范围见声明。</summary>
            Float32 X0;
            /// <summary>保存 <c>Y0</c> 的状态；类型与取值范围见声明。</summary>
            Float32 Y0;
            /// <summary>保存 <c>X1</c> 的状态；类型与取值范围见声明。</summary>
            Float32 X1;
            /// <summary>保存 <c>Y1</c> 的状态；类型与取值范围见声明。</summary>
            Float32 Y1;
        };

        /// <summary>类型 <c>OutlinePoint</c>：职责与用法见下列公开成员。</summary>
        struct OutlinePoint
        {
            /// <summary>保存 <c>X</c> 的状态；类型与取值范围见声明。</summary>
            Float32 X;
            /// <summary>保存 <c>Y</c> 的状态；类型与取值范围见声明。</summary>
            Float32 Y;
            /// <summary>保存 <c>OnCurve</c> 的状态；类型与取值范围见声明。</summary>
            bool OnCurve;
        };

        static void AddEdge(const OutlinePoint& from, const OutlinePoint& to,
                            Collections::List<Edge>& edges)
        {
            if (from.X == to.X && from.Y == to.Y)
            {
                return;
            }
            Edge edge;
            edge.X0 = from.X;
            edge.Y0 = from.Y;
            edge.X1 = to.X;
            edge.Y1 = to.Y;
            edges.PushBack(edge);
        }

        static void EmitQuadratic(const OutlinePoint& from, const OutlinePoint& control,
                                  const OutlinePoint& to, Collections::List<Edge>& edges)
        {
            const Int32 segments = 8;
            OutlinePoint previous = from;
            for (Int32 i = 1; i <= segments; ++i)
            {
                const Float32 t = static_cast<Float32>(i) / static_cast<Float32>(segments);
                const Float32 oneMinus = 1.0f - t;
                OutlinePoint point;
                point.X = oneMinus * oneMinus * from.X + 2.0f * oneMinus * t * control.X +
                          t * t * to.X;
                point.Y = oneMinus * oneMinus * from.Y + 2.0f * oneMinus * t * control.Y +
                          t * t * to.Y;
                point.OnCurve = true;
                AddEdge(previous, point, edges);
                previous = point;
            }
        }

        /// <summary>把一条 TrueType 轮廓展开成折线</summary>
        static void FlattenContour(const Collections::List<Float32>& xs,
                                   const Collections::List<Float32>& ys,
                                   const Collections::List<bool>& onCurve, ASL::SizeType start, ASL::SizeType end,
                                   Collections::List<Edge>& edges)
        {
            const ASL::SizeType count = end >= start ? end - start + 1 : 0;
            if (count < 2)
            {
                return;
            }
            Collections::List<OutlinePoint> points;
            points.Reserve(count);
            for (ASL::SizeType i = start; i <= end; ++i)
            {
                OutlinePoint point;
                point.X = xs[i];
                point.Y = ys[i];
                point.OnCurve = onCurve[i];
                points.PushBack(point);
            }

            OutlinePoint first = points[0];
            OutlinePoint current;
            ASL::SizeType startIndex = 0;
            if (first.OnCurve)
            {
                current = first;
                startIndex = 1;
            }
            else
            {
                // 首点在控制点上：用最后一点与首点的中点作为起点
                const OutlinePoint& last = points[count - 1];
                current.X = (last.X + first.X) / 2.0f;
                current.Y = (last.Y + first.Y) / 2.0f;
                current.OnCurve = true;
                startIndex = 0;
            }
            const OutlinePoint contourStart = current;

            OutlinePoint control;
            control.X = 0.0f;
            control.Y = 0.0f;
            control.OnCurve = false;
            bool hasControl = false;

            for (ASL::SizeType k = 0; k < count; ++k)
            {
                const OutlinePoint& point = points[(startIndex + k) % count];
                if (point.OnCurve)
                {
                    if (hasControl)
                    {
                        EmitQuadratic(current, control, point, edges);
                        hasControl = false;
                    }
                    else
                    {
                        AddEdge(current, point, edges);
                    }
                    current = point;
                }
                else
                {
                    if (hasControl)
                    {
                        OutlinePoint middle;
                        middle.X = (control.X + point.X) / 2.0f;
                        middle.Y = (control.Y + point.Y) / 2.0f;
                        middle.OnCurve = true;
                        EmitQuadratic(current, control, middle, edges);
                        current = middle;
                    }
                    control = point;
                    hasControl = true;
                }
            }

            if (hasControl)
            {
                EmitQuadratic(current, control, contourStart, edges);
            }
            else
            {
                AddEdge(current, contourStart, edges);
            }
        }

        /// <summary>提供 <c>Scale</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Float32 Scale() const noexcept
        {
            return unitsPerEm == 0 ? 0.0f
                                   : pixelSize / static_cast<Float32>(unitsPerEm);
        }

        /// <summary>执行 <c>ReadUInt16</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt16 ReadUInt16(ASL::SizeType offset) const
        {
            if (offset + 2 > rawData.Count())
            {
                return 0;
            }
            return static_cast<UInt16>((static_cast<UInt16>(rawData[offset]) << 8) |
                                       rawData[offset + 1]);
        }

        /// <summary>执行 <c>ReadUInt32</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 ReadUInt32(ASL::SizeType offset) const
        {
            if (offset + 4 > rawData.Count())
            {
                return 0;
            }
            return (static_cast<UInt32>(rawData[offset]) << 24) |
                   (static_cast<UInt32>(rawData[offset + 1]) << 16) |
                   (static_cast<UInt32>(rawData[offset + 2]) << 8) |
                   static_cast<UInt32>(rawData[offset + 3]);
        }

        /// <summary>提供 <c>GlyphOffset</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="glyphIndex">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt32 GlyphOffset(UInt32 glyphIndex) const
        {
            if (longLoca)
            {
                return ReadUInt32(locaOffset + static_cast<ASL::SizeType>(glyphIndex) * 4);
            }
            return static_cast<UInt32>(ReadUInt16(locaOffset + static_cast<ASL::SizeType>(glyphIndex) * 2)) * 2;
        }

    public:
        /// <summary>解一个 UTF-8 码点并前进 index（供绘制端复用）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 DecodeCodePoint(const String& text, ASL::SizeType& index)
        {
            const Byte first = static_cast<Byte>(text[index]);
            if (first < 0x80 || index + 1 >= text.Length())
            {
                return first;
            }
            UInt32 codePoint = 0;
            ASL::SizeType extra = 0;
            if ((first & 0xE0) == 0xC0) { codePoint = first & 0x1F; extra = 1; }
            else if ((first & 0xF0) == 0xE0) { codePoint = first & 0x0F; extra = 2; }
            else if ((first & 0xF8) == 0xF0) { codePoint = first & 0x07; extra = 3; }
            else { return first; }
            for (ASL::SizeType i = 1; i <= extra && index + i < text.Length(); ++i)
            {
                codePoint = (codePoint << 6) | (static_cast<Byte>(text[index + i]) & 0x3F);
            }
            index += extra;
            return codePoint;
        }

    private:
        static void AddSpan(Collections::List<Float32>& coverage, Int32 width, Int32 row,
                            Float32 startX, Float32 endX, Float32 weight)
        {
            if (endX <= startX || width <= 0)
            {
                return;
            }
            const Int32 first = static_cast<Int32>(std::floor(startX));
            const Int32 last = static_cast<Int32>(std::ceil(endX));
            for (Int32 x = first; x < last; ++x)
            {
                if (x < 0 || x >= width)
                {
                    continue;
                }
                const Float32 left = startX > static_cast<Float32>(x) ? startX
                                                                      : static_cast<Float32>(x);
                const Float32 right = endX < static_cast<Float32>(x + 1)
                                          ? endX
                                          : static_cast<Float32>(x + 1);
                if (right > left)
                {
                    coverage[static_cast<ASL::SizeType>(row) * static_cast<ASL::SizeType>(width) +
                             static_cast<ASL::SizeType>(x)] += (right - left) * weight;
                }
            }
        }

        /// <summary>ASCII 大小写无关的子串判定。</summary>
        [[nodiscard]] static bool ContainsIgnoreCase(const String& text, const char* needle) noexcept
        {
            if (needle == nullptr || *needle == '\0') { return true; }
            const SizeType needleLength = static_cast<SizeType>(std::strlen(needle));
            if (text.Length() < needleLength) { return false; }
            for (SizeType start = 0; start + needleLength <= text.Length(); ++start)
            {
                bool matched = true;
                for (SizeType i = 0; i < needleLength; ++i)
                {
                    char left = text[start + i];
                    char right = needle[i];
                    if (left >= 'A' && left <= 'Z') { left = static_cast<char>(left - 'A' + 'a'); }
                    if (right >= 'A' && right <= 'Z') { right = static_cast<char>(right - 'A' + 'a'); }
                    if (left != right) { matched = false; break; }
                }
                if (matched) { return true; }
            }
            return false;
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Parse()
        {
            if (rawData.Count() < 12)
            {
                return false;
            }
            UInt32 version = ReadUInt32(0);
            SizeType directoryBase = 0;
            if (version == 0x74746366u /* 'ttcf' */)
            {
                // TTC 容器：tag(4) + version(4) + numFonts(4) + offsets[]。
                // 表目录从第 0 个字体的偏移开始，而各表的偏移仍是**相对文件起点**，
                // 因此只需给目录与 sfnt 版本字段加基址，后面的表偏移照旧使用。
                if (rawData.Count() < 16)
                {
                    return false;
                }
                directoryBase = ReadUInt32(12);
                if (directoryBase + 12 > rawData.Count())
                {
                    return false;
                }
                version = ReadUInt32(directoryBase);
            }
            if (version != 0x00010000u && version != 0x74727565u /* 'true' */)
            {
                return false;
            }
            const UInt16 tableCount = ReadUInt16(directoryBase + 4);
            ASL::SizeType headOffset = 0;
            ASL::SizeType maxpOffset = 0;
            ASL::SizeType hheaOffset = 0;
            ASL::SizeType cmapTable = 0;
            for (UInt16 i = 0; i < tableCount; ++i)
            {
                const ASL::SizeType entry = directoryBase + 12 + static_cast<ASL::SizeType>(i) * 16;
                if (entry + 16 > rawData.Count())
                {
                    return false;
                }
                const UInt32 tag = ReadUInt32(entry);
                const UInt32 offset = ReadUInt32(entry + 8);
                switch (tag)
                {
                case 0x68656164u: headOffset = offset; break;   // 'head'
                case 0x6D617870u: maxpOffset = offset; break;   // 'maxp'
                case 0x68686561u: hheaOffset = offset; break;   // 'hhea'
                case 0x686D7478u: hmtxOffset = offset; break;   // 'hmtx'
                case 0x6C6F6361u: locaOffset = offset; break;   // 'loca'
                case 0x676C7966u: glyfOffset = offset; break;   // 'glyf'
                case 0x636D6170u: cmapTable = offset; break;    // 'cmap'
                case 0x6E616D65u:                               // 'name'
                {
                    const UInt16 count = ReadUInt16(offset + 2);
                    const ASL::SizeType stringOffset = offset + ReadUInt16(offset + 4);
                    // 同一 nameID 会同时存在多语言记录（中文 Windows 上常把
                    // 「粗体」放在最前面）。按「英文 (3,1,0x0409) > Mac (1) > 其他」
                    // 的优先级挑选，否则 IsBoldStyle 之类会认不出样式。
                    int familyRank = -1;
                    int subfamilyRank = -1;
                    for (UInt16 n = 0; n < count; ++n)
                    {
                        const ASL::SizeType record = offset + 6 + static_cast<ASL::SizeType>(n) * 12;
                        if (record + 12 > rawData.Count())
                        {
                            break;
                        }
                        const UInt16 platformId = ReadUInt16(record);
                        const UInt16 languageId = ReadUInt16(record + 4);
                        const UInt16 nameId = ReadUInt16(record + 6);
                        const UInt16 length = ReadUInt16(record + 8);
                        const UInt16 nameOffset = ReadUInt16(record + 10);
                        // nameID 1 = 家族名，2 = 子家族名（Regular/Bold/Italic…），
                        // 后者用于把同名文件归类成字体的样式变体。
                        if ((nameId != 1 && nameId != 2) || (platformId != 3 && platformId != 1))
                        {
                            continue;
                        }
                        const ASL::SizeType begin = stringOffset + nameOffset;
                        if (begin + length > rawData.Count())
                        {
                            continue;
                        }
                        StringBuilder builder;
                        if (platformId == 3)
                        {
                            for (ASL::SizeType c = 0; c + 1 < length; c += 2)
                            {
                                const UInt16 unit = ReadUInt16(begin + c);
                                builder.Append(unit < 0x80 ? static_cast<char>(unit) : '?');
                            }
                        }
                        else
                        {
                            for (ASL::SizeType c = 0; c < length; ++c)
                            {
                                builder.Append(static_cast<char>(rawData[begin + c]));
                            }
                        }
                        const int rank = (platformId == 3 && languageId == 0x0409) ? 2
                                       : (platformId == 1)                     ? 1
                                                                                : 0;
                        if (nameId == 1)
                        {
                            if (rank > familyRank)
                            {
                                familyName = builder.ToString();
                                familyRank = rank;
                            }
                        }
                        else if (rank > subfamilyRank)
                        {
                            subfamilyName = builder.ToString();
                            subfamilyRank = rank;
                        }
                        // 两个字段都已经拿到最高优先级（英文记录）才收手
                        if (familyRank == 2 && subfamilyRank == 2)
                        {
                            break;
                        }
                    }
                    break;
                }
                default:
                    break;
                }
            }

            if (headOffset == 0 || maxpOffset == 0 || hheaOffset == 0 || cmapTable == 0 ||
                locaOffset == 0 || glyfOffset == 0)
            {
                return false;
            }

            unitsPerEm = ReadUInt16(headOffset + 18);
            indexToLocFormat = static_cast<Int16>(ReadUInt16(headOffset + 50));
            longLoca = indexToLocFormat != 0;
            numGlyphs = ReadUInt16(maxpOffset + 4);
            ascent = static_cast<Int16>(ReadUInt16(hheaOffset + 4));
            descent = static_cast<Int16>(ReadUInt16(hheaOffset + 6));
            lineGap = static_cast<Int16>(ReadUInt16(hheaOffset + 8));
            numberOfHMetrics = ReadUInt16(hheaOffset + 34);

            // cmap：优先 (3,1) format 4
            const UInt16 cmapCount = ReadUInt16(cmapTable + 2);
            ASL::SizeType bestSubtable = 0;
            UInt16 bestFormat = 0;
            for (UInt16 i = 0; i < cmapCount; ++i)
            {
                const ASL::SizeType record = cmapTable + 4 + static_cast<ASL::SizeType>(i) * 8;
                const UInt16 platformId = ReadUInt16(record);
                const UInt16 encodingId = ReadUInt16(record + 2);
                const UInt32 subtable = static_cast<UInt32>(cmapTable) + ReadUInt32(record + 4);
                const UInt16 format = ReadUInt16(subtable);
                // (3,1) 是 BMP 的 UCS-2，(3,10) 是 UCS-4——emoji 与扩展区
                // 只在 (3,10) 的 format 12 里，漏掉它就只能画 .notdef 方框。
                const bool unicode = (platformId == 3 && (encodingId == 1 || encodingId == 10)) ||
                                     (platformId == 0);
                if (unicode && format == 12 && cmapFormat12 == 0)
                {
                    // 只记录，不打断：BMP 仍优先用 format 4（体积小、查得快）
                    cmapFormat12 = subtable;
                }
                if (unicode && format == 4 && bestFormat != 4)
                {
                    // 记录但**不 break**：format 12 通常排在 format 4 后面，
                    // 提前跳出循环会漏掉它（emoji 与扩展区全在那里）。
                    bestSubtable = subtable;
                    bestFormat = 4;
                    continue;
                }
                if (unicode && (format == 0 || format == 6) && bestFormat == 0)
                {
                    bestSubtable = subtable;
                    bestFormat = format;
                }
            }
            if (bestSubtable == 0 && cmapFormat12 != 0)
            {
                // 只有 format 12 的字体（纯 emoji / 只覆盖扩展区的字体）：
                // 让它作为唯一来源，BMP 查询走 LookupFormat12Glyph。
                cmapOffset = static_cast<ASL::SizeType>(cmapFormat12);
                cmapFormat = 12;
                valid = true;
                return true;
            }
            if (bestSubtable == 0)
            {
                return false;
            }
            // format 4 从子表起点解析（+6/+14 由 GlyphIndex 自己算）；format 0 的数组在 +6
            cmapOffset = bestFormat == 4 ? bestSubtable : bestSubtable + 6;
            cmapFormat = bestFormat;
            valid = true;
            return true;
        }

        /// <summary>保存 <c>rawData</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> rawData;
        /// <summary>保存 <c>familyName</c> 的状态；类型与取值范围见声明。</summary>
        String familyName;
        /// <summary>保存 <c>unitsPerEm</c> 的状态；类型与取值范围见声明。</summary>
        ASL::SizeType unitsPerEm = 1000;
        /// <summary>子家族名（Regular / Bold / Italic / Bold Italic…）。</summary>
        String subfamilyName;
        /// <summary>保存 <c>numGlyphs</c> 的状态；类型与取值范围见声明。</summary>
        ASL::SizeType numGlyphs = 0;
        /// <summary>保存 <c>numberOfHMetrics</c> 的状态；类型与取值范围见声明。</summary>
        ASL::SizeType numberOfHMetrics = 0;
        /// <summary>保存 <c>locaOffset</c> 的状态；类型与取值范围见声明。</summary>
        ASL::SizeType locaOffset = 0;
        /// <summary>保存 <c>glyfOffset</c> 的状态；类型与取值范围见声明。</summary>
        ASL::SizeType glyfOffset = 0;
        /// <summary>保存 <c>hmtxOffset</c> 的状态；类型与取值范围见声明。</summary>
        ASL::SizeType hmtxOffset = 0;
        /// <summary>保存 <c>cmapOffset</c> 的状态；类型与取值范围见声明。</summary>
        ASL::SizeType cmapOffset = 0;
        /// <summary>保存 <c>cmapFormat</c> 的状态；类型与取值范围见声明。</summary>
        UInt16 cmapFormat = 0;
        /// <summary>format 12 子表偏移（0 表示没有）。</summary>
        ASL::SizeType cmapFormat12 = 0;
        /// <summary>保存 <c>indexToLocFormat</c> 的状态；类型与取值范围见声明。</summary>
        Int16 indexToLocFormat = 0;
        /// <summary>保存 <c>ascent</c> 的状态；类型与取值范围见声明。</summary>
        Int32 ascent = 0;
        /// <summary>保存 <c>descent</c> 的状态；类型与取值范围见声明。</summary>
        Int32 descent = 0;
        /// <summary>保存 <c>lineGap</c> 的状态；类型与取值范围见声明。</summary>
        Int32 lineGap = 0;
        /// <summary>保存 <c>pixelSize</c> 的状态；类型与取值范围见声明。</summary>
        Float32 pixelSize = 16.0f;
        /// <summary>保存 <c>longLoca</c> 的状态；类型与取值范围见声明。</summary>
        bool longLoca = false;
        /// <summary>保存 <c>valid</c> 的状态；类型与取值范围见声明。</summary>
        bool valid = false;
    };
}  // namespace ASL::Drawing

#endif  // ASL_ENABLE_DRAWING
