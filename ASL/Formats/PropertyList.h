#pragma once

// ============================================================================
//  ASL/Formats/PropertyList.h
//  Apple Property List（XML 与二进制 bplist00 两种载体）
//
//  为什么单独做一套值类型
//  --------------------------------------------------------------------------
//  plist 有 JsonValue 表达不了的东西：<data>（原始字节）与 <date>（时刻）。
//  硬塞进 JSON 值会让"这是字符串还是数据"变得靠猜，所以这里定义 PlistValue，
//  类型是显式的九选一：Boolean / Integer / Real / String / Data / Date /
//  Array / Dictionary。
//
//  日期语义
//  --------------------------------------------------------------------------
//  * 对外统一用 **Unix 秒**（1970-01-01 UTC 起，Float64）表示时刻；
//  * XML 里写成 ISO8601 "YYYY-MM-DDTHH:MM:SSZ"（UTC，秒精度）；
//  * 二进制里存"2001-01-01 UTC 起的秒数"（Apple 纪元，Float64），
//    两者转换常数就是 978307200 秒——把这两个纪元搞混是移植 plist 时最常见的错。
//
//  二进制格式要点（bplist00）
//  --------------------------------------------------------------------------
//  文件 = "bplist00" + 对象表 + 偏移表 + 32 字节尾
//  尾字段依次为：6 字节保留、偏移表元素宽度、对象引用宽度、对象数、
//  顶层对象下标、偏移表起始位置。长度 ≥ 15 时用 0xF 标记 + 一个整数对象
//  表示真实长度；字符串分 ASCII（0x5n）与 UTF-16BE（0x6n）两种编码。
//
//  安全设计
//  --------------------------------------------------------------------------
//  1. 所有长度、偏移、对象下标都做范围检查，畸形输入返回 false 而不是 UB；
//  2. 递归解析带深度上限（MaxDepth），构造出的深层嵌套不会打爆栈；
//  3. 二进制解析对"对象表自引用"天然免疫——引用只能指向更早的对象下标。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Cryptography/Encoding.h"
#include "../String.h"

#include <charconv>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace ASL::Formats::PropertyList
{
    /// <summary>plist 值的类型标签。</summary>
    enum class PlistType : UInt8
    {
        /// <summary>布尔。</summary>
        Boolean = 0,
        /// <summary>整数（有符号 64 位）。</summary>
        Integer = 1,
        /// <summary>实数（IEEE 双精度）。</summary>
        Real = 2,
        /// <summary>字符串（UTF-8）。</summary>
        String = 3,
        /// <summary>原始字节。</summary>
        Data = 4,
        /// <summary>时刻（Unix 秒，Float64）。</summary>
        Date = 5,
        /// <summary>数组。</summary>
        Array = 6,
        /// <summary>字典（键为字符串）。</summary>
        Dictionary = 7,
    };

    // ========================================================================
    //  PlistValue —— 九选一的值容器
    // ========================================================================
    /// <summary>plist 值：类型显式，容器按需分配（与 JsonValue 同一套策略）。</summary>
    class PlistValue final
    {
    public:
        /// <summary>字典成员类型（键 + 值）。</summary>
        using Member = Pair<String, PlistValue>;
        /// <summary>数组存储类型。</summary>
        using ArrayStorage = Collections::List<PlistValue>;
        /// <summary>字典存储类型。</summary>
        using ObjectStorage = Collections::List<Member>;

    private:
        /// <summary>当前类型。</summary>
        PlistType type;
        /// <summary>布尔值。</summary>
        bool booleanValue;
        /// <summary>整数值。</summary>
        Int64 integerValue;
        /// <summary>实数值（日期也放这里，单位 Unix 秒）。</summary>
        Float64 realValue;
        /// <summary>字符串值。</summary>
        String stringValue;
        /// <summary>字节值。</summary>
        Collections::List<Byte>* dataStorage;
        /// <summary>数组存储（惰性分配）。</summary>
        ArrayStorage* arrayStorage;
        /// <summary>字典存储（惰性分配）。</summary>
        ObjectStorage* objectStorage;

        /// <summary>释放容器。</summary>
        void ReleaseContainers() noexcept
        {
            delete dataStorage;
            delete arrayStorage;
            delete objectStorage;
            dataStorage = nullptr;
            arrayStorage = nullptr;
            objectStorage = nullptr;
        }

        /// <summary>深拷贝容器。</summary>
        /// <param name="other">来源值。</param>
        void CopyFrom(const PlistValue& other)
        {
            type = other.type;
            booleanValue = other.booleanValue;
            integerValue = other.integerValue;
            realValue = other.realValue;
            stringValue = other.stringValue;
            if (other.dataStorage != nullptr)
            {
                dataStorage = new Collections::List<Byte>(*other.dataStorage);
            }
            if (other.arrayStorage != nullptr)
            {
                arrayStorage = new ArrayStorage(*other.arrayStorage);
            }
            if (other.objectStorage != nullptr)
            {
                objectStorage = new ObjectStorage(*other.objectStorage);
            }
        }

        /// <summary>取或创建数组存储。</summary>
        /// <returns>数组引用。</returns>
        [[nodiscard]] ArrayStorage& EnsureArray()
        {
            if (arrayStorage == nullptr)
            {
                arrayStorage = new ArrayStorage();
            }
            return *arrayStorage;
        }

        /// <summary>取或创建字典存储。</summary>
        /// <returns>字典引用。</returns>
        [[nodiscard]] ObjectStorage& EnsureObject()
        {
            if (objectStorage == nullptr)
            {
                objectStorage = new ObjectStorage();
            }
            return *objectStorage;
        }

        /// <summary>取或创建字节存储。</summary>
        /// <returns>字节列表引用。</returns>
        [[nodiscard]] Collections::List<Byte>& EnsureData()
        {
            if (dataStorage == nullptr)
            {
                dataStorage = new Collections::List<Byte>();
            }
            return *dataStorage;
        }

    public:
        /// <summary>构造空值（类型为 Boolean=false）。</summary>
        PlistValue() noexcept
            : type(PlistType::Boolean)
            , booleanValue(false)
            , integerValue(0)
            , realValue(0.0)
            , dataStorage(nullptr)
            , arrayStorage(nullptr)
            , objectStorage(nullptr)
        {}

        /// <summary>拷贝构造（深拷贝容器）。</summary>
        /// <param name="other">来源值。</param>
        PlistValue(const PlistValue& other)
            : dataStorage(nullptr)
            , arrayStorage(nullptr)
            , objectStorage(nullptr)
        {
            CopyFrom(other);
        }

        /// <summary>移动构造。</summary>
        /// <param name="other">来源值。</param>
        PlistValue(PlistValue&& other) noexcept
            : type(other.type)
            , booleanValue(other.booleanValue)
            , integerValue(other.integerValue)
            , realValue(other.realValue)
            , stringValue(std::move(other.stringValue))
            , dataStorage(other.dataStorage)
            , arrayStorage(other.arrayStorage)
            , objectStorage(other.objectStorage)
        {
            other.dataStorage = nullptr;
            other.arrayStorage = nullptr;
            other.objectStorage = nullptr;
            other.type = PlistType::Boolean;
            other.booleanValue = false;
        }

        /// <summary>拷贝赋值。</summary>
        /// <param name="other">来源值。</param>
        /// <returns>自身引用。</returns>
        PlistValue& operator=(const PlistValue& other)
        {
            if (this != &other)
            {
                ReleaseContainers();
                CopyFrom(other);
            }
            return *this;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">来源值。</param>
        /// <returns>自身引用。</returns>
        PlistValue& operator=(PlistValue&& other) noexcept
        {
            if (this != &other)
            {
                ReleaseContainers();
                type = other.type;
                booleanValue = other.booleanValue;
                integerValue = other.integerValue;
                realValue = other.realValue;
                stringValue = std::move(other.stringValue);
                dataStorage = other.dataStorage;
                arrayStorage = other.arrayStorage;
                objectStorage = other.objectStorage;
                other.dataStorage = nullptr;
                other.arrayStorage = nullptr;
                other.objectStorage = nullptr;
                other.type = PlistType::Boolean;
                other.booleanValue = false;
            }
            return *this;
        }

        /// <summary>析构。</summary>
        ~PlistValue()
        {
            ReleaseContainers();
        }

        // --------------------------------------------------------------------
        // 工厂
        // --------------------------------------------------------------------
        /// <summary>构造布尔值。</summary>
        /// <param name="value">布尔值。</param>
        /// <returns>新的 plist 值。</returns>
        [[nodiscard]] static PlistValue MakeBoolean(bool value)
        {
            PlistValue result;
            result.type = PlistType::Boolean;
            result.booleanValue = value;
            return result;
        }

        /// <summary>构造整数。</summary>
        /// <param name="value">整数值。</param>
        /// <returns>新的 plist 值。</returns>
        [[nodiscard]] static PlistValue MakeInteger(Int64 value)
        {
            PlistValue result;
            result.type = PlistType::Integer;
            result.integerValue = value;
            return result;
        }

        /// <summary>构造实数。</summary>
        /// <param name="value">实数值。</param>
        /// <returns>新的 plist 值。</returns>
        [[nodiscard]] static PlistValue MakeReal(Float64 value)
        {
            PlistValue result;
            result.type = PlistType::Real;
            result.realValue = value;
            return result;
        }

        /// <summary>构造字符串。</summary>
        /// <param name="value">UTF-8 文本。</param>
        /// <returns>新的 plist 值。</returns>
        [[nodiscard]] static PlistValue MakeString(const String& value)
        {
            PlistValue result;
            result.type = PlistType::String;
            result.stringValue = value;
            return result;
        }

        /// <summary>构造字节串。</summary>
        /// <param name="value">字节序列。</param>
        /// <returns>新的 plist 值。</returns>
        [[nodiscard]] static PlistValue MakeData(const Collections::List<Byte>& value)
        {
            PlistValue result;
            result.type = PlistType::Data;
            result.EnsureData() = value;
            return result;
        }

        /// <summary>构造日期。</summary>
        /// <param name="unixSeconds">Unix 秒（1970 起）。</param>
        /// <returns>新的 plist 值。</returns>
        [[nodiscard]] static PlistValue MakeDate(Float64 unixSeconds)
        {
            PlistValue result;
            result.type = PlistType::Date;
            result.realValue = unixSeconds;
            return result;
        }

        /// <summary>构造空数组。</summary>
        /// <returns>新的 plist 值。</returns>
        [[nodiscard]] static PlistValue MakeArray()
        {
            PlistValue result;
            result.type = PlistType::Array;
            (void)result.EnsureArray();
            return result;
        }

        /// <summary>构造空字典。</summary>
        /// <returns>新的 plist 值。</returns>
        [[nodiscard]] static PlistValue MakeDictionary()
        {
            PlistValue result;
            result.type = PlistType::Dictionary;
            (void)result.EnsureObject();
            return result;
        }

        // --------------------------------------------------------------------
        // 访问
        // --------------------------------------------------------------------
        /// <summary>当前类型。</summary>
        /// <returns>类型标签。</returns>
        [[nodiscard]] PlistType Type() const noexcept { return type; }

        /// <summary>布尔取值。</summary>
        /// <returns>布尔值；非布尔类型返回 false。</returns>
        [[nodiscard]] bool AsBoolean() const noexcept
        {
            return type == PlistType::Boolean && booleanValue;
        }

        /// <summary>整数取值（实数会向零截断）。</summary>
        /// <returns>整数值；不可转换时为 0。</returns>
        [[nodiscard]] Int64 AsInteger() const noexcept
        {
            if (type == PlistType::Integer)
            {
                return integerValue;
            }
            if (type == PlistType::Real || type == PlistType::Date)
            {
                return static_cast<Int64>(realValue);
            }
            if (type == PlistType::Boolean)
            {
                return booleanValue ? 1 : 0;
            }
            return 0;
        }

        /// <summary>实数取值（整数会提升）。</summary>
        /// <returns>实数值；不可转换时为 0。</returns>
        [[nodiscard]] Float64 AsReal() const noexcept
        {
            if (type == PlistType::Real || type == PlistType::Date)
            {
                return realValue;
            }
            if (type == PlistType::Integer)
            {
                return static_cast<Float64>(integerValue);
            }
            return 0.0;
        }

        /// <summary>Unix 秒形式的日期。</summary>
        /// <returns>Unix 秒；非日期类型时为 0。</returns>
        [[nodiscard]] Float64 AsDate() const noexcept
        {
            return type == PlistType::Date ? realValue : 0.0;
        }

        /// <summary>字符串取值。</summary>
        /// <returns>字符串引用；非字符串类型时为空串。</returns>
        [[nodiscard]] const String& AsString() const noexcept
        {
            static const String empty;
            return type == PlistType::String ? stringValue : empty;
        }

        /// <summary>字节取值。</summary>
        /// <returns>字节列表引用；非 Data 类型时为空列表。</returns>
        [[nodiscard]] const Collections::List<Byte>& AsData() const noexcept
        {
            static const Collections::List<Byte> empty;
            return (type == PlistType::Data && dataStorage != nullptr) ? *dataStorage : empty;
        }

        /// <summary>元素或成员个数（标量返回 0）。</summary>
        /// <returns>个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            if (type == PlistType::Array)
            {
                return arrayStorage != nullptr ? arrayStorage->Count() : 0;
            }
            if (type == PlistType::Dictionary)
            {
                return objectStorage != nullptr ? objectStorage->Count() : 0;
            }
            return 0;
        }

        /// <summary>数组追加元素（类型不是数组时会先转成数组）。</summary>
        /// <param name="value">元素。</param>
        void Add(const PlistValue& value)
        {
            if (type != PlistType::Array)
            {
                ReleaseContainers();
                type = PlistType::Array;
            }
            EnsureArray().PushBack(value);
        }

        /// <summary>数组按下标访问。</summary>
        /// <param name="index">下标。</param>
        /// <returns>元素引用；越界返回静态空值。</returns>
        [[nodiscard]] const PlistValue& operator[](SizeType index) const
        {
            static const PlistValue empty;
            if (type != PlistType::Array || arrayStorage == nullptr || index >= arrayStorage->Count())
            {
                return empty;
            }
            return (*arrayStorage)[index];
        }

        /// <summary>字典写入（同键覆盖，保持原位置）。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        void Set(const String& key, const PlistValue& value)
        {
            if (type != PlistType::Dictionary)
            {
                ReleaseContainers();
                type = PlistType::Dictionary;
            }
            ObjectStorage& members = EnsureObject();
            for (SizeType index = 0; index < members.Count(); ++index)
            {
                if (members[index].First == key)
                {
                    members[index].Second = value;
                    return;
                }
            }
            Member entry;
            entry.First = key;
            entry.Second = value;
            members.PushBack(std::move(entry));
        }

        /// <summary>字典查找。</summary>
        /// <param name="key">键。</param>
        /// <returns>值的指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const PlistValue* Find(const String& key) const
        {
            if (type != PlistType::Dictionary || objectStorage == nullptr)
            {
                return nullptr;
            }
            for (SizeType index = 0; index < objectStorage->Count(); ++index)
            {
                if ((*objectStorage)[index].First == key)
                {
                    return &(*objectStorage)[index].Second;
                }
            }
            return nullptr;
        }

        /// <summary>字典第 index 个键。</summary>
        /// <param name="index">下标。</param>
        /// <returns>键引用；越界返回空串。</returns>
        [[nodiscard]] const String& KeyAt(SizeType index) const
        {
            static const String empty;
            if (type != PlistType::Dictionary || objectStorage == nullptr ||
                index >= objectStorage->Count())
            {
                return empty;
            }
            return (*objectStorage)[index].First;
        }

        /// <summary>字典第 index 个值。</summary>
        /// <param name="index">下标。</param>
        /// <returns>值引用；越界返回静态空值。</returns>
        [[nodiscard]] const PlistValue& ValueAt(SizeType index) const
        {
            static const PlistValue empty;
            if (type != PlistType::Dictionary || objectStorage == nullptr ||
                index >= objectStorage->Count())
            {
                return empty;
            }
            return (*objectStorage)[index].Second;
        }
    };

    // ========================================================================
    //  内部工具：日期、字节序、UTF-16
    // ========================================================================
    namespace PlistDetail
    {
        /// <summary>1970-01-01 与 2001-01-01 之间的秒数差。</summary>
        static constexpr Int64 AppleEpochOffset = 978307200;

        /// <summary>递归解析的最大深度。</summary>
        static constexpr SizeType MaxDepth = 64;

        /// <summary>公历日期 → 1970 起的天数（Howard Hinnant 算法）。</summary>
        /// <param name="year">年。</param>
        /// <param name="month">月（1..12）。</param>
        /// <param name="day">日（1..31）。</param>
        /// <returns>天数。</returns>
        [[nodiscard]] inline Int64 DaysFromCivil(Int64 year, UInt32 month, UInt32 day) noexcept
        {
            year -= (month <= 2) ? 1 : 0;
            const Int64 era = (year >= 0 ? year : year - 399) / 400;
            const UInt32 yoe = static_cast<UInt32>(year - era * 400);
            const Int64 shifted = static_cast<Int64>(month) + ((month > 2) ? -3 : 9);
            const UInt32 doy =
                static_cast<UInt32>((153 * shifted + 2) / 5) + day - 1u;
            const UInt32 doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
            return era * 146097 + static_cast<Int64>(doe) - 719468;
        }

        /// <summary>1970 起的天数 → 公历日期。</summary>
        /// <param name="days">天数。</param>
        /// <param name="year">输出年。</param>
        /// <param name="month">输出月。</param>
        /// <param name="day">输出日。</param>
        inline void CivilFromDays(Int64 days, Int64& year, UInt32& month, UInt32& day) noexcept
        {
            days += 719468;
            const Int64 era = (days >= 0 ? days : days - 146096) / 146097;
            const UInt32 doe = static_cast<UInt32>(days - era * 146097);
            const UInt32 yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
            const Int64 y = static_cast<Int64>(yoe) + era * 400;
            const UInt32 doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
            const UInt32 mp = (5u * doy + 2u) / 153u;
            day = doy - (153u * mp + 2u) / 5u + 1u;
            month = mp < 10u ? mp + 3u : mp - 9u;
            year = y + (month <= 2u ? 1 : 0);
        }

        /// <summary>Unix 秒 → ISO8601 文本（UTC，秒精度）。</summary>
        /// <param name="unixSeconds">Unix 秒。</param>
        /// <returns>形如 <c>2026-11-12T04:39:35Z</c> 的文本。</returns>
        [[nodiscard]] inline String ToIso8601(Float64 unixSeconds)
        {
            Int64 whole = static_cast<Int64>(std::floor(unixSeconds));
            const Int64 days = whole >= 0 ? whole / 86400 : -((-whole + 86399) / 86400);
            Int64 secondsOfDay = whole - days * 86400;
            Int64 year = 1970;
            UInt32 month = 1;
            UInt32 day = 1;
            CivilFromDays(days, year, month, day);

            const int hour = static_cast<int>(secondsOfDay / 3600);
            const int minute = static_cast<int>((secondsOfDay % 3600) / 60);
            const int second = static_cast<int>(secondsOfDay % 60);

            char buffer[40] = {};
            std::snprintf(buffer, sizeof(buffer), "%04lld-%02u-%02uT%02d:%02d:%02dZ",
                          static_cast<long long>(year), month, day, hour, minute, second);
            return String(buffer);
        }

        /// <summary>解析固定宽度的十进制数字。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="offset">起始下标。</param>
        /// <param name="count">位数。</param>
        /// <param name="value">输出值。</param>
        /// <returns>全为数字时 true。</returns>
        [[nodiscard]] inline bool ParseDigits(const String& text, SizeType offset, SizeType count,
                                              Int64& value) noexcept
        {
            if (offset + count > text.Length())
            {
                return false;
            }
            Int64 result = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const char character = text[offset + index];
                if (character < '0' || character > '9')
                {
                    return false;
                }
                result = result * 10 + (character - '0');
            }
            value = result;
            return true;
        }

        /// <summary>解析 ISO8601 文本（UTC，秒精度，允许小数秒）。</summary>
        /// <param name="text">形如 <c>2026-11-12T04:39:35Z</c> 的文本。</param>
        /// <param name="unixSeconds">输出 Unix 秒。</param>
        /// <returns>格式不符时 false。</returns>
        [[nodiscard]] inline bool TryParseIso8601(const String& text, Float64& unixSeconds) noexcept
        {
            if (text.Length() < 20)
            {
                return false;
            }
            Int64 year = 0;
            Int64 month = 0;
            Int64 day = 0;
            Int64 hour = 0;
            Int64 minute = 0;
            Int64 second = 0;
            if (!ParseDigits(text, 0, 4, year) || !ParseDigits(text, 5, 2, month) ||
                !ParseDigits(text, 8, 2, day) || !ParseDigits(text, 11, 2, hour) ||
                !ParseDigits(text, 14, 2, minute) || !ParseDigits(text, 17, 2, second))
            {
                return false;
            }
            if (text[4] != '-' || text[7] != '-' || (text[10] != 'T' && text[10] != 't') ||
                text[13] != ':' || text[16] != ':')
            {
                return false;
            }
            if (month < 1 || month > 12 || day < 1 || day > 31 || hour > 23 || minute > 59 ||
                second > 60)
            {
                return false;
            }
            const Int64 days = DaysFromCivil(year, static_cast<UInt32>(month),
                                             static_cast<UInt32>(day));
            Float64 fraction = 0.0;
            if (text.Length() > 19 && text[19] == '.')
            {
                SizeType index = 20;
                Float64 scale = 0.1;
                while (index < text.Length() && text[index] >= '0' && text[index] <= '9')
                {
                    fraction += static_cast<Float64>(text[index] - '0') * scale;
                    scale *= 0.1;
                    ++index;
                }
            }
            unixSeconds = static_cast<Float64>(days * 86400 + hour * 3600 + minute * 60 + second) +
                          fraction;
            return true;
        }

        /// <summary>UTF-8 → UTF-16BE 字节序列。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <param name="output">输出字节列表（会被清空）。</param>
        inline void Utf8ToUtf16Be(const String& text, Collections::List<Byte>& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType length = text.Length();
            SizeType index = 0;
            while (index < length)
            {
                const unsigned char lead = static_cast<unsigned char>(text[index]);
                UInt32 codePoint = 0;
                SizeType extra = 0;
                if (lead < 0x80u)
                {
                    codePoint = lead;
                }
                else if ((lead & 0xE0u) == 0xC0u)
                {
                    codePoint = lead & 0x1Fu;
                    extra = 1;
                }
                else if ((lead & 0xF0u) == 0xE0u)
                {
                    codePoint = lead & 0x0Fu;
                    extra = 2;
                }
                else if ((lead & 0xF8u) == 0xF0u)
                {
                    codePoint = lead & 0x07u;
                    extra = 3;
                }
                else
                {
                    // 非法起始字节：按替换字符 U+FFFD 处理，保证输出始终合法
                    codePoint = 0xFFFDu;
                }
                ++index;
                for (SizeType follow = 0; follow < extra && index < length; ++follow, ++index)
                {
                    codePoint = (codePoint << 6) |
                                (static_cast<unsigned char>(text[index]) & 0x3Fu);
                }
                if (codePoint >= 0x10000u)
                {
                    const UInt32 adjusted = codePoint - 0x10000u;
                    const UInt32 high = 0xD800u + (adjusted >> 10);
                    const UInt32 low = 0xDC00u + (adjusted & 0x3FFu);
                    output.PushBack(static_cast<Byte>((high >> 8) & 0xFFu));
                    output.PushBack(static_cast<Byte>(high & 0xFFu));
                    output.PushBack(static_cast<Byte>((low >> 8) & 0xFFu));
                    output.PushBack(static_cast<Byte>(low & 0xFFu));
                }
                else
                {
                    output.PushBack(static_cast<Byte>((codePoint >> 8) & 0xFFu));
                    output.PushBack(static_cast<Byte>(codePoint & 0xFFu));
                }
            }
        }

        /// <summary>UTF-16BE 字节序列 → UTF-8 文本。</summary>
        /// <param name="data">字节起点。</param>
        /// <param name="byteCount">字节数（必须是偶数）。</param>
        /// <returns>UTF-8 文本。</returns>
        [[nodiscard]] inline String Utf16BeToUtf8(const Byte* data, SizeType byteCount)
        {
            String result;
            SizeType index = 0;
            while (index + 1 < byteCount)
            {
                UInt32 unit = (static_cast<UInt32>(data[index]) << 8) |
                              static_cast<UInt32>(data[index + 1]);
                index += 2;
                if (unit >= 0xD800u && unit <= 0xDBFFu && index + 1 < byteCount)
                {
                    const UInt32 low = (static_cast<UInt32>(data[index]) << 8) |
                                       static_cast<UInt32>(data[index + 1]);
                    if (low >= 0xDC00u && low <= 0xDFFFu)
                    {
                        index += 2;
                        unit = 0x10000u + ((unit - 0xD800u) << 10) + (low - 0xDC00u);
                    }
                }
                if (unit < 0x80u)
                {
                    result.PushBack(static_cast<char>(unit));
                }
                else if (unit < 0x800u)
                {
                    result.PushBack(static_cast<char>(0xC0u | (unit >> 6)));
                    result.PushBack(static_cast<char>(0x80u | (unit & 0x3Fu)));
                }
                else if (unit < 0x10000u)
                {
                    result.PushBack(static_cast<char>(0xE0u | (unit >> 12)));
                    result.PushBack(static_cast<char>(0x80u | ((unit >> 6) & 0x3Fu)));
                    result.PushBack(static_cast<char>(0x80u | (unit & 0x3Fu)));
                }
                else
                {
                    result.PushBack(static_cast<char>(0xF0u | (unit >> 18)));
                    result.PushBack(static_cast<char>(0x80u | ((unit >> 12) & 0x3Fu)));
                    result.PushBack(static_cast<char>(0x80u | ((unit >> 6) & 0x3Fu)));
                    result.PushBack(static_cast<char>(0x80u | (unit & 0x3Fu)));
                }
            }
            return result;
        }

        /// <summary>按大端追加若干字节。</summary>
        /// <param name="output">输出列表。</param>
        /// <param name="value">数值。</param>
        /// <param name="byteCount">字节数（1..8）。</param>
        inline void AppendBigEndian(Collections::List<Byte>& output, UInt64 value,
                                    SizeType byteCount)
        {
            for (SizeType index = 0; index < byteCount; ++index)
            {
                const SizeType shift = (byteCount - 1 - index) * 8;
                output.PushBack(static_cast<Byte>((value >> shift) & 0xFFu));
            }
        }

        /// <summary>按大端读取若干字节。</summary>
        /// <param name="data">字节起点。</param>
        /// <param name="byteCount">字节数（1..8）。</param>
        /// <returns>读到的值。</returns>
        [[nodiscard]] inline UInt64 ReadBigEndian(const Byte* data, SizeType byteCount) noexcept
        {
            UInt64 value = 0;
            for (SizeType index = 0; index < byteCount; ++index)
            {
                value = (value << 8) | static_cast<UInt64>(data[index]);
            }
            return value;
        }

        /// <summary>追加 XML 转义后的文本。</summary>
        /// <param name="output">输出字符串。</param>
        /// <param name="text">原始文本。</param>
        inline void AppendXmlEscaped(String& output, const String& text)
        {
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                switch (text[index])
                {
                    case '&': output.Append("&amp;"); break;
                    case '<': output.Append("&lt;"); break;
                    case '>': output.Append("&gt;"); break;
                    default: output.PushBack(text[index]); break;
                }
            }
        }

        /// <summary>反转义 XML 实体。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>反转义结果。</returns>
        [[nodiscard]] inline String XmlUnescape(const String& text)
        {
            String result;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                if (text[index] != '&')
                {
                    result.PushBack(text[index]);
                    ++index;
                    continue;
                }
                const SizeType semicolon = text.IndexOf(';', index);
                if (semicolon == ASL::InvalidIndex)
                {
                    result.PushBack('&');
                    ++index;
                    continue;
                }
                const String entity = text.SubString(index + 1, semicolon - index - 1);
                if (entity == String("amp"))
                {
                    result.PushBack('&');
                }
                else if (entity == String("lt"))
                {
                    result.PushBack('<');
                }
                else if (entity == String("gt"))
                {
                    result.PushBack('>');
                }
                else if (entity == String("quot"))
                {
                    result.PushBack('"');
                }
                else if (entity == String("apos"))
                {
                    result.PushBack('\'');
                }
                else if (!entity.IsEmpty() && entity[0] == '#')
                {
                    const bool hex = entity.Length() > 1 && (entity[1] == 'x' || entity[1] == 'X');
                    const SizeType start = hex ? 2 : 1;
                    UInt32 codePoint = 0;
                    bool valid = start < entity.Length();
                    for (SizeType digit = start; digit < entity.Length() && valid; ++digit)
                    {
                        const char character = entity[digit];
                        UInt32 nibble = 0;
                        if (character >= '0' && character <= '9')
                        {
                            nibble = static_cast<UInt32>(character - '0');
                        }
                        else if (hex && character >= 'a' && character <= 'f')
                        {
                            nibble = static_cast<UInt32>(character - 'a' + 10);
                        }
                        else if (hex && character >= 'A' && character <= 'F')
                        {
                            nibble = static_cast<UInt32>(character - 'A' + 10);
                        }
                        else
                        {
                            valid = false;
                            break;
                        }
                        codePoint = codePoint * (hex ? 16u : 10u) + nibble;
                        if (codePoint > 0x10FFFFu)
                        {
                            valid = false;
                        }
                    }
                    if (valid)
                    {
                        // 码点 → UTF-8
                        if (codePoint < 0x80u)
                        {
                            result.PushBack(static_cast<char>(codePoint));
                        }
                        else if (codePoint < 0x800u)
                        {
                            result.PushBack(static_cast<char>(0xC0u | (codePoint >> 6)));
                            result.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
                        }
                        else if (codePoint < 0x10000u)
                        {
                            result.PushBack(static_cast<char>(0xE0u | (codePoint >> 12)));
                            result.PushBack(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                            result.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
                        }
                        else
                        {
                            result.PushBack(static_cast<char>(0xF0u | (codePoint >> 18)));
                            result.PushBack(static_cast<char>(0x80u | ((codePoint >> 12) & 0x3Fu)));
                            result.PushBack(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                            result.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
                        }
                    }
                }
                index = semicolon + 1;
            }
            return result;
        }
    }  // namespace PlistDetail

    // ========================================================================
    //  PropertyList —— XML / 二进制两种载体
    // ========================================================================
    /// <summary>plist 编解码入口（全部静态函数）。</summary>
    class PropertyList final
    {
    private:
        // ====================================================================
        //  XML 写入
        // ====================================================================
        /// <summary>向输出追加 depth 层缩进（直接写目标缓冲，不构造临时字符串）。</summary>
        /// <param name="output">输出文本。</param>
        /// <param name="depth">缩进层数。</param>
        static void AppendIndent(String& output, SizeType depth)
        {
            for (SizeType index = 0; index < depth; ++index)
            {
                output.PushBack('\t');
            }
        }

        /// <summary>按缩进写一个值。</summary>
        /// <param name="output">输出文本。</param>
        /// <param name="value">值。</param>
        /// <param name="depth">当前缩进层数。</param>
        static void WriteXmlValue(String& output, const PlistValue& value, SizeType depth)
        {
            // 缩进直接推进输出缓冲：原实现每次都造一个临时 String（深度大于 SSO 容量时还要分配）
            AppendIndent(output, depth);
            switch (value.Type())
            {
                case PlistType::Boolean:
                    output.Append(value.AsBoolean() ? "<true/>\n" : "<false/>\n");
                    break;
                case PlistType::Integer:
                {
                    // to_chars 比 snprintf 快数倍（后者要解析格式串并走通用 printf 内核）
                    char buffer[24];
                    const std::to_chars_result converted =
                        std::to_chars(buffer, buffer + sizeof(buffer), value.AsInteger());
                    output.Append("<integer>");
                    if (converted.ec == std::errc())
                    {
                        output.Append(buffer, static_cast<SizeType>(converted.ptr - buffer));
                    }
                    output.Append("</integer>\n");
                    break;
                }
                case PlistType::Real:
                {
                    // 用 17 位一般格式保证 double 往返无损，再补成带小数点的形式
                    char buffer[40];
                    const std::to_chars_result converted = std::to_chars(
                        buffer, buffer + sizeof(buffer), value.AsReal(), std::chars_format::general, 17);
                    const SizeType written = converted.ec == std::errc()
                                                 ? static_cast<SizeType>(converted.ptr - buffer)
                                                 : 0;
                    bool needsFraction = true;
                    for (SizeType index = 0; index < written; ++index)
                    {
                        const char character = buffer[index];
                        if (character == '.' || character == 'e' || character == 'E' ||
                            character == 'n' || character == 'i')
                        {
                            needsFraction = false;
                            break;
                        }
                    }
                    output.Append("<real>");
                    if (written != 0)
                    {
                        output.Append(buffer, written);
                    }
                    if (needsFraction)
                    {
                        output.Append(".0");
                    }
                    output.Append("</real>\n");
                    break;
                }
                case PlistType::String:
                    output.Append("<string>");
                    PlistDetail::AppendXmlEscaped(output, value.AsString());
                    output.Append("</string>\n");
                    break;
                case PlistType::Data:
                {
                    const String encoded = Cryptography::Base64::Encode(value.AsData());
                    output.Append("<data>");
                    output.Append(encoded);
                    output.Append("</data>\n");
                    break;
                }
                case PlistType::Date:
                    output.Append("<date>");
                    output.Append(PlistDetail::ToIso8601(value.AsDate()));
                    output.Append("</date>\n");
                    break;
                case PlistType::Array:
                {
                    output.Append("<array>\n");
                    for (SizeType index = 0; index < value.Count(); ++index)
                    {
                        WriteXmlValue(output, value[index], depth + 1);
                    }
                    AppendIndent(output, depth);
                    output.Append("</array>\n");
                    break;
                }
                default:
                {
                    output.Append("<dict>\n");
                    for (SizeType index = 0; index < value.Count(); ++index)
                    {
                        AppendIndent(output, depth);
                        output.Append("\t<key>");
                        PlistDetail::AppendXmlEscaped(output, value.KeyAt(index));
                        output.Append("</key>\n");
                        WriteXmlValue(output, value.ValueAt(index), depth + 1);
                    }
                    AppendIndent(output, depth);
                    output.Append("</dict>\n");
                    break;
                }
            }
        }

        // ====================================================================
        //  XML 读取
        // ====================================================================
        /// <summary>XML 游标式解析器。</summary>
        class XmlCursor final
        {
        private:
            /// <summary>源文本。</summary>
            const String& text;
            /// <summary>当前下标。</summary>
            SizeType position;
            /// <summary>错误信息。</summary>
            String error;

            /// <summary>跳过空白。</summary>
            void SkipWhitespace()
            {
                while (position < text.Length())
                {
                    const char character = text[position];
                    if (character == ' ' || character == '\t' || character == '\r' ||
                        character == '\n')
                    {
                        ++position;
                    }
                    else
                    {
                        break;
                    }
                }
            }

            /// <summary>跳过一个以 <paramref name="opening"/> 开头、以 <paramref name="closing"/>
            /// 结尾的区段（含注释、声明、DOCTYPE）。</summary>
            /// <param name="opening">起始标记。</param>
            /// <param name="closing">结束标记。</param>
            /// <returns>跳成功时 true。</returns>
            [[nodiscard]] bool SkipSection(const char* opening, const char* closing)
            {
                const SizeType openingLength = static_cast<SizeType>(std::strlen(opening));
                if (position + openingLength > text.Length())
                {
                    return false;
                }
                for (SizeType index = 0; index < openingLength; ++index)
                {
                    if (text[position + index] != opening[index])
                    {
                        return false;
                    }
                }
                const SizeType end = text.IndexOf(String(closing), position + openingLength);
                if (end == ASL::InvalidIndex)
                {
                    return false;
                }
                position = end + static_cast<SizeType>(std::strlen(closing));
                return true;
            }

            /// <summary>跳过声明、DOCTYPE、注释与空白。</summary>
            /// <returns>成功时 true。</returns>
            [[nodiscard]] bool SkipProlog()
            {
                for (;;)
                {
                    SkipWhitespace();
                    if (position >= text.Length())
                    {
                        return true;
                    }
                    if (text[position] != '<')
                    {
                        return true;
                    }
                    if (SkipSection("<?", "?>"))
                    {
                        continue;
                    }
                    if (SkipSection("<!--", "-->"))
                    {
                        continue;
                    }
                    if (SkipSection("<!DOCTYPE", ">"))
                    {
                        continue;
                    }
                    return true;
                }
            }

            /// <summary>读取开始标签名（不含尖括号）。</summary>
            /// <param name="name">输出标签名。</param>
            /// <param name="selfClosing">输出是否自闭合。</param>
            /// <returns>成功时 true。</returns>
            [[nodiscard]] bool ReadOpenTag(String& name, bool& selfClosing)
            {
                if (position >= text.Length() || text[position] != '<')
                {
                    error = String("expected '<'");
                    return false;
                }
                ++position;
                SizeType start = position;
                while (position < text.Length() && text[position] != '>' && text[position] != '/')
                {
                    ++position;
                }
                name = text.SubString(start, position - start);
                // 去掉可能的属性（name 里带空白就截断）
                const SizeType space = name.IndexOf(' ');
                if (space != ASL::InvalidIndex)
                {
                    name = name.SubString(0, space);
                }
                selfClosing = false;
                if (position < text.Length() && text[position] == '/')
                {
                    selfClosing = true;
                    ++position;
                }
                if (position >= text.Length() || text[position] != '>')
                {
                    error = String("unterminated tag");
                    return false;
                }
                ++position;
                return true;
            }

            /// <summary>读取结束标签并校验名字。</summary>
            /// <param name="expected">期望的标签名。</param>
            /// <returns>匹配时 true。</returns>
            [[nodiscard]] bool ReadCloseTag(const String& expected)
            {
                SkipWhitespace();
                if (position + 2 > text.Length() || text[position] != '<' ||
                    text[position + 1] != '/')
                {
                    error = String("expected closing tag </") + expected + String(">");
                    return false;
                }
                const SizeType nameStart = position + 2;
                SizeType nameEnd = nameStart;
                while (nameEnd < text.Length() && text[nameEnd] != '>' && text[nameEnd] != ' ')
                {
                    ++nameEnd;
                }
                if (text.SubString(nameStart, nameEnd - nameStart) != expected)
                {
                    error = String("mismatched closing tag");
                    return false;
                }
                while (nameEnd < text.Length() && text[nameEnd] != '>')
                {
                    ++nameEnd;
                }
                if (nameEnd >= text.Length())
                {
                    error = String("unterminated closing tag");
                    return false;
                }
                position = nameEnd + 1;
                return true;
            }

            /// <summary>读取到指定结束标签之前的原始文本（不做实体反转义）。</summary>
            /// <param name="closing">结束标签（如 <c>&lt;/string&gt;</c>）。</param>
            /// <param name="output">输出文本。</param>
            /// <returns>找到结束标签时 true。</returns>
            [[nodiscard]] bool ReadRawUntil(const char* closing, String& output)
            {
                const SizeType end = text.IndexOf(String(closing), position);
                if (end == ASL::InvalidIndex)
                {
                    error = String("missing ") + String(closing);
                    return false;
                }
                output = text.SubString(position, end - position);
                position = end + static_cast<SizeType>(std::strlen(closing));
                return true;
            }

        public:
            /// <summary>构造解析游标。</summary>
            /// <param name="source">源文本。</param>
            explicit XmlCursor(const String& source)
                : text(source)
                , position(0)
            {}

            /// <summary>最近一次错误。</summary>
            /// <returns>错误文本。</returns>
            [[nodiscard]] const String& Error() const noexcept { return error; }

            /// <summary>解析完整文档（含 plist 外壳）。</summary>
            /// <param name="output">输出值。</param>
            /// <returns>成功时 true。</returns>
            [[nodiscard]] bool ParseDocument(PlistValue& output)
            {
                if (!SkipProlog())
                {
                    error = String("bad prolog");
                    return false;
                }
                String name;
                bool selfClosing = false;
                if (!ReadOpenTag(name, selfClosing))
                {
                    return false;
                }
                if (name != String("plist"))
                {
                    error = String("root element is not <plist>");
                    return false;
                }
                if (!ParseValue(output, 0))
                {
                    return false;
                }
                if (!ReadCloseTag(String("plist")))
                {
                    return false;
                }
                return true;
            }

            /// <summary>解析一个值。</summary>
            /// <param name="output">输出值。</param>
            /// <param name="depth">当前深度。</param>
            /// <returns>成功时 true。</returns>
            [[nodiscard]] bool ParseValue(PlistValue& output, SizeType depth)
            {
                if (depth > PlistDetail::MaxDepth)
                {
                    error = String("nesting too deep");
                    return false;
                }
                if (!SkipProlog())
                {
                    return false;
                }
                String name;
                bool selfClosing = false;
                if (!ReadOpenTag(name, selfClosing))
                {
                    return false;
                }
                if (name == String("true") || name == String("false"))
                {
                    output = PlistValue::MakeBoolean(name == String("true"));
                    return true;
                }
                if (name == String("dict"))
                {
                    output = PlistValue::MakeDictionary();
                    if (selfClosing)
                    {
                        return true;
                    }
                    for (;;)
                    {
                        if (!SkipProlog())
                        {
                            return false;
                        }
                        if (position + 2 <= text.Length() && text[position] == '<' &&
                            text[position + 1] == '/')
                        {
                            return ReadCloseTag(String("dict"));
                        }
                        String keyTag;
                        bool keySelfClosing = false;
                        if (!ReadOpenTag(keyTag, keySelfClosing))
                        {
                            return false;
                        }
                        if (keyTag != String("key"))
                        {
                            error = String("expected <key> inside <dict>");
                            return false;
                        }
                        String rawKey;
                        if (!keySelfClosing && !ReadRawUntil("</key>", rawKey))
                        {
                            return false;
                        }
                        PlistValue member;
                        if (!ParseValue(member, depth + 1))
                        {
                            return false;
                        }
                        output.Set(PlistDetail::XmlUnescape(rawKey), member);
                    }
                }
                if (name == String("array"))
                {
                    output = PlistValue::MakeArray();
                    if (selfClosing)
                    {
                        return true;
                    }
                    for (;;)
                    {
                        if (!SkipProlog())
                        {
                            return false;
                        }
                        if (position + 2 <= text.Length() && text[position] == '<' &&
                            text[position + 1] == '/')
                        {
                            return ReadCloseTag(String("array"));
                        }
                        PlistValue element;
                        if (!ParseValue(element, depth + 1))
                        {
                            return false;
                        }
                        output.Add(element);
                    }
                }
                if (name == String("string"))
                {
                    String raw;
                    if (!selfClosing && !ReadRawUntil("</string>", raw))
                    {
                        return false;
                    }
                    output = PlistValue::MakeString(PlistDetail::XmlUnescape(raw));
                    return true;
                }
                if (name == String("integer"))
                {
                    String raw;
                    if (!selfClosing && !ReadRawUntil("</integer>", raw))
                    {
                        return false;
                    }
                    const String trimmed = TrimText(raw);
                    if (trimmed.IsEmpty())
                    {
                        error = String("empty <integer>");
                        return false;
                    }
                    char* end = nullptr;
                    const long long value = std::strtoll(trimmed.CStr(), &end, 10);
                    if (end == trimmed.CStr())
                    {
                        error = String("invalid <integer>");
                        return false;
                    }
                    output = PlistValue::MakeInteger(static_cast<Int64>(value));
                    return true;
                }
                if (name == String("real"))
                {
                    String raw;
                    if (!selfClosing && !ReadRawUntil("</real>", raw))
                    {
                        return false;
                    }
                    const String trimmed = TrimText(raw);
                    char* end = nullptr;
                    const double value = std::strtod(trimmed.CStr(), &end);
                    if (trimmed.IsEmpty() || end == trimmed.CStr())
                    {
                        error = String("invalid <real>");
                        return false;
                    }
                    output = PlistValue::MakeReal(value);
                    return true;
                }
                if (name == String("date"))
                {
                    String raw;
                    if (!selfClosing && !ReadRawUntil("</date>", raw))
                    {
                        return false;
                    }
                    Float64 unixSeconds = 0.0;
                    if (!PlistDetail::TryParseIso8601(TrimText(raw), unixSeconds))
                    {
                        error = String("invalid <date>");
                        return false;
                    }
                    output = PlistValue::MakeDate(unixSeconds);
                    return true;
                }
                if (name == String("data"))
                {
                    String raw;
                    if (!selfClosing && !ReadRawUntil("</data>", raw))
                    {
                        return false;
                    }
                    // Base64 允许任意空白分隔
                    String joined;
                    for (SizeType index = 0; index < raw.Length(); ++index)
                    {
                        const char character = raw[index];
                        if (character == ' ' || character == '\t' || character == '\r' ||
                            character == '\n')
                        {
                            continue;
                        }
                        joined.PushBack(character);
                    }
                    Collections::List<Byte> bytes;
                    if (!joined.IsEmpty() &&
                        !Cryptography::Base64::Decode(joined.CStr(), joined.Length(), bytes))
                    {
                        error = String("invalid base64 in <data>");
                        return false;
                    }
                    output = PlistValue::MakeData(bytes);
                    return true;
                }
                error = String("unknown element <") + name + String(">");
                return false;
            }

            /// <summary>去掉首尾空白。</summary>
            /// <param name="text">源文本。</param>
            /// <returns>去空白后的文本。</returns>
            [[nodiscard]] static String TrimText(const String& text)
            {
                SizeType begin = 0;
                SizeType end = text.Length();
                while (begin < end)
                {
                    const char character = text[begin];
                    if (character == ' ' || character == '\t' || character == '\r' ||
                        character == '\n')
                    {
                        ++begin;
                    }
                    else
                    {
                        break;
                    }
                }
                while (end > begin)
                {
                    const char character = text[end - 1];
                    if (character == ' ' || character == '\t' || character == '\r' ||
                        character == '\n')
                    {
                        --end;
                    }
                    else
                    {
                        break;
                    }
                }
                return text.SubString(begin, end - begin);
            }
        };

        // ====================================================================
        //  二进制读取
        // ====================================================================
        /// <summary>对象表里一项的长度与标记信息。</summary>
        struct BinaryContext
        {
            /// <summary>文件字节起点。</summary>
            const Byte* data = nullptr;
            /// <summary>文件字节数。</summary>
            SizeType length = 0;
            /// <summary>对象个数。</summary>
            SizeType objectCount = 0;
            /// <summary>顶层对象下标。</summary>
            SizeType topObject = 0;
            /// <summary>偏移表起点。</summary>
            SizeType offsetTableOffset = 0;
            /// <summary>偏移表元素宽度。</summary>
            SizeType offsetSize = 0;
            /// <summary>对象引用宽度。</summary>
            SizeType referenceSize = 0;
        };

        /// <summary>读取某个对象的起始偏移。</summary>
        /// <param name="context">上下文。</param>
        /// <param name="index">对象下标。</param>
        /// <param name="offset">输出偏移。</param>
        /// <returns>越界时 false。</returns>
        [[nodiscard]] static bool ObjectOffset(const BinaryContext& context, SizeType index,
                                              SizeType& offset)
        {
            if (index >= context.objectCount)
            {
                return false;
            }
            const SizeType entry =
                context.offsetTableOffset + index * context.offsetSize;
            if (entry + context.offsetSize > context.length)
            {
                return false;
            }
            const UInt64 value = PlistDetail::ReadBigEndian(context.data + entry, context.offsetSize);
            if (value >= context.length)
            {
                return false;
            }
            offset = static_cast<SizeType>(value);
            return true;
        }

        /// <summary>读取对象引用（对象下标）。</summary>
        /// <param name="context">上下文。</param>
        /// <param name="offset">引用所在偏移。</param>
        /// <param name="index">输出对象下标。</param>
        /// <returns>越界时 false。</returns>
        [[nodiscard]] static bool ReadReference(const BinaryContext& context, SizeType offset,
                                                SizeType& index)
        {
            if (offset + context.referenceSize > context.length)
            {
                return false;
            }
            const UInt64 value =
                PlistDetail::ReadBigEndian(context.data + offset, context.referenceSize);
            if (value >= context.objectCount)
            {
                return false;
            }
            index = static_cast<SizeType>(value);
            return true;
        }

        /// <summary>读取长度字段（0xF 时后跟一个整数对象）。</summary>
        /// <param name="context">上下文。</param>
        /// <param name="offset">长度字段起始偏移（调用后被推进）。</param>
        /// <param name="nibble">标记里的低 4 位。</param>
        /// <param name="value">输出长度。</param>
        /// <returns>失败时 false。</returns>
        [[nodiscard]] static bool ReadLength(const BinaryContext& context, SizeType& offset,
                                             UInt32 nibble, SizeType& value)
        {
            if (nibble != 0x0Fu)
            {
                value = nibble;
                return true;
            }
            if (offset >= context.length)
            {
                return false;
            }
            const Byte marker = context.data[offset];
            if ((marker & 0xF0u) != 0x10u)
            {
                return false;
            }
            const SizeType byteCount = static_cast<SizeType>(1) << (marker & 0x0Fu);
            ++offset;
            if (byteCount > 8 || offset + byteCount > context.length)
            {
                return false;
            }
            const UInt64 raw = PlistDetail::ReadBigEndian(context.data + offset, byteCount);
            offset += byteCount;
            value = static_cast<SizeType>(raw);
            return true;
        }

        /// <summary>解码一个对象。</summary>
        /// <param name="context">上下文。</param>
        /// <param name="index">对象下标。</param>
        /// <param name="output">输出值。</param>
        /// <param name="depth">当前深度。</param>
        /// <returns>失败时 false。</returns>
        [[nodiscard]] static bool DecodeObject(const BinaryContext& context, SizeType index,
                                               PlistValue& output, SizeType depth)
        {
            if (depth > PlistDetail::MaxDepth)
            {
                return false;
            }
            SizeType offset = 0;
            if (!ObjectOffset(context, index, offset) || offset >= context.length)
            {
                return false;
            }
            const Byte marker = context.data[offset];
            ++offset;
            const UInt32 high = static_cast<UInt32>(marker >> 4);
            const UInt32 low = static_cast<UInt32>(marker & 0x0Fu);

            switch (high)
            {
                case 0x0u:
                    if (marker == 0x08u)
                    {
                        output = PlistValue::MakeBoolean(false);
                        return true;
                    }
                    if (marker == 0x09u)
                    {
                        output = PlistValue::MakeBoolean(true);
                        return true;
                    }
                    return false;   // 0x00 null / 0x0F fill 在 plist 里无意义
                case 0x1u:
                {
                    const SizeType byteCount = static_cast<SizeType>(1) << low;
                    if (byteCount > 8 || offset + byteCount > context.length)
                    {
                        return false;
                    }
                    const UInt64 raw = PlistDetail::ReadBigEndian(context.data + offset, byteCount);
                    Int64 value = 0;
                    if (byteCount == 8)
                    {
                        value = static_cast<Int64>(raw);
                    }
                    else
                    {
                        // 1/2/4 字节视为无符号，和 Apple 的编码习惯一致
                        value = static_cast<Int64>(raw);
                    }
                    output = PlistValue::MakeInteger(value);
                    return true;
                }
                case 0x2u:
                {
                    const SizeType byteCount = static_cast<SizeType>(1) << low;
                    if (offset + byteCount > context.length)
                    {
                        return false;
                    }
                    Float64 value = 0.0;
                    if (byteCount == 4)
                    {
                        const UInt32 raw = static_cast<UInt32>(
                            PlistDetail::ReadBigEndian(context.data + offset, 4));
                        Float32 single = 0.0f;
                        std::memcpy(&single, &raw, 4);
                        value = static_cast<Float64>(single);
                    }
                    else if (byteCount == 8)
                    {
                        const UInt64 raw = PlistDetail::ReadBigEndian(context.data + offset, 8);
                        std::memcpy(&value, &raw, 8);
                    }
                    else
                    {
                        return false;
                    }
                    output = PlistValue::MakeReal(value);
                    return true;
                }
                case 0x3u:
                {
                    if (marker != 0x33u || offset + 8 > context.length)
                    {
                        return false;
                    }
                    const UInt64 raw = PlistDetail::ReadBigEndian(context.data + offset, 8);
                    Float64 appleSeconds = 0.0;
                    std::memcpy(&appleSeconds, &raw, 8);
                    output = PlistValue::MakeDate(
                        appleSeconds + static_cast<Float64>(PlistDetail::AppleEpochOffset));
                    return true;
                }
                case 0x4u:
                {
                    SizeType count = 0;
                    if (!ReadLength(context, offset, low, count) ||
                        offset + count > context.length)
                    {
                        return false;
                    }
                    Collections::List<Byte> bytes;
                    bytes.Reserve(count);
                    for (SizeType position = 0; position < count; ++position)
                    {
                        bytes.PushBack(context.data[offset + position]);
                    }
                    output = PlistValue::MakeData(bytes);
                    return true;
                }
                case 0x5u:
                {
                    SizeType count = 0;
                    if (!ReadLength(context, offset, low, count) ||
                        offset + count > context.length)
                    {
                        return false;
                    }
                    output = PlistValue::MakeString(
                        String(reinterpret_cast<const char*>(context.data + offset), count));
                    return true;
                }
                case 0x6u:
                {
                    SizeType units = 0;
                    if (!ReadLength(context, offset, low, units) || units > context.length / 2 ||
                        offset + units * 2 > context.length)
                    {
                        return false;
                    }
                    output = PlistValue::MakeString(
                        PlistDetail::Utf16BeToUtf8(context.data + offset, units * 2));
                    return true;
                }
                case 0x8u:
                {
                    // UID：按整数保存（Apple 用它做 keyed archiver 的对象引用）
                    const SizeType byteCount = static_cast<SizeType>(low) + 1;
                    if (offset + byteCount > context.length)
                    {
                        return false;
                    }
                    output = PlistValue::MakeInteger(static_cast<Int64>(
                        PlistDetail::ReadBigEndian(context.data + offset, byteCount)));
                    return true;
                }
                case 0xAu:
                case 0xCu:
                {
                    SizeType count = 0;
                    if (!ReadLength(context, offset, low, count))
                    {
                        return false;
                    }
                    if (count > context.length)
                    {
                        return false;
                    }
                    PlistValue array = PlistValue::MakeArray();
                    for (SizeType position = 0; position < count; ++position)
                    {
                        SizeType childIndex = 0;
                        if (!ReadReference(context, offset + position * context.referenceSize,
                                           childIndex))
                        {
                            return false;
                        }
                        PlistValue element;
                        if (!DecodeObject(context, childIndex, element, depth + 1))
                        {
                            return false;
                        }
                        array.Add(element);
                    }
                    output = std::move(array);
                    return true;
                }
                case 0xDu:
                {
                    SizeType count = 0;
                    if (!ReadLength(context, offset, low, count))
                    {
                        return false;
                    }
                    if (count > context.length)
                    {
                        return false;
                    }
                    PlistValue dictionary = PlistValue::MakeDictionary();
                    for (SizeType position = 0; position < count; ++position)
                    {
                        SizeType keyIndex = 0;
                        SizeType valueIndex = 0;
                        if (!ReadReference(context, offset + position * context.referenceSize,
                                           keyIndex) ||
                            !ReadReference(context,
                                           offset + (count + position) * context.referenceSize,
                                           valueIndex))
                        {
                            return false;
                        }
                        PlistValue key;
                        PlistValue value;
                        if (!DecodeObject(context, keyIndex, key, depth + 1) ||
                            !DecodeObject(context, valueIndex, value, depth + 1))
                        {
                            return false;
                        }
                        if (key.Type() != PlistType::String)
                        {
                            return false;
                        }
                        dictionary.Set(key.AsString(), value);
                    }
                    output = std::move(dictionary);
                    return true;
                }
                default:
                    return false;
            }
        }

    public:
        /// <summary>禁用实例化，编解码都是静态函数。</summary>
        PropertyList() = delete;

        /// <summary>解析 XML plist。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出值；失败时不修改。</param>
        /// <param name="errorMessage">可选错误信息。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool TryParseXml(const StringView& text, PlistValue& output,
                                              String* errorMessage = nullptr)
        {
            const String source(text.Data() == nullptr ? "" : text.Data(), text.Length());
            XmlCursor cursor(source);
            PlistValue value;
            if (!cursor.ParseDocument(value))
            {
                if (errorMessage != nullptr)
                {
                    *errorMessage = cursor.Error();
                }
                return false;
            }
            output = std::move(value);
            return true;
        }

        /// <summary>序列化为 XML plist。</summary>
        /// <param name="value">根值。</param>
        /// <returns>完整 XML 文本。</returns>
        [[nodiscard]] static String WriteXml(const PlistValue& value)
        {
            String output;
            output.Append("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
            output.Append(String("<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
                                 "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"));
            output.Append("<plist version=\"1.0\">\n");
            WriteXmlValue(output, value, 0);
            output.Append("</plist>\n");
            return output;
        }

        /// <summary>解析二进制 plist（bplist00）。</summary>
        /// <param name="data">字节起点。</param>
        /// <param name="length">字节数。</param>
        /// <param name="output">输出值；失败时不修改。</param>
        /// <param name="errorMessage">可选错误信息。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool TryParseBinary(const void* data, SizeType length,
                                                 PlistValue& output, String* errorMessage = nullptr)
        {
            const Byte* bytes = static_cast<const Byte*>(data);
            if (bytes == nullptr || length < 8 + 32 ||
                std::memcmp(bytes, "bplist00", 8) != 0)
            {
                if (errorMessage != nullptr)
                {
                    *errorMessage = String("missing bplist00 signature");
                }
                return false;
            }
            const SizeType trailer = length - 32;
            BinaryContext context;
            context.data = bytes;
            context.length = length;
            context.offsetSize = bytes[trailer + 6];
            context.referenceSize = bytes[trailer + 7];
            const UInt64 objectCount = PlistDetail::ReadBigEndian(bytes + trailer + 8, 8);
            const UInt64 topObject = PlistDetail::ReadBigEndian(bytes + trailer + 16, 8);
            const UInt64 offsetTableOffset = PlistDetail::ReadBigEndian(bytes + trailer + 24, 8);
            if (context.offsetSize == 0 || context.offsetSize > 8 || context.referenceSize == 0 ||
                context.referenceSize > 8 || objectCount == 0 || objectCount > length ||
                topObject >= objectCount || offsetTableOffset >= length ||
                offsetTableOffset + objectCount * context.offsetSize > length)
            {
                if (errorMessage != nullptr)
                {
                    *errorMessage = String("corrupt bplist trailer");
                }
                return false;
            }
            context.objectCount = static_cast<SizeType>(objectCount);
            context.topObject = static_cast<SizeType>(topObject);
            context.offsetTableOffset = static_cast<SizeType>(offsetTableOffset);

            PlistValue value;
            if (!DecodeObject(context, context.topObject, value, 0))
            {
                if (errorMessage != nullptr)
                {
                    *errorMessage = String("corrupt bplist object table");
                }
                return false;
            }
            output = std::move(value);
            return true;
        }

        /// <summary>序列化为二进制 plist。</summary>
        /// <param name="value">根值。</param>
        /// <returns>字节序列（以 bplist00 开头）。</returns>
        [[nodiscard]] static Collections::List<Byte> WriteBinary(const PlistValue& value)
        {
            // 第一遍：把值摊平成对象列表（同一标量重复出现也各占一项，简化实现）
            Collections::List<PlistValue> objects;
            Collections::List<Collections::List<SizeType>> children;
            FlattenValue(value, objects, children);

            const SizeType objectCount = objects.Count();
            SizeType referenceSize = 1;
            while (referenceSize < 8 &&
                   (static_cast<UInt64>(objectCount) >> (referenceSize * 8)) != 0)
            {
                ++referenceSize;
            }
            if (objectCount > 0xFFFFFFFFull)
            {
                return Collections::List<Byte>();
            }

            // 第二遍：序列化对象体
            Collections::List<Byte> body;
            Collections::List<SizeType> offsets;
            offsets.Reserve(objectCount);
            // 头 8 字节先占位，最后填 "bplist00"
            for (SizeType index = 0; index < 8; ++index)
            {
                body.PushBack(0);
            }
            for (SizeType index = 0; index < objectCount; ++index)
            {
                offsets.PushBack(body.Count());
                EncodeObject(objects[index], children[index], body, referenceSize);
            }

            // 偏移表
            const SizeType offsetTableOffset = body.Count();
            SizeType offsetSize = 1;
            while (offsetSize < 8 && (static_cast<UInt64>(offsetTableOffset) >> (offsetSize * 8)) != 0)
            {
                ++offsetSize;
            }
            for (SizeType index = 0; index < objectCount; ++index)
            {
                PlistDetail::AppendBigEndian(body, static_cast<UInt64>(offsets[index]), offsetSize);
            }

            // 尾 32 字节
            for (SizeType index = 0; index < 6; ++index)
            {
                body.PushBack(0);
            }
            body.PushBack(static_cast<Byte>(offsetSize));
            body.PushBack(static_cast<Byte>(referenceSize));
            PlistDetail::AppendBigEndian(body, static_cast<UInt64>(objectCount), 8);
            PlistDetail::AppendBigEndian(body, 0, 8);   // 顶层对象恒为下标 0
            PlistDetail::AppendBigEndian(body, static_cast<UInt64>(offsetTableOffset), 8);

            // 回填头
            static const char signature[8] = {'b', 'p', 'l', 'i', 's', 't', '0', '0'};
            for (SizeType index = 0; index < 8; ++index)
            {
                body[index] = static_cast<Byte>(signature[index]);
            }
            return body;
        }

    private:
        /// <summary>把值摊平成对象列表；根对象固定为下标 0。</summary>
        /// <param name="value">值。</param>
        /// <param name="objects">对象列表。</param>
        /// <param name="children">子对象下标表（与对象列表平行）。</param>
        static void FlattenValue(const PlistValue& value, Collections::List<PlistValue>& objects,
                                 Collections::List<Collections::List<SizeType>>& children)
        {
            objects.PushBack(value);
            children.PushBack(Collections::List<SizeType>());
            const SizeType selfIndex = objects.Count() - 1;

            if (value.Type() == PlistType::Array)
            {
                for (SizeType index = 0; index < value.Count(); ++index)
                {
                    const SizeType childIndex = objects.Count();
                    children[selfIndex].PushBack(childIndex);
                    FlattenValue(value[index], objects, children);
                }
                return;
            }
            if (value.Type() != PlistType::Dictionary)
            {
                return;
            }
            // 字典的引用表是"先全部键、再全部值"，所以键和值分两轮摊平，
            // 否则解码端会把值当成键去查（最典型的 bplist 实现错误）
            for (SizeType index = 0; index < value.Count(); ++index)
            {
                const SizeType keyIndex = objects.Count();
                children[selfIndex].PushBack(keyIndex);
                FlattenValue(PlistValue::MakeString(value.KeyAt(index)), objects, children);
            }
            for (SizeType index = 0; index < value.Count(); ++index)
            {
                const SizeType valueIndex = objects.Count();
                children[selfIndex].PushBack(valueIndex);
                FlattenValue(value.ValueAt(index), objects, children);
            }
        }

        /// <summary>编码单个对象体。</summary>
        /// <param name="value">值。</param>
        /// <param name="children">子对象下标（数组/字典用）。</param>
        /// <param name="output">输出字节。</param>
        /// <param name="referenceSize">对象引用宽度。</param>
        static void EncodeObject(const PlistValue& value,
                                 const Collections::List<SizeType>& children,
                                 Collections::List<Byte>& output, SizeType referenceSize)
        {
            switch (value.Type())
            {
                case PlistType::Boolean:
                    output.PushBack(value.AsBoolean() ? 0x09u : 0x08u);
                    break;
                case PlistType::Integer:
                {
                    const Int64 integer = value.AsInteger();
                    SizeType byteCount = 8;
                    if (integer >= 0 && integer <= 0xFF)
                    {
                        byteCount = 1;
                    }
                    else if (integer > 0xFF && integer <= 0xFFFF)
                    {
                        byteCount = 2;
                    }
                    else if (integer > 0xFFFF && integer <= 0xFFFFFFFFll)
                    {
                        byteCount = 4;
                    }
                    SizeType log = 0;
                    while ((static_cast<SizeType>(1) << log) < byteCount)
                    {
                        ++log;
                    }
                    output.PushBack(static_cast<Byte>(0x10u | log));
                    PlistDetail::AppendBigEndian(output, static_cast<UInt64>(integer), byteCount);
                    break;
                }
                case PlistType::Real:
                {
                    output.PushBack(0x23u);
                    Float64 number = value.AsReal();
                    UInt64 bits = 0;
                    std::memcpy(&bits, &number, 8);
                    PlistDetail::AppendBigEndian(output, bits, 8);
                    break;
                }
                case PlistType::Date:
                {
                    output.PushBack(0x33u);
                    const Float64 appleSeconds =
                        value.AsDate() - static_cast<Float64>(PlistDetail::AppleEpochOffset);
                    UInt64 bits = 0;
                    std::memcpy(&bits, &appleSeconds, 8);
                    PlistDetail::AppendBigEndian(output, bits, 8);
                    break;
                }
                case PlistType::Data:
                {
                    const Collections::List<Byte>& bytes = value.AsData();
                    WriteMarkerLength(output, 0x40u, bytes.Count());
                    for (SizeType index = 0; index < bytes.Count(); ++index)
                    {
                        output.PushBack(bytes[index]);
                    }
                    break;
                }
                case PlistType::String:
                {
                    const String& text = value.AsString();
                    bool ascii = true;
                    for (SizeType index = 0; index < text.Length() && ascii; ++index)
                    {
                        if (static_cast<unsigned char>(text[index]) >= 0x80u)
                        {
                            ascii = false;
                        }
                    }
                    if (ascii)
                    {
                        WriteMarkerLength(output, 0x50u, text.Length());
                        for (SizeType index = 0; index < text.Length(); ++index)
                        {
                            output.PushBack(static_cast<Byte>(text[index]));
                        }
                    }
                    else
                    {
                        Collections::List<Byte> utf16;
                        PlistDetail::Utf8ToUtf16Be(text, utf16);
                        WriteMarkerLength(output, 0x60u, utf16.Count() / 2);
                        for (SizeType index = 0; index < utf16.Count(); ++index)
                        {
                            output.PushBack(utf16[index]);
                        }
                    }
                    break;
                }
                case PlistType::Array:
                {
                    WriteMarkerLength(output, 0xA0u, children.Count());
                    for (SizeType index = 0; index < children.Count(); ++index)
                    {
                        PlistDetail::AppendBigEndian(output, static_cast<UInt64>(children[index]),
                                                     referenceSize);
                    }
                    break;
                }
                default:
                {
                    // 字典：children 里前半是键、后半是值
                    const SizeType count = children.Count() / 2;
                    WriteMarkerLength(output, 0xD0u, count);
                    for (SizeType index = 0; index < children.Count(); ++index)
                    {
                        PlistDetail::AppendBigEndian(output, static_cast<UInt64>(children[index]),
                                                     referenceSize);
                    }
                    break;
                }
            }
        }

        /// <summary>写标记字节与长度（≥15 时用整数对象扩展）。</summary>
        /// <param name="output">输出字节。</param>
        /// <param name="base">标记高 4 位（已左移好）。</param>
        /// <param name="count">数量。</param>
        static void WriteMarkerLength(Collections::List<Byte>& output, Byte base, SizeType count)
        {
            if (count < 15)
            {
                output.PushBack(static_cast<Byte>(base | static_cast<Byte>(count)));
                return;
            }
            output.PushBack(static_cast<Byte>(base | 0x0Fu));
            SizeType byteCount = 1;
            while (byteCount < 8 && (static_cast<UInt64>(count) >> (byteCount * 8)) != 0)
            {
                ++byteCount;
            }
            SizeType log = 0;
            while ((static_cast<SizeType>(1) << log) < byteCount)
            {
                ++log;
            }
            output.PushBack(static_cast<Byte>(0x10u | log));
            PlistDetail::AppendBigEndian(output, static_cast<UInt64>(count), byteCount);
        }
    };
}  // namespace ASL::Formats::PropertyList
