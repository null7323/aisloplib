// ASL/Formats/AiffHeader.h
// AIFF / AIFC 文件头与 COMM 块
#ifndef ASL_FORMATS_AIFFHEADER_H
#define ASL_FORMATS_AIFFHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>AIFF 头部字段。</summary>
    struct AiffHeaderInfo
    {
        /// <summary>FORM 块声明的文件字节数（大端）。</summary>
        UInt32 FormLength = 0;
        /// <summary>声道数。</summary>
        UInt32 Channels = 0;
        /// <summary>采样帧数。</summary>
        UInt32 FrameCount = 0;
        /// <summary>每样本位数。</summary>
        UInt32 SampleSize = 0;
        /// <summary>采样率（80 位扩展精度取整数部分）。</summary>
        UInt32 SampleRate = 0;
        /// <summary>是否为 AIFC（压缩）形式。</summary>
        bool IsCompressed = false;
    };

    /// <summary>AIFF 头部解析器。</summary>
    /// <remarks>
    /// 起始 12 字节为 'FORM'、大端 32 位长度、形式类型 'AIFF' 或 'AIFC'；紧接着的
    /// 首个块必须是 'COMM'，其负载依次为声道数(16)、帧数(32)、位深(16) 与 80 位
    /// 扩展精度采样率(10)，因此缓冲至少 38 字节。采样率只取整数部分。
    /// </remarks>
    class AiffHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AiffHeader() = delete;

        /// <summary>解析文件头与 COMM 块。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>FORM、形式类型与 COMM 均匹配返回 true。</returns>
        static bool Parse(const Byte* data, SizeType length, AiffHeaderInfo& info) noexcept
        {
            info = AiffHeaderInfo();
            if (!HasFormType(data, length) || length < 38) { return false; }
            if (data[12] != 'C' || data[13] != 'O' || data[14] != 'M' || data[15] != 'M') { return false; }
            info.FormLength = Read32Big(data + 4);
            info.Channels = Read16Big(data + 20);
            info.FrameCount = Read32Big(data + 22);
            info.SampleSize = Read16Big(data + 26);
            info.SampleRate = ReadExtendedRate(data + 28);
            info.IsCompressed = data[11] == 'C';
            return info.Channels != 0;
        }

        /// <summary>判断是否为 AIFF 家族文件。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <returns>FORM 头与 AIFF/AIFC 形式类型均匹配返回 true。</returns>
        [[nodiscard]] static bool HasFormType(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length < 12) { return false; }
            if (data[0] != 'F' || data[1] != 'O' || data[2] != 'R' || data[3] != 'M') { return false; }
            if (data[8] != 'A' || data[9] != 'I' || data[10] != 'F') { return false; }
            return data[11] == 'F' || data[11] == 'C';
        }

        /// <summary>判断是否为压缩形式。</summary>
        /// <param name="info">头部字段。</param>
        /// <returns>形式类型为 AIFC 返回 true。</returns>
        [[nodiscard]] static bool IsCompressed(const AiffHeaderInfo& info) noexcept
        {
            return info.IsCompressed;
        }

    private:
        /// <summary>读取大端 16 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 Read16Big(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 8) | data[1];
        }

        /// <summary>读取大端 32 位整数。</summary>
        /// <param name="data">字节指针。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] static UInt32 Read32Big(const Byte* data) noexcept
        {
            return (static_cast<UInt32>(data[0]) << 24) | (static_cast<UInt32>(data[1]) << 16)
                 | (static_cast<UInt32>(data[2]) << 8) | static_cast<UInt32>(data[3]);
        }

        /// <summary>读取 80 位扩展精度浮点的整数部分。</summary>
        /// <param name="data">10 字节字段指针。</param>
        /// <returns>整数部分；超出 32 位范围返回 0。</returns>
        [[nodiscard]] static UInt32 ReadExtendedRate(const Byte* data) noexcept
        {
            const Int32 exponent =
                static_cast<Int32>(((static_cast<UInt32>(data[0] & 0x7F) << 8) | data[1])) - 16383;
            UInt64 mantissa = 0;
            for (SizeType index = 0; index < 8; ++index)
            {
                mantissa = (mantissa << 8) | data[2 + index];
            }
            if (exponent < 0 || exponent > 63) { return 0; }
            const UInt64 integerPart = mantissa >> (63 - exponent);
            return integerPart > 0xFFFFFFFFull ? 0u : static_cast<UInt32>(integerPart);
        }

        public:
        /// <summary>以 2 为底的对数近似（位提取 + 3 项 atanh 级数，相对误差约 1e-6）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>log2(x)；x 非正返回 -1e300。</returns>
        [[nodiscard]] static double ApproxLog2(double x) noexcept
        {
            if (!(x > 0.0)) { return -1.0e300; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = x;
            const int exponent = static_cast<int>((value.asBits >> 52) & 0x7FFull) - 1023;
            value.asBits = (value.asBits & 0x000FFFFFFFFFFFFFull) | (1023ull << 52);
            const double mantissa = value.asDouble;
            const double s = (mantissa - 1.0) / (mantissa + 1.0);
            const double s2 = s * s;
            return static_cast<double>(exponent) + 2.8853900817779268 * s * (1.0 + s2 / 3.0 + s2 * s2 / 5.0);
        }

        /// <summary>2 的 x 次幂近似（就近指数归约 + 3 阶多项式，相对误差约 1e-5）。</summary>
        /// <param name="x">指数。</param>
        /// <returns>2^x；溢出返回极大值，下溢返回 0。</returns>
        [[nodiscard]] static double ApproxExp2(double x) noexcept
        {
            if (x > 1023.0) { return 1.0e308; }
            if (x < -1074.0) { return 0.0; }
            const double kd = x >= 0.0
                ? static_cast<double>(static_cast<long long>(x + 0.5))
                : static_cast<double>(static_cast<long long>(x - 0.5));
            const double r = x - kd;
            const double poly = 1.0 + r * (0.6931471805599453 +
                                          r * (0.2402265069591007 + r * 0.05550410866482158));
            const int k = static_cast<int>(kd);
            if (k > 1023) { return 1.0e308; }
            if (k < -1074) { return 0.0; }
            union { double asDouble; UInt64 asBits; } power;
            power.asBits = static_cast<UInt64>(k + 1023) << 52;
            return poly * power.asDouble;
        }

        /// <summary>魔数初值 + 一次牛顿迭代的倒数平方根近似（相对误差约 1e-3）。</summary>
        /// <param name="x">正实数。</param>
        /// <returns>1/sqrt(x)；x 非正返回 0。</returns>
        [[nodiscard]] static double ApproxInvSqrt(double x) noexcept
        {
            if (!(x > 0.0)) { return 0.0; }
            union { double asDouble; UInt64 asBits; } value;
            value.asDouble = x;
            value.asBits = 0x5FE6EB50C7B537A9ull - (value.asBits >> 1);
            const double guess = value.asDouble;
            return guess * (1.5 - 0.5 * x * guess * guess);
        }

        /// <summary>基于倒数平方根的平方根近似（相对误差约 2e-3）。</summary>
        /// <param name="x">非负数。</param>
        /// <returns>sqrt(x)；x 非正返回 0。</returns>
        [[nodiscard]] static double ApproxSqrt(double x) noexcept
        {
            return x > 0.0 ? x * ApproxInvSqrt(x) : 0.0;
        }

        /// <summary>无开方的二维欧氏范数近似（较大分量乘二次多项式，误差约 2%）。</summary>
        /// <param name="a">第一分量。</param>
        /// <param name="b">第二分量。</param>
        /// <returns>近似 sqrt(a*a + b*b)。</returns>
        [[nodiscard]] static double ApproxHypot(double a, double b) noexcept
        {
            double hi = a > b ? a : b;
            double lo = a > b ? b : a;
            if (hi < 0.0) { hi = -hi; }
            if (lo < 0.0) { lo = -lo; }
            if (hi == 0.0) { return 0.0; }
            const double t = lo / hi;
            return hi * (1.0 + 0.41421356 * t * t);
        }

    };
}
#endif  // ASL_FORMATS_AIFFHEADER_H
