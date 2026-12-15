#pragma once

// ============================================================================
//  Extension/Humanize.h
//  人类可读格式化：字节、时长、数量级、百分比、相对时间、序数、复数
//
//  语义
//  --------------------------------------------------------------------------
//    * 全部返回展示用文本；数值四舍五入到指定小数位并裁掉末尾 0；
//    * Bytes 用 1024 进制（KiB/MiB…），DecimalBytes 用 1000 进制（KB/MB…）；
//    * Duration 对 <1 秒用 ms/us，对更长区间给出「2h 3m」「1d 4h」这种两段式；
//    * Relative 以「秒」为单位的差值计算：过去 "3 minutes ago"、未来 "in 2 hours"；
//    * Pluralize 只做最简单的 +s（不规则复数请直接传 plural）。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace ASL::Utility
{
    /// <summary>人类可读格式化静态门面。</summary>
    class Humanize final
    {
    private:
        /// <summary>std::string 转 String。</summary>
        /// <param name="text">输入。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String ToXclString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>定点格式化。</summary>
        /// <param name="value">数值。</param>
        /// <param name="decimals">小数位。</param>
        /// <returns>文本。</returns>
        [[nodiscard]] static std::string Format(Float64 value, Int32 decimals)
        {
            if (decimals < 0) { decimals = 0; }
            if (decimals > 9) { decimals = 9; }
            char buffer[64];
            std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
            std::string text(buffer);
            if (text.find('.') != std::string::npos)
            {
                while (!text.empty() && text.back() == '0') { text.pop_back(); }
                if (!text.empty() && text.back() == '.') { text.pop_back(); }
            }
            return text.empty() ? std::string("0") : text;
        }

    public:
        /// <summary>二进制字节数（1024 进制）。</summary>
        /// <param name="bytes">字节数。</param>
        /// <param name="decimals">小数位。</param>
        /// <returns>如 "1.5 KiB"。</returns>
        [[nodiscard]] static String Bytes(UInt64 bytes, Int32 decimals = 1)
        {
            static constexpr const char* units[] = {"B", "KiB", "MiB", "GiB", "TiB", "PiB"};
            if (bytes < 1024)
            {
                return ToXclString(std::to_string(bytes) + " B");
            }
            Float64 value = static_cast<Float64>(bytes);
            SizeType unit = 0;
            while (value >= 1024.0 && unit + 1 < 6)
            {
                value /= 1024.0;
                ++unit;
            }
            return ToXclString(Format(value, decimals) + " " + units[unit]);
        }

        /// <summary>十进制字节数（1000 进制）。</summary>
        /// <param name="bytes">字节数。</param>
        /// <param name="decimals">小数位。</param>
        /// <returns>如 "1.5 MB"。</returns>
        [[nodiscard]] static String DecimalBytes(UInt64 bytes, Int32 decimals = 1)
        {
            static constexpr const char* units[] = {"B", "KB", "MB", "GB", "TB", "PB"};
            if (bytes < 1000)
            {
                return ToXclString(std::to_string(bytes) + " B");
            }
            Float64 value = static_cast<Float64>(bytes);
            SizeType unit = 0;
            while (value >= 1000.0 && unit + 1 < 6)
            {
                value /= 1000.0;
                ++unit;
            }
            return ToXclString(Format(value, decimals) + " " + units[unit]);
        }

        /// <summary>时长。</summary>
        /// <param name="seconds">秒数，可为负。</param>
        /// <returns>如 "1.25 s"、"2m 3s"、"1h 20m"、"3d 4h"。</returns>
        [[nodiscard]] static String Duration(Float64 seconds)
        {
            if (seconds < 0.0)
            {
                String result("-");
                result.Append(Duration(-seconds));
                return result;
            }
            if (seconds < 0.001)
            {
                return ToXclString(Format(seconds * 1e6, 0) + " us");
            }
            if (seconds < 1.0)
            {
                return ToXclString(Format(seconds * 1000.0, 0) + " ms");
            }
            if (seconds < 60.0)
            {
                return ToXclString(Format(seconds, 2) + " s");
            }
            const UInt64 total = static_cast<UInt64>(std::floor(seconds));
            if (total < 3600)
            {
                return ToXclString(std::to_string(total / 60) + "m " +
                                   std::to_string(total % 60) + "s");
            }
            if (total < 86400)
            {
                return ToXclString(std::to_string(total / 3600) + "h " +
                                   std::to_string((total % 3600) / 60) + "m");
            }
            return ToXclString(std::to_string(total / 86400) + "d " +
                               std::to_string((total % 86400) / 3600) + "h");
        }

        /// <summary>数量级（K/M/B/T）。</summary>
        /// <param name="value">数值。</param>
        /// <param name="decimals">小数位。</param>
        /// <returns>如 "1.2K"、"3.4M"。</returns>
        [[nodiscard]] static String Number(Float64 value, Int32 decimals = 1)
        {
            static constexpr const char* suffixes[] = {"", "K", "M", "B", "T"};
            const bool negative = value < 0.0;
            Float64 magnitude = std::fabs(value);
            SizeType suffix = 0;
            while (magnitude >= 1000.0 && suffix + 1 < 5)
            {
                magnitude /= 1000.0;
                ++suffix;
            }
            return ToXclString((negative ? "-" : "") + Format(magnitude, decimals) +
                               suffixes[suffix]);
        }

        /// <summary>百分比。</summary>
        /// <param name="ratio">比例（1.0 表示 100%）。</param>
        /// <param name="decimals">小数位。</param>
        /// <returns>如 "12.5%"。</returns>
        [[nodiscard]] static String Percent(Float64 ratio, Int32 decimals = 1)
        {
            return ToXclString(Format(ratio * 100.0, decimals) + "%");
        }

        /// <summary>相对时间描述。</summary>
        /// <param name="deltaSeconds">与当前时刻的差（正数表示未来）。</param>
        /// <returns>如 "3 minutes ago"、"in 2 hours"、"just now"。</returns>
        [[nodiscard]] static String Relative(Float64 deltaSeconds)
        {
            const Float64 magnitude = std::fabs(deltaSeconds);
            if (magnitude < 5.0) { return String("just now"); }
            const bool future = deltaSeconds > 0.0;
            const char* unit = "seconds";
            UInt64 count = static_cast<UInt64>(std::floor(magnitude));
            if (magnitude < 60.0) { unit = "seconds"; }
            else if (magnitude < 3600.0)
            {
                unit = "minutes";
                count = static_cast<UInt64>(std::floor(magnitude / 60.0));
            }
            else if (magnitude < 86400.0)
            {
                unit = "hours";
                count = static_cast<UInt64>(std::floor(magnitude / 3600.0));
            }
            else if (magnitude < 2592000.0)
            {
                unit = "days";
                count = static_cast<UInt64>(std::floor(magnitude / 86400.0));
            }
            else if (magnitude < 31536000.0)
            {
                unit = "months";
                count = static_cast<UInt64>(std::floor(magnitude / 2592000.0));
            }
            else
            {
                unit = "years";
                count = static_cast<UInt64>(std::floor(magnitude / 31536000.0));
            }
            std::string text = std::to_string(count) + " " + unit;
            if (count == 1)
            {
                text.pop_back();                // 去掉复数 s
            }
            if (future) { text = "in " + text; }
            else { text += " ago"; }
            return ToXclString(text);
        }

        /// <summary>英文序数。</summary>
        /// <param name="value">整数。</param>
        /// <returns>如 "1st"、"2nd"、"11th"。</returns>
        [[nodiscard]] static String Ordinal(Int64 value)
        {
            const Int64 magnitude = value < 0 ? -value : value;
            const Int64 lastTwo = magnitude % 100;
            const Int64 lastOne = magnitude % 10;
            const char* suffix = "th";
            if (lastTwo < 11 || lastTwo > 13)
            {
                if (lastOne == 1) { suffix = "st"; }
                else if (lastOne == 2) { suffix = "nd"; }
                else if (lastOne == 3) { suffix = "rd"; }
            }
            return ToXclString(std::to_string(value) + suffix);
        }

        /// <summary>按数量选择单复数。</summary>
        /// <param name="count">数量。</param>
        /// <param name="singular">单数形式。</param>
        /// <param name="plural">复数形式；为空时自动加 s。</param>
        /// <returns>合适的形式。</returns>
        [[nodiscard]] static String Pluralize(SizeType count, const String& singular,
                                              const String& plural = String())
        {
            if (count == 1) { return singular; }
            if (!plural.IsEmpty()) { return plural; }
            String result = singular;
            result.Append(String("s"));
            return result;
        }
    };
}
