#pragma once

// ============================================================================
//  ASL/Imaging/Exif.h
//  Exif 2.32 / TIFF 6.0 元数据解析（只读）
//
//  格式依据
//  --------------------------------------------------------------------------
//  1. JPEG 里的 Exif 寄生在 APP1 段：FF D8 之后逐个 segmarker 扫描，段标记
//     为 FF xx，段长为 2 字节**大端**且包含长度字段自身（Exif 2.32 §4.7.2 /
//     JPEG ISO 10918-1 B.2.4.6）。APP1 负载以 6 字节 "Exif\0\0" 开头，
//     其后的 TIFF 结构才是真正的元数据；因此 TIFF 内部所有偏移都相对这
//     6 字节之后的 TIFF 头，而不是相对 JPEG 文件头。
//  2. TIFF 6.0 头固定 8 字节：2 字节字节序（II 小端 / MM 大端）、2 字节
//     魔数 42、4 字节 IFD0 偏移。**同一文件内所有整数一律使用该字节序**，
//     不存在"某字段固定大端"的例外。
//  3. IFD 由 2 字节条目数 + 每项 12 字节（tag / type / count / value|offset）
//     + 4 字节 next-IFD 偏移组成。值字段只有 4 字节，所以「值总字节数
//     ≤ 4」时直接内联存放，否则存的是相对 TIFF 头的偏移 —— 这个 4 字节
//     阈值是 TIFF 6.0 §2 的直接结论，不是实现偏好。
//  4. 内联值在 4 字节槽内是**左对齐**的：首字节就是值的最低地址字节。
//     因此从槽起始处按文件字节序读取，大小端都能自然得到正确结果
//     （大端 Orientation=6 存成 00 06 00 00，小端存成 06 00 00 00）。
//  5. Exif 子目录（0x8769）与 GPS 子目录（0x8825）不是独立文件，而是
//     通过 IFD 里的 LONG 指针链接；解析时递归展开并合并进同一张表，
//     两个目录的 tag 空间互不重叠（Exif 2.32 §4.6.3 / §4.6.6）。
//
//  安全策略
//  --------------------------------------------------------------------------
//  * 所有偏移 / 长度在解引用之前都先过 IsRangeInside，越界一律跳过条目
//    或让整段解析失败，不做任何"信任输入"的读；
//  * 递归深度上限 4 层，防止 IFD 指针自指或成环导致栈溢出；
//  * 条目值在解析期就被拷贝进自有缓冲区，之后的读取不再触碰调用方的
//    原始字节，调用方可以在解析完成后立即释放输入缓冲。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

#include <cstring>

namespace ASL::Imaging
{
    // ------------------------------------------------------------------------
    //  内部实现细节
    //
    //  Entry 把"原始值字节 + 文件字节序"分开保存：值字节保持文件里的原始
    //  排布（内联槽也原样拷贝），读取时再按字节序解释。这样同一份数据既
    //  能当 ASCII 用，也能当 SHORT/LONG 用，不必在解析期猜测类型用途。
    // ------------------------------------------------------------------------
    namespace Implementation
    {
        /// <summary>IFD 递归深度上限：Exif 实际层级为 IFD0 → Exif IFD → (Interop IFD) 共 3 层，留一层余量即可，同时阻断环状引用。</summary>
        inline constexpr SizeType ExifMaxIfdDepth = 4;

        /// <summary>APP1 负载前缀 "Exif\0\0" 的长度；TIFF 头紧随其后。</summary>
        inline constexpr SizeType ExifHeaderLength = 6;

        /// <summary>IFD 单个条目的固定长度（TIFF 6.0 §2）。</summary>
        inline constexpr SizeType ExifEntryLength = 12;

        /// <summary>值字段本身的长度；值不超过它时内联存放。</summary>
        inline constexpr SizeType ExifInlineCapacity = 4;

        /// <summary>单个解析条目：tag + TIFF 类型 + 元素个数 + 值的原始字节。</summary>
        struct ExifEntry
        {
            /// <summary>条目标签号（TIFF / Exif 定义的 16 位标识）。</summary>
            UInt16 tagValue = 0;
            /// <summary>TIFF 字段类型：1=BYTE 2=ASCII 3=SHORT 4=LONG 5=RATIONAL 7=UNDEFINED 9=SLONG 10=SRATIONAL。</summary>
            UInt16 typeValue = 0;
            /// <summary>元素个数（不是字节数）。</summary>
            UInt32 elementCount = 0;
            /// <summary>值的原始字节，长度恰为 elementCount * 类型长度。</summary>
            Collections::List<Byte> bytes;
        };

        /// <summary>一次 TIFF 解析的上下文：输入视图、已确认的字节序、累积的条目表。</summary>
        struct ExifParseState
        {
            /// <summary>TIFF 头起始地址，不是 JPEG 文件起始地址。</summary>
            const Byte* data = nullptr;
            /// <summary>从 TIFF 头起的可用字节数。</summary>
            SizeType length = 0;
            /// <summary>TIFF 头声明的字节序，目录内的所有整数都按它解释。</summary>
            Endian order = Endian::Little;
            /// <summary>已解析条目，按出现顺序追加。</summary>
            Collections::List<ExifEntry> entries;
        };

        /// <summary>判断 [offset, offset + size) 是否完整落在 [0, total) 内，且不会因加法溢出而失效。</summary>
        /// <param name="offset">起始偏移。</param>
        /// <param name="size">需要的字节数。</param>
        /// <param name="total">缓冲区总长度。</param>
        /// <returns>完全落界返回 true。</returns>
        [[nodiscard]] inline bool IsRangeInside(SizeType offset, SizeType size, SizeType total) noexcept
        {
            return offset <= total && size <= total - offset;
        }

        /// <summary>按 TIFF 字节序读取 16 位无符号整数；调用方必须已用 IsRangeInside 校验过 [offset, offset+2)。</summary>
        /// <param name="buffer">缓冲区起始地址。</param>
        /// <param name="offset">相对缓冲区起始的偏移。</param>
        /// <param name="order">文件字节序。</param>
        /// <returns>主机序的 16 位值。</returns>
        [[nodiscard]] inline UInt16 ReadUInt16At(const Byte* buffer, SizeType offset, Endian order) noexcept
        {
            return Endianness::ReadInteger<UInt16>(buffer + offset, order);
        }

        /// <summary>按 TIFF 字节序读取 32 位无符号整数；调用方必须已校验过 [offset, offset+4)。</summary>
        /// <param name="buffer">缓冲区起始地址。</param>
        /// <param name="offset">相对缓冲区起始的偏移。</param>
        /// <param name="order">文件字节序。</param>
        /// <returns>主机序的 32 位值。</returns>
        [[nodiscard]] inline UInt32 ReadUInt32At(const Byte* buffer, SizeType offset, Endian order) noexcept
        {
            return Endianness::ReadInteger<UInt32>(buffer + offset, order);
        }

        /// <summary>按 TIFF 字节序读取 32 位有符号整数。</summary>
        /// <param name="buffer">缓冲区起始地址。</param>
        /// <param name="offset">相对缓冲区起始的偏移。</param>
        /// <param name="order">文件字节序。</param>
        /// <returns>主机序的 32 位有符号值。</returns>
        [[nodiscard]] inline Int32 ReadInt32At(const Byte* buffer, SizeType offset, Endian order) noexcept
        {
            return Endianness::ReadInteger<Int32>(buffer + offset, order);
        }

        /// <summary>查询 TIFF 字段类型的单元素字节数；未定义类型返回 false（该条目整体跳过）。</summary>
        /// <param name="typeValue">TIFF type 字段。</param>
        /// <param name="typeSize">输出：单元素字节数。</param>
        /// <returns>类型受支持返回 true。</returns>
        [[nodiscard]] inline bool TryGetTypeSize(UInt16 typeValue, SizeType& typeSize) noexcept
        {
            switch (typeValue)
            {
            case 1:  // BYTE
            case 2:  // ASCII
            case 6:  // SBYTE
            case 7:  // UNDEFINED
                typeSize = 1;
                return true;
            case 3:  // SHORT
            case 8:  // SSHORT
                typeSize = 2;
                return true;
            case 4:  // LONG
            case 9:  // SLONG
            case 11: // FLOAT
                typeSize = 4;
                return true;
            case 5:  // RATIONAL（两个 LONG）
            case 10: // SRATIONAL（两个 SLONG）
            case 12: // DOUBLE
                typeSize = 8;
                return true;
            default:
                return false;
            }
        }

        /// <summary>目录里是否已经收录过同一 tag：子 IFD 与 IFD0 理论上不冲突，真冲突时保留先出现的那个，避免 Contains 语义摇摆。</summary>
        /// <param name="entries">已解析条目表。</param>
        /// <param name="tagValue">待检查的 tag 号。</param>
        /// <returns>已存在返回 true。</returns>
        [[nodiscard]] inline bool ContainsTagValue(const Collections::List<ExifEntry>& entries, UInt16 tagValue)
        {
            for (SizeType index = 0; index < entries.Count(); ++index)
            {
                if (entries[index].tagValue == tagValue)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>把无符号整数以十进制追加到字符串末尾（不依赖 &lt;cstdio&gt;，保持头文件轻量）。</summary>
        /// <param name="text">目标字符串。</param>
        /// <param name="value">待格式化的值。</param>
        inline void AppendUnsignedDecimal(String& text, UInt64 value)
        {
            if (value == 0)
            {
                text.Append('0');
                return;
            }

            char digits[20] = {};
            SizeType digitCount = 0;
            while (value > 0)
            {
                digits[digitCount++] = static_cast<char>('0' + static_cast<int>(value % 10));
                value /= 10;
            }
            while (digitCount > 0)
            {
                text.Append(digits[--digitCount]);
            }
        }

        /// <summary>
        /// 保留一位小数并把整数尾零去掉（2.8 → "2.8"，2.0 → "2"）。
        /// 只用于 f 值 / 秒数这类展示文本，因此不做往返可逆性保证。
        /// </summary>
        /// <param name="text">目标字符串。</param>
        /// <param name="value">待格式化的非负值。</param>
        inline void AppendTenths(String& text, Float64 value)
        {
            if (value < 0.0)
            {
                text.Append('-');
                value = -value;
            }

            const UInt64 tenths = static_cast<UInt64>(value * 10.0 + 0.5);
            AppendUnsignedDecimal(text, tenths / 10);
            const UInt64 fraction = tenths % 10;
            if (fraction != 0)
            {
                text.Append('.');
                text.Append(static_cast<char>('0' + static_cast<int>(fraction)));
            }
        }

        /// <summary>
        /// 读取单个 IFD 表并把条目合并进 state；子 IFD 指针在表扫完之后递归展开。
        /// </summary>
        /// <param name="state">解析上下文。</param>
        /// <param name="ifdOffset">该 IFD 相对 TIFF 头的偏移。</param>
        /// <param name="depth">当前递归深度，IFD0 为 0。</param>
        /// <returns>目录结构完整（条目表与 next-IFD 偏移都在界内）返回 true。</returns>
        [[nodiscard]] inline bool ReadDirectory(ExifParseState& state, SizeType ifdOffset, SizeType depth)
        {
            if (depth >= ExifMaxIfdDepth)
            {
                return false;
            }
            if (!IsRangeInside(ifdOffset, 2, state.length))
            {
                return false;
            }

            const SizeType entryCount = ReadUInt16At(state.data, ifdOffset, state.order);
            // 条目数最大 65535，乘 12 不会溢出 SizeType（最低 32 位平台也够）。
            const SizeType tableLength = entryCount * ExifEntryLength;
            const SizeType tableOffset = ifdOffset + 2;
            if (!IsRangeInside(tableOffset, tableLength, state.length))
            {
                return false;
            }
            // TIFF 6.0 规定条目表之后必须还有 4 字节 next-IFD 偏移；缺了就是截断文件。
            if (!IsRangeInside(tableOffset + tableLength, 4, state.length))
            {
                return false;
            }

            // 子 IFD 偏移先收集、后递归：这样即便子目录里的 tag 与父目录重名，
            // 也能稳定地"父目录优先"，与解析顺序无关。
            Collections::List<SizeType> childOffsets;

            for (SizeType index = 0; index < entryCount; ++index)
            {
                const SizeType entryOffset = tableOffset + index * ExifEntryLength;
                const UInt16 tagValue = ReadUInt16At(state.data, entryOffset, state.order);
                const UInt16 typeValue = ReadUInt16At(state.data, entryOffset + 2, state.order);
                const UInt32 elementCount = ReadUInt32At(state.data, entryOffset + 4, state.order);

                SizeType typeSize = 0;
                if (!TryGetTypeSize(typeValue, typeSize) || elementCount == 0)
                {
                    continue;  // 未知类型 / 空值：跳过，不影响其它条目
                }

                const UInt64 valueBytes64 = static_cast<UInt64>(elementCount) * typeSize;
                if (valueBytes64 > state.length)
                {
                    continue;  // 声称的值比整个 TIFF 还大，必然是垃圾
                }
                const SizeType valueBytes = static_cast<SizeType>(valueBytes64);

                // ≤ 4 字节内联在 value 字段起始处（左对齐）；否则该字段是相对
                // TIFF 头的偏移。判断顺序不能反：小端时内联槽会看起来像一个
                // 很小的偏移，幸好数值大小本身就区分了两种情况。
                SizeType valueOffset = entryOffset + 8;
                if (valueBytes > ExifInlineCapacity)
                {
                    valueOffset = ReadUInt32At(state.data, entryOffset + 8, state.order);
                }

                if (!IsRangeInside(valueOffset, valueBytes, state.length))
                {
                    continue;  // 值指针越界：跳过该条目，绝不越界读
                }

                // Exif / GPS 子目录指针本身就是链接，不进条目表（避免 Tags() 里
                // 出现一个既非元数据也非图像属性的孤立指针）。
                if (tagValue == 0x8769 || tagValue == 0x8825)
                {
                    if (valueBytes >= 4)
                    {
                        childOffsets.Add(ReadUInt32At(state.data, valueOffset, state.order));
                    }
                    continue;
                }

                if (ContainsTagValue(state.entries, tagValue))
                {
                    continue;
                }

                ExifEntry entry;
                entry.tagValue = tagValue;
                entry.typeValue = typeValue;
                entry.elementCount = elementCount;
                entry.bytes.AddRange(state.data + valueOffset, valueBytes);
                state.entries.Add(entry);
            }

            for (SizeType index = 0; index < childOffsets.Count(); ++index)
            {
                // 子目录损坏只丢子目录，不让整张 EXIF 解析失败：主图信息通常
                // 仍在 IFD0，全部否决反而是更差的行为。
                (void)ReadDirectory(state, childOffsets[index], depth + 1);
            }
            return true;
        }

        /// <summary>解析从 TIFF 头开始的字节块（已跳过 JPEG 的 "Exif\0\0"）。</summary>
        /// <param name="tiff">TIFF 头地址。</param>
        /// <param name="length">可用字节数。</param>
        /// <param name="state">输出上下文。</param>
        /// <returns>TIFF 头合法且 IFD0 完整返回 true。</returns>
        [[nodiscard]] inline bool ParseTiff(const Byte* tiff, SizeType length, ExifParseState& state)
        {
            if (tiff == nullptr || length < 8)
            {
                return false;
            }

            Endian order = Endian::Unknown;
            if (tiff[0] == 0x49 && tiff[1] == 0x49)
            {
                order = Endian::Little;  // "II"：Intel 序
            }
            else if (tiff[0] == 0x4D && tiff[1] == 0x4D)
            {
                order = Endian::Big;     // "MM"：Motorola 序
            }
            else
            {
                return false;
            }

            if (ReadUInt16At(tiff, 2, order) != 42)
            {
                return false;  // TIFF 6.0 的固定魔数
            }

            state.data = tiff;
            state.length = length;
            state.order = order;

            const SizeType ifd0Offset = ReadUInt32At(tiff, 4, order);
            return ReadDirectory(state, ifd0Offset, 0);
        }

        /// <summary>
        /// 在整段 JPEG 里定位 APP1(Exif) 段，输出其内部 TIFF 块的位置。
        /// </summary>
        /// <param name="jpeg">JPEG 文件起始地址。</param>
        /// <param name="length">文件字节数。</param>
        /// <param name="tiffOffset">输出：TIFF 头相对 jpeg 的偏移。</param>
        /// <param name="tiffLength">输出：TIFF 块可用字节数。</param>
        /// <returns>找到 Exif APP1 返回 true。</returns>
        [[nodiscard]] inline bool FindExifSegment(const Byte* jpeg, SizeType length,
                                                 SizeType& tiffOffset, SizeType& tiffLength)
        {
            if (jpeg == nullptr || length < 4)
            {
                return false;
            }
            if (jpeg[0] != 0xFF || jpeg[1] != 0xD8)
            {
                return false;  // 不是 SOI，不浪费时间猜测
            }

            static const Byte exifSignature[ExifHeaderLength] = {0x45, 0x78, 0x69, 0x66, 0x00, 0x00};

            SizeType position = 2;
            while (position < length)
            {
                if (jpeg[position] != 0xFF)
                {
                    return false;  // 段标记失去同步，文件已损坏
                }
                // 允许任意数量的 FF 填充字节（ISO 10918-1 B.1.1.2）。
                while (position < length && jpeg[position] == 0xFF)
                {
                    ++position;
                }
                if (position >= length)
                {
                    return false;
                }

                const Byte marker = jpeg[position++];

                // EOI 与 SOS 之后不会再有元数据段：SOS 之后是熵编码数据，
                // 里面出现的 FF 只是字节填充，按段解析一定会跑飞。
                if (marker == 0xD9 || marker == 0xDA)
                {
                    return false;
                }
                // TEM(01) 与 RST0..RST7(D0..D7) 没有长度字段。
                if (marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7))
                {
                    continue;
                }
                if (!IsRangeInside(position, 2, length))
                {
                    return false;
                }

                const UInt16 segmentLength = ReadUInt16At(jpeg, position, Endian::Big);
                if (segmentLength < 2)
                {
                    return false;  // 长度字段必须包含它自己
                }

                const SizeType payloadOffset = position + 2;
                const SizeType segmentEnd = position + segmentLength;
                if (segmentEnd > length || segmentEnd < payloadOffset)
                {
                    return false;
                }

                if (marker == 0xE1 && segmentEnd - payloadOffset >= ExifHeaderLength &&
                    std::memcmp(jpeg + payloadOffset, exifSignature, ExifHeaderLength) == 0)
                {
                    tiffOffset = payloadOffset + ExifHeaderLength;
                    tiffLength = segmentEnd - tiffOffset;
                    return tiffLength >= 8;
                }

                position = segmentEnd;
            }
            return false;
        }
    }  // namespace Implementation

    // ------------------------------------------------------------------------
    //  Exif
    // ------------------------------------------------------------------------
    /// <summary>
    /// 只读的 Exif 元数据表：一次解析，多次按 tag 取值。
    /// </summary>
    /// <remarks>
    /// 解析成功后不再持有输入缓冲，条目值已拷贝到内部；因此可以安全地把
    /// <c>Exif</c> 跨线程传递（只读），也可以立刻释放 JPEG 字节。
    /// </remarks>
    class Exif final
    {
    public:
        /// <summary>本项目需要识别的 TIFF / Exif 标签子集（数值来自 Exif 2.32 标签表）。</summary>
        enum class Tag : UInt16
        {
            /// <summary>枚举值 <c>ImageWidth</c>。</summary>
            ImageWidth = 0x0100,
            /// <summary>枚举值 <c>ImageLength</c>。</summary>
            ImageLength = 0x0101,
            /// <summary>枚举值 <c>BitsPerSample</c>。</summary>
            BitsPerSample = 0x0102,
            /// <summary>枚举值 <c>Compression</c>。</summary>
            Compression = 0x0103,
            /// <summary>枚举值 <c>Make</c>。</summary>
            Make = 0x010F,
            /// <summary>枚举值 <c>Model</c>。</summary>
            Model = 0x0110,
            /// <summary>枚举值 <c>Orientation</c>。</summary>
            Orientation = 0x0112,
            /// <summary>枚举值 <c>XResolution</c>。</summary>
            XResolution = 0x011A,
            /// <summary>枚举值 <c>YResolution</c>。</summary>
            YResolution = 0x011B,
            /// <summary>枚举值 <c>ResolutionUnit</c>。</summary>
            ResolutionUnit = 0x0128,
            /// <summary>枚举值 <c>Software</c>。</summary>
            Software = 0x0131,
            /// <summary>枚举值 <c>DateTime</c>。</summary>
            DateTime = 0x0132,
            /// <summary>Exif 子 IFD 的指针；解析时被展开，不进入条目表。</summary>
            ExifIfdPointer = 0x8769,
            /// <summary>GPS 子 IFD 的指针；解析时被展开，不进入条目表。</summary>
            GpsIfdPointer = 0x8825,
            /// <summary>枚举值 <c>ExposureTime</c>。</summary>
            ExposureTime = 0x829A,
            /// <summary>枚举值 <c>FNumber</c>。</summary>
            FNumber = 0x829D,
            /// <summary>枚举值 <c>IsoSpeedRatings</c>。</summary>
            IsoSpeedRatings = 0x8827,
            /// <summary>枚举值 <c>DateTimeOriginal</c>。</summary>
            DateTimeOriginal = 0x9003,
            /// <summary>枚举值 <c>DateTimeDigitized</c>。</summary>
            DateTimeDigitized = 0x9004,
            /// <summary>枚举值 <c>ShutterSpeedValue</c>。</summary>
            ShutterSpeedValue = 0x9201,
            /// <summary>枚举值 <c>ApertureValue</c>。</summary>
            ApertureValue = 0x9202,
            /// <summary>枚举值 <c>FocalLength</c>。</summary>
            FocalLength = 0x920A,
            /// <summary>枚举值 <c>ColorSpace</c>。</summary>
            ColorSpace = 0xA001,
            /// <summary>枚举值 <c>PixelXDimension</c>。</summary>
            PixelXDimension = 0xA002,
            /// <summary>枚举值 <c>PixelYDimension</c>。</summary>
            PixelYDimension = 0xA003,
        };

    private:
        /// <summary>别名 <c>Entry</c>：等价于声明中的目标类型。</summary>
        using Entry = Implementation::ExifEntry;

        /// <summary>文件字节序；所有条目共用同一个，因为 TIFF 头决定了整段数据。</summary>
        Endian byteOrder = Endian::Little;
        /// <summary>已解析条目，按出现顺序保存；同一 tag 只保留第一次出现的值。</summary>
        Collections::List<Entry> entries;

        /// <summary>按 tag 查找条目，未找到返回 nullptr。</summary>
        /// <param name="tag">目标标签。</param>
        /// <returns>条目指针，生命周期同本对象。</returns>
        [[nodiscard]] const Entry* FindEntry(Tag tag) const noexcept
        {
            const UInt16 tagValue = static_cast<UInt16>(tag);
            const SizeType entriesCount = entries.Count();
            for (SizeType index = 0; index < entriesCount; ++index)
            {
                if (entries[index].tagValue == tagValue)
                {
                    return &entries[index];
                }
            }
            return nullptr;
        }

    public:
        /// <summary>构造空表（0 个条目）。</summary>
        Exif() = default;

        /// <summary>从整段 JPEG 字节里找 APP1(Exif) 段并解析。</summary>
        /// <param name="jpeg">JPEG 文件起始地址（必须以 FF D8 开头）。</param>
        /// <param name="length">文件字节数。</param>
        /// <param name="result">输出：解析成功时被整体替换；失败时保持原样。</param>
        /// <returns>找到并成功解析 Exif 返回 true。</returns>
        [[nodiscard]] static bool TryParseJpeg(const Byte* jpeg, SizeType length, Exif& result);

        /// <summary>直接从 "Exif\0\0" 之后的 TIFF 头开始解析（跳过了 JPEG 段扫描）。</summary>
        /// <param name="tiff">TIFF 头地址（"II"/"MM" 起始）。</param>
        /// <param name="length">从 TIFF 头起的可用字节数。</param>
        /// <param name="result">输出：解析成功时被整体替换；失败时保持原样。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool TryParseTiff(const Byte* tiff, SizeType length, Exif& result);

        /// <summary>读取 ASCII 类型标签（Make / Model / DateTime / Software 等）。</summary>
        /// <param name="tag">目标标签。</param>
        /// <param name="value">输出：按首个 '\0' 截断的文本。</param>
        /// <returns>条目存在且为文本类型返回 true。</returns>
        [[nodiscard]] bool TryGetString(Tag tag, String& value) const;

        /// <summary>读取单值无符号整数标签（Orientation / Compression / PixelXDimension 等）。</summary>
        /// <param name="tag">目标标签。</param>
        /// <param name="value">输出：第一个元素的值；SHORT/LONG/BYTE/SLONG 均可。</param>
        /// <returns>条目存在且类型可解释为整数返回 true。</returns>
        [[nodiscard]] bool TryGetUInt32(Tag tag, UInt32& value) const;

        /// <summary>读取单值有理数标签（XResolution / ExposureTime / FNumber / FocalLength 等）。</summary>
        /// <param name="tag">目标标签。</param>
        /// <param name="value">输出：分子 / 分母的浮点商；整数类型标签直接取整数值。</param>
        /// <returns>条目存在、类型可解释且分母非零返回 true。</returns>
        [[nodiscard]] bool TryGetRational(Tag tag, Float64& value) const;

        /// <summary>读取整数数组标签（BitsPerSample / IsoSpeedRatings / 各维度数组）。</summary>
        /// <param name="tag">目标标签。</param>
        /// <param name="values">输出：按文件顺序展开的整数列表；失败时被清空。</param>
        /// <returns>条目存在且为整数类型返回 true。</returns>
        [[nodiscard]] bool TryGetInt32Array(Tag tag, Collections::List<Int32>& values) const;

        /// <summary>判断某个标签是否被解析到。</summary>
        /// <param name="tag">目标标签。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(Tag tag) const;

        /// <summary>已解析条目总数（含 Exif / GPS 子目录合并进来的条目）。</summary>
        /// <returns>条目个数。</returns>
        [[nodiscard]] SizeType EntryCount() const noexcept { return entries.Count(); }

        /// <summary>便于诊断：按解析顺序返回所有已解析条目的 tag 列表。</summary>
        /// <returns>tag 列表。</returns>
        [[nodiscard]] Collections::List<Tag> Tags() const;

        /// <summary>曝光时间格式化为 "1/250 s" / "2.5 s" 这类展示文本。</summary>
        /// <returns>文本；无 ExposureTime 时返回空串。</returns>
        [[nodiscard]] String GetExposureTimeText() const;

        /// <summary>光圈格式化为 "f/2.8"（来自 FNumber，不带 APEX 换算）。</summary>
        /// <returns>文本；无 FNumber 时返回空串。</returns>
        [[nodiscard]] String GetApertureText() const;
    };

    // ------------------------------------------------------------------------
    //  解析入口
    // ------------------------------------------------------------------------
    /// <summary>函数 <c>TryParseJpeg</c>：按参数完成对应操作。</summary>
    /// <param name="jpeg">输入参数 <c>jpeg</c>。</param>
    /// <param name="length">输入参数 <c>length</c>。</param>
    /// <param name="result">输入参数 <c>result</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Exif::TryParseJpeg(const Byte* jpeg, SizeType length, Exif& result)
    {
        SizeType tiffOffset = 0;
        SizeType tiffLength = 0;
        if (!Implementation::FindExifSegment(jpeg, length, tiffOffset, tiffLength))
        {
            return false;
        }
        return TryParseTiff(jpeg + tiffOffset, tiffLength, result);
    }

    /// <summary>函数 <c>TryParseTiff</c>：按参数完成对应操作。</summary>
    /// <param name="tiff">输入参数 <c>tiff</c>。</param>
    /// <param name="length">输入参数 <c>length</c>。</param>
    /// <param name="result">输入参数 <c>result</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Exif::TryParseTiff(const Byte* tiff, SizeType length, Exif& result)
    {
        Implementation::ExifParseState state;
        if (!Implementation::ParseTiff(tiff, length, state))
        {
            return false;
        }

        // 先构造再整体赋值：失败路径上 result 保持调用方原值。
        Exif parsed;
        parsed.byteOrder = state.order;
        parsed.entries = state.entries;
        result = parsed;
        return true;
    }

    // ------------------------------------------------------------------------
    //  取值
    // ------------------------------------------------------------------------
    /// <summary>函数 <c>TryGetString</c>：按参数完成对应操作。</summary>
    /// <param name="tag">输入参数 <c>tag</c>。</param>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Exif::TryGetString(Tag tag, String& value) const
    {
        const Entry* entry = FindEntry(tag);
        if (entry == nullptr)
        {
            return false;
        }

        // ASCII(2) 是规范的文本类型；UNDEFINED(7) 常见于 UserComment 等
        // 自由文本字段，按字节直接当 UTF-8 处理是业界通行做法。
        if (entry->typeValue != 2 && entry->typeValue != 7)
        {
            return false;
        }

        const SizeType total = entry->bytes.Count();
        SizeType textLength = 0;
        while (textLength < total && entry->bytes[textLength] != 0)
        {
            ++textLength;
        }
        if (textLength == 0)
        {
            return false;
        }

        value = String(reinterpret_cast<const char*>(entry->bytes.Data()), textLength);
        return true;
    }

    /// <summary>函数 <c>TryGetUInt32</c>：按参数完成对应操作。</summary>
    /// <param name="tag">输入参数 <c>tag</c>。</param>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Exif::TryGetUInt32(Tag tag, UInt32& value) const
    {
        const Entry* entry = FindEntry(tag);
        if (entry == nullptr || entry->elementCount == 0)
        {
            return false;
        }

        switch (entry->typeValue)
        {
        case 1:  // BYTE
            value = static_cast<UInt32>(entry->bytes[0]);
            return true;
        case 3:  // SHORT：内联时值在 4 字节槽起始处，按文件字节序读即是正确值
            if (entry->bytes.Count() >= 2)
            {
                value = static_cast<UInt32>(Implementation::ReadUInt16At(entry->bytes.Data(), 0, byteOrder));
                return true;
            }
            return false;
        case 4:  // LONG
            if (entry->bytes.Count() >= 4)
            {
                value = Implementation::ReadUInt32At(entry->bytes.Data(), 0, byteOrder);
                return true;
            }
            return false;
        case 9:  // SLONG：负数按二补码原样转成无符号，便于诊断而非做范围校验
            if (entry->bytes.Count() >= 4)
            {
                value = static_cast<UInt32>(Implementation::ReadInt32At(entry->bytes.Data(), 0, byteOrder));
                return true;
            }
            return false;
        default:
            return false;
        }
    }

    /// <summary>函数 <c>TryGetRational</c>：按参数完成对应操作。</summary>
    /// <param name="tag">输入参数 <c>tag</c>。</param>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Exif::TryGetRational(Tag tag, Float64& value) const
    {
        const Entry* entry = FindEntry(tag);
        if (entry == nullptr || entry->elementCount == 0)
        {
            return false;
        }

        switch (entry->typeValue)
        {
        case 5:   // RATIONAL：两个 LONG
        case 10:  // SRATIONAL：两个 SLONG
            if (entry->bytes.Count() < 8)
            {
                return false;
            }
            else
            {
                const Float64 numerator =
                    static_cast<Float64>(Implementation::ReadInt32At(entry->bytes.Data(), 0, byteOrder));
                const Float64 denominator =
                    static_cast<Float64>(Implementation::ReadInt32At(entry->bytes.Data(), 4, byteOrder));
                if (denominator == 0.0)
                {
                    return false;  // 除零：损坏或占位数据，按缺省处理
                }
                value = numerator / denominator;
                return true;
            }
        case 3:  // SHORT
            if (entry->bytes.Count() >= 2)
            {
                value = static_cast<Float64>(Implementation::ReadUInt16At(entry->bytes.Data(), 0, byteOrder));
                return true;
            }
            return false;
        case 4:  // LONG
            if (entry->bytes.Count() >= 4)
            {
                value = static_cast<Float64>(Implementation::ReadUInt32At(entry->bytes.Data(), 0, byteOrder));
                return true;
            }
            return false;
        case 9:  // SLONG
            if (entry->bytes.Count() >= 4)
            {
                value = static_cast<Float64>(Implementation::ReadInt32At(entry->bytes.Data(), 0, byteOrder));
                return true;
            }
            return false;
        default:
            return false;
        }
    }

    /// <summary>函数 <c>TryGetInt32Array</c>：按参数完成对应操作。</summary>
    /// <param name="tag">输入参数 <c>tag</c>。</param>
    /// <param name="values">输入参数 <c>values</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Exif::TryGetInt32Array(Tag tag, Collections::List<Int32>& values) const
    {
        values.Clear();

        const Entry* entry = FindEntry(tag);
        if (entry == nullptr)
        {
            return false;
        }

        SizeType typeSize = 0;
        if (!Implementation::TryGetTypeSize(entry->typeValue, typeSize))
        {
            return false;
        }
        if (entry->typeValue != 1 && entry->typeValue != 3 &&
            entry->typeValue != 4 && entry->typeValue != 9)
        {
            return false;  // 只接受整数族；RATIONAL / ASCII 不在此列
        }

        const SizeType available = entry->bytes.Count();
        for (SizeType index = 0; index < entry->elementCount; ++index)
        {
            const SizeType offset = index * typeSize;
            if (offset + typeSize > available)
            {
                return false;  // 数据比声称的元素个数短，视为损坏
            }

            switch (entry->typeValue)
            {
            case 1:
                values.Add(static_cast<Int32>(entry->bytes[offset]));
                break;
            case 3:
                values.Add(static_cast<Int32>(
                    Implementation::ReadUInt16At(entry->bytes.Data(), offset, byteOrder)));
                break;
            case 4:
                values.Add(static_cast<Int32>(
                    Implementation::ReadUInt32At(entry->bytes.Data(), offset, byteOrder)));
                break;
            default:
                values.Add(Implementation::ReadInt32At(entry->bytes.Data(), offset, byteOrder));
                break;
            }
        }
        return !values.IsEmpty();
    }

    /// <summary>函数 <c>Contains</c>：按参数完成对应操作。</summary>
    /// <param name="tag">输入参数 <c>tag</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Exif::Contains(Tag tag) const
    {
        return FindEntry(tag) != nullptr;
    }

    /// <summary>函数 <c>Tags</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Collections::List<Exif::Tag> Exif::Tags() const
    {
        Collections::List<Tag> result;
        result.Reserve(entries.Count());
        for (SizeType index = 0; index < entries.Count(); ++index)
        {
            result.Add(static_cast<Tag>(entries[index].tagValue));
        }
        return result;
    }

    // ------------------------------------------------------------------------
    //  展示文本
    // ------------------------------------------------------------------------
    /// <summary>函数 <c>GetExposureTimeText</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String Exif::GetExposureTimeText() const
    {
        Float64 seconds = 0.0;
        if (!TryGetRational(Tag::ExposureTime, seconds) || seconds <= 0.0)
        {
            return String();
        }

        String text;
        if (seconds >= 1.0)
        {
            Implementation::AppendTenths(text, seconds);
            text.Append(" s");
            return text;
        }

        // 短曝光惯例写成 1/N：把商取倒数再四舍五入到整数分母，
        // 一个像素的浮点误差不会影响 1/250 这类标准档位的输出。
        const Float64 inverse = 1.0 / seconds;
        const UInt64 denominator = (inverse >= 1.0) ? static_cast<UInt64>(inverse + 0.5) : 1;
        text.Append("1/");
        Implementation::AppendUnsignedDecimal(text, denominator);
        text.Append(" s");
        return text;
    }

    /// <summary>函数 <c>GetApertureText</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String Exif::GetApertureText() const
    {
        Float64 fNumber = 0.0;
        if (!TryGetRational(Tag::FNumber, fNumber) || fNumber <= 0.0)
        {
            return String();
        }

        String text;
        text.Append("f/");
        Implementation::AppendTenths(text, fNumber);
        return text;
    }
}  // namespace ASL::Imaging
