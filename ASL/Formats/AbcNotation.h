// ASL/Formats/AbcNotation.h
// ABC 记谱法文件头
#ifndef ASL_FORMATS_ABCNOTATION_H
#define ASL_FORMATS_ABCNOTATION_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ABC 谱头部字段。</summary>
    struct AbcNotationDocument
    {
        /// <summary>X: 参考号。</summary>
        String Reference;
        /// <summary>T: 标题。</summary>
        String Title;
        /// <summary>M: 拍号（如 4/4）。</summary>
        String Meter;
        /// <summary>L: 默认音符时值（如 1/8）。</summary>
        String DefaultNoteLength;
        /// <summary>K: 调号，标志头部结束。</summary>
        String Key;
        /// <summary>识别到的头部字段行数。</summary>
        SizeType HeaderCount = 0;
    };

    /// <summary>ABC 记谱法解析器。</summary>
    /// <remarks>
    /// ABC 是纯文本记谱：头部是若干 "字母:值" 行，X 为编号、T 为标题、
    /// M 为拍号、L 为默认时值、K 为调号（必须存在且是最后一条头部字段），
    /// 之后才是音符正文。以 % 开头的行为注释。本类只取头部字段，不解析音符。
    /// </remarks>
    class AbcNotation final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AbcNotation() = delete;
        /// <summary>解析 ABC 头部字段。</summary>
        /// <param name="text">文件全文。</param>
        /// <param name="document">输出摘要。</param>
        /// <returns>识别到的头部字段行数。</returns>
        static SizeType Parse(StringView text, AbcNotationDocument& document)
        {
            AbcNotationDocument result;
            const Collections::List<StringView> lines = text.Split('\n');
            bool inBody = false;
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty() || line.Data()[0] == '%') { continue; }
                if (inBody || line.Length() < 2 || line.Data()[1] != ':') { continue; }
                const char field = line.Data()[0];
                const StringView value = line.SubView(2).Trim();
                if (field == 'X') { result.Reference = String(value); }
                else if (field == 'T') { result.Title = String(value); }
                else if (field == 'M') { result.Meter = String(value); }
                else if (field == 'L') { result.DefaultNoteLength = String(value); }
                else if (field == 'K') { result.Key = String(value); inBody = true; }
                else { continue; }
                ++result.HeaderCount;
            }
            document = std::move(result);
            return document.HeaderCount;
        }
        /// <summary>粗略判断是否为 ABC 谱。</summary>
        /// <param name="text">文件全文。</param>
        /// <returns>含 K: 字段返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            return text.Contains(StringView("K:"));
        }
        /// <summary>判断是否取到了调号。</summary>
        /// <param name="document">摘要。</param>
        /// <returns>K: 字段非空返回 true。</returns>
        [[nodiscard]] static bool HasKeyField(const AbcNotationDocument& document) noexcept
        {
            return !document.Key.IsEmpty();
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
#endif  // ASL_FORMATS_ABCNOTATION_H
