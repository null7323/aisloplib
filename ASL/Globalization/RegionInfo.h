#pragma once

// ============================================================================
//  ASL/Globalization/RegionInfo.h
//  RegionInfo —— 对应 System.Globalization.RegionInfo
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 本库不链接 ICU / NLS，因此内置一张常用地区的静态表（约 20 条），
//     其余 ISO 3166 两位代码可以用 RegionInfo::Create 建出来，但货币符号等
//     元数据为空 —— 明确"不知道"好过给出错的值。
//  2. 字段名与 .NET 一一对应：TwoLetterISORegionName / ISOCurrencySymbol /
//     CurrencySymbol / IsMetric …
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Runtime/Exceptions.h"

namespace ASL::Globalization
{
    /// <summary>类型 <c>RegionInfo</c>：职责与用法见下列公开成员。</summary>
    class RegionInfo
    {
    private:
        /// <summary>保存 <c>twoLetter</c> 的状态；类型与取值范围见声明。</summary>
        const char* twoLetter;
        /// <summary>保存 <c>threeLetter</c> 的状态；类型与取值范围见声明。</summary>
        const char* threeLetter;
        /// <summary>保存 <c>englishName</c> 的状态；类型与取值范围见声明。</summary>
        const char* englishName;
        /// <summary>保存 <c>nativeName</c> 的状态；类型与取值范围见声明。</summary>
        const char* nativeName;
        /// <summary>保存 <c>currencySymbol</c> 的状态；类型与取值范围见声明。</summary>
        const char* currencySymbol;
        const char* currencyCode;      // ISO 4217
        /// <summary>保存 <c>metric</c> 的状态；类型与取值范围见声明。</summary>
        bool metric;
        static constexpr const char* CurrentRegionName = "001";   // 不变文化的"世界"

        /// <summary>类型 <c>Entry</c>：职责与用法见下列公开成员。</summary>
        struct Entry
        {
            /// <summary>保存 <c>TwoLetter</c> 的状态；类型与取值范围见声明。</summary>
            const char* TwoLetter;
            /// <summary>保存 <c>ThreeLetter</c> 的状态；类型与取值范围见声明。</summary>
            const char* ThreeLetter;
            /// <summary>保存 <c>EnglishName</c> 的状态；类型与取值范围见声明。</summary>
            const char* EnglishName;
            /// <summary>保存 <c>NativeName</c> 的状态；类型与取值范围见声明。</summary>
            const char* NativeName;
            /// <summary>保存 <c>CurrencySymbol</c> 的状态；类型与取值范围见声明。</summary>
            const char* CurrencySymbol;
            /// <summary>保存 <c>CurrencyCode</c> 的状态；类型与取值范围见声明。</summary>
            const char* CurrencyCode;
            /// <summary>保存 <c>Metric</c> 的状态；类型与取值范围见声明。</summary>
            bool Metric;
        };

        /// <summary>提供 <c>Lookup</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="code">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static const Entry* Lookup(const char* code) noexcept
        {
            static constexpr Entry table[] = {
                { "CN", "CHN", "China", "中国", "¥", "CNY", true },
                { "HK", "HKG", "Hong Kong SAR", "中国香港", "HK$", "HKD", true },
                { "MO", "MAC", "Macao SAR", "中国澳门", "MOP$", "MOP", true },
                { "TW", "TWN", "Taiwan", "中国台湾", "NT$", "TWD", true },
                { "US", "USA", "United States", "United States", "$", "USD", false },
                { "GB", "GBR", "United Kingdom", "United Kingdom", "£", "GBP", true },
                { "JP", "JPN", "Japan", "日本", "¥", "JPY", true },
                { "KR", "KOR", "Korea", "대한민국", "₩", "KRW", true },
                { "SG", "SGP", "Singapore", "Singapore", "S$", "SGD", true },
                { "IN", "IND", "India", "India", "₹", "INR", true },
                { "DE", "DEU", "Germany", "Deutschland", "€", "EUR", true },
                { "FR", "FRA", "France", "France", "€", "EUR", true },
                { "IT", "ITA", "Italy", "Italia", "€", "EUR", true },
                { "ES", "ESP", "Spain", "España", "€", "EUR", true },
                { "RU", "RUS", "Russia", "Россия", "₽", "RUB", true },
                { "BR", "BRA", "Brazil", "Brasil", "R$", "BRL", true },
                { "CA", "CAN", "Canada", "Canada", "$", "CAD", true },
                { "AU", "AUS", "Australia", "Australia", "$", "AUD", true },
                { "CH", "CHE", "Switzerland", "Schweiz", "CHF", "CHF", true },
                { "NL", "NLD", "Netherlands", "Nederland", "€", "EUR", true },
            };

            for (const Entry& entry : table)
            {
                if (std::strcmp(entry.TwoLetter, code) == 0)
                {
                    return &entry;
                }
            }
            return nullptr;
        }

        /// <summary>提供 <c>RegionInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="entry">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RegionInfo(const Entry& entry) noexcept
            : twoLetter(entry.TwoLetter)
            , threeLetter(entry.ThreeLetter)
            , englishName(entry.EnglishName)
            , nativeName(entry.NativeName)
            , currencySymbol(entry.CurrencySymbol)
            , currencyCode(entry.CurrencyCode)
            , metric(entry.Metric)
        {}

    public:
        /// <summary>不变文化对应的"世界"地区（对应 RegionInfo.CurrentRegion 的退化形式）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RegionInfo() noexcept
            : twoLetter(CurrentRegionName)
            , threeLetter("")
            , englishName("Invariant Country")
            , nativeName("Invariant Country")
            , currencySymbol("¤")
            , currencyCode("XXX")
            , metric(true)
        {}

        /// <summary>按两位 ISO 代码构造；未知代码抛 ArgumentException（与 .NET 一致）</summary>
        /// <param name="twoLetterCode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static RegionInfo Create(const String& twoLetterCode)
        {
            String upper = twoLetterCode.ToUpper();
            const Entry* entry = Lookup(upper.CStr());
            if (entry == nullptr)
            {
                Runtime::ThrowHelpers::ThrowArgument("The region name is not supported.", "name");
            }
            return RegionInfo(*entry);
        }

        /// <summary>尝试完成 <c>TryCreate</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="twoLetterCode">其类型与用途由方法签名决定。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static bool TryCreate(const String& twoLetterCode, RegionInfo& result)
        {
            String upper = twoLetterCode.ToUpper();
            const Entry* entry = Lookup(upper.CStr());
            if (entry == nullptr)
            {
                return false;
            }
            result = RegionInfo(*entry);
            return true;
        }

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Name() const { return String(twoLetter); }
        /// <summary>提供 <c>TwoLetterISORegionName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String TwoLetterISORegionName() const { return String(twoLetter); }
        /// <summary>提供 <c>ThreeLetterISORegionName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ThreeLetterISORegionName() const { return String(threeLetter); }
        /// <summary>提供 <c>EnglishName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String EnglishName() const { return String(englishName); }
        /// <summary>提供 <c>NativeName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String NativeName() const { return String(nativeName); }
        /// <summary>提供 <c>CurrencySymbol</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String CurrencySymbol() const { return String(currencySymbol); }
        /// <summary>提供 <c>ISOCurrencySymbol</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ISOCurrencySymbol() const { return String(currencyCode); }

        /// <summary>是否使用公制</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsMetric() const noexcept { return metric; }

        /// <summary>不变地区</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsInvariantRegion() const noexcept
        {
            return std::strcmp(twoLetter, CurrentRegionName) == 0;
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const RegionInfo& other) const noexcept
        {
            return std::strcmp(twoLetter, other.twoLetter) == 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const RegionInfo& other) const noexcept { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const RegionInfo& other) const noexcept { return !Equals(other); }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const { return EnglishName(); }
    };
}  // namespace ASL::Globalization
