#pragma once

// ============================================================================
//  Extension/UnitConverter.h
//  单位换算、量纲检查与数量文本解析
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    Humanize.h 只做「字节 / 时长」的单向格式化，Money.h 处理货币；
//    库里没有通用的「带单位数值」换算。手写换算最容易错在四处：
//      * 把不同量纲直接相乘（m 转 s 却给出一个看似合理的数）；
//      * 摄氏 / 华氏是**仿射变换**而不是比例，不能用单一因子；
//      * SI 前缀与单位名冲突（m 既是 milli 又是米，M 是 mega；
//        min 是分钟而不是 milli-inch）；
//      * KB / KiB 的十进制与二进制差了 2.4%，混用会静默算错。
//
//  规则
//  --------------------------------------------------------------------------
//    * 每个单位统一表示为 base = (value + Offset) * Factor，
//      反变换 value = base / Factor - Offset；只有温度有非零 Offset；
//    * 名称**大小写敏感**（m 与 M、C 与 c 含义不同）；精确匹配优先于前缀拆分，
//      因此 min 稳定解析为分钟，mm 才是毫米；
//    * 十进制前缀 n/u/m/c/d/k/M/G/T 与二进制前缀 Ki/Mi/Gi/Ti 只对
//      AllowPrefix=true 的单位生效；DataSize 的 KB/MB 与 KiB/MiB 显式定义；
//    * 跨量纲换算一律返回 false，非有限输入 / 结果也返回 false。
//
//  命名空间按功能命名为 ASL::Utility，不带 Extension 层。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

namespace ASL::Utility
{
    /// <summary>量纲（同量纲之间才允许换算）。</summary>
    enum class UnitDimension : UInt8
    {
        /// <summary>未知 / 单位不存在。</summary>
        Unknown,
        /// <summary>长度，基准 m。</summary>
        Length,
        /// <summary>质量，基准 kg。</summary>
        Mass,
        /// <summary>时间，基准 s。</summary>
        Time,
        /// <summary>温度，基准 K。</summary>
        Temperature,
        /// <summary>数据量，基准 B。</summary>
        DataSize,
        /// <summary>速度，基准 m/s。</summary>
        Speed,
        /// <summary>角度，基准 rad。</summary>
        Angle,
        /// <summary>频率，基准 Hz。</summary>
        Frequency
    };

    /// <summary>单位换算与量纲查询。</summary>
    class UnitConverter final
    {
    private:
        /// <summary>单位定义；Names 用竖线分隔，第一项是规范名。</summary>
        struct UnitDefinition
        {
            /// <summary>规范名与别名。</summary>
            const char* Names;
            /// <summary>量纲。</summary>
            UnitDimension Dimension;
            /// <summary>到基准单位的比例因子。</summary>
            Float64 Factor;
            /// <summary>仿射偏移（仅温度非零）。</summary>
            Float64 Offset;
            /// <summary>是否允许拼接 SI / 二进制前缀。</summary>
            bool AllowPrefix;
        };

        /// <summary>前缀定义。</summary>
        struct PrefixDefinition
        {
            /// <summary>前缀文本。</summary>
            const char* Text;
            /// <summary>倍率。</summary>
            Float64 Factor;
        };

        /// <summary>内置单位表。</summary>
        /// <returns>静态表引用。</returns>
        static const std::vector<UnitDefinition>& Table()
        {
            static const std::vector<UnitDefinition> table = {
                {"m|meter|metre|meters", UnitDimension::Length, 1.0, 0.0, true},
                {"in|inch|inches", UnitDimension::Length, 0.0254, 0.0, true},
                {"ft|foot|feet", UnitDimension::Length, 0.3048, 0.0, true},
                {"yd|yard", UnitDimension::Length, 0.9144, 0.0, true},
                {"mi|mile", UnitDimension::Length, 1609.344, 0.0, true},
                {"nmi", UnitDimension::Length, 1852.0, 0.0, true},
                {"kg|kilogram", UnitDimension::Mass, 1.0, 0.0, true},
                {"g|gram", UnitDimension::Mass, 0.001, 0.0, true},
                {"t|tonne|ton", UnitDimension::Mass, 1000.0, 0.0, true},
                {"lb|pound", UnitDimension::Mass, 0.45359237, 0.0, true},
                {"oz|ounce", UnitDimension::Mass, 0.028349523125, 0.0, true},
                {"s|sec|second|seconds", UnitDimension::Time, 1.0, 0.0, true},
                {"min|minute|minutes", UnitDimension::Time, 60.0, 0.0, false},
                {"h|hr|hour|hours", UnitDimension::Time, 3600.0, 0.0, false},
                {"d|day|days", UnitDimension::Time, 86400.0, 0.0, false},
                {"wk|week|weeks", UnitDimension::Time, 604800.0, 0.0, false},
                {"K|kelvin", UnitDimension::Temperature, 1.0, 0.0, false},
                {"C|celsius|degC", UnitDimension::Temperature, 1.0, 273.15, false},
                {"F|fahrenheit|degF", UnitDimension::Temperature, 5.0 / 9.0, 459.67, false},
                {"B|byte|bytes", UnitDimension::DataSize, 1.0, 0.0, false},
                {"bit|bits", UnitDimension::DataSize, 0.125, 0.0, false},
                {"KB", UnitDimension::DataSize, 1e3, 0.0, false},
                {"MB", UnitDimension::DataSize, 1e6, 0.0, false},
                {"GB", UnitDimension::DataSize, 1e9, 0.0, false},
                {"TB", UnitDimension::DataSize, 1e12, 0.0, false},
                {"KiB", UnitDimension::DataSize, 1024.0, 0.0, false},
                {"MiB", UnitDimension::DataSize, 1048576.0, 0.0, false},
                {"GiB", UnitDimension::DataSize, 1073741824.0, 0.0, false},
                {"TiB", UnitDimension::DataSize, 1099511627776.0, 0.0, false},
                {"mps|m/s", UnitDimension::Speed, 1.0, 0.0, false},
                {"kph|km/h", UnitDimension::Speed, 1000.0 / 3600.0, 0.0, false},
                {"mph", UnitDimension::Speed, 0.44704, 0.0, false},
                {"kn|knot|knots", UnitDimension::Speed, 1852.0 / 3600.0, 0.0, false},
                {"rad|radian|radians", UnitDimension::Angle, 1.0, 0.0, true},
                {"deg|degree|degrees", UnitDimension::Angle,
                 3.14159265358979323846 / 180.0, 0.0, false},
                {"grad", UnitDimension::Angle, 3.14159265358979323846 / 200.0, 0.0, false},
                {"turn|rev|revolution", UnitDimension::Angle,
                 2.0 * 3.14159265358979323846, 0.0, false},
                {"Hz|hertz", UnitDimension::Frequency, 1.0, 0.0, true}
            };
            return table;
        }

        /// <summary>内置前缀表（长前缀在前，保证 Ki 先于单字符尝试）。</summary>
        /// <returns>静态表引用。</returns>
        static const std::vector<PrefixDefinition>& Prefixes()
        {
            static const std::vector<PrefixDefinition> prefixes = {
                {"Ki", 1024.0}, {"Mi", 1048576.0}, {"Gi", 1073741824.0},
                {"Ti", 1099511627776.0},
                {"n", 1e-9}, {"u", 1e-6}, {"m", 1e-3}, {"c", 1e-2},
                {"d", 1e-1}, {"k", 1e3}, {"M", 1e6}, {"G", 1e9}, {"T", 1e12}};
            return prefixes;
        }

        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>取单位定义的第一项（规范名）。</summary>
        /// <param name="names">竖线分隔的名称串。</param>
        /// <returns>规范名。</returns>
        [[nodiscard]] static std::string Canonical(const char* names)
        {
            const std::string all(names);
            const std::string::size_type bar = all.find('|');
            return bar == std::string::npos ? all : all.substr(0, bar);
        }

        /// <summary>名称是否与定义里的任一别名精确相等。</summary>
        /// <param name="name">待查名称。</param>
        /// <param name="names">竖线分隔的名称串。</param>
        /// <returns>命中时 true。</returns>
        [[nodiscard]] static bool Matches(const std::string& name, const char* names)
        {
            const std::string all(names);
            std::string::size_type begin = 0;
            while (begin <= all.size())
            {
                const std::string::size_type bar = all.find('|', begin);
                const std::string::size_type end =
                    bar == std::string::npos ? all.size() : bar;
                if (all.compare(begin, end - begin, name) == 0) { return true; }
                if (bar == std::string::npos) { break; }
                begin = bar + 1;
            }
            return false;
        }

        /// <summary>精确查找单位定义。</summary>
        /// <param name="name">单位名。</param>
        /// <returns>定义指针；不存在时为空。</returns>
        [[nodiscard]] static const UnitDefinition* Exact(const std::string& name)
        {
            if (name.empty()) { return nullptr; }
            for (const UnitDefinition& definition : Table())
            {
                if (Matches(name, definition.Names)) { return &definition; }
            }
            return nullptr;
        }

        /// <summary>解析单位为「到基准的比例因子 / 偏移 / 量纲 / 规范名」。</summary>
        /// <param name="name">单位名。</param>
        /// <param name="factor">比例因子。</param>
        /// <param name="offset">仿射偏移。</param>
        /// <param name="dimension">量纲。</param>
        /// <param name="canonical">规范名。</param>
        /// <returns>识别成功时 true。</returns>
        [[nodiscard]] static bool Lookup(const std::string& name, Float64& factor,
                                        Float64& offset, UnitDimension& dimension,
                                        std::string& canonical)
        {
            const UnitDefinition* definition = Exact(name);
            if (definition != nullptr)
            {
                factor = definition->Factor;
                offset = definition->Offset;
                dimension = definition->Dimension;
                canonical = Canonical(definition->Names);
                return true;
            }
            for (const PrefixDefinition& prefix : Prefixes())
            {
                const std::string text(prefix.Text);
                if (name.size() <= text.size() ||
                    name.compare(0, text.size(), text) != 0) { continue; }
                const std::string rest = name.substr(text.size());
                const UnitDefinition* base = Exact(rest);
                if (base == nullptr || !base->AllowPrefix) { continue; }
                factor = prefix.Factor * base->Factor;
                offset = 0.0;
                dimension = base->Dimension;
                canonical = text + Canonical(base->Names);
                return true;
            }
            return false;
        }

    public:
        /// <summary>构造（无状态，保留默认构造以统一风格）。</summary>
        UnitConverter() = default;

        /// <summary>换算带单位的数值。</summary>
        /// <param name="value">源数值。</param>
        /// <param name="from">源单位名。</param>
        /// <param name="to">目标单位名。</param>
        /// <param name="result">成功时写入结果。</param>
        /// <returns>单位已知、量纲相同且结果有限时 true。</returns>
        [[nodiscard]] static bool TryConvert(Float64 value, const String& from,
                                             const String& to, Float64& result)
        {
            Float64 fromFactor = 0.0;
            Float64 fromOffset = 0.0;
            Float64 toFactor = 0.0;
            Float64 toOffset = 0.0;
            UnitDimension fromDimension = UnitDimension::Unknown;
            UnitDimension toDimension = UnitDimension::Unknown;
            std::string ignored;
            if (!std::isfinite(value) ||
                !Lookup(ToStd(from), fromFactor, fromOffset, fromDimension, ignored) ||
                !Lookup(ToStd(to), toFactor, toOffset, toDimension, ignored))
            {
                return false;
            }
            if (fromDimension != toDimension || toFactor == 0.0) { return false; }
            const Float64 base = (value + fromOffset) * fromFactor;
            const Float64 converted = base / toFactor - toOffset;
            if (!std::isfinite(converted)) { return false; }
            result = converted;
            return true;
        }

        /// <summary>两个单位是否同量纲且都已知。</summary>
        /// <param name="left">单位名。</param>
        /// <param name="right">单位名。</param>
        /// <returns>可互换算时 true。</returns>
        [[nodiscard]] static bool AreCompatible(const String& left, const String& right)
        {
            Float64 factor = 0.0;
            Float64 offset = 0.0;
            UnitDimension leftDimension = UnitDimension::Unknown;
            UnitDimension rightDimension = UnitDimension::Unknown;
            std::string ignored;
            if (!Lookup(ToStd(left), factor, offset, leftDimension, ignored) ||
                !Lookup(ToStd(right), factor, offset, rightDimension, ignored))
            {
                return false;
            }
            return leftDimension == rightDimension;
        }

        /// <summary>查询单位所属量纲。</summary>
        /// <param name="unit">单位名。</param>
        /// <returns>量纲；未知单位返回 Unknown。</returns>
        [[nodiscard]] static UnitDimension DimensionOf(const String& unit)
        {
            Float64 factor = 0.0;
            Float64 offset = 0.0;
            UnitDimension dimension = UnitDimension::Unknown;
            std::string ignored;
            if (!Lookup(ToStd(unit), factor, offset, dimension, ignored))
            {
                return UnitDimension::Unknown;
            }
            return dimension;
        }

        /// <summary>单位是否可识别（含前缀组合）。</summary>
        /// <param name="unit">单位名。</param>
        /// <returns>可识别时 true。</returns>
        [[nodiscard]] static bool IsKnownUnit(const String& unit)
        {
            return DimensionOf(unit) != UnitDimension::Unknown;
        }

        /// <summary>取单位的规范名（前缀组合会重建为前缀 + 基准规范名）。</summary>
        /// <param name="unit">单位名。</param>
        /// <param name="canonical">成功时写入规范名。</param>
        /// <returns>可识别时 true。</returns>
        [[nodiscard]] static bool TryNormalize(const String& unit, String& canonical)
        {
            Float64 factor = 0.0;
            Float64 offset = 0.0;
            UnitDimension dimension = UnitDimension::Unknown;
            std::string name;
            if (!Lookup(ToStd(unit), factor, offset, dimension, name)) { return false; }
            canonical = MakeString(name);
            return true;
        }

        /// <summary>解析「数值 + 单位」文本，如 "12.5 km"。</summary>
        /// <param name="text">数量文本。</param>
        /// <param name="value">成功时写入数值。</param>
        /// <param name="unit">成功时写入单位名原文（已去首尾空白）。</param>
        /// <returns>数值有限、单位可识别时 true。</returns>
        [[nodiscard]] static bool TryParseQuantity(const String& text, Float64& value,
                                                   String& unit)
        {
            const std::string source = ToStd(text);
            std::string::size_type index = 0;
            while (index < source.size() &&
                   (source[index] == ' ' || source[index] == '\t')) { ++index; }
            char* end = nullptr;
            const double parsed = std::strtod(source.c_str() + index, &end);
            if (end == source.c_str() + index || !std::isfinite(parsed)) { return false; }
            index = static_cast<std::string::size_type>(end - source.c_str());
            while (index < source.size() &&
                   (source[index] == ' ' || source[index] == '\t')) { ++index; }
            std::string::size_type last = source.size();
            while (last > index && (source[last - 1] == ' ' || source[last - 1] == '\t'))
            {
                --last;
            }
            const std::string unitName = source.substr(index, last - index);
            Float64 factor = 0.0;
            Float64 offset = 0.0;
            UnitDimension dimension = UnitDimension::Unknown;
            std::string ignored;
            if (!Lookup(unitName, factor, offset, dimension, ignored)) { return false; }
            value = static_cast<Float64>(parsed);
            unit = MakeString(unitName);
            return true;
        }

        /// <summary>列出某量纲下显式定义的单位规范名（按字典序）。</summary>
        /// <param name="dimension">量纲。</param>
        /// <returns>规范名列表。</returns>
        [[nodiscard]] static Collections::List<String> UnitsOf(UnitDimension dimension)
        {
            std::vector<std::string> names;
            for (const UnitDefinition& definition : Table())
            {
                if (definition.Dimension == dimension)
                {
                    names.push_back(Canonical(definition.Names));
                }
            }
            std::sort(names.begin(), names.end());
            names.erase(std::unique(names.begin(), names.end()), names.end());
            Collections::List<String> result;
            for (const std::string& name : names) { result.Add(MakeString(name)); }
            return result;
        }

        /// <summary>量纲的基准单位规范名。</summary>
        /// <param name="dimension">量纲。</param>
        /// <returns>基准单位名；Unknown 返回空串。</returns>
        [[nodiscard]] static String BaseUnit(UnitDimension dimension)
        {
            switch (dimension)
            {
                case UnitDimension::Length: return String("m");
                case UnitDimension::Mass: return String("kg");
                case UnitDimension::Time: return String("s");
                case UnitDimension::Temperature: return String("K");
                case UnitDimension::DataSize: return String("B");
                case UnitDimension::Speed: return String("mps");
                case UnitDimension::Angle: return String("rad");
                case UnitDimension::Frequency: return String("Hz");
                default: return String();
            }
        }

        /// <summary>量纲的可读名称。</summary>
        /// <param name="dimension">量纲。</param>
        /// <returns>名称。</returns>
        [[nodiscard]] static String DimensionName(UnitDimension dimension)
        {
            switch (dimension)
            {
                case UnitDimension::Length: return String("Length");
                case UnitDimension::Mass: return String("Mass");
                case UnitDimension::Time: return String("Time");
                case UnitDimension::Temperature: return String("Temperature");
                case UnitDimension::DataSize: return String("DataSize");
                case UnitDimension::Speed: return String("Speed");
                case UnitDimension::Angle: return String("Angle");
                case UnitDimension::Frequency: return String("Frequency");
                default: return String("Unknown");
            }
        }

        /// <summary>显式定义的单位数量（不含前缀组合）。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] static SizeType UnitCount()
        {
            return static_cast<SizeType>(Table().size());
        }
    };
}  // namespace ASL::Utility
