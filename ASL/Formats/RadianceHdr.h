// ASL/Formats/RadianceHdr.h
// Radiance HDR（.hdr）文本头
#ifndef ASL_FORMATS_RADIANCEHDR_H
#define ASL_FORMATS_RADIANCEHDR_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Radiance HDR 头字段。</summary>
    struct RadianceHdrFields
    {
        /// <summary>签名行（"#?RADIANCE" 或 "#?RGBE"）。</summary>
        String Signature;
        /// <summary>FORMAT 行取值（通常为 32-bit_rle_rgbe）。</summary>
        String Format;
        /// <summary>图像宽度。</summary>
        UInt32 Width = 0;
        /// <summary>图像高度。</summary>
        UInt32 Height = 0;
        /// <summary>扫描行是否自上而下（分辨率行以 -Y 开头）。</summary>
        bool TopDown = true;
    };

    /// <summary>Radiance HDR 头解析器。</summary>
    /// <remarks>
    /// 头部是若干文本行，以空行结束：首行签名 "#?RADIANCE" 或 "#?RGBE"，
    /// 中间是 VARIABLE=value 形式的变量，最后一行是分辨率行，形如
    /// "-Y 512 +X 768"（自上而下）或 "+Y 512 -X 768"（自下而上）。
    /// 像素数据是 4 字节 RGBE，这里不涉及。
    /// </remarks>
    class RadianceHdr final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RadianceHdr() = delete;
        /// <summary>解析 HDR 文本头。</summary>
        /// <param name="text">头部文本。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>签名与分辨率行都就绪返回 true。</returns>
        static bool Parse(StringView text, RadianceHdrFields& fields)
        {
            if (text.IsEmpty()) { return false; }
            const Collections::List<StringView> lines = text.Split('\n');
            RadianceHdrFields result;
            bool hasSignature = false;
            bool hasResolution = false;
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty()) { continue; }
                if (!hasSignature)
                {
                    if (!line.StartsWith(StringView("#?"))) { return false; }
                    result.Signature = String(line);
                    hasSignature = true;
                    continue;
                }
                if (line.StartsWith(StringView("FORMAT=")))
                {
                    result.Format = String(line.SubView(7).Trim());
                    continue;
                }
                if (line.StartsWith(StringView("-Y")) || line.StartsWith(StringView("+Y")))
                {
                    result.TopDown = line.StartsWith(StringView("-Y"));
                    result.Height = NumberAfter(line, 2);
                    const SizeType axis = line.IndexOf('X');
                    result.Width = axis == StringView::NPos ? 0 : NumberAfter(line, axis + 1);
                    hasResolution = result.Width != 0 && result.Height != 0;
                }
            }
            if (!hasSignature || !hasResolution) { return false; }
            fields = std::move(result);
            return true;
        }
        /// <summary>判断 FORMAT 是否 RGBE。</summary>
        /// <param name="fields">头字段。</param>
        /// <returns>格式为 32-bit_rle_rgbe 返回 true。</returns>
        [[nodiscard]] static bool IsRgbe(const RadianceHdrFields& fields) noexcept
        {
            return fields.Format.Equals(StringView("32-bit_rle_rgbe"));
        }
        /// <summary>判断宽高是否都已赋值。</summary>
        /// <param name="fields">头字段。</param>
        /// <returns>宽高都非零返回 true。</returns>
        [[nodiscard]] static bool IsValid(const RadianceHdrFields& fields) noexcept
        {
            return fields.Width != 0 && fields.Height != 0;
        }
    private:
        /// <summary>从给定位置跳过非数字后读取整数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起点。</param>
        /// <returns>读到的数值，没有数字返回 0。</returns>
        static UInt32 NumberAfter(StringView text, SizeType start) noexcept
        {
            SizeType index = start;
            while (index < text.Length() && (text.Data()[index] < '0' || text.Data()[index] > '9')) { ++index; }
            UInt32 value = 0;
            while (index < text.Length() && text.Data()[index] >= '0' && text.Data()[index] <= '9')
            {
                value = value * 10 + static_cast<UInt32>(text.Data()[index] - '0');
                ++index;
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_RADIANCEHDR_H
