// ASL/Formats/PhylipDistance.h
// PHYLIP 距离矩阵
#ifndef ASL_FORMATS_PHYLIPDISTANCE_H
#define ASL_FORMATS_PHYLIPDISTANCE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PHYLIP 距离矩阵摘要。</summary>
    struct PhylipDistanceInfo
    {
        /// <summary>矩阵维数（首行给出的条目数）。</summary>
        SizeType Dimension = 0;
        /// <summary>首行数据里的名称。</summary>
        String FirstName;
        /// <summary>首行数据里的第一个距离值。</summary>
        Float64 FirstDistance = 0;
        /// <summary>实际读到的距离值个数。</summary>
        SizeType ValueCount = 0;
    };

    /// <summary>PHYLIP 距离矩阵解析器：首行是维数，随后每行 "name d1 d2 ..."。</summary>
    class PhylipDistance final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PhylipDistance() = delete;
        /// <summary>解析距离矩阵。</summary>
        /// <param name="text">矩阵文本。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>维数合法且数据行数匹配时返回 true。</returns>
        static bool Parse(StringView text, PhylipDistanceInfo& info)
        {
            const Collections::List<StringView> lines = text.Trim().Split('\n');
            if (lines.Count() < 2) { return false; }
            const SizeType dimension = static_cast<SizeType>(ParseDouble(lines[0].Trim()));
            if (dimension == 0) { return false; }
            PhylipDistanceInfo result;
            result.Dimension = dimension;
            SizeType rows = 0;
            for (SizeType cursor = 1; cursor < lines.Count(); ++cursor)
            {
                const StringView line = lines[cursor].Trim();
                if (line.IsEmpty()) { continue; }
                const Collections::List<StringView> parts =
                    line.SplitAny(StringView(" \t"), StringSplitOptions::RemoveEmptyEntries);
                if (parts.Count() < 2) { return false; }
                for (SizeType index = 1; index < parts.Count(); ++index)
                {
                    if (rows == 0 && index == 1)
                    {
                        result.FirstName = String(parts[0]);
                        result.FirstDistance = ParseDouble(parts[1]);
                    }
                    ++result.ValueCount;
                }
                ++rows;
            }
            if (rows != dimension) { return false; }
            info = std::move(result);
            return true;
        }
        /// <summary>判断矩阵是否为方阵。</summary>
        /// <param name="info">已解析的摘要。</param>
        /// <returns>数值个数等于 N*N 时返回 true。</returns>
        [[nodiscard]] static bool IsSquare(const PhylipDistanceInfo& info) noexcept
        {
            return info.Dimension != 0 && info.ValueCount == info.Dimension * info.Dimension;
        }
    private:
        /// <summary>把十进制非负小数文本转成浮点数。</summary>
        static Float64 ParseDouble(StringView text) noexcept
        {
            Float64 value = 0;
            SizeType index = 0;
            while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
            {
                value = value * 10 + static_cast<Float64>(text[index++] - '0');
            }
            if (index >= text.Length() || text[index] != '.') { return value; }
            Float64 scale = 0.1;
            for (++index; index < text.Length() && text[index] >= '0' && text[index] <= '9'; ++index)
            {
                value += static_cast<Float64>(text[index] - '0') * scale;
                scale *= 0.1;
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_PHYLIPDISTANCE_H
