// ============================================================================
//  ASL/Formats/QrCode.h
//  QR 码编码器（版本 1–4、字节模式、L/M/Q/H 纠错、掩码自动选择）。
//
//    * 数据：按 UTF-8 字节写入，字节模式（0100）+ 8 位长度；
//    * 纠错：GF(256) 上的 Reed-Solomon，多块版本按标准交错规则排列；
//    * 矩阵：定位图案/分隔符/时序图案/对齐图案/暗模块/格式信息（BCH(15,5)）；
//    * 掩码：8 种掩码逐一代入，用 4 条标准罚分规则选出最优；
//    * 输出：`QrCode`（版本、尺寸、纠错级、掩码、模块位图），可导出 ASCII 图。
//  版本上限为 4（33×33，字节模式最大 78 字节 @L）；更大文本请先压缩或分片。
// ============================================================================
#ifndef ASL_FORMATS_QRCODE_H
#define ASL_FORMATS_QRCODE_H

#include "../Core/Types.h"
#include "../String.h"

#include <vector>
#include <cstddef>

namespace ASL::Formats
{
    /// <summary>QR 纠错等级（对应标准 L/M/Q/H，纠错能力递增）。</summary>
    enum class QrEccLevel
    {
        /// <summary>L：约 7% 纠错。</summary>
        L = 0,
        /// <summary>M：约 15% 纠错。</summary>
        M = 1,
        /// <summary>Q：约 25% 纠错。</summary>
        Q = 2,
        /// <summary>H：约 30% 纠错。</summary>
        H = 3
    };

    /// <summary>编码结果：模块位图与元信息。</summary>
    struct QrCode
    {
        /// <summary>版本号（1–4）。</summary>
        Int32 Version = 0;
        /// <summary>边长（模块数，= 21 + 4×(版本-1)）。</summary>
        Int32 Size = 0;
        /// <summary>纠错等级。</summary>
        QrEccLevel Ecc = QrEccLevel::L;
        /// <summary>选中的掩码（0–7）。</summary>
        Int32 Mask = 0;
        /// <summary>模块位图（行优先，1 = 深色）。</summary>
        std::vector<char> Modules;

        /// <summary>查询模块颜色。</summary>
        /// <param name="x">列。</param>
        /// <param name="y">行。</param>
        /// <returns>深色返回 true；越界返回 false。</returns>
        [[nodiscard]] bool At(Int32 x, Int32 y) const noexcept
        {
            if (x < 0 || y < 0 || x >= Size || y >= Size) { return false; }
            return Modules[static_cast<SizeType>(y * Size + x)] != 0;
        }

        /// <summary>统计深色模块数量。</summary>
        /// <returns>深色模块数。</returns>
        [[nodiscard]] Int32 CountDark() const noexcept
        {
            Int32 count = 0;
            for (const char value : Modules)
            {
                if (value != 0) { ++count; }
            }
            return count;
        }

        /// <summary>导出 ASCII 图（每个模块两个字符宽，深色用 "##"）。</summary>
        /// <returns>多行文本。</returns>
        [[nodiscard]] String ToAsciiArt() const
        {
            String art;
            for (Int32 y = 0; y < Size; ++y)
            {
                for (Int32 x = 0; x < Size; ++x)
                {
                    art.Append(At(x, y) ? "##" : "  ");
                }
                art.PushBack('\n');
            }
            return art;
        }
    };

    /// <summary>QR 编码器（纯函数，无状态）。</summary>
    class QrEncoder
    {
    public:
        /// <summary>版本对应的矩阵边长。</summary>
        /// <param name="version">版本（1–4）。</param>
        /// <returns>边长；越界返回 0。</returns>
        [[nodiscard]] static Int32 MatrixSize(Int32 version) noexcept
        {
            if (version < 1 || version > 4) { return 0; }
            return 17 + version * 4;
        }

        /// <summary>指定版本/纠错等级下字节模式可容纳的最大字节数。</summary>
        /// <param name="version">版本（1–4）。</param>
        /// <param name="ecc">纠错等级。</param>
        /// <returns>字节容量；版本越界返回 0。</returns>
        [[nodiscard]] static Int32 CapacityBytes(Int32 version, QrEccLevel ecc) noexcept
        {
            const Int32 data = DataCodewords(version, ecc);
            if (data <= 0) { return 0; }
            return (data * 8 - 12) / 8;
        }

        /// <summary>在指定纠错等级下容纳 byteLength 字节所需的最小版本。</summary>
        /// <param name="byteLength">字节数。</param>
        /// <param name="ecc">纠错等级。</param>
        /// <returns>版本 1–4；放不下返回 0。</returns>
        [[nodiscard]] static Int32 MinVersion(SizeType byteLength, QrEccLevel ecc) noexcept
        {
            for (Int32 version = 1; version <= 4; ++version)
            {
                const Int32 capacity = CapacityBytes(version, ecc);
                if (capacity > 0 && static_cast<SizeType>(capacity) >= byteLength)
                {
                    return version;
                }
            }
            return 0;
        }

        /// <summary>格式信息的 15 位 BCH 编码（含 0x5412 掩码）。</summary>
        /// <param name="ecc">纠错等级。</param>
        /// <param name="mask">掩码 0–7。</param>
        /// <returns>15 位格式值。</returns>
        [[nodiscard]] static Int32 FormatBits(QrEccLevel ecc, Int32 mask) noexcept
        {
            static const Int32 levelBits[4] = { 1, 0, 3, 2 };   // L/M/Q/H
            Int32 eccl = static_cast<Int32>(ecc);
            if (eccl < 0 || eccl > 3) { eccl = 0; }
            if (mask < 0) { mask = 0; }
            if (mask > 7) { mask = 7; }
            const Int32 data = (levelBits[eccl] << 3) | mask;
            Int32 remainder = data << 10;
            for (Int32 bit = 14; bit >= 10; --bit)
            {
                if ((remainder & (1 << bit)) != 0)
                {
                    remainder ^= 0x537 << (bit - 10);
                }
            }
            return ((data << 10) | (remainder & 0x3FF)) ^ 0x5412;
        }

        /// <summary>编码文本（UTF-8 字节，字节模式）。</summary>
        /// <param name="text">文本（字节数受版本 1–4 容量限制）。</param>
        /// <param name="ecc">纠错等级。</param>
        /// <param name="out">输出结果。</param>
        /// <returns>成功返回 true（超长或空文本返回 false）。</returns>
        static bool Encode(StringView text, QrEccLevel ecc, QrCode& out)
        {
            if (text.Length() == 0) { return false; }
            const Int32 version = MinVersion(text.Length(), ecc);
            if (version == 0) { return false; }
            const Int32 size = MatrixSize(version);
            const std::vector<Int32> codewords = BuildCodewords(text, version, ecc);
            if (codewords.empty()) { return false; }
            std::vector<char> bits;
            bits.reserve(codewords.size() * 8);
            for (const Int32 codeword : codewords)
            {
                for (Int32 bit = 7; bit >= 0; --bit)
                {
                    bits.push_back(static_cast<char>((codeword >> bit) & 1));
                }
            }
            std::vector<char> modules(static_cast<SizeType>(size * size), 0);
            std::vector<char> reserved(static_cast<SizeType>(size * size), 0);
            DrawFunctionPatterns(modules, reserved, size, version);
            PlaceData(modules, reserved, size, bits);
            Int32 bestMask = 0;
            Int32 bestPenalty = 0x7FFFFFFF;
            std::vector<char> bestModules;
            for (Int32 mask = 0; mask < 8; ++mask)
            {
                std::vector<char> candidate = modules;
                ApplyMask(candidate, reserved, size, mask);
                WriteFormatBits(candidate, size, ecc, mask);
                const Int32 penalty = Penalty(candidate, size);
                if (penalty < bestPenalty)
                {
                    bestPenalty = penalty;
                    bestMask = mask;
                    bestModules = std::move(candidate);
                }
            }
            out.Version = version;
            out.Size = size;
            out.Ecc = ecc;
            out.Mask = bestMask;
            out.Modules = std::move(bestModules);
            return true;
        }

    private:
        /// <summary>版本/等级对应的数据码字数。</summary>
        /// <param name="version">版本。</param>
        /// <param name="ecc">纠错等级。</param>
        /// <returns>数据码字数；越界返回 0。</returns>
        [[nodiscard]] static Int32 DataCodewords(Int32 version, QrEccLevel ecc) noexcept
        {
            static const Int32 table[4][4] = {
                { 19, 16, 13, 9 },
                { 34, 28, 22, 16 },
                { 55, 44, 34, 26 },
                { 80, 64, 48, 36 }
            };
            if (version < 1 || version > 4) { return 0; }
            const Int32 level = static_cast<Int32>(ecc);
            if (level < 0 || level > 3) { return 0; }
            return table[version - 1][level];
        }

        /// <summary>版本/等级对应的每块纠错码字数。</summary>
        /// <param name="version">版本。</param>
        /// <param name="ecc">纠错等级。</param>
        /// <returns>每块纠错码字数。</returns>
        [[nodiscard]] static Int32 EccCodewords(Int32 version, QrEccLevel ecc) noexcept
        {
            static const Int32 table[4][4] = {
                { 7, 10, 13, 17 },
                { 10, 16, 22, 28 },
                { 15, 26, 18, 22 },
                { 20, 18, 26, 16 }
            };
            if (version < 1 || version > 4) { return 0; }
            const Int32 level = static_cast<Int32>(ecc);
            if (level < 0 || level > 3) { return 0; }
            return table[version - 1][level];
        }

        /// <summary>版本/等级对应的纠错块数。</summary>
        /// <param name="version">版本。</param>
        /// <param name="ecc">纠错等级。</param>
        /// <returns>块数。</returns>
        [[nodiscard]] static Int32 BlockCount(Int32 version, QrEccLevel ecc) noexcept
        {
            static const Int32 table[4][4] = {
                { 1, 1, 1, 1 },
                { 1, 1, 1, 1 },
                { 1, 1, 2, 2 },
                { 1, 2, 2, 4 }
            };
            if (version < 1 || version > 4) { return 0; }
            const Int32 level = static_cast<Int32>(ecc);
            if (level < 0 || level > 3) { return 0; }
            return table[version - 1][level];
        }

        /// <summary>GF(256) 乘法（本原多项式 0x11D）。</summary>
        /// <param name="x">乘数。</param>
        /// <param name="y">乘数。</param>
        /// <returns>乘积。</returns>
        [[nodiscard]] static Int32 GfMultiply(Int32 x, Int32 y) noexcept
        {
            Int32 result = 0;
            for (Int32 bit = 7; bit >= 0; --bit)
            {
                result = (result << 1) ^ (((result >> 7) & 1) * 0x11D);
                result ^= ((y >> bit) & 1) * x;
            }
            return result & 0xFF;
        }

        /// <summary>构造 Reed-Solomon 生成多项式（次数 = degree）。</summary>
        /// <param name="degree">纠错码字数。</param>
        /// <returns>系数（不含最高次 1，长度 = degree）。</returns>
        [[nodiscard]] static std::vector<Int32> RsGenerator(Int32 degree)
        {
            std::vector<Int32> result(static_cast<SizeType>(degree), 0);
            if (degree <= 0) { return result; }
            result[static_cast<SizeType>(degree - 1)] = 1;
            Int32 root = 1;
            for (Int32 i = 0; i < degree; ++i)
            {
                for (Int32 j = 0; j < degree; ++j)
                {
                    result[static_cast<SizeType>(j)] =
                        GfMultiply(result[static_cast<SizeType>(j)], root);
                    if (j + 1 < degree)
                    {
                        result[static_cast<SizeType>(j)] ^=
                            result[static_cast<SizeType>(j + 1)];
                    }
                }
                root = GfMultiply(root, 2);
            }
            return result;
        }

        /// <summary>计算一个数据块的 RS 纠错码字。</summary>
        /// <param name="data">数据码字。</param>
        /// <param name="generator">生成多项式。</param>
        /// <returns>纠错码字。</returns>
        [[nodiscard]] static std::vector<Int32> RsRemainder(const std::vector<Int32>& data,
                                                            const std::vector<Int32>& generator)
        {
            std::vector<Int32> result(generator.size(), 0);
            for (const Int32 value : data)
            {
                const Int32 factor = value ^ result[0];
                for (SizeType i = 0; i + 1 < result.size(); ++i)
                {
                    result[i] = result[i + 1];
                }
                result[result.size() - 1] = 0;
                const SizeType generatorSize = generator.size();
                for (SizeType i = 0; i < generatorSize; ++i)
                {
                    result[i] ^= GfMultiply(generator[i], factor);
                }
            }
            return result;
        }

        /// <summary>生成最终交错后的码字序列（数据 + 纠错）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="version">版本。</param>
        /// <param name="ecc">纠错等级。</param>
        /// <returns>码字序列；参数非法时为空。</returns>
        [[nodiscard]] static std::vector<Int32> BuildCodewords(StringView text, Int32 version,
                                                               QrEccLevel ecc)
        {
            const Int32 total = DataCodewords(version, ecc);
            const Int32 eccPerBlock = EccCodewords(version, ecc);
            const Int32 blocks = BlockCount(version, ecc);
            if (total <= 0 || eccPerBlock <= 0 || blocks <= 0) { return {}; }
            const Int32 dataPerBlock = total / blocks;
            if (dataPerBlock * blocks != total) { return {}; }
            // 比特流：模式 0100 + 8 位长度 + 字节 + 终止符 + 补齐
            std::vector<char> bits;
            const auto append = [&bits](Int32 value, Int32 count)
            {
                for (Int32 bit = count - 1; bit >= 0; --bit)
                {
                    bits.push_back(static_cast<char>((value >> bit) & 1));
                }
            };
            append(4, 4);
            append(static_cast<Int32>(text.Length()), 8);
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                append(static_cast<Int32>(static_cast<UInt8>(text.Data()[index])), 8);
            }
            const SizeType capacityBits = static_cast<SizeType>(total * 8);
            const SizeType terminator = capacityBits - bits.size() < 4
                                            ? capacityBits - bits.size()
                                            : 4;
            for (SizeType i = 0; i < terminator; ++i) { bits.push_back(0); }
            while (bits.size() % 8 != 0) { bits.push_back(0); }
            std::vector<Int32> dataCodewords;
            dataCodewords.reserve(static_cast<SizeType>(total));
            for (SizeType i = 0; i < bits.size(); i += 8)
            {
                Int32 value = 0;
                for (SizeType k = 0; k < 8; ++k)
                {
                    value = (value << 1) | (bits[i + k] != 0 ? 1 : 0);
                }
                dataCodewords.push_back(value);
            }
            bool useFirstPad = true;
            while (static_cast<Int32>(dataCodewords.size()) < total)
            {
                dataCodewords.push_back(useFirstPad ? 0xEC : 0x11);
                useFirstPad = !useFirstPad;
            }
            const std::vector<Int32> generator = RsGenerator(eccPerBlock);
            std::vector<std::vector<Int32>> dataBlocks(static_cast<SizeType>(blocks));
            std::vector<std::vector<Int32>> eccBlocks(static_cast<SizeType>(blocks));
            for (Int32 block = 0; block < blocks; ++block)
            {
                const SizeType start = static_cast<SizeType>(block * dataPerBlock);
                dataBlocks[static_cast<SizeType>(block)].assign(
                    dataCodewords.begin() + static_cast<std::ptrdiff_t>(start),
                    dataCodewords.begin() + static_cast<std::ptrdiff_t>(start +
                                                                        dataPerBlock));
                eccBlocks[static_cast<SizeType>(block)] =
                    RsRemainder(dataBlocks[static_cast<SizeType>(block)], generator);
            }
            std::vector<Int32> interleaved;
            interleaved.reserve(static_cast<SizeType>(total + eccPerBlock * blocks));
            for (Int32 i = 0; i < dataPerBlock; ++i)
            {
                for (Int32 block = 0; block < blocks; ++block)
                {
                    interleaved.push_back(
                        dataBlocks[static_cast<SizeType>(block)][static_cast<SizeType>(i)]);
                }
            }
            for (Int32 i = 0; i < eccPerBlock; ++i)
            {
                for (Int32 block = 0; block < blocks; ++block)
                {
                    interleaved.push_back(
                        eccBlocks[static_cast<SizeType>(block)][static_cast<SizeType>(i)]);
                }
            }
            return interleaved;
        }

        /// <summary>绘制定位/时序/对齐/暗模块并标记功能区。</summary>
        /// <param name="modules">模块位图。</param>
        /// <param name="reserved">功能区位图。</param>
        /// <param name="size">边长。</param>
        /// <param name="version">版本。</param>
        static void DrawFunctionPatterns(std::vector<char>& modules,
                                         std::vector<char>& reserved, Int32 size,
                                         Int32 version)
        {
            const auto setModule = [&modules, &reserved, size](Int32 x, Int32 y, bool dark)
            {
                if (x < 0 || y < 0 || x >= size || y >= size) { return; }
                modules[static_cast<SizeType>(y * size + x)] = dark ? 1 : 0;
                reserved[static_cast<SizeType>(y * size + x)] = 1;
            };
            // 定位图案 + 分隔符（三个角）
            const auto finder = [&setModule](Int32 left, Int32 top)
            {
                for (Int32 dy = -1; dy <= 7; ++dy)
                {
                    for (Int32 dx = -1; dx <= 7; ++dx)
                    {
                        const bool inside = dx >= 0 && dx <= 6 && dy >= 0 && dy <= 6;
                        const bool dark = inside &&
                                          ((dx == 0 || dx == 6 || dy == 0 || dy == 6) ||
                                           (dx >= 2 && dx <= 4 && dy >= 2 && dy <= 4));
                        setModule(left + dx, top + dy, dark);
                    }
                }
            };
            finder(0, 0);
            finder(size - 7, 0);
            finder(0, size - 7);
            // 时序图案
            for (Int32 i = 8; i < size - 8; ++i)
            {
                const bool dark = (i % 2 == 0);
                setModule(i, 6, dark);
                setModule(6, i, dark);
            }
            // 对齐图案（版本 2–4 仅右下角一处不与定位图案重叠）
            if (version >= 2)
            {
                const Int32 center = size - 7;
                for (Int32 dy = -2; dy <= 2; ++dy)
                {
                    for (Int32 dx = -2; dx <= 2; ++dx)
                    {
                        const bool dark = (dx == -2 || dx == 2 || dy == -2 || dy == 2 ||
                                           (dx == 0 && dy == 0));
                        setModule(center + dx, center + dy, dark);
                    }
                }
            }
            // 格式信息区（两处副本）与暗模块
            for (Int32 i = 0; i <= 5; ++i) { setModule(8, i, false); }
            setModule(8, 7, false);
            setModule(8, 8, false);
            setModule(7, 8, false);
            for (Int32 i = 9; i <= 14; ++i) { setModule(14 - i, 8, false); }
            for (Int32 i = 0; i <= 7; ++i) { setModule(size - 1 - i, 8, false); }
            for (Int32 i = 8; i <= 14; ++i) { setModule(8, size - 15 + i, false); }
            setModule(8, size - 8, true);
        }

        /// <summary>按之字形把数据位放入非功能区。</summary>
        /// <param name="modules">模块位图。</param>
        /// <param name="reserved">功能区位图。</param>
        /// <param name="size">边长。</param>
        /// <param name="bits">数据位序列。</param>
        static void PlaceData(std::vector<char>& modules, const std::vector<char>& reserved,
                              Int32 size, const std::vector<char>& bits)
        {
            SizeType index = 0;
            for (Int32 right = size - 1; right >= 1; right -= 2)
            {
                if (right == 6) { right = 5; }
                for (Int32 vert = 0; vert < size; ++vert)
                {
                    for (Int32 j = 0; j < 2; ++j)
                    {
                        const Int32 x = right - j;
                        const bool upward = ((right + 1) & 2) == 0;
                        const Int32 y = upward ? size - 1 - vert : vert;
                        if (reserved[static_cast<SizeType>(y * size + x)] != 0) { continue; }
                        const char value = index < bits.size() ? bits[index] : 0;
                        modules[static_cast<SizeType>(y * size + x)] = value;
                        ++index;
                    }
                }
            }
        }

        /// <summary>对非功能区应用掩码。</summary>
        /// <param name="modules">模块位图（就地修改）。</param>
        /// <param name="reserved">功能区位图。</param>
        /// <param name="size">边长。</param>
        /// <param name="mask">掩码 0–7。</param>
        static void ApplyMask(std::vector<char>& modules, const std::vector<char>& reserved,
                              Int32 size, Int32 mask)
        {
            for (Int32 y = 0; y < size; ++y)
            {
                for (Int32 x = 0; x < size; ++x)
                {
                    if (reserved[static_cast<SizeType>(y * size + x)] != 0) { continue; }
                    bool invert = false;
                    switch (mask)
                    {
                        case 0: invert = ((x + y) % 2) == 0; break;
                        case 1: invert = (y % 2) == 0; break;
                        case 2: invert = (x % 3) == 0; break;
                        case 3: invert = ((x + y) % 3) == 0; break;
                        case 4: invert = ((y / 2 + x / 3) % 2) == 0; break;
                        case 5: invert = ((x * y) % 2 + (x * y) % 3) == 0; break;
                        case 6: invert = (((x * y) % 2 + (x * y) % 3) % 2) == 0; break;
                        default: invert = (((x + y) % 2 + (x * y) % 3) % 2) == 0; break;
                    }
                    if (invert)
                    {
                        char& value = modules[static_cast<SizeType>(y * size + x)];
                        value = static_cast<char>(value == 0 ? 1 : 0);
                    }
                }
            }
        }

        /// <summary>写入 15 位格式信息（含暗模块）。</summary>
        /// <param name="modules">模块位图（就地修改）。</param>
        /// <param name="size">边长。</param>
        /// <param name="ecc">纠错等级。</param>
        /// <param name="mask">掩码。</param>
        static void WriteFormatBits(std::vector<char>& modules, Int32 size, QrEccLevel ecc,
                                    Int32 mask)
        {
            const Int32 bits = FormatBits(ecc, mask);
            const auto bit = [bits](Int32 index) { return ((bits >> index) & 1) != 0; };
            const auto set = [&modules, size](Int32 x, Int32 y, bool dark)
            {
                modules[static_cast<SizeType>(y * size + x)] = dark ? 1 : 0;
            };
            for (Int32 i = 0; i <= 5; ++i) { set(8, i, bit(i)); }
            set(8, 7, bit(6));
            set(8, 8, bit(7));
            set(7, 8, bit(8));
            for (Int32 i = 9; i <= 14; ++i) { set(14 - i, 8, bit(i)); }
            for (Int32 i = 0; i <= 7; ++i) { set(size - 1 - i, 8, bit(i)); }
            for (Int32 i = 8; i <= 14; ++i) { set(8, size - 15 + i, bit(i)); }
            set(8, size - 8, true);
        }

        /// <summary>标准罚分（4 条规则之和，越小越好）。</summary>
        /// <param name="modules">模块位图。</param>
        /// <param name="size">边长。</param>
        /// <returns>罚分。</returns>
        [[nodiscard]] static Int32 Penalty(const std::vector<char>& modules, Int32 size)
        {
            Int32 penalty = 0;
            const auto cell = [&modules, size](Int32 x, Int32 y) -> bool
            {
                return modules[static_cast<SizeType>(y * size + x)] != 0;
            };
            // 规则 1：行/列连续同色 >= 5
            for (Int32 y = 0; y < size; ++y)
            {
                Int32 run = 1;
                for (Int32 x = 1; x < size; ++x)
                {
                    if (cell(x, y) == cell(x - 1, y)) { ++run; continue; }
                    if (run >= 5) { penalty += 3 + (run - 5); }
                    run = 1;
                }
                if (run >= 5) { penalty += 3 + (run - 5); }
            }
            for (Int32 x = 0; x < size; ++x)
            {
                Int32 run = 1;
                for (Int32 y = 1; y < size; ++y)
                {
                    if (cell(x, y) == cell(x, y - 1)) { ++run; continue; }
                    if (run >= 5) { penalty += 3 + (run - 5); }
                    run = 1;
                }
                if (run >= 5) { penalty += 3 + (run - 5); }
            }
            // 规则 2：2x2 同色块
            for (Int32 y = 0; y + 1 < size; ++y)
            {
                for (Int32 x = 0; x + 1 < size; ++x)
                {
                    const bool color = cell(x, y);
                    if (cell(x + 1, y) == color && cell(x, y + 1) == color &&
                        cell(x + 1, y + 1) == color)
                    {
                        penalty += 3;
                    }
                }
            }
            // 规则 3：类定位图案 1011101（含一侧 4 个浅色）
            for (Int32 y = 0; y < size; ++y)
            {
                for (Int32 x = 0; x + 11 <= size; ++x)
                {
                    if (cell(x, y) && !cell(x + 1, y) && cell(x + 2, y) && cell(x + 3, y) &&
                        cell(x + 4, y) && !cell(x + 5, y) && cell(x + 6, y) &&
                        (!cell(x + 7, y) && !cell(x + 8, y) && !cell(x + 9, y) &&
                         !cell(x + 10, y)))
                    {
                        penalty += 40;
                    }
                    if (!cell(x, y) && !cell(x + 1, y) && !cell(x + 2, y) && !cell(x + 3, y) &&
                        cell(x + 4, y) && !cell(x + 5, y) && cell(x + 6, y) &&
                        cell(x + 7, y) && cell(x + 8, y) && !cell(x + 9, y) &&
                        cell(x + 10, y))
                    {
                        penalty += 40;
                    }
                }
            }
            for (Int32 x = 0; x < size; ++x)
            {
                for (Int32 y = 0; y + 11 <= size; ++y)
                {
                    if (cell(x, y) && !cell(x, y + 1) && cell(x, y + 2) && cell(x, y + 3) &&
                        cell(x, y + 4) && !cell(x, y + 5) && cell(x, y + 6) &&
                        (!cell(x, y + 7) && !cell(x, y + 8) && !cell(x, y + 9) &&
                         !cell(x, y + 10)))
                    {
                        penalty += 40;
                    }
                    if (!cell(x, y) && !cell(x, y + 1) && !cell(x, y + 2) &&
                        !cell(x, y + 3) && cell(x, y + 4) && !cell(x, y + 5) &&
                        cell(x, y + 6) && cell(x, y + 7) && cell(x, y + 8) &&
                        !cell(x, y + 9) && cell(x, y + 10))
                    {
                        penalty += 40;
                    }
                }
            }
            // 规则 4：深色比例偏离 50%
            Int32 dark = 0;
            for (const char value : modules)
            {
                if (value != 0) { ++dark; }
            }
            const Int32 total = size * size;
            const Int32 percent = dark * 100 / total;
            const Int32 deviation = percent > 50 ? percent - 50 : 50 - percent;
            penalty += (deviation / 5) * 10;
            return penalty;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_QRCODE_H
