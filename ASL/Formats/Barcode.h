// ============================================================================
//  ASL/Formats/Barcode.h
//  一维条码编码：EAN-13 / EAN-8 / UPC-A / Code 128（B 子集）
//
//  输出为模块串（'1' = 深色条，'0' = 空白），宽度即模块数：
//    * EAN-13 / UPC-A：95 模块；EAN-8：67 模块；
//    * Code 128：11 × (起始 + 数据 + 校验) + 13（终止符）。
//  只做编码与校验位计算，不涉及光栅渲染；调用方按模块串逐列绘制即可。
// ============================================================================
#ifndef ASL_FORMATS_BARCODE_H
#define ASL_FORMATS_BARCODE_H

#include "../Core/Types.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>支持的条码制式。</summary>
    enum class BarcodeSymbology
    {
        /// <summary>EAN-13：13 位数字（含校验位），95 模块。</summary>
        Ean13,
        /// <summary>EAN-8：8 位数字（含校验位），67 模块。</summary>
        Ean8,
        /// <summary>UPC-A：12 位数字（含校验位），95 模块（等价 EAN-13 首位 0）。</summary>
        UpcA,
        /// <summary>Code 128 B 子集：可打印 ASCII 32..126。</summary>
        Code128
    };

    /// <summary>一次编码的结果：制式、规范化文本与模块串。</summary>
    struct BarcodeSymbol
    {
        /// <summary>制式。</summary>
        BarcodeSymbology Symbology = BarcodeSymbology::Ean13;
        /// <summary>规范化文本（数字制式含补全后的校验位）。</summary>
        String Text;
        /// <summary>模块串：'1' 深色条、'0' 空白。</summary>
        String Modules;

        /// <summary>模块总数（= 条码宽度）。</summary>
        /// <returns>模块数。</returns>
        [[nodiscard]] Int32 Width() const noexcept
        {
            return static_cast<Int32>(Modules.Length());
        }

        /// <summary>是否为空（编码失败或未编码）。</summary>
        /// <returns>无模块时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return Modules.IsEmpty(); }
    };

    /// <summary>条码编码器（纯函数，无状态）。</summary>
    class Barcode
    {
    public:
        /// <summary>判断文本是否全为 ASCII 数字且非空。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>全为数字返回 true。</returns>
        [[nodiscard]] static bool IsDigits(StringView text) noexcept
        {
            if (text.Length() == 0) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char c = text.Data()[i];
                if (c < '0' || c > '9') { return false; }
            }
            return true;
        }

        /// <summary>计算 EAN/UPC 校验位（对不含校验位的前缀，自右向左 3/1 加权）。</summary>
        /// <param name="digits">不含校验位的数字串。</param>
        /// <returns>校验位 0..9；含非数字返回 -1。</returns>
        [[nodiscard]] static Int32 EanCheckDigit(StringView digits) noexcept
        {
            if (!IsDigits(digits)) { return -1; }
            Int32 sum = 0;
            Int32 weight = 3;
            for (SizeType i = digits.Length(); i > 0; --i)
            {
                sum += (digits.Data()[i - 1] - '0') * weight;
                weight = (weight == 3) ? 1 : 3;
            }
            return (10 - sum % 10) % 10;
        }

        /// <summary>把游程串（如 "212222"）展开为模块串（从深色条开始交替）。</summary>
        /// <param name="runs">游程串，每个字符为 1..9 的条/空宽度。</param>
        /// <returns>模块串。</returns>
        [[nodiscard]] static String ExpandRuns(const char* runs)
        {
            String modules;
            if (runs == nullptr) { return modules; }
            bool dark = true;
            for (const char* p = runs; *p != '\0'; ++p)
            {
                const Int32 count = *p - '0';
                if (count <= 0) { continue; }
                for (Int32 i = 0; i < count; ++i)
                {
                    modules.PushBack(dark ? '1' : '0');
                }
                dark = !dark;
            }
            return modules;
        }

        /// <summary>把模块串压缩为游程串（每段宽度写成一个数字字符）。</summary>
        /// <param name="modules">模块串。</param>
        /// <returns>游程串；单段超过 9 时按 9 截断。</returns>
        [[nodiscard]] static String Compact(const String& modules)
        {
            String runs;
            SizeType index = 0;
            const SizeType modulesLength = modules.Length();
            while (index < modulesLength)
            {
                const char value = modules.Data()[index];
                SizeType count = 0;
                while (index < modules.Length() && modules.Data()[index] == value)
                {
                    ++index;
                    ++count;
                }
                if (count > 9) { count = 9; }
                runs.PushBack(static_cast<char>('0' + static_cast<char>(count)));
            }
            return runs;
        }

        /// <summary>取 Code 128 的游程图案（0..106；106 为终止符）。</summary>
        /// <param name="value">码值 0..106。</param>
        /// <returns>游程串；越界返回 nullptr。</returns>
        [[nodiscard]] static const char* Code128Pattern(Int32 value) noexcept
        {
            static const char* const patterns[107] = {
                "212222", "222122", "222221", "121223", "121322", "131222", "122213",
                "122312", "132212", "221213", "221312", "231212", "112232", "122132",
                "122231", "113222", "123122", "123221", "223211", "221132", "221231",
                "213212", "223112", "312131", "311222", "321122", "321221", "312212",
                "322112", "322211", "212123", "212321", "232121", "111323", "131123",
                "131321", "112313", "132113", "132311", "211313", "231113", "231311",
                "112133", "112331", "132131", "113123", "113321", "133121", "313121",
                "211331", "231131", "213113", "213311", "213131", "311123", "311321",
                "331121", "312113", "312311", "332111", "314111", "221411", "431111",
                "111224", "111422", "121124", "121421", "141122", "141221", "112214",
                "112412", "122114", "122411", "142112", "142211", "241211", "221114",
                "413111", "241112", "134111", "111242", "121142", "121241", "114212",
                "124112", "124211", "411212", "421112", "421211", "212141", "214121",
                "412121", "111143", "111341", "131141", "114113", "114311", "411113",
                "411311", "113141", "114131", "311141", "411131", "211412", "211214",
                "211232", "2331112"
            };
            if (value < 0 || value > 106) { return nullptr; }
            return patterns[value];
        }

        /// <summary>编码 EAN-13（12 位自动补校验位，13 位校验后编码）。</summary>
        /// <param name="digits">12 或 13 位数字串。</param>
        /// <param name="out">输出符号。</param>
        /// <returns>成功返回 true。</returns>
        static bool EncodeEan13(StringView digits, BarcodeSymbol& out)
        {
            static const char* const leftOdd[10] = {
                "0001101", "0011001", "0010011", "0111101", "0100011",
                "0110001", "0101111", "0111011", "0110111", "0001011"
            };
            static const char* const leftEven[10] = {
                "0100111", "0110011", "0011011", "0100001", "0011101",
                "0111001", "0000101", "0010001", "0001001", "0010111"
            };
            static const char* const right[10] = {
                "1110010", "1100110", "1101100", "1000010", "1011100",
                "1001110", "1010000", "1000100", "1001000", "1110100"
            };
            static const char* const parity[10] = {
                "000000", "001011", "001101", "001110", "010011",
                "011001", "011100", "010101", "010110", "011010"
            };
            String data;
            if (digits.Length() == 12)
            {
                if (!IsDigits(digits)) { return false; }
                const Int32 check = EanCheckDigit(digits);
                data.Append(digits);
                data.PushBack(static_cast<char>('0' + static_cast<char>(check)));
            }
            else if (digits.Length() == 13)
            {
                if (!IsDigits(digits)) { return false; }
                if (EanCheckDigit(StringView(digits.Data(), 12)) !=
                    digits.Data()[12] - '0')
                {
                    return false;
                }
                data.Append(digits);
            }
            else
            {
                return false;
            }
            String modules;
            modules.Append("101");
            const char* bits = parity[data.Data()[0] - '0'];
            for (Int32 i = 1; i <= 6; ++i)
            {
                const Int32 digit = data.Data()[i] - '0';
                modules.Append(bits[i - 1] == '0' ? leftOdd[digit] : leftEven[digit]);
            }
            modules.Append("01010");
            for (Int32 i = 7; i <= 12; ++i)
            {
                modules.Append(right[data.Data()[i] - '0']);
            }
            modules.Append("101");
            out.Symbology = BarcodeSymbology::Ean13;
            out.Text = data;
            out.Modules = std::move(modules);
            return true;
        }

        /// <summary>编码 EAN-8（7 位自动补校验位，8 位校验后编码）。</summary>
        /// <param name="digits">7 或 8 位数字串。</param>
        /// <param name="out">输出符号。</param>
        /// <returns>成功返回 true。</returns>
        static bool EncodeEan8(StringView digits, BarcodeSymbol& out)
        {
            static const char* const leftOdd[10] = {
                "0001101", "0011001", "0010011", "0111101", "0100011",
                "0110001", "0101111", "0111011", "0110111", "0001011"
            };
            static const char* const right[10] = {
                "1110010", "1100110", "1101100", "1000010", "1011100",
                "1001110", "1010000", "1000100", "1001000", "1110100"
            };
            String data;
            if (digits.Length() == 7)
            {
                if (!IsDigits(digits)) { return false; }
                const Int32 check = EanCheckDigit(digits);
                data.Append(digits);
                data.PushBack(static_cast<char>('0' + static_cast<char>(check)));
            }
            else if (digits.Length() == 8)
            {
                if (!IsDigits(digits)) { return false; }
                if (EanCheckDigit(StringView(digits.Data(), 7)) !=
                    digits.Data()[7] - '0')
                {
                    return false;
                }
                data.Append(digits);
            }
            else
            {
                return false;
            }
            String modules;
            modules.Append("101");
            for (Int32 i = 0; i < 4; ++i)
            {
                modules.Append(leftOdd[data.Data()[i] - '0']);
            }
            modules.Append("01010");
            for (Int32 i = 4; i < 8; ++i)
            {
                modules.Append(right[data.Data()[i] - '0']);
            }
            modules.Append("101");
            out.Symbology = BarcodeSymbology::Ean8;
            out.Text = data;
            out.Modules = std::move(modules);
            return true;
        }

        /// <summary>编码 UPC-A（11 位自动补校验位，12 位校验后按 EAN-13 首位 0 编码）。</summary>
        /// <param name="digits">11 或 12 位数字串。</param>
        /// <param name="out">输出符号。</param>
        /// <returns>成功返回 true。</returns>
        static bool EncodeUpcA(StringView digits, BarcodeSymbol& out)
        {
            String data;
            if (digits.Length() == 11)
            {
                if (!IsDigits(digits)) { return false; }
                const Int32 check = EanCheckDigit(digits);
                data.Append(digits);
                data.PushBack(static_cast<char>('0' + static_cast<char>(check)));
            }
            else if (digits.Length() == 12)
            {
                if (!IsDigits(digits)) { return false; }
                if (EanCheckDigit(StringView(digits.Data(), 11)) !=
                    digits.Data()[11] - '0')
                {
                    return false;
                }
                data.Append(digits);
            }
            else
            {
                return false;
            }
            String ean;
            ean.PushBack('0');
            ean.Append(data);
            if (!EncodeEan13(StringView(ean), out)) { return false; }
            out.Symbology = BarcodeSymbology::UpcA;
            out.Text = data;
            return true;
        }

        /// <summary>编码 Code 128（仅 B 子集：可打印 ASCII 32..126）。</summary>
        /// <param name="text">待编码文本（非空）。</param>
        /// <param name="out">输出符号。</param>
        /// <returns>成功返回 true。</returns>
        static bool EncodeCode128(StringView text, BarcodeSymbol& out)
        {
            if (text.Length() == 0) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char c = text.Data()[i];
                if (c < 32 || c > 126) { return false; }
            }
            String modules;
            const auto appendValue = [&modules](Int32 value)
            {
                modules.Append(ExpandRuns(Code128Pattern(value)));
            };
            appendValue(104);   // Start B
            Int32 checksum = 104;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const Int32 value = static_cast<Int32>(text.Data()[i]) - 32;
                appendValue(value);
                checksum += static_cast<Int32>(i + 1) * value;
            }
            appendValue(checksum % 103);
            modules.Append(ExpandRuns(Code128Pattern(106)));   // 终止符（含终止条）
            out.Symbology = BarcodeSymbology::Code128;
            out.Text = String(text.Data(), text.Length());
            out.Modules = std::move(modules);
            return true;
        }

        /// <summary>按制式分派编码。</summary>
        /// <param name="symbology">制式。</param>
        /// <param name="text">输入文本。</param>
        /// <param name="out">输出符号。</param>
        /// <returns>成功返回 true。</returns>
        static bool Encode(BarcodeSymbology symbology, StringView text, BarcodeSymbol& out)
        {
            switch (symbology)
            {
                case BarcodeSymbology::Ean13: return EncodeEan13(text, out);
                case BarcodeSymbology::Ean8: return EncodeEan8(text, out);
                case BarcodeSymbology::UpcA: return EncodeUpcA(text, out);
                case BarcodeSymbology::Code128: return EncodeCode128(text, out);
                default: return false;
            }
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_BARCODE_H
