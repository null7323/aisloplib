// ASL/Formats/XbmImage.h
// X BitMap 文本头
#ifndef ASL_FORMATS_XBMIMAGE_H
#define ASL_FORMATS_XBMIMAGE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>XBM 图像字段。</summary>
    struct XbmImageFields
    {
        /// <summary>符号前缀（即 width/height 之前的名字）。</summary>
        String Name;
        /// <summary>图像宽度（像素）。</summary>
        UInt32 Width = 0;
        /// <summary>图像高度（像素）。</summary>
        UInt32 Height = 0;
        /// <summary>是否存在位数组声明。</summary>
        bool HasBits = false;
    };

    /// <summary>XBM 文本头解析器。</summary>
    /// <remarks>
    /// XBM 是 C 源码形式的单色位图，头部形如：
    /// <c>#define 名字_width 宽</c>、<c>#define 名字_height 高</c>，
    /// 随后是 <c>static unsigned char 名字_bits[] = { ... }</c>。
    /// 这里只用字符串扫描取前缀与宽高，不解析位数组内容。
    /// </remarks>
    class XbmImage final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XbmImage() = delete;
        /// <summary>解析 XBM 文本头。</summary>
        /// <param name="text">文件全文。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>找到宽高定义返回 true。</returns>
        static bool Parse(StringView text, XbmImageFields& fields)
        {
            const SizeType widthTag = text.IndexOf(StringView("_width"));
            if (widthTag == StringView::NPos) { return false; }
            const SizeType heightTag = text.IndexOf(StringView("_height"), widthTag);
            if (heightTag == StringView::NPos) { return false; }
            const SizeType define = text.IndexOf(StringView("#define"));
            if (define == StringView::NPos || define + 7 > widthTag) { return false; }
            XbmImageFields result;
            result.Width = NumberAfter(text, widthTag + 6);
            result.Height = NumberAfter(text, heightTag + 7);
            if (result.Width == 0 || result.Height == 0) { return false; }
            result.Name = String(text.SubView(define + 7, widthTag - define - 7).Trim());
            result.HasBits = text.Contains(StringView("_bits"));
            fields = std::move(result);
            return true;
        }
        /// <summary>粗略判断文本是否像 XBM。</summary>
        /// <param name="text">文件全文。</param>
        /// <returns>同时含 #define 与 _bits 返回 true。</returns>
        [[nodiscard]] static bool LooksLikeXbm(StringView text) noexcept
        {
            return text.Contains(StringView("#define")) && text.Contains(StringView("_bits"));
        }
        /// <summary>判断字段是否构成有效图像。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>宽高都非零返回 true。</returns>
        [[nodiscard]] static bool IsValid(const XbmImageFields& fields) noexcept
        {
            return fields.Width != 0 && fields.Height != 0;
        }
    private:
        /// <summary>从给定位置起跳过非数字后读取整数。</summary>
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
#endif  // ASL_FORMATS_XBMIMAGE_H
