// ============================================================================
//  ASL/Formats/Netpbm.h
//  Netpbm（P1-P6）图像读写：PBM 位图 / PGM 灰度 / PPM 真彩，ASCII 与二进制
//
//    * P1/P4 像素值 0（白）或 1（黑）；P2/P5 每像素 1 字节；P3/P6 每像素 3 字节；
//    * MaxValue 限 1..255（字节存储）；P4 行按位打包（高位在前，行边界字节对齐）；
//    * 头部支持 '#' 注释；二进制头后只消费一个换行分隔符；
//    * WriteAscii 按像素类型输出 P1/P2/P3，WriteBinary 输出 P4/P5/P6。
// ============================================================================
#ifndef ASL_FORMATS_NETPBM_H
#define ASL_FORMATS_NETPBM_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>Netpbm 图像。</summary>
    struct NetpbmImage final
    {
        /// <summary>格式编号 1..6。</summary>
        Int32 Format = 2;
        /// <summary>宽度（像素）。</summary>
        Int32 Width = 0;
        /// <summary>高度（像素）。</summary>
        Int32 Height = 0;
        /// <summary>最大采样值（PBM 固定为 1；其它 1..255）。</summary>
        Int32 MaxValue = 1;
        /// <summary>像素字节（按行优先；位图为 0/1，灰度 1 字节，真彩 RGB 3 字节）。</summary>
        Collections::List<Byte> Pixels;
    };

    /// <summary>Netpbm P1-P6 读写器。</summary>
    class Netpbm final
    {
    public:
        /// <summary>解析 Netpbm 文本/二进制。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView data, NetpbmImage& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Reader reader{data, 0};
            String magic;
            if (!reader.Next(magic) || magic.Length() != 2 || magic[0] != 'P' ||
                magic[1] < '1' || magic[1] > '6')
            {
                return Fail(error, "unsupported Netpbm magic");
            }
            NetpbmImage image;
            image.Format = magic[1] - '0';
            Int32 width = 0, height = 0, maxValue = 1;
            String token;
            if (!reader.Next(token) || !ParseInt(StringView(token), width) ||
                !reader.Next(token) || !ParseInt(StringView(token), height))
            {
                return Fail(error, "invalid dimensions");
            }
            if (width <= 0 || height <= 0) { return Fail(error, "dimensions must be positive"); }
            if (image.Format != 1 && image.Format != 4)
            {
                if (!reader.Next(token) || !ParseInt(StringView(token), maxValue))
                {
                    return Fail(error, "missing maxval");
                }
                if (maxValue < 1 || maxValue > 255)
                {
                    return Fail(error, "maxval must be in 1..255");
                }
            }
            image.Width = width;
            image.Height = height;
            image.MaxValue = maxValue;
            const SizeType pixelCount = static_cast<SizeType>(width) * static_cast<SizeType>(height);
            const bool binary = image.Format >= 4;
            if (image.Format == 4)
            {
                if (!reader.ConsumeBinarySeparator()) { return Fail(error, "missing binary data"); }
                const SizeType rowBytes = (static_cast<SizeType>(width) + 7) / 8;
                if (data.Length() - reader.pos < rowBytes * static_cast<SizeType>(height))
                {
                    return Fail(error, "truncated binary bitmap");
                }
                for (Int32 y = 0; y < height; ++y)
                {
                    for (SizeType xByte = 0; xByte < rowBytes; ++xByte)
                    {
                        const Byte value = static_cast<Byte>(data[reader.pos++]);
                        for (int bit = 7; bit >= 0; --bit)
                        {
                            const SizeType x = xByte * 8 + static_cast<SizeType>(7 - bit);
                            if (x < static_cast<SizeType>(width))
                            {
                                image.Pixels.PushBack(static_cast<Byte>((value >> bit) & 1));
                            }
                        }
                    }
                }
            }
            else if (binary)
            {
                if (!reader.ConsumeBinarySeparator()) { return Fail(error, "missing binary data"); }
                const SizeType channels = image.Format == 5 ? 1u : 3u;
                const SizeType needed = pixelCount * channels;
                if (data.Length() - reader.pos < needed)
                {
                    return Fail(error, "truncated binary pixels");
                }
                for (SizeType i = 0; i < needed; ++i)
                {
                    image.Pixels.PushBack(static_cast<Byte>(data[reader.pos++]));
                }
            }
            else
            {
                const SizeType channels = image.Format == 1 ? 1u
                                           : (image.Format == 2 ? 1u : 3u);
                const SizeType needed = pixelCount * channels;
                while (image.Pixels.Count() < needed)
                {
                    if (!reader.Next(token)) { return Fail(error, "not enough pixel values"); }
                    Int32 value = 0;
                    if (!ParseInt(StringView(token), value))
                    {
                        return Fail(error, "invalid pixel value");
                    }
                    const Int32 limit = image.Format == 1 ? 1 : maxValue;
                    if (value < 0 || value > limit)
                    {
                        return Fail(error, "pixel value out of range");
                    }
                    image.Pixels.PushBack(static_cast<Byte>(value));
                }
            }
            while (reader.pos < data.Length())
            {
                const char ch = data[reader.pos++];
                if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n')
                {
                    return Fail(error, "trailing data after pixels");
                }
            }
            output = std::move(image);
            return true;
        }

        /// <summary>写出 ASCII 形式（P1/P2/P3）。</summary>
        /// <param name="image">图像。</param>
        /// <returns>文本；图像非法时返回空串。</returns>
        [[nodiscard]] static String WriteAscii(const NetpbmImage& image)
        {
            if (!Valid(image)) { return String(); }
            const Int32 asciiFormat = image.Format <= 3 ? image.Format : image.Format - 3;
            String out;
            out.Append(String("P")); out.PushBack(static_cast<char>('0' + asciiFormat)); out.PushBack('\n');
            AppendInt(out, image.Width); out.PushBack(' ');
            AppendInt(out, image.Height); out.PushBack('\n');
            if (asciiFormat != 1)
            {
                AppendInt(out, image.MaxValue); out.PushBack('\n');
            }
            const SizeType channels = asciiFormat == 3 ? 3u : 1u;
            for (Int32 y = 0; y < image.Height; ++y)
            {
                for (Int32 x = 0; x < image.Width; ++x)
                {
                    if (x != 0) { out.PushBack(' '); }
                    const SizeType base = (static_cast<SizeType>(y) * static_cast<SizeType>(image.Width) +
                                           static_cast<SizeType>(x)) * channels;
                    for (SizeType c = 0; c < channels; ++c)
                    {
                        if (c != 0) { out.PushBack(' '); }
                        AppendInt(out, image.Pixels[base + c]);
                    }
                }
                out.PushBack('\n');
            }
            return out;
        }

        /// <summary>写出二进制形式（P4/P5/P6）。</summary>
        /// <param name="image">图像。</param>
        /// <returns>字节文本；图像非法时返回空串。</returns>
        [[nodiscard]] static String WriteBinary(const NetpbmImage& image)
        {
            if (!Valid(image)) { return String(); }
            const Int32 binaryFormat = image.Format >= 4 ? image.Format : image.Format + 3;
            String out;
            out.Append(String("P")); out.PushBack(static_cast<char>('0' + binaryFormat)); out.PushBack('\n');
            AppendInt(out, image.Width); out.PushBack(' ');
            AppendInt(out, image.Height); out.PushBack('\n');
            if (binaryFormat != 4)
            {
                AppendInt(out, image.MaxValue); out.PushBack('\n');
            }
            if (binaryFormat == 4)
            {
                const SizeType rowBytes = (static_cast<SizeType>(image.Width) + 7) / 8;
                for (Int32 y = 0; y < image.Height; ++y)
                {
                    for (SizeType xByte = 0; xByte < rowBytes; ++xByte)
                    {
                        unsigned int packed = 0;
                        for (int bit = 0; bit < 8; ++bit)
                        {
                            const SizeType x = xByte * 8 + static_cast<SizeType>(bit);
                            const Byte value = x < static_cast<SizeType>(image.Width)
                                                   ? image.Pixels[static_cast<SizeType>(y) *
                                                                      static_cast<SizeType>(image.Width) + x]
                                                   : 0;
                            packed = (packed << 1) | (value != 0 ? 1u : 0u);
                        }
                        out.PushBack(static_cast<char>(packed));
                    }
                }
            }
            else
            {
                for (Byte value : image.Pixels) { out.PushBack(static_cast<char>(value)); }
            }
            return out;
        }

    private:
        struct Reader final
        {
            StringView text;
            SizeType pos = 0;

            [[nodiscard]] bool Next(String& token)
            {
                token = String();
                while (pos < text.Length())
                {
                    const char ch = text[pos];
                    if (ch == '#')
                    {
                        while (pos < text.Length() && text[pos] != '\n') { ++pos; }
                        continue;
                    }
                    if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') { ++pos; continue; }
                    break;
                }
                if (pos >= text.Length()) { return false; }
                const SizeType start = pos;
                while (pos < text.Length())
                {
                    const char ch = text[pos];
                    if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '#') { break; }
                    ++pos;
                }
                token = String(text.Data() + start, pos - start);
                return true;
            }

            [[nodiscard]] bool ConsumeBinarySeparator()
            {
                if (pos >= text.Length()) { return false; }
                if (text[pos] == '\r' && pos + 1 < text.Length() && text[pos + 1] == '\n')
                {
                    pos += 2;
                    return true;
                }
                if (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\r' || text[pos] == '\n')
                {
                    ++pos;
                    return true;
                }
                return false;
            }
        };

        [[nodiscard]] static bool Valid(const NetpbmImage& image)
        {
            if (image.Format < 1 || image.Format > 6 || image.Width <= 0 || image.Height <= 0)
            {
                return false;
            }
            if (image.MaxValue < 1 || image.MaxValue > 255) { return false; }
            const SizeType count = static_cast<SizeType>(image.Width) *
                                   static_cast<SizeType>(image.Height);
            const SizeType channels = image.Format == 3 || image.Format == 6 ? 3u : 1u;
            if (image.Pixels.Count() != count * channels) { return false; }
            const Int32 limit = image.Format == 1 || image.Format == 4 ? 1 : image.MaxValue;
            for (Byte value : image.Pixels)
            {
                if (value > limit) { return false; }
            }
            return true;
        }

        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool ParseInt(StringView text, Int32& value)
        {
            if (text.IsEmpty() || text.Length() > 9) { return false; }
            Int64 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
                result = result * 10 + (text[i] - '0');
            }
            if (result > 2147483647LL) { return false; }
            value = static_cast<Int32>(result);
            return true;
        }

        static void AppendInt(String& out, Int32 value)
        {
            char buffer[16];
            int length = 0;
            unsigned int number = static_cast<unsigned int>(value);
            if (number == 0) { buffer[length++] = '0'; }
            while (number > 0) { buffer[length++] = static_cast<char>('0' + number % 10); number /= 10; }
            while (length > 0) { out.PushBack(buffer[--length]); }
        }
    };
}  // namespace ASL::Formats
#endif
