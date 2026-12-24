// ASL/Formats/DxfLite.h
// DXF ASCII 实体（LINE / CIRCLE / TEXT）
#ifndef ASL_FORMATS_DXFLITE_H
#define ASL_FORMATS_DXFLITE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>DXF 实体。</summary>
    struct DxfEntity
    {
        /// <summary>实体类型（LINE / CIRCLE / TEXT 等）。</summary>
        String Type;
        /// <summary>图层名（组码 8）。</summary>
        String Layer;
        /// <summary>起点 x / 圆心 x（组码 10）。</summary>
        double X = 0.0;
        /// <summary>起点 y / 圆心 y（组码 20）。</summary>
        double Y = 0.0;
        /// <summary>终点 x（组码 11，LINE 有效）。</summary>
        double X2 = 0.0;
        /// <summary>终点 y（组码 21，LINE 有效）。</summary>
        double Y2 = 0.0;
        /// <summary>半径（组码 40，CIRCLE 有效）。</summary>
        double Radius = 0.0;
        /// <summary>文本内容（组码 1）。</summary>
        String Text;
    };

    /// <summary>DXF ASCII 解析器（只提取 ENTITIES 段常见实体）。</summary>
    class DxfLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DxfLite() = delete;
        /// <summary>解析实体。</summary>
        /// <param name="text">DXF 文本。</param>
        /// <param name="entities">输出实体列表（先清空）。</param>
        /// <returns>解析到的实体个数。</returns>
        static SizeType Parse(StringView text, Collections::List<DxfEntity>& entities)
        {
            entities.Clear();
            entities.Reserve(text.Length());
            DxfEntity current;
            bool active = false;
            int code = -1;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const StringView line = ReadLine(text, index);
                if (line.Length() == 0) { continue; }
                if (code < 0)
                {
                    code = ToInt(line);
                    continue;
                }
                if (code == 0)
                {
                    if (active) { entities.PushBack(current); }
                    current = DxfEntity();
                    current.Type = line.Trim().ToString();
                    active = current.Type != String("ENDSEC") && current.Type != String("EOF")
                        && current.Type != String("SECTION") && current.Type != String("TABLE")
                        && current.Type != String("BLOCK") && current.Type != String("VERTEX")
                        && current.Type != String("SEQEND");
                }
                else if (active)
                {
                    Apply(current, code, line);
                }
                code = -1;
            }
            if (active) { entities.PushBack(current); }
            return entities.Count();
        }
        /// <summary>统计文本中的组码对数。</summary>
        /// <param name="text">DXF 文本。</param>
        /// <returns>对数。</returns>
        [[nodiscard]] static SizeType PairCount(StringView text) noexcept
        {
            SizeType lines = 0;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const StringView line = ReadLine(text, index);
                if (line.Length() > 0) { ++lines; }
            }
            return lines / 2;
        }
    private:
        /// <summary>读取一行并推进游标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="index">游标。</param>
        /// <returns>行视图。</returns>
        static StringView ReadLine(StringView text, SizeType& index) noexcept
        {
            const SizeType begin = index;
            while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
            {
                ++index;
            }
            const StringView line = text.SubString(begin, index - begin);
            while (index < text.Length()
                   && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
            {
                ++index;
            }
            return line;
        }
        /// <summary>组码文本转整数。</summary>
        /// <param name="view">文本。</param>
        /// <returns>组码；非法返回 -1。</returns>
        static int ToInt(StringView view) noexcept
        {
            int value = 0;
            bool negative = false;
            SizeType index = 0;
            while (index < view.Length() && view.Data()[index] == ' ') { ++index; }
            if (index < view.Length() && view.Data()[index] == '-')
            {
                negative = true;
                ++index;
            }
            SizeType digits = 0;
            while (index < view.Length() && view.Data()[index] >= '0' && view.Data()[index] <= '9')
            {
                value = value * 10 + (view.Data()[index] - '0');
                ++digits;
                ++index;
            }
            if (digits == 0) { return -1; }
            return negative ? -value : value;
        }
        /// <summary>文本转数值。</summary>
        /// <param name="view">文本。</param>
        /// <returns>数值。</returns>
        static double ToDouble(StringView view) noexcept
        {
            bool negative = false;
            SizeType index = 0;
            while (index < view.Length() && view.Data()[index] == ' ') { ++index; }
            if (index < view.Length() && view.Data()[index] == '-')
            {
                negative = true;
                ++index;
            }
            double value = 0.0;
            while (index < view.Length() && view.Data()[index] >= '0' && view.Data()[index] <= '9')
            {
                value = value * 10.0 + static_cast<double>(view.Data()[index] - '0');
                ++index;
            }
            double fraction = 0.0;
            double scale = 1.0;
            if (index < view.Length() && view.Data()[index] == '.')
            {
                ++index;
                while (index < view.Length() && view.Data()[index] >= '0'
                       && view.Data()[index] <= '9')
                {
                    fraction = fraction * 10.0 + static_cast<double>(view.Data()[index] - '0');
                    scale *= 10.0;
                    ++index;
                }
            }
            value += fraction / scale;
            return negative ? -value : value;
        }
        /// <summary>按组码把值写入实体。</summary>
        /// <param name="entity">实体。</param>
        /// <param name="code">组码。</param>
        /// <param name="value">值文本。</param>
        static void Apply(DxfEntity& entity, int code, StringView value)
        {
            switch (code)
            {
            case 1: entity.Text = value.Trim().ToString(); break;
            case 8: entity.Layer = value.Trim().ToString(); break;
            case 10: entity.X = ToDouble(value); break;
            case 20: entity.Y = ToDouble(value); break;
            case 11: entity.X2 = ToDouble(value); break;
            case 21: entity.Y2 = ToDouble(value); break;
            case 40: entity.Radius = ToDouble(value); break;
            default: break;
            }
        }
    };
}
#endif  // ASL_FORMATS_DXFLITE_H
