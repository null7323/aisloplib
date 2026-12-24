#pragma once

// ============================================================================
//  ASL/Resources/ResourceBundle.h
//  多区域资源包、参数格式化与二进制持久化
//
//  本头与 ResourceManager.h 互补：ResourceManager 负责单组资源的按链查找与
//  JSON 载入；这里提供多区域包的统一容器、{0}/{name} 占位符格式化，以及
//  可被截断/损坏输入检验的 "ASLRES1" 二进制格式。
//
//  二进制布局（所有整数为 4 字节小端）：
//    "ASLRES1" | cultureCount
//    [ cultureLen cultureUTF8 entryCount
//      [ keyLen keyUTF8 valueLen valueUTF8 ] ... ] ...
// ============================================================================

#include "ResourceManager.h"

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../IO/File.h"
#include "../String.h"

namespace ASL::Resources
{
    namespace Detail
    {
        /// <summary>取 culture 的父级：从末尾截断最后一个 '-' 或 '_' 及其后内容，无分隔段时返回空串。</summary>
        /// <param name="culture">待截断的区域名。</param>
        /// <returns>父级区域名；本身没有分隔段时为空字符串。</returns>
        inline String ParentCultureOf(const String& culture)
        {
            for (SizeType i = culture.Length(); i > 0; --i)
            {
                if (culture[i - 1] == '-' || culture[i - 1] == '_')
                {
                    return culture.SubString(0, i - 1);
                }
            }
            return String();
        }

        /// <summary>在区域回退链中判重；链元素按包含关系严格缩短，重复项只可能来自畸形输入。</summary>
        inline bool ChainContains(const Collections::List<String>& chain, const String& value)
        {
            for (SizeType i = 0; i < chain.Count(); ++i)
            {
                if (chain[i] == value)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>判断末段是否为地区段：两位大写字母（ISO 3166）或三位数字（UN M.49）。</summary>
        inline bool IsRegionSegment(const String& segment)
        {
            if (segment.Length() == 2)
            {
                return segment[0] >= 'A' && segment[0] <= 'Z' &&
                       segment[1] >= 'A' && segment[1] <= 'Z';
            }
            if (segment.Length() == 3)
            {
                return segment[0] >= '0' && segment[0] <= '9' &&
                       segment[1] >= '0' && segment[1] <= '9' &&
                       segment[2] >= '0' && segment[2] <= '9';
            }
            return false;
        }
    }  // namespace Detail

    class ResourceBinary;

    // ========================================================================
    //  CultureInfoLite
    // ========================================================================
    class CultureInfoLite final
    {
    private:
        /// <summary>原始区域名，空串表示不变文化。</summary>
        String name;

    public:
        /// <summary>用区域名构造；不做合法性裁剪，非法名仍可按段规则生成回退链。</summary>
        /// <param name="name">形如 "zh-Hans-CN"、"en-US" 或空串。</param>
        explicit CultureInfoLite(const String& name)
            : name(name)
        {
        }

        /// <summary>返回构造时传入的原始区域名。</summary>
        [[nodiscard]] String Name() const noexcept
        {
            return name;
        }

        /// <summary>去掉地区段后的中性区域名；末段不是地区（如脚本 Hans）时保持原样。</summary>
        [[nodiscard]] String NeutralName() const
        {
            if (name.IsEmpty())
            {
                return String();
            }
            const SizeType lastDash = name.LastIndexOf('-');
            if (lastDash == InvalidIndex)
            {
                return name;
            }
            const String lastSegment = name.SubString(lastDash + 1);
            return Detail::IsRegionSegment(lastSegment) ? name.SubString(0, lastDash) : name;
        }

        /// <summary>取第一段语言码；空串返回空串。</summary>
        [[nodiscard]] String Language() const
        {
            const SizeType firstDash = name.IndexOf('-');
            return firstDash == InvalidIndex ? name : name.SubString(0, firstDash);
        }

        /// <summary>生成由具体到一般的回退链，例如 zh-Hans-CN 得到
        /// ["zh-Hans-CN", "zh-Hans", "zh", ""]；结果去重且以不变文化收尾。</summary>
        [[nodiscard]] Collections::List<String> FallbackChain() const
        {
            Collections::List<String> chain;
            String current = name;
            while (true)
            {
                if (!Detail::ChainContains(chain, current))
                {
                    chain.Add(current);
                }
                if (current.IsEmpty())
                {
                    return chain;
                }
                current = Detail::ParentCultureOf(current);
            }
        }

        /// <summary>校验区域名：空串合法；其余必须以 '-' 分段，每段非空且只含字母或数字。</summary>
        [[nodiscard]] static bool IsWellFormed(const String& name)
        {
            if (name.IsEmpty())
            {
                return true;
            }
            SizeType segmentStart = 0;
            for (SizeType i = 0; i <= name.Length(); ++i)
            {
                if (i != name.Length() && name[i] != '-')
                {
                    const char c = name[i];
                    const bool isLetter = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
                    const bool isDigit = c >= '0' && c <= '9';
                    if (!isLetter && !isDigit)
                    {
                        return false;
                    }
                    continue;
                }
                if (i == segmentStart)
                {
                    return false;  // 空段：前导、尾部或连续 '-'
                }
                segmentStart = i + 1;
            }
            return true;
        }
    };

    // ========================================================================
    //  ResourceBundle
    // ========================================================================
    /// <summary>类型 <c>ResourceBundle</c>：职责与用法见下列公开成员。</summary>
    class ResourceBundle final
    {
    private:
        /// <summary>culture 字符串到资源集的映射；空 key 表示不变文化。</summary>
        Collections::Dictionary<String, ResourceSet> sets;

        friend class ResourceBinary;

    public:
        /// <summary>按 culture 注册资源集；同名 culture 以本次内容覆盖。</summary>
        /// <param name="culture">区域名，可为空串。</param>
        /// <param name="set">该区域下的键值集合。</param>
        void Add(const String& culture, const ResourceSet& set)
        {
            sets.InsertOrAssign(culture, set);
        }

        /// <summary>按 CultureInfoLite::FallbackChain 逐层查找；全部未命中时返回 false 且不修改 out。</summary>
        /// <param name="culture">起始区域名。</param>
        /// <param name="key">资源键。</param>
        /// <param name="out">命中时写入对应字符串。</param>
        /// <returns>找到返回 true，否则返回 false。</returns>
        [[nodiscard]] bool TryGetString(const String& culture, const String& key, String& out) const
        {
            const Collections::List<String> chain = CultureInfoLite(culture).FallbackChain();
            for (SizeType i = 0; i < chain.Count(); ++i)
            {
                const ResourceSet* set = sets.TryGetValue(chain[i]);
                if (set == nullptr)
                {
                    continue;
                }
                String value;
                if (set->TryGetValue(key, value))
                {
                    out = value;
                    return true;
                }
            }
            return false;
        }

        /// <summary>查找资源，未命中时返回调用方提供的兜底字符串。</summary>
        [[nodiscard]] String GetStringOrDefault(const String& culture, const String& key,
                                                const String& fallback) const
        {
            String value;
            return TryGetString(culture, key, value) ? value : fallback;
        }

        /// <summary>判断按回退链能否取到指定键（包括不变文化层）。</summary>
        [[nodiscard]] bool Contains(const String& culture, const String& key) const
        {
            String ignored;
            return TryGetString(culture, key, ignored);
        }

        /// <summary>返回已注册的资源集个数。</summary>
        [[nodiscard]] SizeType CultureCount() const noexcept
        {
            return sets.Count();
        }

        /// <summary>返回按字典序排列的全部 culture 名。</summary>
        [[nodiscard]] Collections::List<String> Cultures() const
        {
            Collections::List<String> cultures;
            for (auto it = sets.Begin(); it != sets.End(); ++it)
            {
                cultures.Add(it->First);
            }
            cultures.Sort();
            return cultures;
        }

        /// <summary>清空全部区域资源集，对象可继续使用。</summary>
        void Clear() noexcept
        {
            sets.Clear();
        }

        /// <summary>父级区域规则，与 ResourceManager 的 ParentCulture 对齐（支持 '-' 与 '_'）。</summary>
        [[nodiscard]] static String ParentCulture(const String& culture)
        {
            return Detail::ParentCultureOf(culture);
        }
    };

    // ========================================================================
    //  ResourceFormatter
    // ========================================================================
    /// <summary>类型 <c>ResourceFormatter</c>：职责与用法见下列公开成员。</summary>
    class ResourceFormatter final
    {
    private:
        /// <summary>把 [open, close) 内的 ASCII 数字解析为非负索引；非数字或溢出均视为失败。</summary>
        static bool ParseIndex(const String& pattern, SizeType open, SizeType close, SizeType& index)
        {
            if (close <= open)
            {
                return false;
            }
            UInt64 value = 0;
            for (SizeType i = open; i < close; ++i)
            {
                const char c = pattern[i];
                if (c < '0' || c > '9')
                {
                    return false;
                }
                value = value * 10 + static_cast<UInt64>(c - '0');
                if (value > static_cast<UInt64>(InvalidIndex))
                {
                    return false;
                }
            }
            index = static_cast<SizeType>(value);
            return true;
        }

    public:
        /// <summary>逐字符展开 {0}/{1} 占位符；"{{" 与 "}}" 输出字面大括号且不会被二次扫描。</summary>
        /// <param name="pattern">含占位符的模板。</param>
        /// <param name="arguments">按索引排列的替换值。</param>
        /// <param name="out">写入展开结果；缺参数或越界时保留原占位符文本。</param>
        /// <returns>所有占位符都有对应参数且无未闭合括号时返回 true。</returns>
        static bool TryFormat(const String& pattern, const Collections::List<String>& arguments, String& out)
        {
            out.Clear();
            out.Reserve(pattern.Length());
            bool success = true;
            const SizeType length = pattern.Length();
            SizeType i = 0;
            while (i < length)
            {
                const char current = pattern[i];
                if (current == '{' && i + 1 < length && pattern[i + 1] == '{')
                {
                    out.PushBack('{');
                    i += 2;
                    continue;
                }
                if (current == '{')
                {
                    SizeType close = i + 1;
                    while (close < length && pattern[close] != '}')
                    {
                        ++close;
                    }
                    if (close == length)
                    {
                        while (i < length)
                        {
                            out.PushBack(pattern[i]);
                            ++i;
                        }
                        success = false;
                        break;
                    }
                    SizeType index = 0;
                    if (ParseIndex(pattern, i + 1, close, index) && index < arguments.Count())
                    {
                        out = out + arguments[index];
                    }
                    else
                    {
                        for (SizeType k = i; k <= close; ++k)
                        {
                            out.PushBack(pattern[k]);
                        }
                        success = false;
                    }
                    i = close + 1;
                    continue;
                }
                if (current == '}' && i + 1 < length && pattern[i + 1] == '}')
                {
                    out.PushBack('}');
                    i += 2;
                    continue;
                }
                out.PushBack(current);
                ++i;
            }
            return success;
        }

        /// <summary>调用 TryFormat 展开模板；失败时仍返回已写出的、保留原占位符的结果。</summary>
        [[nodiscard]] static String Format(const String& pattern, const Collections::List<String>& arguments)
        {
            String result;
            (void)TryFormat(pattern, arguments, result);
            return result;
        }

        /// <summary>按 {name} 展开命名占位符；转义规则与 TryFormat 相同，未知名字原样保留。</summary>
        /// <param name="pattern">含命名占位符的模板。</param>
        /// <param name="arguments">名字到替换值的映射。</param>
        /// <param name="out">写入展开结果。</param>
        /// <returns>全部名字都能解析且无未闭合括号时返回 true。</returns>
        static bool TryFormatNamed(const String& pattern,
                                   const Collections::Dictionary<String, String>& arguments,
                                   String& out)
        {
            out.Clear();
            out.Reserve(pattern.Length());
            bool success = true;
            const SizeType length = pattern.Length();
            SizeType i = 0;
            while (i < length)
            {
                const char current = pattern[i];
                if (current == '{' && i + 1 < length && pattern[i + 1] == '{')
                {
                    out.PushBack('{');
                    i += 2;
                    continue;
                }
                if (current == '{')
                {
                    SizeType close = i + 1;
                    while (close < length && pattern[close] != '}')
                    {
                        ++close;
                    }
                    if (close == length)
                    {
                        while (i < length)
                        {
                            out.PushBack(pattern[i]);
                            ++i;
                        }
                        success = false;
                        break;
                    }
                    const String name = pattern.SubString(i + 1, close - i - 1);
                    String value;
                    if (!name.IsEmpty() && arguments.TryGetValue(name, value))
                    {
                        out = out + value;
                    }
                    else
                    {
                        for (SizeType k = i; k <= close; ++k)
                        {
                            out.PushBack(pattern[k]);
                        }
                        success = false;
                    }
                    i = close + 1;
                    continue;
                }
                if (current == '}' && i + 1 < length && pattern[i + 1] == '}')
                {
                    out.PushBack('}');
                    i += 2;
                    continue;
                }
                out.PushBack(current);
                ++i;
            }
            return success;
        }
    };

    // ========================================================================
    //  ResourceBinary
    // ========================================================================
    /// <summary>类型 <c>ResourceBinary</c>：职责与用法见下列公开成员。</summary>
    class ResourceBinary final
    {
    private:
        static constexpr const char* Magic = "ASLRES1";
        static constexpr SizeType MagicLength = 7;
        static constexpr SizeType LengthFieldSize = 4;

        /// <summary>把 32 位无符号整数按小端追加到字节流。</summary>
        static void AppendUInt32(Collections::List<UInt8>& bytes, UInt32 value)
        {
            bytes.Add(static_cast<UInt8>(value & 0xFFu));
            bytes.Add(static_cast<UInt8>((value >> 8) & 0xFFu));
            bytes.Add(static_cast<UInt8>((value >> 16) & 0xFFu));
            bytes.Add(static_cast<UInt8>((value >> 24) & 0xFFu));
        }

        /// <summary>从字节流指定偏移读取小端 32 位无符号整数；调用方须保证范围有效。</summary>
        [[nodiscard]] static UInt32 ReadUInt32(const UInt8* data, SizeType offset) noexcept
        {
            return static_cast<UInt32>(data[offset]) |
                   (static_cast<UInt32>(data[offset + 1]) << 8) |
                   (static_cast<UInt32>(data[offset + 2]) << 16) |
                   (static_cast<UInt32>(data[offset + 3]) << 24);
        }

        /// <summary>把一段 UTF-8 字节原样追加；String 的内部表示即 UTF-8 字节序列。</summary>
        static void AppendText(Collections::List<UInt8>& bytes, const String& text)
        {
            const char* source = text.CStr();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                bytes.Add(static_cast<UInt8>(source[i]));
            }
        }

        /// <summary>严格校验 UTF-8 片段：拒绝非法首字节、截断序列、续接字节错位、代理区与超范围码点。</summary>
        [[nodiscard]] static bool IsValidUtf8(const UInt8* data, SizeType length) noexcept
        {
            SizeType i = 0;
            while (i < length)
            {
                const UInt8 lead = data[i];
                if (lead < 0x80u)
                {
                    ++i;
                    continue;
                }
                SizeType extra = 0;
                UInt32 codePoint = 0;
                if (lead >= 0xC2u && lead <= 0xDFu)
                {
                    extra = 1;
                    codePoint = lead & 0x1Fu;
                }
                else if (lead >= 0xE0u && lead <= 0xEFu)
                {
                    extra = 2;
                    codePoint = lead & 0x0Fu;
                }
                else if (lead >= 0xF0u && lead <= 0xF4u)
                {
                    extra = 3;
                    codePoint = lead & 0x07u;
                }
                else
                {
                    return false;
                }
                if (extra >= length - i)
                {
                    return false;
                }
                for (SizeType j = 1; j <= extra; ++j)
                {
                    const UInt8 continuation = data[i + j];
                    if ((continuation & 0xC0u) != 0x80u)
                    {
                        return false;
                    }
                    codePoint = (codePoint << 6) | (continuation & 0x3Fu);
                }
                if (extra == 2 && (codePoint < 0x800u ||
                    (codePoint >= 0xD800u && codePoint <= 0xDFFFu)))
                {
                    return false;
                }
                if (extra == 3 && (codePoint < 0x10000u || codePoint > 0x10FFFFu))
                {
                    return false;
                }
                i += extra + 1;
            }
            return true;
        }

        /// <summary>读取一个带长度前缀的 UTF-8 字段，并同步推进游标。</summary>
        static bool ReadTextField(const UInt8* data, SizeType size, SizeType& offset,
                                  String& field, const char* fieldName, String& error)
        {
            if (size - offset < LengthFieldSize)
            {
                error = String("truncated length field for ") + fieldName;
                return false;
            }
            const UInt32 length = ReadUInt32(data, offset);
            offset += LengthFieldSize;
            if (static_cast<UInt64>(length) > static_cast<UInt64>(size - offset))
            {
                error = String(fieldName) + String(" length exceeds remaining bytes");
                return false;
            }
            if (!IsValidUtf8(data + offset, length))
            {
                error = String("invalid UTF-8 in ") + fieldName;
                return false;
            }
            field = String(reinterpret_cast<const char*>(data + offset), length);
            offset += length;
            return true;
        }

    public:
        /// <summary>把资源包序列化为内存字节流，culture 与键按字典序输出以保证结果确定。</summary>
        /// <param name="bundle">待序列化的资源包。</param>
        /// <param name="bytes">输出字节流；调用前先清空。</param>
        /// <returns>长度字段未溢出时返回 true。</returns>
        static bool Serialize(const ResourceBundle& bundle, Collections::List<UInt8>& bytes)
        {
            bytes.Clear();
            for (SizeType i = 0; i < MagicLength; ++i)
            {
                bytes.Add(static_cast<UInt8>(Magic[i]));
            }
            const Collections::List<String> cultures = bundle.Cultures();
            if (cultures.Count() > static_cast<SizeType>(0xFFFFFFFFull))
            {
                return false;
            }
            AppendUInt32(bytes, static_cast<UInt32>(cultures.Count()));

            for (SizeType c = 0; c < cultures.Count(); ++c)
            {
                const String& culture = cultures[c];
                const ResourceSet* set = bundle.sets.TryGetValue(culture);
                if (set == nullptr)
                {
                    return false;
                }
                if (culture.Length() > static_cast<SizeType>(0xFFFFFFFFull))
                {
                    return false;
                }
                AppendUInt32(bytes, static_cast<UInt32>(culture.Length()));
                AppendText(bytes, culture);

                const Collections::Dictionary<String, String>& entries = set->Entries();
                if (entries.Count() > static_cast<SizeType>(0xFFFFFFFFull))
                {
                    return false;
                }
                AppendUInt32(bytes, static_cast<UInt32>(entries.Count()));
                for (auto it = entries.Begin(); it != entries.End(); ++it)
                {
                    const String& key = it->First;
                    const String& value = it->Second;
                    if (key.Length() > static_cast<SizeType>(0xFFFFFFFFull) ||
                        value.Length() > static_cast<SizeType>(0xFFFFFFFFull))
                    {
                        return false;
                    }
                    AppendUInt32(bytes, static_cast<UInt32>(key.Length()));
                    AppendText(bytes, key);
                    AppendUInt32(bytes, static_cast<UInt32>(value.Length()));
                    AppendText(bytes, value);
                }
            }
            return true;
        }

        /// <summary>从字节流还原资源包；任何字段越界、损坏或多余尾部都会给出具体 error。</summary>
        /// <param name="data">字节流起始地址。</param>
        /// <param name="size">字节流长度。</param>
        /// <param name="out">成功时写入还原出的资源包，失败时保持不变。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>校验通过返回 true。</returns>
        static bool Deserialize(const UInt8* data, SizeType size, ResourceBundle& out, String& error)
        {
            error.Clear();
            error.Reserve(size);
            if (data == nullptr || size < MagicLength)
            {
                error = String("input shorter than ASLRES1 magic");
                return false;
            }
            for (SizeType i = 0; i < MagicLength; ++i)
            {
                if (data[i] != static_cast<UInt8>(Magic[i]))
                {
                    error = String("bad magic: expected ASLRES1");
                    return false;
                }
            }

            SizeType offset = MagicLength;
            ResourceBundle restored;
            if (size - offset < LengthFieldSize)
            {
                error = String("truncated culture count");
                return false;
            }
            const UInt32 cultureCount = ReadUInt32(data, offset);
            offset += LengthFieldSize;

            for (UInt32 c = 0; c < cultureCount; ++c)
            {
                String culture;
                if (!ReadTextField(data, size, offset, culture, "culture", error))
                {
                    return false;
                }
                if (size - offset < LengthFieldSize)
                {
                    error = String("truncated entry count");
                    return false;
                }
                const UInt32 entryCount = ReadUInt32(data, offset);
                offset += LengthFieldSize;
                if (static_cast<UInt64>(entryCount) * 8u >
                    static_cast<UInt64>(size - offset))
                {
                    error = String("entry count exceeds remaining bytes");
                    return false;
                }

                ResourceSet set;
                for (UInt32 e = 0; e < entryCount; ++e)
                {
                    String key;
                    if (!ReadTextField(data, size, offset, key, "key", error))
                    {
                        return false;
                    }
                    String value;
                    if (!ReadTextField(data, size, offset, value, "value", error))
                    {
                        return false;
                    }
                    set.Add(key, value);
                }
                restored.Add(culture, set);
            }

            if (offset != size)
            {
                error = String("trailing bytes after resource bundle");
                return false;
            }
            out = restored;
            return true;
        }

        /// <summary>序列化后写入文件；序列化或写盘失败时返回 false 并写入 error。</summary>
        static bool Write(const ResourceBundle& bundle, const String& filePath, String& error)
        {
            error.Clear();
            Collections::List<UInt8> bytes;
            if (!Serialize(bundle, bytes))
            {
                error = String("resource bundle too large to serialize");
                return false;
            }
            if (!IO::File::WriteAllBytes(filePath, bytes.Data(), bytes.Count()))
            {
                error = String("cannot write resource file: ") + filePath;
                return false;
            }
            return true;
        }

        /// <summary>读取文件并反序列化；读盘失败或内容损坏时返回 false 并写入 error。</summary>
        static bool Read(const String& filePath, ResourceBundle& out, String& error)
        {
            error.Clear();
            Collections::List<ASL::Byte> bytes;
            if (!IO::File::ReadAllBytes(filePath, bytes))
            {
                error = String("cannot read resource file: ") + filePath;
                return false;
            }
            return Deserialize(reinterpret_cast<const UInt8*>(bytes.Data()), bytes.Count(), out, error);
        }
    };

    // ========================================================================
    //  ResourceFallbackChain
    // ========================================================================
    /// <summary>类型 <c>ResourceFallbackChain</c>：职责与用法见下列公开成员。</summary>
    class ResourceFallbackChain final
    {
    public:
        /// <summary>无需构造 CultureInfoLite 即可生成与其实例方法同语义的回退链。</summary>
        [[nodiscard]] static Collections::List<String> Build(const String& culture)
        {
            return CultureInfoLite(culture).FallbackChain();
        }
    };
}  // namespace ASL::Resources
