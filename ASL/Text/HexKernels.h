// ASL/Text/HexKernels.h
// 十六进制编解码内核
#ifndef ASL_TEXT_HEXKERNELS_H
#define ASL_TEXT_HEXKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>十六进制编解码内核工具。</summary>
    class HexKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HexKernels() = delete;
        /// <summary>按小写十六进制编码字节缓冲区。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType EncodeLower(const UInt8* data, SizeType length, String& output)
        {
            return EncodeCore(data, length, output, "0123456789abcdef");
        }
        /// <summary>按大写十六进制编码字节缓冲区。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType EncodeUpper(const UInt8* data, SizeType length, String& output)
        {
            return EncodeCore(data, length, output, "0123456789ABCDEF");
        }
        /// <summary>解码十六进制文本到字节缓冲区。</summary>
        /// <param name="text">十六进制文本。</param>
        /// <param name="output">输出缓冲区。</param>
        /// <param name="capacity">缓冲区容量。</param>
        /// <param name="written">输出写入字节数（失败清零）。</param>
        /// <returns>合法且容量足够返回 true。</returns>
        [[nodiscard]] static bool Decode(StringView text, UInt8* output, SizeType capacity,
                                         SizeType& written) noexcept
        {
            written = 0;
            if ((text.Length() % 2u) != 0u) { return false; }
            const SizeType bytes = text.Length() / 2;
            if (bytes > 0 && output == nullptr) { return false; }
            if (bytes > capacity) { return false; }
            for (SizeType i = 0; i < bytes; ++i)
            {
                const int high = Nibble(text[i * 2]);
                const int low = Nibble(text[i * 2 + 1]);
                if (high < 0 || low < 0) { written = 0; return false; }
                output[i] = static_cast<UInt8>((high << 4) | low);
            }
            written = bytes;
            return true;
        }
        /// <summary>判断文本是否为偶数长度且全部为十六进制字符。</summary>
        /// <param name="text">十六进制文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsHex(StringView text) noexcept
        {
            if ((text.Length() % 2u) != 0u) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (Nibble(text[i]) < 0) { return false; }
            }
            return true;
        }
        /// <summary>把十六进制字符转换为数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15；非法返回 -1。</returns>
        [[nodiscard]] static int Nibble(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    private:
        /// <summary>按给定字符表编码字节。</summary>
        /// <param name="data">字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出字符串。</param>
        /// <param name="digits">十六进制字符表。</param>
        /// <returns>输出字节数。</returns>
        static SizeType EncodeCore(const UInt8* data, SizeType length, String& output,
                                   const char* digits)
        {
            output.Clear();
            output.Reserve(length);
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < length; ++i)
            {
                output.PushBack(digits[data[i] >> 4]);
                output.PushBack(digits[data[i] & 0x0Fu]);
            }
            return output.Length();
        }

        public:
        /// <summary>Welford 单遍在线方差状态更新（数值稳定）。</summary>
        /// <param name="mean">当前均值（原地更新）。</param>
        /// <param name="m2">平方差累加（原地更新）。</param>
        /// <param name="count">样本数（原地更新）。</param>
        /// <param name="sample">新样本。</param>
        /// <returns>无返回值。</returns>
        static void WelfordUpdate(double& mean, double& m2, SizeType& count, double sample) noexcept
        {
            ++count;
            const double delta = sample - mean;
            mean += delta / static_cast<double>(count);
            m2 += delta * (sample - mean);
        }

        /// <summary>由 Welford 状态得到样本方差。</summary>
        /// <param name="m2">平方差累加。</param>
        /// <param name="count">样本数。</param>
        /// <returns>样本方差；样本不足两个返回 0。</returns>
        [[nodiscard]] static double WelfordVariance(double m2, SizeType count) noexcept
        {
            return count < 2 ? 0.0 : m2 / static_cast<double>(count - 1);
        }

        /// <summary>最近秩分位数近似（要求输入已排序，不做插值）。</summary>
        /// <param name="data">已排序数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="quantile">分位比例，0 到 1。</param>
        /// <returns>近似分位数；空数组返回 0。</returns>
        [[nodiscard]] static double ApproxQuantile(const double* data, SizeType length, double quantile) noexcept
        {
            if (data == nullptr || length == 0) { return 0.0; }
            if (quantile <= 0.0) { return data[0]; }
            if (quantile >= 1.0) { return data[length - 1]; }
            const double rank = quantile * static_cast<double>(length - 1);
            const SizeType index = static_cast<SizeType>(rank + 0.5);
            return data[index < length ? index : length - 1];
        }

        /// <summary>单遍指数移动平均更新（alpha 在 0 到 1 之间）。</summary>
        /// <param name="ema">当前 EMA（原地更新）。</param>
        /// <param name="sample">新样本。</param>
        /// <param name="alpha">平滑系数。</param>
        /// <returns>更新后的 EMA。</returns>
        static double StreamingEma(double& ema, double sample, double alpha) noexcept
        {
            ema += (sample - ema) * alpha; return ema;
        }

        /// <summary>单遍扫描同时给出最小值和最大值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="low">输出最小值。</param>
        /// <param name="high">输出最大值。</param>
        /// <returns>无返回值；空数组输出 0。</returns>
        static void MinMaxScan(const double* data, SizeType length, double& low, double& high) noexcept
        {
            if (data == nullptr || length == 0) { low = 0.0; high = 0.0; return; }
            double lo = data[0], hi = data[0];
            for (SizeType i = 1; i < length; ++i)
            {
                if (data[i] < lo) { lo = data[i]; }
                if (data[i] > hi) { hi = data[i]; }
            }
            low = lo; high = hi;
        }

    };
}
#endif  // ASL_TEXT_HEXKERNELS_H
