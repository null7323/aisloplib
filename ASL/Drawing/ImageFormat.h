#pragma once

// ============================================================================
//  ASL/Drawing/ImageFormat.h
//  ImageFormat + 格式探测 —— 对应 System.Drawing.Imaging.ImageFormat
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 枚举成员与 .NET 同名（Bmp / Gif / Icon / Jpeg / Png / Tiff），
//     Tga 是 .NET 没有但本库支持的补充格式（无魔数，按头字段判定）。
//     Unknown 对应 .NET 的"内存格式"缺省情况。
//  2. 真正实现编解码的是 Bmp / Png / Jpeg 三种；Gif / Tiff / Icon 只做识别，
//     Save 时会明确返回 false（原版 GDI+ 靠系统编解码器，本库不假装支持）。
//  3. 探测一律看魔数而不是扩展名——扩展名可以随便改，文件内容不会骗人。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../String.h"

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing
{
    /// <summary>与 System.Drawing.Imaging.ImageFormat 对应</summary>
    enum class ImageFormat : UInt8
    {
        /// <summary>枚举值 <c>Bmp</c>。</summary>
        Bmp = 0,
        /// <summary>枚举值 <c>Gif</c>。</summary>
        Gif = 1,
        /// <summary>枚举值 <c>Icon</c>。</summary>
        Icon = 2,
        /// <summary>枚举值 <c>Jpeg</c>。</summary>
        Jpeg = 3,
        /// <summary>枚举值 <c>Png</c>。</summary>
        Png = 4,
        /// <summary>枚举值 <c>Tiff</c>。</summary>
        Tiff = 5,
        /// <summary>枚举值 <c>Wmf</c>。</summary>
        Wmf = 6,
        /// <summary>枚举值 <c>Emf</c>。</summary>
        Emf = 7,
        /// <summary>枚举值 <c>Tga</c>。</summary>
        Tga = 8,
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown = 255,
    };

    /// <summary>类型 <c>ImageFormatInfo</c>：职责与用法见下列公开成员。</summary>
    class ImageFormatInfo
    {
    public:
        /// <summary>按魔数判断格式</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImageFormat Detect(const Byte* data, ASL::SizeType length) noexcept
        {
            if (data == nullptr || length < 4)
            {
                return ImageFormat::Unknown;
            }
            // PNG: 89 50 4E 47
            if (length >= 8 && data[0] == 0x89 && data[1] == 0x50 && data[2] == 0x4E && data[3] == 0x47)
            {
                return ImageFormat::Png;
            }
            // BMP: 'BM'
            if (data[0] == 'B' && data[1] == 'M')
            {
                return ImageFormat::Bmp;
            }
            // JPEG: FF D8 FF
            if (data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF)
            {
                return ImageFormat::Jpeg;
            }
            // GIF: 'GIF8'
            if (data[0] == 'G' && data[1] == 'I' && data[2] == 'F' && data[3] == '8')
            {
                return ImageFormat::Gif;
            }
            // TIFF: II*\0 或 MM\0*
            if ((data[0] == 'I' && data[1] == 'I' && data[2] == 0x2A && data[3] == 0x00) ||
                (data[0] == 'M' && data[1] == 'M' && data[2] == 0x00 && data[3] == 0x2A))
            {
                return ImageFormat::Tiff;
            }
            // ICO: 00 00 01 00
            if (data[0] == 0x00 && data[1] == 0x00 && data[2] == 0x01 && data[3] == 0x00)
            {
                return ImageFormat::Icon;
            }
            // EMF: EMR_HEADER(1) + ... + " EMF"（偏移 40）
            if (length >= 44 && data[0] == 0x01 && data[1] == 0x00 && data[2] == 0x00 &&
                data[3] == 0x00 && data[40] == ' ' && data[41] == 'E' && data[42] == 'M' &&
                data[43] == 'F')
            {
                return ImageFormat::Emf;
            }
            // WMF placeable: D7 CD C6 9A
            if (data[0] == 0xD7 && data[1] == 0xCD && data[2] == 0xC6 && data[3] == 0x9A)
            {
                return ImageFormat::Wmf;
            }
            // WMF 标准头：type(1/2) + headersize = 9
            if (length >= 18 && (data[0] == 0x01 || data[0] == 0x02) && data[1] == 0x00 &&
                data[2] == 0x09 && data[3] == 0x00)
            {
                return ImageFormat::Wmf;
            }
            // TGA 没有固定魔数，放在最后判定：先看 TGA 2.0 的 footer，
            // 再退回"头字段是否自洽"的启发式，避免把别的格式误判走
            if (length >= 18)
            {
                if (length >= 26)
                {
                    static const char signature[] = "TRUEVISION-XFILE.";
                    bool matched = true;
                    for (ASL::SizeType index = 0; index < sizeof(signature) - 1; ++index)
                    {
                        if (data[length - 18 + index] != static_cast<Byte>(signature[index]))
                        {
                            matched = false;
                            break;
                        }
                    }
                    if (matched)
                    {
                        return ImageFormat::Tga;
                    }
                }
                const Byte tgaColorMap = data[1];
                const Byte tgaType = data[2];
                const Byte tgaBpp = data[16];
                const bool tgaTypeOk = tgaType == 2 || tgaType == 3 ||
                                       tgaType == 10 || tgaType == 11;
                const bool tgaBppOk = tgaBpp == 8 || tgaBpp == 24 || tgaBpp == 32;
                if (tgaColorMap == 0 && tgaTypeOk && tgaBppOk)
                {
                    const unsigned tgaWidth = static_cast<unsigned>(data[12]) |
                                              (static_cast<unsigned>(data[13]) << 8);
                    const unsigned tgaHeight = static_cast<unsigned>(data[14]) |
                                               (static_cast<unsigned>(data[15]) << 8);
                    if (tgaWidth > 0 && tgaHeight > 0)
                    {
                        return ImageFormat::Tga;
                    }
                }
            }
            return ImageFormat::Unknown;
        }

        /// <summary>由扩展名推断（.png/.bmp/.jpg/.jpeg/.gif/.tif/.tiff/.ico）</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ImageFormat FromExtension(const String& path) noexcept
        {
            String lower = path.ToLower();
            if (lower.EndsWith(String(".png")))
            {
                return ImageFormat::Png;
            }
            if (lower.EndsWith(String(".bmp")))
            {
                return ImageFormat::Bmp;
            }
            if (lower.EndsWith(String(".jpg")) || lower.EndsWith(String(".jpeg")))
            {
                return ImageFormat::Jpeg;
            }
            if (lower.EndsWith(String(".gif")))
            {
                return ImageFormat::Gif;
            }
            if (lower.EndsWith(String(".tif")) || lower.EndsWith(String(".tiff")))
            {
                return ImageFormat::Tiff;
            }
            if (lower.EndsWith(String(".ico")))
            {
                return ImageFormat::Icon;
            }
            if (lower.EndsWith(String(".wmf")))
            {
                return ImageFormat::Wmf;
            }
            if (lower.EndsWith(String(".emf")))
            {
                return ImageFormat::Emf;
            }
            if (lower.EndsWith(String(".tga")))
            {
                return ImageFormat::Tga;
            }
            return ImageFormat::Unknown;
        }

        /// <summary>本库能写出的格式</summary>
        /// <param name="format">目标格式。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool CanEncode(ImageFormat format) noexcept
        {
            return format == ImageFormat::Bmp || format == ImageFormat::Png ||
                   format == ImageFormat::Jpeg || format == ImageFormat::Gif ||
                   format == ImageFormat::Tiff || format == ImageFormat::Icon ||
                   format == ImageFormat::Wmf || format == ImageFormat::Emf ||
                   format == ImageFormat::Tga;
        }

        /// <summary>本库能读入的格式</summary>
        /// <param name="format">目标格式。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool CanDecode(ImageFormat format) noexcept
        {
            return CanEncode(format);
        }

        /// <summary>提供 <c>Extension</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="format">目标格式。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const char* Extension(ImageFormat format) noexcept
        {
            switch (format)
            {
                case ImageFormat::Bmp: return ".bmp";
                case ImageFormat::Gif: return ".gif";
                case ImageFormat::Icon: return ".ico";
                case ImageFormat::Jpeg: return ".jpg";
                case ImageFormat::Png: return ".png";
                case ImageFormat::Tiff: return ".tif";
                case ImageFormat::Wmf: return ".wmf";
                case ImageFormat::Emf: return ".emf";
                case ImageFormat::Tga: return ".tga";
                default: return "";
            }
        }

        /// <summary>与 .NET 的 ImageFormat.MimeType 对应</summary>
        /// <param name="format">目标格式。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const char* MimeType(ImageFormat format) noexcept
        {
            switch (format)
            {
                case ImageFormat::Bmp: return "image/bmp";
                case ImageFormat::Gif: return "image/gif";
                case ImageFormat::Icon: return "image/x-icon";
                case ImageFormat::Jpeg: return "image/jpeg";
                case ImageFormat::Png: return "image/png";
                case ImageFormat::Tiff: return "image/tiff";
                case ImageFormat::Wmf: return "image/x-wmf";
                case ImageFormat::Emf: return "image/x-emf";
                case ImageFormat::Tga: return "image/x-tga";
                default: return "application/octet-stream";
            }
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <param name="format">目标格式。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static String ToString(ImageFormat format)
        {
            switch (format)
            {
                case ImageFormat::Bmp: return String("Bmp");
                case ImageFormat::Gif: return String("Gif");
                case ImageFormat::Icon: return String("Icon");
                case ImageFormat::Jpeg: return String("Jpeg");
                case ImageFormat::Png: return String("Png");
                case ImageFormat::Tiff: return String("Tiff");
                case ImageFormat::Wmf: return String("Wmf");
                case ImageFormat::Emf: return String("Emf");
                case ImageFormat::Tga: return String("Tga");
                default: return String("Unknown");
            }
        }
    };
}  // namespace ASL::Drawing

#endif  // ASL_ENABLE_DRAWING
