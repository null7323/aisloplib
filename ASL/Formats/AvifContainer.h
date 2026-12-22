// ASL/Formats/AvifContainer.h
// AVIF / HEIF（ISO BMFF）主品牌与兼容品牌
#ifndef ASL_FORMATS_AVIFCONTAINER_H
#define ASL_FORMATS_AVIFCONTAINER_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ftyp 盒信息。</summary>
    struct AvifBrandInfo
    {
        /// <summary>主品牌四字符码。</summary>
        char MajorBrand[5] = {0, 0, 0, 0, 0};
        /// <summary>次版本号。</summary>
        UInt32 MinorVersion = 0;
        /// <summary>兼容品牌列表。</summary>
        Collections::List<String> CompatibleBrands;
    };

    /// <summary>AVIF / HEIF 品牌解析器。</summary>
    class AvifContainer final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AvifContainer() = delete;
        /// <summary>解析 ftyp 盒。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="info">输出信息。</param>
        /// <returns>是 ftyp 盒返回 true。</returns>
        static bool Parse(const Byte* data, SizeType count, AvifBrandInfo& info)
        {
            info = AvifBrandInfo();
            if (data == nullptr || count < 16) { return false; }
            if (!(data[4] == 'f' && data[5] == 't' && data[6] == 'y' && data[7] == 'p')) { return false; }
            const UInt32 size = ReadBigEndian32(data);
            if (size < 16 || size > count) { return false; }
            for (SizeType i = 0; i < 4; ++i) { info.MajorBrand[i] = static_cast<char>(data[8 + i]); }
            info.MinorVersion = ReadBigEndian32(data + 12);
            for (SizeType offset = 16; offset + 4 <= size; offset += 4)
            {
                char brand[5] = {0, 0, 0, 0, 0};
                for (SizeType i = 0; i < 4; ++i) { brand[i] = static_cast<char>(data[offset + i]); }
                info.CompatibleBrands.PushBack(String(StringView(brand, 4)));
            }
            return true;
        }
        /// <summary>判断是否为 AVIF（主品牌或兼容品牌含 avif/avis）。</summary>
        /// <param name="info">ftyp 信息。</param>
        /// <returns>是 AVIF 返回 true。</returns>
        [[nodiscard]] static bool IsAvif(const AvifBrandInfo& info)
        {
            if (EqualsBrand(info.MajorBrand, "avif") || EqualsBrand(info.MajorBrand, "avis"))
            {
                return true;
            }
            for (SizeType index = 0; index < info.CompatibleBrands.Count(); ++index)
            {
                if (info.CompatibleBrands[index] == String("avif")
                    || info.CompatibleBrands[index] == String("avis"))
                {
                    return true;
                }
            }
            return false;
        }
        /// <summary>判断是否为 HEIF（mif1/msf1/heic）。</summary>
        /// <param name="info">ftyp 信息。</param>
        /// <returns>是 HEIF 返回 true。</returns>
        [[nodiscard]] static bool IsHeif(const AvifBrandInfo& info)
        {
            return EqualsBrand(info.MajorBrand, "mif1") || EqualsBrand(info.MajorBrand, "msf1")
                || EqualsBrand(info.MajorBrand, "heic") || EqualsBrand(info.MajorBrand, "heix");
        }
    private:
        /// <summary>四字符码比较。</summary>
        /// <param name="brand">品牌字段。</param>
        /// <param name="expected">期望码。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] static bool EqualsBrand(const char* brand, const char* expected) noexcept
        {
            for (SizeType i = 0; i < 4; ++i)
            {
                if (brand[i] != expected[i]) { return false; }
            }
            return true;
        }
        /// <summary>读 32 位大端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 ReadBigEndian32(const Byte* source) noexcept
        {
            return (static_cast<UInt32>(source[0]) << 24) | (static_cast<UInt32>(source[1]) << 16)
                | (static_cast<UInt32>(source[2]) << 8) | static_cast<UInt32>(source[3]);
        }
    };
}
#endif  // ASL_FORMATS_AVIFCONTAINER_H
