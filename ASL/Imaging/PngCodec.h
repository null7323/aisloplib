#pragma once

// ============================================================================
//  ASL/Imaging/PngCodec.h
//  PNG 编解码（W3C PNG 第二版 / RFC 2083）—— 解码到 RGBA8、从 RGBA8 编码
//
//  为什么单独一个文件而不是拆成 Image/Codec 两个门类
//  --------------------------------------------------------------------------
//  PNG 的"解码"和"编码"共用一整套字节级约定（签名、chunk 布局、过滤器的
//  预测公式、CRC 口径），拆开就要么复制一份常量表，要么再抽一个公共头。
//  这部分契约本身很短，放在一个文件里反而更容易一眼看全。
//
//  文件布局
//  --------------------------------------------------------------------------
//  8 字节签名 89 50 4E 47 0D 0A 1A 0A，随后是一串 chunk，每个 chunk 依次为
//
//      Length (4 字节，大端)   —— 只算 Data 的字节数，不含 Type 与 Crc
//      Type   (4 字节 ASCII)   —— 首字母大写 = 关键块，小写 = 辅助块
//      Data   (Length 字节)
//      Crc    (4 字节，大端)   —— 覆盖 Type + Data，不含 Length 本身
//
//  Length 上限 2^31-1（规范硬性要求），越界一律按"文件被截断/伪造"拒绝，
//  绝不做"猜一个合理值继续读"这种事：PNG 的每个长度字段都直接决定后续
//  读取跨度，猜错就是越界读。
//
//  CRC 口径
//  --------------------------------------------------------------------------
//  PNG 用的就是标准 CRC-32/ISO-HDLC：poly 0x04C11DB7、init 0xFFFFFFFF、
//  refin/refout 为真、xorout 0xFFFFFFFF，与 zlib 的 crc32(0, ...) 完全一致，
//  check 值（ASCII "123456789"）为 0xCBF43926。本文件不另造一套实现，直接
//  调 Compression::Checksums::Crc32，且**只用 seed=0 的单次调用**：那个函数的
//  seed 形参按文档是"上一段的结果"，但实现把 seed 直接当寄存器初值（init =
//  seed ^ 0xFFFFFFFF），少了输出反射的逆变换，只有 seed=0 时才与 zlib 一致，
//  非零 seed 续算会得到错值（实测与本文件注释里给出的期望值不符）。PNG 的
//  Type 与 Data 在文件里本来连续，一次算完即可，无需续算。
//  之所以强调口径：很多"PNG 打不开"的根因是 CRC 表用了 CRC-32/BZIP2 的
//  init/xorout，字节流看起来正常、校验永远对不上。
//
//  行过滤器
//  --------------------------------------------------------------------------
//  解压后的扫描线数据是"每行 1 字节过滤器类型 + 该行过滤后的字节"。
//  记 a = 左侧同一通道的已还原字节（相距 bpp 字节，行首为 0），
//  b = 上一行同位置字节（首行为 0），c = 左上角字节（首行或行首为 0），
//  bpp = 每像素字节数向上取整（位深小于 8 时按 1 算）：
//
//      None    (0):  Filt(x) = Orig(x)
//      Sub     (1):  Filt(x) = Orig(x) - a
//      Up      (2):  Filt(x) = Orig(x) - b
//      Average (3):  Filt(x) = Orig(x) - floor((a + b) / 2)
//      Paeth   (4):  Filt(x) = Orig(x) - Paeth(a, b, c)
//
//  全部按 256 取模（UInt8 自然回绕）。Paeth 预测器：
//      p = a + b - c
//      pa = |p - a|, pb = |p - b|, pc = |p - c|
//      pa <= pb 且 pa <= pc 取 a；否则 pb <= pc 取 b；否则取 c
//  注意三个距离相等时按上式取 a（先满足 pa 分支），这是规范里唯一的平局规则，
//  写成 "<= pb && < pc" 之类的变体在纯色块上不会暴露，在渐变图上会错一个字节。
//
//  支持范围（明确列出，避免"看起来成功其实是垃圾"）
//  --------------------------------------------------------------------------
//  * 位深：1 / 2 / 4 / 8 / 16 全部支持。16 位按**高字节**截断到 8 位（不做
//    舍入、不做 gamma 校正）；1/2/4 位按位展开并按 255/max 线性映射到 8 位，
//    调色板索引则原样取用不做缩放（索引不是颜色强度）。
//  * 颜色类型：0 灰度、2 RGB、3 调色板、4 灰度+alpha、6 RGBA，全部支持。
//  * 辅助块：解释 PLTE / tRNS，并验证 gAMA/sRGB/iCCP 的唯一性、长度与前置顺序；
//    默认仍不改色样，PngDecodeOptions 可显式应用 gAMA（sRGB/iCCP 优先并禁用此近似）。
//  * Adam7：七个 pass 分别解过滤、展开并散布到完整图像；所有非隔行支持的
//    颜色类型和位深共享同一条展开路径。
//  * 未知关键块：按规范拒绝（关键块的名字大写，语义未知时无法保证像素正确）。
//
//  失败语义
//  --------------------------------------------------------------------------
//  全部接口不抛异常，失败返回 false 并把原因写进 String& error（成功时清空）。
//  失败时输出容器一律清空：半截像素对调用方没有任何用处，留着只会把问题
//  推迟到更难排查的地方。
//
// 与 ImageBuffer.h 的关系
//  --------------------------------------------------------------------------
//  ImageBuffer.h 里的 Image<T> 是**单通道**模板（GrayImage / FloatImage），
//  没有 4 通道类型；而且整个文件被 ASL_ENABLE_DRAWING 包着，默认值是跟随
//  ASL_ENABLE_PLATFORM_BINDINGS，在纯算法构建里根本不存在。PNG 解码的结果
//  必须能脱离 Drawing 门类使用，因此这里定义独立的 RgbaImage（宽、高、
//  连续 RGBA8 缓冲）。它与 Image<UInt8> 的差别只在"每像素 4 字节"这一点，
//  需要单通道结果时由调用方按 4 字节步长自行取样，本文件不提供隐式转换
//  （隐式转换会让"这是灰度图还是 RGBA"变得不可见，正是要避免的歧义）。
// ============================================================================

#include "../Collections/List.h"
#include "../Compression/Deflate.h"
#include "../Core/Types.h"
#include "../IO/File.h"
#include "../String.h"

#include <cmath>

namespace ASL::Imaging
{
    // ========================================================================
    //  PngColorType
    // ========================================================================
    /// <summary>PNG 的 IHDR 颜色类型字段（规范第 11.2.2 节，取值 0/2/3/4/6）。</summary>
    /// <remarks>
    /// 数值与文件里的字节完全一致，可以安全地 static_cast 到 UInt8 用于写 IHDR；
    /// 反方向必须先校验取值，1 与 5 在规范里是保留值，直接强转会把非法文件
    /// 当成合法颜色类型继续解。
    /// </remarks>
    enum class PngColorType : UInt8
    {
        /// <summary>单通道灰度，允许位深 1/2/4/8/16。</summary>
        Grayscale = 0,
        /// <summary>红绿蓝三通道，允许位深 8/16。</summary>
        Rgb = 2,
        /// <summary>调色板索引，每像素一个索引样本，允许位深 1/2/4/8，必须有 PLTE。</summary>
        Palette = 3,
        /// <summary>灰度 + 独立 alpha，允许位深 8/16，不允许 tRNS。</summary>
        GrayscaleAlpha = 4,
        /// <summary>红绿蓝 + 独立 alpha，允许位深 8/16，不允许 tRNS，编码端固定用这一种。</summary>
        Rgba = 6
    };

    // ========================================================================
    //  PngDetail —— 字节序、chunk 游标、位打包等纯机械操作
    // ========================================================================
    namespace PngDetail
    {
        /// <summary>8 字节文件签名：0x89 后接 "PNG" 与 CRLF、SUB、LF。</summary>
        /// <remarks>
        /// 0x89 的最高位为 1，用来让 7 位传输通道（当年的邮件网关）能识别出
        /// "这不是文本"；后面 0x0D 0x0A 被换成 0x0A 时签名必定不匹配，
        /// 因此这段同时兼任换行转换检测器。
        /// </remarks>
        inline constexpr UInt8 Signature[8] = {0x89u, 0x50u, 0x4Eu, 0x47u,
                                               0x0Du, 0x0Au, 0x1Au, 0x0Au};

        /// <summary>签名长度，解析 chunk 的起始偏移。</summary>
        inline constexpr SizeType SignatureSize = 8;

        /// <summary>单个 chunk 的最小开销：Length + Type + Crc。</summary>
        inline constexpr SizeType ChunkOverhead = 12;

        /// <summary>IHDR 的固定数据长度，规范规定必须是 13。</summary>
        inline constexpr SizeType IhdrLength = 13;

        /// <summary>IHDR 里宽高的规范上限（2^31 - 1），超过即视为伪造。</summary>
        inline constexpr UInt32 MaxDimension = 0x7FFFFFFFu;

        /// <summary>
        /// 解码时允许的最大解压缓冲（1 GiB）。超出直接拒绝而不是尝试分配：
        /// 一个 200 字节的 IDAT 可以合法地声明 6 万 x 6 万像素，先分配再失败
        /// 等于把拒绝服务的机会交给输入。
        /// </summary>
        inline constexpr UInt64 MaxRawBytes = 1ull << 30;

        /// <summary>把无符号整数按十进制追加到 String（错误信息里要带数值）。</summary>
        /// <param name="target">目标字符串，内容被保留。</param>
        /// <param name="value">待追加的非负整数。</param>
        /// <remarks>
        /// 不用 String::Format 是为了让本头文件不依赖 Text/StringFormat.h —— 那个
        /// 文件为了抛 FormatException 引入了异常头，而本模块明确不抛异常。
        /// </remarks>
        inline void AppendUnsigned(String& target, UInt64 value)
        {
            char digits[24];
            SizeType count = 0;
            do
            {
                digits[count++] = static_cast<char>('0' + static_cast<int>(value % 10ull));
                value /= 10ull;
            } while (value != 0ull);

            for (SizeType index = 0; index < count; ++index)
            {
                target.PushBack(digits[count - 1 - index]);
            }
        }

        /// <summary>读大端 32 位；调用方必须保证 <paramref name="data"/> 后可读 4 字节。</summary>
        /// <param name="data">指向 4 字节区间的首字节，按最高有效字节在前的顺序排列。</param>
        /// <returns>按大端拼出的值。</returns>
        [[nodiscard]] inline UInt32 ReadU32Be(const UInt8* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) |
                   (static_cast<UInt32>(data[1]) << 16) |
                   (static_cast<UInt32>(data[2]) << 8) |
                   static_cast<UInt32>(data[3]);
        }

        /// <summary>读大端 16 位；用于 tRNS 里的样本值与 16 位像素通道。</summary>
        /// <param name="data">指向 2 字节区间的首字节，高字节在前。</param>
        /// <returns>按大端拼出的值。</returns>
        [[nodiscard]] inline UInt16 ReadU16Be(const UInt8* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt32>(data[0]) << 8) |
                                       static_cast<UInt32>(data[1]));
        }

        /// <summary>比较 chunk 类型名与 4 字母字面量。</summary>
        /// <param name="type">文件里的 4 字节类型，不要求以 0 结尾。</param>
        /// <param name="name">以 0 结尾的 4 字母名字（如 "IDAT"）。</param>
        /// <returns>四个字节全部相同时返回 true。</returns>
        [[nodiscard]] inline bool TypeEquals(const UInt8* type, const char* name) noexcept
        {
            return type[0] == static_cast<UInt8>(name[0]) &&
                   type[1] == static_cast<UInt8>(name[1]) &&
                   type[2] == static_cast<UInt8>(name[2]) &&
                   type[3] == static_cast<UInt8>(name[3]);
        }

        /// <summary>判断 8 字节签名是否匹配。</summary>
        /// <param name="data">指向 PNG 文件首字节，也就是 8 字节签名的起点。</param>
        /// <param name="size">可读字节数；不足 8 时直接返回 false。</param>
        /// <returns>逐字节相等时返回 true。</returns>
        [[nodiscard]] inline bool HasSignature(const UInt8* data, SizeType size) noexcept
        {
            if (data == nullptr || size < SignatureSize)
            {
                return false;
            }
            for (SizeType index = 0; index < SignatureSize; ++index)
            {
                if (data[index] != Signature[index])
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>chunk 类型名是否为首字母小写（辅助块）。</summary>
        /// <param name="type">4 字节类型名。</param>
        /// <returns>首字节的第 5 位为 1 时返回 true（即 a-z）。</returns>
        /// <remarks>
        /// 规范用"首字母大小写"区分关键/辅助：关键块的语义必须被实现理解，
        /// 辅助块可以安全跳过。这里不检查其余三个字母，因为对"能否跳过"而言
        /// 只有首字母有意义。
        /// </remarks>
        [[nodiscard]] inline bool IsAncillary(const UInt8* type) noexcept
        {
            return (type[0] & 0x20u) != 0u;
        }

        /// <summary>判断 4 字节类型名是否全部为 ASCII 字母。</summary>
        /// <param name="type">4 字节类型名。</param>
        /// <returns>四字节都落在 A-Z 或 a-z 时返回 true。</returns>
        /// <remarks>
        /// 规范要求类型名只能由字母组成。校验它能顺带把"文件长度字段错位导致
        /// 把图像数据当 chunk 头解析"这种情形拦下来，否则后面会读到一个荒唐的
        /// Length 再触发一次误报。
        /// </remarks>
        [[nodiscard]] inline bool IsValidChunkType(const UInt8* type) noexcept
        {
            for (SizeType index = 0; index < 4; ++index)
            {
                const UInt8 value = type[index];
                const bool upper = value >= 0x41u && value <= 0x5Au;
                const bool lower = value >= 0x61u && value <= 0x7Au;
                if (!upper && !lower)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>一个 chunk 的只读视图，Data 指向文件内部而非副本。</summary>
        /// <remarks>
        /// 不拷贝数据是刻意的：IDAT 可能有几十 MB，逐块拷贝等于把峰值内存翻倍。
        /// 视图只在 <c>NextChunk</c> 返回后到下一个 chunk 被解析前有效，
        /// 底层文件缓冲必须在此期间保持存活。
        /// </remarks>
        struct ChunkView final
        {
            /// <summary>指向 4 字节类型名的起点。</summary>
            const UInt8* Type = nullptr;

            /// <summary>指向数据区起点；Length 为 0 时仍然指向合法位置。</summary>
            const UInt8* Data = nullptr;

            /// <summary>数据区字节数（大端 Length 字段的值，已校验不越界）。</summary>
            SizeType Length = 0;
        };

        /// <summary>从 <paramref name="offset"/> 处解析下一个 chunk 并校验其 CRC。</summary>
        /// <param name="fileData">整个文件缓冲起点。</param>
        /// <param name="fileSize">文件缓冲的总字节数，所有"剩余空间"校验都以它为界。</param>
        /// <param name="offset">当前 chunk 起点，必须已按 12 + 上一块 Length 推进。</param>
        /// <param name="chunk">成功时填入该 chunk 的视图。</param>
        /// <param name="nextOffset">成功时填入下一个 chunk 的起点。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>长度字段、类型名与 CRC 全部合法时返回 true。</returns>
        /// <remarks>
        /// 这是整个解码器唯一的越界入口，因此校验顺序是刻意安排的：
        /// 1) 先确认"还够不够 12 字节"（Length + Type + Crc 的固定开销）；
        /// 2) 再把 Length 与"扣掉固定开销后的剩余字节"比较，先减后比，
        ///    不会出现 <c>offset + 12 + length</c> 溢出回绕；
        /// 3) Length 上限 2^31-1，超了按伪造处理（规范规定）；
        /// 4) 类型名必须是 4 个字母；
        /// 5) 最后才算 CRC —— 前面任何一步失败都不该去摸数据区。
        /// CRC 复用了文件里的连续性：Type 与 Data 在文件中相邻，所以一次
        /// <c>Crc32(fileData + offset + 4, 4 + Length)</c> 就覆盖了 Type + Data。
        /// </remarks>
        [[nodiscard]] inline bool NextChunk(const UInt8* fileData, SizeType fileSize, SizeType offset,
                                            ChunkView& chunk, SizeType& nextOffset, String& error)
        {
            if (offset > fileSize)
            {
                error = String("PNG: chunk offset is past the end of the buffer");
                return false;
            }
            if (fileSize - offset < ChunkOverhead)
            {
                error = String("PNG: truncated chunk header (need 12 bytes for Length+Type+Crc)");
                return false;
            }

            const UInt32 length = ReadU32Be(fileData + offset);
            if (length > MaxDimension)
            {
                error = String("PNG: chunk Length exceeds the 2^31-1 limit (corrupt or forged file)");
                return false;
            }

            const SizeType payload = static_cast<SizeType>(length);
            if (fileSize - offset - ChunkOverhead < payload)
            {
                error = String("PNG: chunk data runs past the end of the buffer (truncated file)");
                return false;
            }

            const UInt8* type = fileData + offset + 4;
            if (!IsValidChunkType(type))
            {
                error = String("PNG: chunk type is not four ASCII letters (stream is misaligned)");
                return false;
            }

            const UInt32 stored = ReadU32Be(type + 4 + payload);
            const UInt32 actual = Compression::Checksums::Crc32(type, 4 + payload, 0);
            if (stored != actual)
            {
                error = String("PNG: CRC mismatch in chunk '");
                error.Append(reinterpret_cast<const char*>(type), 4);
                error += String("'");
                return false;
            }

            chunk.Type = type;
            chunk.Data = type + 4;
            chunk.Length = payload;
            nextOffset = offset + ChunkOverhead + payload;
            return true;
        }

        /// <summary>Paeth 预测器（规范第 9.4 节），返回三个邻居中最接近 p 的那个。</summary>
        /// <param name="left">a，左侧已还原字节。</param>
        /// <param name="above">b，上一行同位置字节。</param>
        /// <param name="upperLeft">c，左上角字节。</param>
        /// <returns>a / b / c 之一。</returns>
        /// <remarks>
        /// 用有符号 Int32 算 p 与三个距离：a+b-c 的取值范围是 -255..510，
        /// 用 UInt32 会让负数回绕，比较结果完全错乱（这是 Paeth 最常见的写错点）。
        /// 平局规则：pa 与 pb/pc 相等时优先 a，pb 与 pc 相等时优先 b。
        /// </remarks>
        [[nodiscard]] inline UInt8 PaethPredictor(UInt32 left, UInt32 above, UInt32 upperLeft) noexcept
        {
            const Int32 a = static_cast<Int32>(left);
            const Int32 b = static_cast<Int32>(above);
            const Int32 c = static_cast<Int32>(upperLeft);

            const Int32 p = a + b - c;
            const Int32 pa = (p > a) ? (p - a) : (a - p);
            const Int32 pb = (p > b) ? (p - b) : (b - p);
            const Int32 pc = (p > c) ? (p - c) : (c - p);

            if (pa <= pb && pa <= pc)
            {
                return static_cast<UInt8>(a);
            }
            if (pb <= pc)
            {
                return static_cast<UInt8>(b);
            }
            return static_cast<UInt8>(c);
        }

        /// <summary>颜色类型对应的通道数（调色板按 1 个索引样本计）。</summary>
        /// <param name="type">待求通道数的颜色类型，取值已由 IHDR 校验过。</param>
        /// <returns>灰度 1、RGB 3、调色板 1、灰度+alpha 2、RGBA 4；未知值返回 0。</returns>
        [[nodiscard]] inline UInt32 ChannelCount(PngColorType type) noexcept
        {
            switch (type)
            {
            case PngColorType::Grayscale: return 1;
            case PngColorType::Rgb: return 3;
            case PngColorType::Palette: return 1;
            case PngColorType::GrayscaleAlpha: return 2;
            case PngColorType::Rgba: return 4;
            default: return 0;
            }
        }

        /// <summary>颜色类型名，用于 ToText 与错误信息。</summary>
        /// <param name="type">待取名字的颜色类型，未知取值会落到 "Unknown"。</param>
        /// <returns>可读名字；未知取值返回 "Unknown"。</returns>
        [[nodiscard]] inline const char* ColorTypeName(PngColorType type) noexcept
        {
            switch (type)
            {
            case PngColorType::Grayscale: return "Grayscale";
            case PngColorType::Rgb: return "RGB";
            case PngColorType::Palette: return "Palette";
            case PngColorType::GrayscaleAlpha: return "Grayscale+Alpha";
            case PngColorType::Rgba: return "RGBA";
            default: return "Unknown";
            }
        }

        /// <summary>把某一位深的样本值线性映射到 8 位。</summary>
        /// <param name="sample">原始样本值，范围 0..(2^bitDepth - 1)。</param>
        /// <param name="bitDepth">位深 1/2/4/8/16。</param>
        /// <returns>8 位值。16 位取高字节（截断），低位直接丢弃。</returns>
        /// <remarks>
        /// 低位深用 <c>sample * 255 / max</c> 而不是左移补零：2 位深的最大值 3
        /// 左移 6 位只能到 192，全白会变成浅灰；线性映射才能让 3 映射到 255。
        /// 16 位取高字节是规范允许的近似（相当于除以 257 再截断），不做舍入
        /// 会让 0xFFFF 与 0xFF00 都落到 255，这在"够用就好"的 8 位目标下可接受。
        /// </remarks>
        [[nodiscard]] inline UInt8 ScaleToByte(UInt32 sample, UInt8 bitDepth) noexcept
        {
            if (bitDepth == 8)
            {
                return static_cast<UInt8>(sample);
            }
            if (bitDepth == 16)
            {
                return static_cast<UInt8>(sample >> 8);
            }
            const UInt32 maximum = (1u << bitDepth) - 1u;
            return static_cast<UInt8>((sample * 255u) / maximum);
        }

        /// <summary>从一行已还原的扫描线里取第 index 个样本（按位深解包）。</summary>
        /// <param name="row">该行像素起点（不含过滤器字节）。</param>
        /// <param name="index">样本序号，0 起，按通道顺序排列。</param>
        /// <param name="bitDepth">位深 1/2/4/8/16。</param>
        /// <returns>原始样本值：8 位返回 0..255，16 位返回 0..65535，低位深返回未缩放的原始值。</returns>
        /// <remarks>
        /// 低位深按"高位在前"打包：第 0 个样本占首字节的最高 bitDepth 位。
        /// 16 位按大端存放（PNG 所有多字节整数都是网络序），这一点和第 6 个字节
        /// 之后的数据混在一起时极易写反，写反的表现是整张图偏色但不崩。
        /// </remarks>
        [[nodiscard]] inline UInt32 SampleAt(const UInt8* row, SizeType index, UInt8 bitDepth) noexcept
        {
            if (bitDepth == 8)
            {
                return row[index];
            }
            if (bitDepth == 16)
            {
                const SizeType offset = index * 2;
                return (static_cast<UInt32>(row[offset]) << 8) | static_cast<UInt32>(row[offset + 1]);
            }

            const SizeType bitOffset = index * bitDepth;
            const UInt32 shift = 8u - static_cast<UInt32>(bitDepth) -
                                 static_cast<UInt32>(bitOffset & 7u);
            const UInt32 mask = (1u << bitDepth) - 1u;
            return (static_cast<UInt32>(row[bitOffset >> 3]) >> shift) & mask;
        }

        /// <summary>IHDR 声明的位深是否与颜色类型匹配（规范第 11.2.2 节的组合表）。</summary>
        /// <param name="type">IHDR 里声明的颜色类型。</param>
        /// <param name="bitDepth">IHDR 里声明的位深，取值只能是 1/2/4/8/16。</param>
        /// <returns>组合合法时返回 true。</returns>
        /// <remarks>
        /// 合法组合只有：灰度 1/2/4/8/16、RGB 8/16、调色板 1/2/4/8、GA 8/16、RGBA 8/16。
        /// 校验它的意义在于：行字节数完全由 (宽 × 通道 × 位深) 推出，一个非法位深
        /// 会让后续所有偏移都错位，最终表现是"解出来了但图像斜着花"，比直接报错
        /// 难排查得多。
        /// </remarks>
        [[nodiscard]] inline bool IsBitDepthValid(PngColorType type, UInt8 bitDepth) noexcept
        {
            switch (type)
            {
            case PngColorType::Grayscale:
                return bitDepth == 1 || bitDepth == 2 || bitDepth == 4 ||
                       bitDepth == 8 || bitDepth == 16;
            case PngColorType::Rgb:
            case PngColorType::GrayscaleAlpha:
            case PngColorType::Rgba:
                return bitDepth == 8 || bitDepth == 16;
            case PngColorType::Palette:
                return bitDepth == 1 || bitDepth == 2 || bitDepth == 4 || bitDepth == 8;
            default:
                return false;
            }
        }

        /// <summary>把 0..9 的压缩等级映射到本库 DEFLATE 的枚举档位。</summary>
        /// <param name="level">压缩等级，超出 0..9 时按端点夹取。</param>
        /// <returns>对应的 DeflateLevel。</returns>
        /// <remarks>
        /// 0 走 Store（不压缩，只加块头），1..3 走 Fast，4..7 走 Default，8..9 走 Best。
        /// 夹取而不是报错：等级只是性能提示，调用方传了 12 也应该是"尽力压缩"
        /// 而不是让整张图存不下来。
        /// </remarks>
        [[nodiscard]] inline Compression::DeflateLevel LevelFromInt(Int32 level) noexcept
        {
            if (level <= 0)
            {
                return Compression::DeflateLevel::Store;
            }
            if (level <= 3)
            {
                return Compression::DeflateLevel::Fast;
            }
            if (level <= 7)
            {
                return Compression::DeflateLevel::Default;
            }
            return Compression::DeflateLevel::Best;
        }
    }  // namespace PngDetail

    // ========================================================================
    //  PngInfo
    // ========================================================================
    /// <summary>IHDR 的解析结果：尺寸、位深、颜色类型、是否隔行。</summary>
    /// <remarks>
    /// 只描述文件头声明的内容，不保证后续数据真的能解出来；要确认可解码请用
    /// <c>PngDecoder::Decode</c>。默认值（0x0、8 位、RGBA、非隔行）对应本库
    /// 编码器的输出，也是"空信息"最不意外的形态。
    /// </remarks>
    struct PngInfo final
    {
        /// <summary>宽（像素），规范要求 1..2^31-1。</summary>
        UInt32 Width = 0;

        /// <summary>高（像素），规范要求 1..2^31-1。</summary>
        UInt32 Height = 0;

        /// <summary>每通道位深：1/2/4/8/16，与颜色类型的合法组合见 IsBitDepthValid。</summary>
        UInt8 BitDepth = 8;

        /// <summary>颜色类型，决定通道数与 PLTE/tRNS 是否允许出现。</summary>
        PngColorType ColorType = PngColorType::Rgba;

        /// <summary>true 表示文件采用 Adam7 七遍扫描线存储。</summary>
        bool Interlaced = false;

        /// <summary>每个像素的通道数（调色板按 1 个索引样本计）。</summary>
        /// <returns>灰度 1、RGB 3、调色板 1、灰度+alpha 2、RGBA 4；未知类型返回 0。</returns>
        [[nodiscard]] UInt32 ChannelCount() const noexcept
        {
            return PngDetail::ChannelCount(ColorType);
        }

        /// <summary>生成便于日志输出的单行描述，字段依次为宽、高、位深、颜色类型、隔行状态。</summary>
        /// <returns>形如 <c>1920x1080, 8-bit, RGBA, non-interlaced</c> 的字符串。</returns>
        [[nodiscard]] String ToText() const
        {
            String text;
            PngDetail::AppendUnsigned(text, Width);
            text.PushBack('x');
            PngDetail::AppendUnsigned(text, Height);
            text += ", ";
            PngDetail::AppendUnsigned(text, BitDepth);
            text += "-bit, ";
            text += String(PngDetail::ColorTypeName(ColorType));
            text += Interlaced ? ", Adam7 interlaced" : ", non-interlaced";
            return text;
        }
    };

    // ========================================================================
    //  PngDecodeOptions
    // ========================================================================
    /// <summary>PNG 解码的可选色彩处理策略；默认保持文件样本字节原样。</summary>
    /// <remarks>
    /// gAMA 校正只在请求时执行，并把 PNG 声明的图像 gamma 映射到标准输出 gamma
    /// 0.45455；alpha 通道不作 gamma 变换。sRGB/iCCP 色彩管理不在本选项范围内，且优先级高于 gAMA。
    /// </remarks>
    struct PngDecodeOptions final
    {
        /// <summary>是否应用 gAMA 校正；false 时行为与原解码器完全一致。</summary>
        bool ApplyGammaCorrection = false;
    };

    // ========================================================================
    //  RgbaImage
    // ========================================================================
    /// <summary>行主序的 8 位 RGBA 图像：宽、高、以及长度为 width*height*4 的连续缓冲。</summary>
    /// <remarks>
    /// 之所以不复用 <c>Image&lt;UInt32&gt;</c> 之类的既有类型：
    /// 1. ImageBuffer.h 整体被 ASL_ENABLE_DRAWING 包住，默认关闭时该类型不存在，
    ///    PNG 编解码不该跟着 Drawing 门类的开关一起消失；
    /// 2. Image&lt;T&gt; 是每像素一个 T 的单通道容器，装 RGBA 要么用 UInt32 打包
    ///    （与 PNG 的字节序约定纠缠，容易在 alpha 位置写反），要么扩成多通道模板
    ///    （改动的是另一个文件的公共 API，本次不允许）；
    /// 3. 解码器直接产出字节流，与 PNG 的"每像素 4 字节、R/G/B/A 顺序"一一对应，
    ///    零转换、零假设，对接任何外部图形 API 时只需一次内存拷贝。
    /// 需要落到 Drawing 的容器时，用 MapToArgb / MapToGray 显式搬运。
    /// </remarks>
    class RgbaImage final
    {
    public:
        /// <summary>宽（像素数）；与 Height 一起决定 Pixels 的字节数。</summary>
        UInt32 Width = 0;

        /// <summary>高（像素数）；与 Width 一起决定 Pixels 的字节数。</summary>
        UInt32 Height = 0;

        /// <summary>像素字节，长度恒为 Width*Height*4，顺序为 R,G,B,A。</summary>
        Collections::List<UInt8> Pixels;

        /// <summary>重新分配为指定尺寸并把所有字节清零（等价于全透明黑）。</summary>
        /// <param name="imageWidth">宽，0 表示空图。</param>
        /// <param name="imageHeight">高，0 表示空图。</param>
        /// <returns>尺寸非零且分配成功时返回 true；宽或高为 0 时清空并返回 false。</returns>
        bool Create(UInt32 imageWidth, UInt32 imageHeight)
        {
            Width = imageWidth;
            Height = imageHeight;
            Pixels.Clear();
            if (imageWidth == 0 || imageHeight == 0)
            {
                return false;
            }
            Pixels.Resize(static_cast<SizeType>(imageWidth) * imageHeight * 4u, 0);
            return true;
        }

        /// <summary>是否没有像素（宽或高为 0，或缓冲长度与尺寸不符）。</summary>
        /// <returns>不能安全按 (x, y) 寻址时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            const SizeType expected = static_cast<SizeType>(Width) * Height * 4u;
            return Width == 0 || Height == 0 || Pixels.Count() != expected;
        }

        /// <summary>取第 y 行的首地址（可写）。</summary>
        /// <param name="y">行下标，调用方保证小于 Height。</param>
        /// <returns>该行第一个像素的 R 通道地址；空图返回 nullptr。</returns>
        [[nodiscard]] UInt8* Row(UInt32 y) noexcept
        {
            if (IsEmpty())
            {
                return nullptr;
            }
            return Pixels.Data() + static_cast<SizeType>(y) * Width * 4u;
        }

        /// <summary>取第 y 行的首地址（只读）。</summary>
        /// <param name="y">行下标，调用方保证小于 Height。</param>
        /// <returns>该行第一个像素的 R 通道地址；空图返回 nullptr。</returns>
        [[nodiscard]] const UInt8* Row(UInt32 y) const noexcept
        {
            if (IsEmpty())
            {
                return nullptr;
            }
            return Pixels.Data() + static_cast<SizeType>(y) * Width * 4u;
        }
    };

    // ========================================================================
    //  PngDecoder
    // ========================================================================
    /// <summary>PNG 解码器：把文件字节还原成行主序 RGBA8，不做任何隐式色彩变换。</summary>
    /// <remarks>
    /// 所有函数都是静态的、无状态、线程安全（只在栈和输出容器上工作）。
    /// 输入按"不可信字节流"对待：每个长度字段先与剩余字节数比较再使用，
    /// 解压时给 zlib 一个等于"按 IHDR 算出的应有长度"的上限，从而同时挡住
    /// 越界读与解压炸弹。
    /// </remarks>
    class PngDecoder final
    {
    public:
        /// <summary>禁用实例化：解码过程不持有跨调用的状态。</summary>
        PngDecoder() = delete;

        /// <summary>只解析 IHDR 与必要的前置校验，不解压 IDAT（用于快速探测尺寸）。</summary>
        /// <param name="data">指向完整文件缓冲的首字节，签名必须位于该位置。</param>
        /// <param name="size">文件缓冲的字节数，chunk 读取一律以此为界。</param>
        /// <param name="out">成功时填入 IHDR 内容；失败时恢复为默认值。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>签名正确、首个 chunk 是合法 IHDR 且其 CRC 通过时返回 true。</returns>
        /// <remarks>
        /// 只走一遍 chunk 头链，遇到 IDAT 立刻停：探测尺寸不需要解压，也就不该
        /// 为一张 100 MB 的图付出解压代价。但"能读出信息"不等于"能解码"——
        /// 后面的 PLTE 缺失、IDAT 截断、过滤器非法都还要靠 Decode 才能发现。
        /// </remarks>
        static bool ReadInfo(const UInt8* data, SizeType size, PngInfo& out, String& error)
        {
            error = String();
            out = PngInfo{};

            if (data == nullptr)
            {
                error = String("PngDecoder::ReadInfo: data is null");
                return false;
            }
            if (!PngDetail::HasSignature(data, size))
            {
                error = String("PngDecoder::ReadInfo: not a PNG file (8-byte signature mismatch)");
                return false;
            }
            if (size - PngDetail::SignatureSize < PngDetail::ChunkOverhead + PngDetail::IhdrLength)
            {
                error = String("PngDecoder::ReadInfo: buffer ends before the IHDR chunk is complete");
                return false;
            }

            PngDetail::ChunkView chunk;
            SizeType next = 0;
            if (!PngDetail::NextChunk(data, size, PngDetail::SignatureSize, chunk, next, error))
            {
                return false;
            }
            if (!PngDetail::TypeEquals(chunk.Type, "IHDR"))
            {
                error = String("PngDecoder::ReadInfo: first chunk is not IHDR");
                return false;
            }

            PngInfo parsed;
            if (!ParseIhdr(chunk.Data, chunk.Length, parsed, error))
            {
                return false;
            }
            out = parsed;
            return true;
        }

        /// <summary>解码为 8 位 RGBA：行主序，每像素 4 字节，顺序 R,G,B,A。</summary>
        /// <param name="data">指向完整文件缓冲的首字节，必须先匹配 8 字节签名。</param>
        /// <param name="size">文件缓冲字节数，越界读取一律按"被截断"拒绝。</param>
        /// <param name="info">成功时填入 IHDR 内容；失败时恢复为默认值。</param>
        /// <param name="rgba">输出缓冲，成功时长度恰为 width*height*4；失败时被清空。</param>
        /// <param name="error">失败原因（含具体 chunk 名或坐标）；成功时被清空。</param>
        /// <param name="options">可选 gAMA 校正；默认选项保持既有像素字节值。</param>
        /// <returns>整条流水线（签名、chunk 链、PLTE/tRNS、zlib、过滤器、展开）全部通过时返回 true。</returns>
        /// <remarks>
        /// 处理顺序与失败点：
        /// 1. 签名与 chunk 链（含每块 CRC）；
        /// 2. IHDR：尺寸上限、位深与颜色类型组合、压缩/过滤/隔行字段；
        /// 3. PLTE / tRNS 的存在性与长度（调色板图缺 PLTE 直接拒绝）；
        /// 4. 拼接全部 IDAT 作为一条 zlib 流解压 —— zlib 的 Adler-32 会覆盖
        ///    全部解压结果，因此 IDAT 里任何一个字节被改写都会在这里失败；
        /// 5. 解压长度必须**恰好**等于非交错行或七个 Adam7 pass 的扫描线总长；
        /// 6. 每个 pass 独立去过滤（pass 边界重置上行历史），再按网格散布到 RGBA8；
        /// 7. 展开颜色样本（16 位取高字节、低位深线性映射、调色板查表），可选 gAMA。
        /// 调色板索引越界按错误处理而不是夹取到黑色：索引越界说明 PLTE 与 IDAT
        /// 不匹配，静默产出"少数像素变黑"的图比失败更难发现。
        /// </remarks>
        static bool Decode(const UInt8* data, SizeType size, PngInfo& info,
                           Collections::List<UInt8>& rgba, String& error,
                           const PngDecodeOptions& options = PngDecodeOptions{})
        {
            error = String();
            rgba.Clear();
            rgba.Reserve(size);
            info = PngInfo{};

            if (data == nullptr)
            {
                error = String("PngDecoder::Decode: data is null");
                return false;
            }
            if (!PngDetail::HasSignature(data, size))
            {
                error = String("PngDecoder::Decode: not a PNG file (8-byte signature mismatch)");
                return false;
            }
            if (size - PngDetail::SignatureSize < PngDetail::ChunkOverhead + PngDetail::IhdrLength)
            {
                error = String("PngDecoder::Decode: buffer ends before the IHDR chunk is complete");
                return false;
            }

            PngInfo parsed;
            bool haveHeader = false;
            bool haveEnd = false;
            bool havePalette = false;
            UInt32 paletteEntries = 0;

            UInt8 palette[768] = {};
            UInt8 paletteAlpha[256] = {};
            for (SizeType index = 0; index < 256; ++index)
            {
                paletteAlpha[index] = 255;
            }

            bool haveTransparency = false;
            bool haveGamma = false;
            bool haveSrgb = false;
            bool haveIccp = false;
            bool haveIdat = false;
            bool gammaSuperseded = false;
            UInt32 gammaValue = 0;
            UInt16 transparentGray = 0;
            UInt16 transparentRed = 0;
            UInt16 transparentGreen = 0;
            UInt16 transparentBlue = 0;

            Collections::List<UInt8> compressed;
            SizeType offset = PngDetail::SignatureSize;
            SizeType chunkIndex = 0;

            while (offset < size && !haveEnd)
            {
                PngDetail::ChunkView chunk;
                SizeType next = 0;
                if (!PngDetail::NextChunk(data, size, offset, chunk, next, error))
                {
                    return false;
                }

                if (PngDetail::TypeEquals(chunk.Type, "IHDR"))
                {
                    if (chunkIndex != 0)
                    {
                        error = String("PNG: IHDR must be the very first chunk");
                        return false;
                    }
                    if (!ParseIhdr(chunk.Data, chunk.Length, parsed, error))
                    {
                        return false;
                    }
                    haveHeader = true;
                }
                else if (!haveHeader)
                {
                    error = String("PNG: first chunk is not IHDR");
                    return false;
                }
                else if (PngDetail::TypeEquals(chunk.Type, "PLTE"))
                {
                    if (chunk.Length == 0 || chunk.Length % 3 != 0 || chunk.Length > 768)
                    {
                        error = String("PNG: PLTE length must be a non-zero multiple of 3 and at most 768");
                        return false;
                    }
                    if (parsed.ColorType == PngColorType::Grayscale ||
                        parsed.ColorType == PngColorType::GrayscaleAlpha)
                    {
                        error = String("PNG: PLTE is forbidden for grayscale color types");
                        return false;
                    }
                    paletteEntries = static_cast<UInt32>(chunk.Length / 3);
                    if (parsed.ColorType == PngColorType::Palette &&
                        paletteEntries > (1u << parsed.BitDepth))
                    {
                        error = String("PNG: PLTE has more entries than the bit depth allows");
                        return false;
                    }
                    for (SizeType index = 0; index < chunk.Length; ++index)
                    {
                        palette[index] = chunk.Data[index];
                    }
                    havePalette = true;
                }
                else if (PngDetail::TypeEquals(chunk.Type, "sRGB"))
                {
                    if (chunk.Length != 1 || chunk.Data[0] > 3u || haveSrgb || haveIccp ||
                        havePalette || haveIdat)
                    {
                        error = String("PNG: sRGB must precede PLTE/IDAT, be one byte in 0..3, and exclude iCCP");
                        return false;
                    }
                    haveSrgb = true;
                    gammaSuperseded = true;
                }
                else if (PngDetail::TypeEquals(chunk.Type, "iCCP"))
                {
                    if (haveSrgb || haveIccp || havePalette || haveIdat)
                    {
                        error = String("PNG: iCCP must precede PLTE/IDAT, appear once, and exclude sRGB");
                        return false;
                    }
                    haveIccp = true;
                    gammaSuperseded = true;
                }
                else if (PngDetail::TypeEquals(chunk.Type, "gAMA"))
                {
                    if (chunk.Length != 4)
                    {
                        error = String("PNG: gAMA must be exactly 4 bytes");
                        return false;
                    }
                    if (havePalette || haveIdat)
                    {
                        error = String("PNG: gAMA must precede PLTE and IDAT");
                        return false;
                    }
                    if (haveGamma)
                    {
                        error = String("PNG: duplicate gAMA chunk");
                        return false;
                    }
                    gammaValue = PngDetail::ReadU32Be(chunk.Data);
                    if (gammaValue == 0)
                    {
                        error = String("PNG: gAMA value must be non-zero");
                        return false;
                    }
                    haveGamma = true;
                }
                else if (PngDetail::TypeEquals(chunk.Type, "tRNS"))
                {
                    switch (parsed.ColorType)
                    {
                    case PngColorType::Palette:
                    {
                        if (!havePalette)
                        {
                            error = String("PNG: tRNS for a palette image must follow PLTE");
                            return false;
                        }
                        if (chunk.Length > paletteEntries)
                        {
                            error = String("PNG: tRNS has more alpha entries than PLTE has colors");
                            return false;
                        }
                        for (SizeType index = 0; index < chunk.Length; ++index)
                        {
                            paletteAlpha[index] = chunk.Data[index];
                        }
                        haveTransparency = true;
                        break;
                    }
                    case PngColorType::Grayscale:
                    {
                        if (chunk.Length != 2)
                        {
                            error = String("PNG: tRNS for grayscale must be exactly 2 bytes");
                            return false;
                        }
                        transparentGray = PngDetail::ReadU16Be(chunk.Data);
                        haveTransparency = true;
                        break;
                    }
                    case PngColorType::Rgb:
                    {
                        if (chunk.Length != 6)
                        {
                            error = String("PNG: tRNS for RGB must be exactly 6 bytes");
                            return false;
                        }
                        transparentRed = PngDetail::ReadU16Be(chunk.Data);
                        transparentGreen = PngDetail::ReadU16Be(chunk.Data + 2);
                        transparentBlue = PngDetail::ReadU16Be(chunk.Data + 4);
                        haveTransparency = true;
                        break;
                    }
                    default:
                    {
                        error = String("PNG: tRNS is not allowed for color types that carry an alpha channel");
                        return false;
                    }
                    }
                }
                else if (PngDetail::TypeEquals(chunk.Type, "IDAT"))
                {
                    if (parsed.ColorType == PngColorType::Palette && !havePalette)
                    {
                        error = String("PNG: palette image has IDAT before PLTE");
                        return false;
                    }
                    compressed.PushRange(chunk.Data, chunk.Length);
                    haveIdat = true;
                }
                else if (PngDetail::TypeEquals(chunk.Type, "IEND"))
                {
                    if (chunk.Length != 0)
                    {
                        error = String("PNG: IEND must have an empty data field");
                        return false;
                    }
                    haveEnd = true;
                }
                else if (!PngDetail::IsAncillary(chunk.Type))
                {
                    error = String("PNG: unknown critical chunk '");
                    error.Append(reinterpret_cast<const char*>(chunk.Type), 4);
                    error += String("' cannot be ignored");
                    return false;
                }

                offset = next;
                ++chunkIndex;
            }

            if (!haveHeader)
            {
                error = String("PNG: IHDR not found");
                return false;
            }
            if (!haveEnd)
            {
                error = String("PNG: IEND not found (file is truncated)");
                return false;
            }
            if (parsed.ColorType == PngColorType::Palette && !havePalette)
            {
                error = String("PNG: palette image is missing the PLTE chunk");
                return false;
            }
            if (compressed.Count() == 0)
            {
                error = String("PNG: no IDAT data");
                return false;
            }

            const UInt32 channels = parsed.ChannelCount();
            const UInt64 bitsPerPixel = static_cast<UInt64>(channels) * parsed.BitDepth;
            static constexpr UInt32 passStartX[7] = {0, 4, 0, 2, 0, 1, 0};
            static constexpr UInt32 passStartY[7] = {0, 0, 4, 0, 2, 0, 1};
            static constexpr UInt32 passStepX[7] = {8, 8, 4, 4, 2, 2, 1};
            static constexpr UInt32 passStepY[7] = {8, 8, 8, 4, 4, 2, 2};
            const UInt32 passCount = parsed.Interlaced ? 7u : 1u;
            UInt32 passWidths[7] = {};
            UInt32 passHeights[7] = {};
            UInt64 passRowBytes[7] = {};
            UInt64 rawBytes64 = 0;

            for (UInt32 pass = 0; pass < passCount; ++pass)
            {
                const UInt32 startX = parsed.Interlaced ? passStartX[pass] : 0u;
                const UInt32 startY = parsed.Interlaced ? passStartY[pass] : 0u;
                const UInt32 stepX = parsed.Interlaced ? passStepX[pass] : 1u;
                const UInt32 stepY = parsed.Interlaced ? passStepY[pass] : 1u;
                passWidths[pass] = parsed.Width > startX
                    ? (parsed.Width - startX + stepX - 1u) / stepX : 0u;
                passHeights[pass] = parsed.Height > startY
                    ? (parsed.Height - startY + stepY - 1u) / stepY : 0u;
                if (passWidths[pass] == 0 || passHeights[pass] == 0)
                {
                    continue;
                }

                passRowBytes[pass] =
                    (static_cast<UInt64>(passWidths[pass]) * bitsPerPixel + 7ull) / 8ull;
                const UInt64 scanlineBytes = passRowBytes[pass] + 1ull;
                if (scanlineBytes > PngDetail::MaxRawBytes / passHeights[pass] ||
                    scanlineBytes * passHeights[pass] > PngDetail::MaxRawBytes - rawBytes64)
                {
                    error = String("PNG: image scanline data exceeds the 1 GiB decode budget");
                    return false;
                }
                rawBytes64 += scanlineBytes * passHeights[pass];
            }

            if (rawBytes64 == 0)
            {
                error = String("PNG: image has no scanlines");
                return false;
            }

            const SizeType rawBytes = static_cast<SizeType>(rawBytes64);
            Collections::List<UInt8> raw;
            if (!Compression::Zlib::Decompress(compressed.Data(), compressed.Count(), raw,
                                               rawBytes, error))
            {
                return false;
            }
            if (raw.Count() != rawBytes)
            {
                error = String("PNG: IDAT decompressed to ");
                PngDetail::AppendUnsigned(error, raw.Count());
                error += String(" bytes, but IHDR implies ");
                PngDetail::AppendUnsigned(error, rawBytes);
                error += String(" bytes (image data and header disagree)");
                raw.Clear();
                return false;
            }

            rgba.Resize(static_cast<SizeType>(parsed.Width) * parsed.Height * 4u, 0);
            SizeType rawOffset = 0;
            for (UInt32 pass = 0; pass < passCount; ++pass)
            {
                if (passWidths[pass] == 0 || passHeights[pass] == 0)
                {
                    continue;
                }

                const SizeType rowBytes = static_cast<SizeType>(passRowBytes[pass]);
                const SizeType passBytes = (rowBytes + 1u) * passHeights[pass];
                Collections::List<UInt8> passRaw;
                passRaw.Reserve(passBytes);
                for (SizeType index = 0; index < passBytes; ++index)
                {
                    passRaw.PushBack(raw[rawOffset + index]);
                }
                rawOffset += passBytes;
                const UInt32 bytesPerPixel =
                    (channels * static_cast<UInt32>(parsed.BitDepth) + 7u) / 8u;
                if (!UnfilterRows(passRaw, passHeights[pass], rowBytes, bytesPerPixel, error))
                {
                    rgba.Clear();
                    return false;
                }

                const UInt32 startX = parsed.Interlaced ? passStartX[pass] : 0u;
                const UInt32 startY = parsed.Interlaced ? passStartY[pass] : 0u;
                const UInt32 stepX = parsed.Interlaced ? passStepX[pass] : 1u;
                const UInt32 stepY = parsed.Interlaced ? passStepY[pass] : 1u;
                if (!ExpandRows(passRaw, rowBytes, parsed, passWidths[pass], passHeights[pass],
                                startX, startY, stepX, stepY, palette, paletteAlpha,
                                paletteEntries, haveTransparency, transparentGray, transparentRed,
                                transparentGreen, transparentBlue, haveGamma, gammaValue,
                                options.ApplyGammaCorrection && !gammaSuperseded, rgba, error))
                {
                    rgba.Clear();
                    return false;
                }
            }

            info = parsed;
            return true;
        }

    private:
        /// <summary>校验并解析 13 字节 IHDR 数据区。</summary>
        /// <param name="chunk">指向 IHDR 数据区（不含 Length/Type/Crc）。</param>
        /// <param name="length">数据区字节数，必须是 13。</param>
        /// <param name="info">成功时填入解析结果。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>字段全部合法时返回 true。</returns>
        /// <remarks>
        /// 逐字段拒绝的理由：宽高为 0 会让行字节数变成 0（后续取模/除零）、
        /// 超过 2^31-1 是规范禁止的伪造值、压缩方法必须是 0（否则数据不是
        /// DEFLATE）、过滤方法必须是 0（否则过滤器编号另有含义）、隔行只能是
        /// 0 或 1。这些都不做"取默认值继续"的兜底，因为任何兜底都会让后续
        /// 的偏移计算失去依据。
        /// </remarks>
        static bool ParseIhdr(const UInt8* chunk, SizeType length, PngInfo& info, String& error)
        {
            if (length != PngDetail::IhdrLength)
            {
                error = String("PNG: IHDR must be exactly 13 bytes, got ");
                PngDetail::AppendUnsigned(error, length);
                return false;
            }

            const UInt32 width = PngDetail::ReadU32Be(chunk);
            const UInt32 height = PngDetail::ReadU32Be(chunk + 4);
            const UInt8 bitDepth = chunk[8];
            const UInt8 colorTypeByte = chunk[9];
            const UInt8 compression = chunk[10];
            const UInt8 filterMethod = chunk[11];
            const UInt8 interlace = chunk[12];

            if (width == 0 || height == 0)
            {
                error = String("PNG: IHDR declares a zero width or height");
                return false;
            }
            if (width > PngDetail::MaxDimension || height > PngDetail::MaxDimension)
            {
                error = String("PNG: IHDR width/height exceeds the 2^31-1 limit");
                return false;
            }

            PngColorType colorType = PngColorType::Rgba;
            switch (colorTypeByte)
            {
            case 0: colorType = PngColorType::Grayscale; break;
            case 2: colorType = PngColorType::Rgb; break;
            case 3: colorType = PngColorType::Palette; break;
            case 4: colorType = PngColorType::GrayscaleAlpha; break;
            case 6: colorType = PngColorType::Rgba; break;
            default:
                error = String("PNG: IHDR color type ");
                PngDetail::AppendUnsigned(error, colorTypeByte);
                error += String(" is reserved (only 0/2/3/4/6 are defined)");
                return false;
            }

            if (!PngDetail::IsBitDepthValid(colorType, bitDepth))
            {
                error = String("PNG: bit depth ");
                PngDetail::AppendUnsigned(error, bitDepth);
                error += String(" is not allowed for color type ");
                error += String(PngDetail::ColorTypeName(colorType));
                return false;
            }
            if (compression != 0)
            {
                error = String("PNG: IHDR compression method must be 0 (DEFLATE-only)");
                return false;
            }
            if (filterMethod != 0)
            {
                error = String("PNG: IHDR filter method must be 0");
                return false;
            }
            if (interlace > 1)
            {
                error = String("PNG: IHDR interlace method must be 0 or 1");
                return false;
            }

            info.Width = width;
            info.Height = height;
            info.BitDepth = bitDepth;
            info.ColorType = colorType;
            info.Interlaced = (interlace == 1);
            return true;
        }

        /// <summary>原地还原所有扫描线的过滤器。</summary>
        /// <param name="raw">解压后的原始数据，布局为 height 行，每行 1+rowBytes 字节。</param>
        /// <param name="height">扫描线行数，等于 IHDR 的 Height。</param>
        /// <param name="rowBytes">每行像素字节数，不含行首那一个过滤器字节。</param>
        /// <param name="bytesPerPixel">过滤器用的 bpp，至少为 1。</param>
        /// <param name="error">遇到非法过滤器编号时写入原因。</param>
        /// <returns>全部行还原成功时返回 true。</returns>
        /// <remarks>
        /// 原地还原之所以安全：第 y 行只读"本行左侧已还原字节"与"第 y-1 行
        /// 已还原字节"，两者在正向遍历时都已经处理过；写入位置始终是当前字节，
        /// 不会读到还没还原的数据。
        /// 行跨度是 rowBytes+1 而不是 rowBytes —— 那个多出来的字节就是过滤器
        /// 编号，忘记它会让所有行整体错位一个字节，图像呈现"斜向撕裂"。
        /// </remarks>
        static bool UnfilterRows(Collections::List<UInt8>& raw, UInt32 height,
                                 SizeType rowBytes, UInt32 bytesPerPixel, String& error)
        {
            const SizeType stride = rowBytes + 1;
            UInt8* base = raw.Data();

            for (UInt32 y = 0; y < height; ++y)
            {
                const SizeType rowStart = static_cast<SizeType>(y) * stride;
                const UInt8 filter = base[rowStart];
                UInt8* row = base + rowStart + 1;
                const UInt8* previous = (y == 0) ? nullptr : (base + (rowStart - stride) + 1);

                switch (filter)
                {
                case 0:
                {
                    break;
                }
                case 1:
                {
                    for (SizeType index = bytesPerPixel; index < rowBytes; ++index)
                    {
                        row[index] = static_cast<UInt8>(row[index] + row[index - bytesPerPixel]);
                    }
                    break;
                }
                case 2:
                {
                    if (previous != nullptr)
                    {
                        for (SizeType index = 0; index < rowBytes; ++index)
                        {
                            row[index] = static_cast<UInt8>(row[index] + previous[index]);
                        }
                    }
                    break;
                }
                case 3:
                {
                    for (SizeType index = 0; index < rowBytes; ++index)
                    {
                        const UInt32 left = (index >= bytesPerPixel) ? row[index - bytesPerPixel] : 0u;
                        const UInt32 above = (previous != nullptr) ? previous[index] : 0u;
                        const UInt32 average = (left + above) / 2u;
                        row[index] = static_cast<UInt8>(row[index] + average);
                    }
                    break;
                }
                case 4:
                {
                    for (SizeType index = 0; index < rowBytes; ++index)
                    {
                        const UInt32 left = (index >= bytesPerPixel) ? row[index - bytesPerPixel] : 0u;
                        const UInt32 above = (previous != nullptr) ? previous[index] : 0u;
                        const UInt32 upperLeft =
                            (previous != nullptr && index >= bytesPerPixel)
                                ? previous[index - bytesPerPixel]
                                : 0u;
                        row[index] = static_cast<UInt8>(
                            row[index] + PngDetail::PaethPredictor(left, above, upperLeft));
                    }
                    break;
                }
                default:
                {
                    error = String("PNG: row ");
                    PngDetail::AppendUnsigned(error, y);
                    error += String(" uses filter type ");
                    PngDetail::AppendUnsigned(error, filter);
                    error += String(" (only 0..4 are defined)");
                    return false;
                }
                }
            }
            return true;
        }

        /// <summary>把已还原的扫描线展开成 8 位 RGBA。</summary>
        /// <param name="raw">已去过滤的扫描线数据。</param>
        /// <param name="rowBytes">每行像素字节数（不含过滤器字节）。</param>
        /// <param name="info">已校验的 IHDR 内容。</param>
        /// <param name="palette">PLTE 数据（最多 768 字节），非调色板图不使用。</param>
        /// <param name="paletteAlpha">tRNS 给出的逐项 alpha，未覆盖项默认 255。</param>
        /// <param name="paletteEntries">PLTE 的项数。</param>
        /// <param name="hasTransparency">是否存在 tRNS。</param>
        /// <param name="transparentGray">tRNS 声明的透明灰度样本（原始量级）。</param>
        /// <param name="transparentRed">tRNS 声明的透明红分量（原始量级）。</param>
        /// <param name="transparentGreen">tRNS 声明的透明绿分量（原始量级）。</param>
        /// <param name="transparentBlue">tRNS 声明的透明蓝分量（原始量级）。</param>
        /// <param name="rgba">输出缓冲，被重设为 width*height*4 字节。</param>
        /// <param name="error">调色板索引越界时写入原因与坐标。</param>
        /// <returns>全部像素展开成功时返回 true；失败时 rgba 被清空。</returns>
        /// <remarks>
        /// 每种颜色类型走独立分支而不是在循环里做多路判断：展开是纯内存带宽
        /// 密集的循环，把这层 switch 提到行外能让编译器把每种形态都向量化。
        /// tRNS 的比较一律使用**原始样本值**（16 位比较 16 位、低位深比较未缩放
        /// 的值），而不是映射后的 8 位值 —— 否则 16 位文件里 0x1234 与 0x1200
        /// 会被当成同一个透明色，出现"本应透明的地方有一条实边"。
        /// </remarks>
        static bool ExpandRows(const Collections::List<UInt8>& raw, SizeType rowBytes,
                               const PngInfo& info, UInt32 passWidth, UInt32 passHeight,
                               UInt32 startX, UInt32 startY, UInt32 stepX, UInt32 stepY,
                               const UInt8* palette, const UInt8* paletteAlpha,
                               UInt32 paletteEntries, bool hasTransparency, UInt16 transparentGray,
                               UInt16 transparentRed, UInt16 transparentGreen,
                               UInt16 transparentBlue, bool hasGamma, UInt32 gammaValue,
                               bool applyGamma, Collections::List<UInt8>& rgba, String& error)
        {
            const UInt32 width = info.Width;
            const UInt8 depth = info.BitDepth;

            UInt8* destination = rgba.Data();
            const SizeType stride = rowBytes + 1;
            const double gammaExponent = applyGamma && hasGamma
                ? 0.45455 / (static_cast<double>(gammaValue) / 100000.0) : 1.0;
            auto correctByte = [&](UInt8 value) -> UInt8
            {
                if (gammaExponent == 1.0)
                {
                    return value;
                }
                const double corrected = std::pow(static_cast<double>(value) / 255.0,
                                                  gammaExponent) * 255.0;
                const UInt32 rounded = static_cast<UInt32>(corrected + 0.5);
                return static_cast<UInt8>(rounded > 255u ? 255u : rounded);
            };
            auto colorByte = [&](UInt32 sample) -> UInt8
            {
                return correctByte(PngDetail::ScaleToByte(sample, depth));
            };

            for (UInt32 y = 0; y < passHeight; ++y)
            {
                const UInt8* row = raw.Data() + static_cast<SizeType>(y) * stride + 1;
                const UInt32 targetY = startY + y * stepY;
                UInt8* out = destination + static_cast<SizeType>(targetY) * width * 4u;

                switch (info.ColorType)
                {
                case PngColorType::Grayscale:
                {
                    for (UInt32 x = 0; x < passWidth; ++x)
                    {
                        const UInt32 sample = PngDetail::SampleAt(row, x, depth);
                        const UInt8 gray = colorByte(sample);
                        const bool transparent =
                            hasTransparency && sample == static_cast<UInt32>(transparentGray);
                        const SizeType pixel = static_cast<SizeType>(startX + x * stepX) * 4u;
                        out[pixel] = gray;
                        out[pixel + 1] = gray;
                        out[pixel + 2] = gray;
                        out[pixel + 3] = transparent ? static_cast<UInt8>(0) : static_cast<UInt8>(255);
                    }
                    break;
                }
                case PngColorType::Rgb:
                {
                    for (UInt32 x = 0; x < passWidth; ++x)
                    {
                        const SizeType base = static_cast<SizeType>(x) * 3u;
                        const UInt32 red = PngDetail::SampleAt(row, base, depth);
                        const UInt32 green = PngDetail::SampleAt(row, base + 1, depth);
                        const UInt32 blue = PngDetail::SampleAt(row, base + 2, depth);
                        const bool transparent =
                            hasTransparency &&
                            red == static_cast<UInt32>(transparentRed) &&
                            green == static_cast<UInt32>(transparentGreen) &&
                            blue == static_cast<UInt32>(transparentBlue);
                        const SizeType pixel = static_cast<SizeType>(startX + x * stepX) * 4u;
                        out[pixel] = colorByte(red);
                        out[pixel + 1] = colorByte(green);
                        out[pixel + 2] = colorByte(blue);
                        out[pixel + 3] = transparent ? static_cast<UInt8>(0) : static_cast<UInt8>(255);
                    }
                    break;
                }
                case PngColorType::Palette:
                {
                    for (UInt32 x = 0; x < passWidth; ++x)
                    {
                        const UInt32 index = PngDetail::SampleAt(row, x, depth);
                        if (index >= paletteEntries)
                        {
                            error = String("PNG: palette index ");
                            PngDetail::AppendUnsigned(error, index);
                            error += String(" at (");
                            PngDetail::AppendUnsigned(error, x);
                            error += String(", ");
                            PngDetail::AppendUnsigned(error, y);
                            error += String(") exceeds PLTE size ");
                            PngDetail::AppendUnsigned(error, paletteEntries);
                            rgba.Clear();
                            return false;
                        }
                        const SizeType pixel = static_cast<SizeType>(startX + x * stepX) * 4u;
                        out[pixel] = correctByte(palette[index * 3u]);
                        out[pixel + 1] = correctByte(palette[index * 3u + 1]);
                        out[pixel + 2] = correctByte(palette[index * 3u + 2]);
                        out[pixel + 3] = paletteAlpha[index];
                    }
                    break;
                }
                case PngColorType::GrayscaleAlpha:
                {
                    for (UInt32 x = 0; x < passWidth; ++x)
                    {
                        const SizeType base = static_cast<SizeType>(x) * 2u;
                        const UInt32 graySample = PngDetail::SampleAt(row, base, depth);
                        const UInt32 alphaSample = PngDetail::SampleAt(row, base + 1, depth);
                        const UInt8 gray = colorByte(graySample);
                        const SizeType pixel = static_cast<SizeType>(startX + x * stepX) * 4u;
                        out[pixel] = gray;
                        out[pixel + 1] = gray;
                        out[pixel + 2] = gray;
                        out[pixel + 3] = PngDetail::ScaleToByte(alphaSample, depth);
                    }
                    break;
                }
                case PngColorType::Rgba:
                {
                    for (UInt32 x = 0; x < passWidth; ++x)
                    {
                        const SizeType base = static_cast<SizeType>(x) * 4u;
                        const SizeType pixel = static_cast<SizeType>(startX + x * stepX) * 4u;
                        out[pixel] = colorByte(PngDetail::SampleAt(row, base, depth));
                        out[pixel + 1] = colorByte(PngDetail::SampleAt(row, base + 1, depth));
                        out[pixel + 2] = colorByte(PngDetail::SampleAt(row, base + 2, depth));
                        out[pixel + 3] = PngDetail::ScaleToByte(PngDetail::SampleAt(row, base + 3, depth), depth);
                    }
                    break;
                }
                default:
                {
                    error = String("PNG: unsupported color type in the expansion stage");
                    rgba.Clear();
                    return false;
                }
                }
            }
            return true;
        }
    };

    // ========================================================================
    //  PngEncoder
    // ========================================================================
    /// <summary>PNG 编码器：从行主序 RGBA8 生成合法的 PNG 字节流。</summary>
    /// <remarks>
    /// 输出固定为 8 位 RGBA（颜色类型 6、非隔行），因此解码端只需要一条路径。
    /// 全部 chunk 都带正确的 CRC32；IDAT 超过 1 MiB 时按 1 MiB 拆块，小于等于
    /// 1 MiB 时只有一个 IDAT。
    /// </remarks>
    class PngEncoder final
    {
    public:
        /// <summary>逐行过滤器策略。</summary>
        enum class FilterStrategy : UInt8
        {
            /// <summary>每行都用 None（过滤器 0）：输出体积最大，但压缩前不做任何计算，最快。</summary>
            None = 0,
            /// <summary>每行都用 Paeth（过滤器 4）：对照片与渐变通常最省字节，固定开销也固定。</summary>
            Paeth = 1,
            /// <summary>逐行在五种过滤器里选"绝对值和最小"的那个：压缩率最好，代价是每行多算四遍。</summary>
            Adaptive = 2
        };

        /// <summary>禁用实例化：编码过程不持有跨调用的状态。</summary>
        PngEncoder() = delete;

        /// <summary>用自适应过滤策略编码 RGBA8。</summary>
        /// <param name="rgba">输入像素，长度必须为 width*height*4，顺序 R,G,B,A。</param>
        /// <param name="width">宽，1..2^31-1。</param>
        /// <param name="height">高，1..2^31-1。</param>
        /// <param name="out">输出容器；成功时被覆写为完整 PNG 文件字节。</param>
        /// <param name="compressionLevel">zlib 压缩等级 0..9，超出按端点夹取；默认 6。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>参数合法且 zlib 压缩成功时返回 true。</returns>
        static bool EncodeRgba8(const UInt8* rgba, UInt32 width, UInt32 height,
                                Collections::List<UInt8>& out, Int32 compressionLevel,
                                String& error)
        {
            return EncodeCore(rgba, width, height, out, FilterStrategy::Adaptive,
                              compressionLevel, error);
        }

        /// <summary>用指定过滤策略编码 RGBA8。</summary>
        /// <param name="rgba">输入像素，长度必须为 width*height*4，顺序 R,G,B,A。</param>
        /// <param name="width">宽，1..2^31-1。</param>
        /// <param name="height">高，1..2^31-1。</param>
        /// <param name="out">输出容器；成功时被覆写为完整 PNG 文件字节。</param>
        /// <param name="strategy">逐行过滤器策略。</param>
        /// <param name="compressionLevel">zlib 压缩等级 0..9，超出按端点夹取。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>参数合法且 zlib 压缩成功时返回 true。</returns>
        /// <remarks>
        /// 过滤只影响压缩率，不影响可解性：任何标准解码器都会按行首的过滤器
        /// 编号还原，所以三种策略产生的文件在语义上完全等价。
        /// </remarks>
        static bool EncodeRgba8(const UInt8* rgba, UInt32 width, UInt32 height,
                                Collections::List<UInt8>& out, FilterStrategy strategy,
                                Int32 compressionLevel, String& error)
        {
            return EncodeCore(rgba, width, height, out, strategy, compressionLevel, error);
        }

    private:
        /// <summary>IDAT 单块上限；超过就拆块，避免把 Length 逼近 2^31-1 的上限。</summary>
        inline static constexpr SizeType IdatChunkLimit = 1u << 20;

        /// <summary>编码主流程：参数校验 → 逐行过滤 → zlib → 拼装 chunk。</summary>
        /// <param name="rgba">输入像素，长度必须为 width*height*4。</param>
        /// <param name="width">宽（像素数），为 0 或超过 2^31-1 时直接失败。</param>
        /// <param name="height">高（像素数），为 0 或超过 2^31-1 时直接失败。</param>
        /// <param name="out">输出容器，成功时被覆写为完整 PNG 字节流。</param>
        /// <param name="strategy">逐行过滤器策略。</param>
        /// <param name="compressionLevel">zlib 压缩等级。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 缓冲预算与解码端一致（1 GiB）：超过就先拒绝，而不是让 height*(1+rowBytes)
        /// 在 64 位上合法、在分配时把进程打死。
        /// 失败路径统一清空 out —— 半截 PNG 更危险，它会因为签名正确而被下游
        /// 当成"文件损坏"而不是"编码失败"。
        /// </remarks>
        static bool EncodeCore(const UInt8* rgba, UInt32 width, UInt32 height,
                               Collections::List<UInt8>& out, FilterStrategy strategy,
                               Int32 compressionLevel, String& error)
        {
            error = String();
            out.Clear();

            if (rgba == nullptr)
            {
                error = String("PngEncoder::EncodeRgba8: pixel buffer is null");
                return false;
            }
            if (width == 0 || height == 0)
            {
                error = String("PngEncoder::EncodeRgba8: width and height must both be non-zero");
                return false;
            }
            if (width > PngDetail::MaxDimension || height > PngDetail::MaxDimension)
            {
                error = String("PngEncoder::EncodeRgba8: width/height exceeds the 2^31-1 limit");
                return false;
            }

            const SizeType rowBytes = static_cast<SizeType>(width) * 4u;
            const UInt64 rawBytes64 = static_cast<UInt64>(height) * (rowBytes + 1ull);
            if (rawBytes64 > PngDetail::MaxRawBytes)
            {
                error = String("PngEncoder::EncodeRgba8: image needs ");
                PngDetail::AppendUnsigned(error, rawBytes64);
                error += String(" bytes of scanline data, above the 1 GiB encode budget");
                return false;
            }

            Collections::List<UInt8> filtered;
            filtered.Reserve(static_cast<SizeType>(rawBytes64));

            Collections::List<UInt8> candidates;
            if (strategy == FilterStrategy::Adaptive)
            {
                candidates.Resize(rowBytes * 5u, 0);
            }
            else
            {
                candidates.Resize(rowBytes, 0);
            }

            for (UInt32 y = 0; y < height; ++y)
            {
                const UInt8* current = rgba + static_cast<SizeType>(y) * rowBytes;
                const UInt8* previous = (y == 0) ? nullptr : (current - rowBytes);

                if (strategy == FilterStrategy::None)
                {
                    filtered.PushBack(0);
                    filtered.PushRange(current, rowBytes);
                    continue;
                }

                if (strategy == FilterStrategy::Paeth)
                {
                    UInt8* buffer = candidates.Data();
                    BuildFilteredRow(4, current, previous, rowBytes, buffer);
                    filtered.PushBack(4);
                    filtered.PushRange(buffer, rowBytes);
                    continue;
                }

                // 自适应：五种过滤器各算一遍，取"把字节按有符号解释后绝对值和最小"的那个。
                // 用绝对值和而不是方差，是因为它就是 PNG 规范附录里推荐的启发式，
                // 且与 zlib 的 LZ77 匹配倾向一致（小数值更容易撞上重复片段）。
                UInt8 bestFilter = 0;
                UInt64 bestScore = 0;
                for (UInt8 filter = 0; filter < 5; ++filter)
                {
                    UInt8* buffer = candidates.Data() + static_cast<SizeType>(filter) * rowBytes;
                    BuildFilteredRow(filter, current, previous, rowBytes, buffer);
                    const UInt64 score = FilteredScore(buffer, rowBytes);
                    if (filter == 0 || score < bestScore)
                    {
                        bestScore = score;
                        bestFilter = filter;
                    }
                }

                const UInt8* chosen = candidates.Data() + static_cast<SizeType>(bestFilter) * rowBytes;
                filtered.PushBack(bestFilter);
                filtered.PushRange(chosen, rowBytes);
            }

            Collections::List<UInt8> compressed;
            if (!Compression::Zlib::Compress(filtered.Data(), filtered.Count(), compressed,
                                             PngDetail::LevelFromInt(compressionLevel), error))
            {
                out.Clear();
                return false;
            }

            UInt8 header[PngDetail::IhdrLength] = {};
            WriteU32Be(header, width);
            WriteU32Be(header + 4, height);
            header[8] = 8;                                        // 位深
            header[9] = static_cast<UInt8>(PngColorType::Rgba);   // 颜色类型 6
            header[10] = 0;                                       // 压缩方法：DEFLATE
            header[11] = 0;                                       // 过滤方法：标准五过滤器
            header[12] = 0;                                       // 非隔行

            out.Reserve(PngDetail::SignatureSize + PngDetail::ChunkOverhead + PngDetail::IhdrLength +
                        PngDetail::ChunkOverhead + compressed.Count() + PngDetail::ChunkOverhead);
            for (SizeType index = 0; index < PngDetail::SignatureSize; ++index)
            {
                out.PushBack(PngDetail::Signature[index]);
            }

            if (!WriteChunk(out, "IHDR", header, PngDetail::IhdrLength, error))
            {
                out.Clear();
                return false;
            }

            const UInt8* payload = compressed.Data();
            SizeType remaining = compressed.Count();
            while (remaining > 0)
            {
                const SizeType take = (remaining < IdatChunkLimit) ? remaining : IdatChunkLimit;
                if (!WriteChunk(out, "IDAT", payload, take, error))
                {
                    out.Clear();
                    return false;
                }
                payload += take;
                remaining -= take;
            }

            if (!WriteChunk(out, "IEND", nullptr, 0, error))
            {
                out.Clear();
                return false;
            }
            return true;
        }

        /// <summary>按指定过滤器把一行原始像素变换成待压缩字节。</summary>
        /// <param name="filter">过滤器编号 0..4。</param>
        /// <param name="current">当前行像素起点（RGBA8，每像素 4 字节）。</param>
        /// <param name="previous">上一行像素起点；首行传 nullptr，按全 0 处理。</param>
        /// <param name="rowBytes">每行字节数（RGBA8，因此等于 width * 4）。</param>
        /// <param name="destination">输出缓冲，容量至少 rowBytes。</param>
        /// <remarks>
        /// bpp 固定为 4（RGBA8），正好是一个像素的字节数，因此"左侧同一通道"
        /// 就是下标减 4。预测值按 256 取模后相减，与解码端的加法互为逆运算。
        /// </remarks>
        static void BuildFilteredRow(UInt8 filter, const UInt8* current, const UInt8* previous,
                                     SizeType rowBytes, UInt8* destination) noexcept
        {
            constexpr UInt32 bytesPerPixel = 4;
            for (SizeType index = 0; index < rowBytes; ++index)
            {
                const UInt32 raw = current[index];
                const UInt32 left = (index >= bytesPerPixel) ? current[index - bytesPerPixel] : 0u;
                const UInt32 above = (previous != nullptr) ? previous[index] : 0u;
                const UInt32 upperLeft =
                    (previous != nullptr && index >= bytesPerPixel)
                        ? previous[index - bytesPerPixel]
                        : 0u;

                UInt32 predictor = 0;
                switch (filter)
                {
                case 1: predictor = left; break;
                case 2: predictor = above; break;
                case 3: predictor = (left + above) / 2u; break;
                case 4: predictor = PngDetail::PaethPredictor(left, above, upperLeft); break;
                default: predictor = 0; break;
                }
                destination[index] = static_cast<UInt8>(raw - predictor);
            }
        }

        /// <summary>按"signed byte 的绝对值和"给过滤后的行打分。</summary>
        /// <param name="row">过滤后的行字节。</param>
        /// <param name="count">该行的字节数，等于 rowBytes。</param>
        /// <returns>绝对值和，越小越适合压缩。</returns>
        /// <remarks>
        /// 把字节当有符号数（&gt;= 128 视为负值）而不是无符号求和：0xFF 表示 -1，
        /// 无符号求和会把它算成 255，从而系统性地偏好"大偏移"的过滤器。
        /// </remarks>
        [[nodiscard]] static UInt64 FilteredScore(const UInt8* row, SizeType count) noexcept
        {
            UInt64 sum = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt32 value = row[index];
                sum += (value < 128u) ? value : (256u - value);
            }
            return sum;
        }

        /// <summary>写一个完整 chunk（Length + Type + Data + Crc）。</summary>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="type">4 字母类型名，必须以 0 结尾。</param>
        /// <param name="data">数据区；length 为 0 时可为 nullptr。</param>
        /// <param name="length">数据字节数，上限 2^31-1。</param>
        /// <param name="error">长度越界时写入原因。</param>
        /// <returns>写入成功时返回 true。</returns>
        /// <remarks>
        /// CRC 一次算完：Type 与 Data 写进 <paramref name="out"/> 之后已经是连续区间，
        /// 直接对 4 + Length 字节调用一次 <c>Checksums::Crc32</c>。
        /// 这里刻意**不**用它的 seed 形参做"先算 Type、再把结果当 seed 算 Data"的
        /// 两段式：那个形参的语义是 zlib 的 <c>crc32(seed, ...)</c>，而本库实现把
        /// seed 直接映射成寄存器初值（init = seed ^ 0xFFFFFFFF），少了"输出值已
        /// 反射"这一步逆变换，所以只有 seed=0 时结果正确，非零 seed 的续算与
        /// 拼接后整段一次算出的值不同（实测 IHDR 得到 0xf23df58b，正确值
        /// 0xb4f4aec6）。既然 Type+Data 本来就连续，一次算完既快也不用踩这个坑。
        /// </remarks>
        static bool WriteChunk(Collections::List<UInt8>& out, const char* type, const UInt8* data,
                               SizeType length, String& error)
        {
            if (length > PngDetail::MaxDimension)
            {
                error = String("PngEncoder: chunk payload exceeds the 2^31-1 limit");
                return false;
            }

            WriteU32Be(out, static_cast<UInt32>(length));
            const UInt8* typeBytes = reinterpret_cast<const UInt8*>(type);
            const SizeType typeStart = out.Count();
            for (SizeType index = 0; index < 4; ++index)
            {
                out.PushBack(typeBytes[index]);
            }
            if (length > 0)
            {
                out.PushRange(data, length);
            }

            // Type 与 Data 在 out 内连续，一次算完整区间；先算再追加 4 字节 CRC，
            // 避免后面的追加使 Data() 失效。
            const UInt32 crc = Compression::Checksums::Crc32(out.Data() + typeStart, 4 + length, 0);
            WriteU32Be(out, crc);
            return true;
        }

        /// <summary>把 32 位值按大端追加到字节容器。</summary>
        /// <param name="out">输出容器，内容被追加。</param>
        /// <param name="value">待按大端写出的 32 位值（Length 或 CRC）。</param>
        static void WriteU32Be(Collections::List<UInt8>& out, UInt32 value)
        {
            out.PushBack(static_cast<UInt8>((value >> 24) & 0xFFu));
            out.PushBack(static_cast<UInt8>((value >> 16) & 0xFFu));
            out.PushBack(static_cast<UInt8>((value >> 8) & 0xFFu));
            out.PushBack(static_cast<UInt8>(value & 0xFFu));
        }

        /// <summary>把 32 位值按大端写进给定的 4 字节缓冲（不追加）。</summary>
        /// <param name="destination">目标缓冲，容量至少 4 字节。</param>
        /// <param name="value">待按大端写出的 32 位值（Length 或 CRC）。</param>
        static void WriteU32Be(UInt8* destination, UInt32 value) noexcept
        {
            destination[0] = static_cast<UInt8>((value >> 24) & 0xFFu);
            destination[1] = static_cast<UInt8>((value >> 16) & 0xFFu);
            destination[2] = static_cast<UInt8>((value >> 8) & 0xFFu);
            destination[3] = static_cast<UInt8>(value & 0xFFu);
        }
    };

    // ========================================================================
    //  PngFile
    // ========================================================================
    /// <summary>把 PNG 编解码接到整文件读写上（内部走 <c>IO::File</c>）。</summary>
    /// <remarks>
    /// 刻意不在这里做流式或 mmap：PNG 的 IDAT 需要先拼齐全量再解压，逐块读文件
    /// 并不能省下内存，反而多一层状态机。真要处理超大图，应该走"分块解码 +
    /// 增量输出"的专用接口，而不是在这个便捷层里塞半成品。
    /// </remarks>
    class PngFile final
    {
    public:
        /// <summary>禁用实例化：只有两个静态函数。</summary>
        PngFile() = delete;

        /// <summary>读取并解码一个 PNG 文件。</summary>
        /// <param name="path">文件路径（UTF-8）。</param>
        /// <param name="info">成功时填入 IHDR 内容；失败时恢复为默认值。</param>
        /// <param name="rgba">成功时为 width*height*4 字节的 RGBA8；失败时被清空。</param>
        /// <param name="error">失败原因，包含路径或 chunk 级细节；成功时被清空。</param>
        /// <returns>文件可读且内容可解码时返回 true。</returns>
        /// <remarks>
        /// 文件读失败与解码失败被区分开（错误信息前缀不同），因为两者的处理方式
        /// 完全不同：前者是路径/权限问题，后者要么换实现要么放弃这张图。
        /// </remarks>
        static bool Load(const String& path, PngInfo& info, Collections::List<UInt8>& rgba,
                         String& error)
        {
            error = String();
            info = PngInfo{};
            rgba.Clear();

            Collections::List<Byte> bytes;
            if (!IO::File::ReadAllBytes(path, bytes))
            {
                error = String("PngFile::Load: cannot read '");
                error += path;
                error += String("' (missing, locked, or no permission)");
                return false;
            }
            if (bytes.Count() == 0)
            {
                error = String("PngFile::Load: '");
                error += path;
                error += String("' is empty");
                return false;
            }

            if (!PngDecoder::Decode(bytes.Data(), bytes.Count(), info, rgba, error))
            {
                String detail = String("PngFile::Load: '");
                detail += path;
                detail += String("' -> ");
                detail += error;
                error = detail;
                return false;
            }
            return true;
        }

        /// <summary>把 RGBA8 编码并写入文件（覆盖已存在的内容）。</summary>
        /// <param name="path">目标路径（UTF-8），目录必须已存在。</param>
        /// <param name="rgba">输入像素，长度必须为 width*height*4。</param>
        /// <param name="width">宽（像素数），为 0 时编码阶段直接失败。</param>
        /// <param name="height">高（像素数），为 0 时编码阶段直接失败。</param>
        /// <param name="compressionLevel">zlib 压缩等级 0..9，超出按端点夹取。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>编码成功且全部字节落盘时返回 true。</returns>
        /// <remarks>
        /// 先完整编码到内存再写文件：这样写失败时不会留下半截 PNG（那比完全不写
        /// 更糟，因为下游会把它当成"文件损坏"）。需要原子写请叠加 IO::AtomicFile。
        /// </remarks>
        static bool Save(const String& path, const UInt8* rgba, UInt32 width, UInt32 height,
                         Int32 compressionLevel, String& error)
        {
            error = String();

            Collections::List<UInt8> encoded;
            if (!PngEncoder::EncodeRgba8(rgba, width, height, encoded, compressionLevel, error))
            {
                return false;
            }
            if (!IO::File::WriteAllBytes(path, encoded.Data(), encoded.Count()))
            {
                error = String("PngFile::Save: cannot write '");
                error += path;
                error += String("' (directory missing, disk full, or no permission)");
                return false;
            }
            return true;
        }
    };
}  // namespace ASL::Imaging
