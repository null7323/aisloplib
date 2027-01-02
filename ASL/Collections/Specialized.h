#pragma once

// ============================================================================
//  ASL/Collections/Specialized.h
//  专用集合（对应 System.Collections.Specialized）
//
//  提供
//  --------------------------------------------------------------------------
//    BitVector32        —— 用一个 32 位整数存 32 个开关，或切成若干小节
//    NameValueCollection —— 一个键对应多个值（HTTP 头、查询串的天然结构）
//    StringCollection   —— 字符串列表的强类型别名
//    StringDictionary   —— 大小写不敏感的字符串字典
//    ListDictionary     —— 线性查找的小字典（元素很少时比哈希更省）
//    HybridDictionary   —— 小的时候用 ListDictionary，变大后自动换哈希表
//    OrderedDictionary  —— 既按插入顺序索引，又能按键查找
//
//  为什么还留着"老"集合
//  --------------------------------------------------------------------------
//  .NET 这些类型诞生于泛型之前，但它们的语义至今仍被广泛依赖：
//  比如 NameValueCollection 的"同键多值 + 逗号合并"就是 ASP.NET 查询串
//  的标准行为。这里保留同样的语义，只是内部用泛型容器实现。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "Dictionary.h"
#include "List.h"

#include <utility>

namespace ASL::Collections::Specialized
{
    // ========================================================================
    //  BitVector32
    // ========================================================================
    /// <summary>类型 <c>BitVector32</c>：职责与用法见下列公开成员。</summary>
    class BitVector32
    {
    public:
        /// <summary>位段：按掩码与位移定义一小段连续比特</summary>
        class Section
        {
        private:
            /// <summary>该位段在 32 位向量中的掩码，已左移到目标位置；0 是特殊值，表示“整值访问”。</summary>
            UInt16 mask;
            /// <summary>右移位数，即该段最低位在向量中的下标（0 到 31）。</summary>
            Int16 offset;

        public:
            /// <summary>构造“整值段”：掩码为 0、位移为 0。</summary>
            /// <remarks>
            /// 掩码为 0 时 <c>BitVector32::operator[]</c> 走特例分支，直接返回完整 32 位，
            /// 而不是按位与（否则结果恒为 0）。要访问整个向量时用这个默认构造。
            /// </remarks>
            Section() noexcept
                : mask(0)
                , offset(0)
            {}

            /// <summary>用给定掩码与位移直接构造位段。</summary>
            /// <param name="sectionMask">已左移到目标位置的掩码；应为连续的低位 1，本构造不做校验。</param>
            /// <param name="sectionOffset">该段最低位在向量中的下标，0 到 31；与掩码不匹配会导致读写错位。</param>
            /// <remarks>除非确有需要，优先用 <c>CreateSection</c> 生成，避免掩码与位移不自洽。</remarks>
            Section(UInt16 sectionMask, Int16 sectionOffset) noexcept
                : mask(sectionMask)
                , offset(sectionOffset)
            {}

            /// <summary>读取位段的掩码。</summary>
            /// <returns>掩码值；0 表示该段是“整值段”（由默认构造产生）。</returns>
            [[nodiscard]] UInt16 Mask() const noexcept
            {
                return mask;
            }

            /// <summary>读取位段的右移位数。</summary>
            /// <returns>该段最低位在 32 位向量中的下标，0 到 31。</returns>
            [[nodiscard]] Int16 Offset() const noexcept
            {
                return offset;
            }

            /// <summary>由"最大值"推导掩码：maxValue = 7 → 3 位</summary>
            /// <param name="maxValue">该段需要容纳的最大值，取值范围 1 到 32767；0 或负数抛 <c>ArgumentOutOfRangeException</c>。</param>
            /// <returns>从第 0 位起、位宽恰好能表示 0 到 <paramref name="maxValue"/> 的连续低位数。</returns>
            /// <remarks>
            /// 位宽 = 能表示 0 到 <c>maxValue</c> 的最少位数，例如 1 需要 1 位、7 需要 3 位、8 需要 4 位；
            /// 参数类型是 <c>Int16</c>，所以最多只能得到 15 位的段。掩码是连续的低位 1，位移恒为 0。
            /// </remarks>
            [[nodiscard]] static Section CreateSection(Int16 maxValue)
            {
                if (maxValue < 1)
                {
                    Runtime::ThrowHelpers::ThrowArgumentOutOfRange("maxValue");
                }
                UInt16 bits = 1;
                while (bits <= static_cast<UInt16>(maxValue) && bits != 0)
                {
                    bits = static_cast<UInt16>(bits << 1);
                }
                if (bits == 0)
                {
                    Runtime::ThrowHelpers::ThrowArgumentOutOfRange("maxValue");
                }
                return Section(static_cast<UInt16>(bits - 1), 0);
            }

            /// <summary>在已有位段之后再切一段（自动跳过已占用位）</summary>
            /// <param name="maxValue">新段要容纳的最大值，语义同单参数版本；1 到 32767，越界抛 <c>ArgumentOutOfRangeException</c>。</param>
            /// <param name="previous">
            /// 前一个位段，新段紧接它之后；应来自 <c>CreateSection</c>（掩码为连续低位 1），
            /// 否则“已占用位数”会被算错。传默认构造的整值段（掩码 0）等价于从第 0 位开始。
            /// </param>
            /// <returns>掩码已左移、位移为前一占用位数的新位段。</returns>
            /// <remarks>
            /// 新段总占用位数超过 16 位时抛 <c>ArgumentOutOfRangeException</c>（底层掩码是 <c>UInt16</c>）；
            /// 也就是说单个向量最多容纳 16 位的“有效载荷”，不是 32 位。
            /// </remarks>
            [[nodiscard]] static Section CreateSection(Int16 maxValue, const Section& previous)
            {
                Section created = CreateSection(maxValue);
                Int16 offset = static_cast<Int16>(previous.Offset() + BitCount(previous.Mask()));
                UInt32 shifted = static_cast<UInt32>(created.Mask()) << offset;
                if (shifted > 0xFFFF)
                {
                    Runtime::ThrowHelpers::ThrowArgumentOutOfRange("maxValue");
                }
                return Section(static_cast<UInt16>(shifted), offset);
            }

        private:
            /// <summary>数出掩码占用的位数：即最高置位的位置（掩码为 0 时返回 0）。</summary>
            /// <param name="value">掩码值；只有“连续低位 1”时才等于位数，其它形状会把空洞算进去。</param>
            /// <returns>0 到 16 之间的位数。</returns>
            /// <remarks>逐位右移计数，O(位数)；仅用于 <c>CreateSection</c> 内部推算下一个段的位移。</remarks>
            [[nodiscard]] static Int16 BitCount(UInt16 value) noexcept
            {
                Int16 count = 0;
                while (value != 0)
                {
                    value = static_cast<UInt16>(value >> 1);
                    ++count;
                }
                return count;
            }
        };

    private:
        /// <summary>32 位存储本体；所有位段都只是对它的掩码视图。</summary>
        UInt32 bits;

    public:
        /// <summary>构造全 0 的位向量（32 个开关全部关闭）。</summary>
        BitVector32() noexcept
            : bits(0)
        {}

        /// <summary>用给定初值构造位向量，便于从序列化的整数恢复状态。</summary>
        /// <param name="initial">按位解释的初值；不会做任何掩码或校验，原样保存。</param>
        explicit BitVector32(UInt32 initial) noexcept
            : bits(initial)
        {}

        /// <summary>读取完整的 32 位原始值。</summary>
        /// <returns>当前向量的位模式，适合整体持久化或与 <c>BitVector32(initial)</c> 配对使用。</returns>
        [[nodiscard]] UInt32 Data() const noexcept
        {
            return bits;
        }

        /// <summary>整个 32 位向量当作一个"位段"</summary>
        /// <returns>掩码为 <c>0xFFFF</c>、位移为 0 的位段。</returns>
        /// <remarks>
        /// 与 .NET 有差异：.NET 的 <c>CreateMask()</c> 返回掩码 0，从而覆盖全部 32 位；
        /// 本实现返回 <c>0xFFFF</c>，只覆盖低 16 位。要读写完整 32 位，请用默认构造的 <c>Section</c>
        /// （掩码 0 时按整值处理），或直接调用 <c>Data()</c>。
        /// </remarks>
        [[nodiscard]] static Section CreateMask() noexcept
        {
            return Section(0xFFFF, 0);
        }

        /// <summary>按位下标读取单个开关。</summary>
        /// <param name="bit">位下标，0 是最低位；必须在 0 到 31 之间，否则抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <returns>该位为 1 时 true。</returns>
        [[nodiscard]] bool operator[](Int32 bit) const
        {
            if (bit < 0 || bit >= 32)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("bit");
            }
            return (bits & (1u << bit)) != 0;
        }

        /// <summary>以位下标访问：`vector[3] = true`</summary>
        /// <param name="bit">位下标，0 是最低位；越界（小于 0 或不小于 32）抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <returns>该位为 1 时 true；行为与 <c>operator[](Int32)</c> 完全一致，只是名字更直白。</returns>
        [[nodiscard]] bool GetBit(Int32 bit) const
        {
            return (*this)[bit];
        }

        /// <summary>按位下标写入单个开关，其余位保持不变。</summary>
        /// <param name="bit">位下标，0 是最低位；必须在 0 到 31 之间，否则抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <param name="value">true 置 1，false 清 0。</param>
        void SetBit(Int32 bit, bool value)
        {
            if (bit < 0 || bit >= 32)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("bit");
            }
            UInt32 mask = 1u << bit;
            bits = value ? (bits | mask) : (bits & ~mask);
        }

        /// <summary>按位段读写</summary>
        /// <param name="section">位段，一般由 <c>Section::CreateSection</c> 链式生成；传默认构造的段（掩码 0）表示整值访问。</param>
        /// <returns>
        /// 该段的值 = 按位与掩码后右移位移。掩码为 0 时直接返回完整 32 位并按 <c>Int32</c> 解释，
        /// 因此最高位为 1 时会得到负数。
        /// </returns>
        /// <remarks>不做越界检查，位移与掩码不自洽时读到的是错位数据；本函数为 O(1) 且不可抛异常。</remarks>
        [[nodiscard]] Int32 operator[](const Section& section) const noexcept
        {
            if (section.Mask() == 0)
            {
                return static_cast<Int32>(bits);
            }
            return static_cast<Int32>((bits & section.Mask()) >> section.Offset());
        }

        /// <summary>把一个值写进位段：段内按掩码写入，段外的位保持不变。</summary>
        /// <param name="section">目标位段，通常由 <c>Section::CreateSection</c> 生成；掩码为 0 时退化为整体覆盖。</param>
        /// <param name="value">
        /// 要写入的值，必须落在 0 到该段可表示的最大值（掩码右移位移后的结果）之间；
        /// 掩码为 0 时按完整 32 位解释，负数会以补码形式整体写入。
        /// </param>
        /// <remarks>
        /// 段内越界（负数或超出段宽）抛 <c>ArgumentOutOfRangeException</c>，不会静默截断——与手工位运算不同，
        /// 可用来尽早暴露配置错误。整体覆盖分支不做任何范围检查。
        /// </remarks>
        void SetSection(const Section& section, Int32 value)
        {
            if (section.Mask() == 0)
            {
                bits = static_cast<UInt32>(value);
                return;
            }
            UInt32 maximum = section.Mask() >> section.Offset();
            if (value < 0 || static_cast<UInt32>(value) > maximum)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("value");
            }
            bits = (bits & ~static_cast<UInt32>(section.Mask())) |
                   ((static_cast<UInt32>(value) << section.Offset()) & section.Mask());
        }

        /// <summary>把向量渲染成 32 个字符的 0/1 串，最高位在左、最低位在右。</summary>
        /// <returns>定长 32 字符的字符串，例如全 0 时为 32 个 <c>'0'</c>；仅用于显示与调试。</returns>
        /// <remarks>每次调用都会新建 <c>StringBuilder</c>，不要放在热路径；输出格式与 .NET 的 <c>BitVector32.ToString()</c> 一致。</remarks>
        [[nodiscard]] String ToString() const
        {
            // 与 .NET 一致：从最高位到最低位输出 0/1
            StringBuilder builder;
            for (Int32 bit = 31; bit >= 0; --bit)
            {
                builder.Append(((bits >> bit) & 1u) != 0 ? '1' : '0');
            }
            return builder.ToStringMove();
        }
    };

    namespace Implementation
    {
        /// <summary>大小写不敏感的键：统一转成小写，避免每次比较都转换</summary>
        /// <param name="key">原始键，可含任意字节；不会被修改。</param>
        /// <returns>仅把 ASCII 大写字母 <c>A</c>~<c>Z</c> 换成小写后的新字符串。</returns>
        /// <remarks>
        /// 只处理 ASCII：非 ASCII 字符（中文、带重音的拉丁字母等）原样保留，因此“大小写不敏感”对这些字符不成立。
        /// 与 .NET 用 <c>StringComparer.OrdinalIgnoreCase</c>/InvariantCulture 的行为并不等价，跨语言场景需自行归一化。
        /// 复杂度 O(n)，每次查找都会重新折叠（未缓存），键很多时是主要开销。
        /// </remarks>
        [[nodiscard]] inline String FoldKey(const String& key)
        {
            StringBuilder builder;
            const SizeType keyLength = key.Length();
            for (SizeType i = 0; i < keyLength; ++i)
            {
                char character = key[i];
                builder.Append((character >= 'A' && character <= 'Z')
                                   ? static_cast<char>(character - 'A' + 'a')
                                   : character);
            }
            return builder.ToStringMove();
        }
    }  // namespace Implementation

    // ========================================================================
    //  NameValueCollection
    // ========================================================================
    /// <summary>类型 <c>NameValueCollection</c>：职责与用法见下列公开成员。</summary>
    class NameValueCollection
    {
    private:
        /// <summary>每个键对应的值列表；.NET 的语义是"同键多值按逗号合并读取"</summary>
        struct Entry
        {
            String Key;                      ///< 首次出现时的原始大小写
            /// <summary>该键名下的全部值，按加入顺序排列；创建条目时总会带一个值，因此恒非空。</summary>
            List<String> Values;
        };

        /// <summary>条目列表，顺序即键首次插入的顺序；查找靠线性扫描，元素多时是主要开销。</summary>
        List<Entry> entries;
        /// <summary>键比较是否区分大小写；由构造函数决定，构造后不再变化。</summary>
        bool caseSensitive;

        /// <summary>定位键所在条目。</summary>
        /// <param name="name">要查找的键，可含任意字符；比较方式由 <c>caseSensitive</c> 决定。</param>
        /// <returns>条目下标；不存在时返回 <c>InvalidIndex</c>（即 <c>SizeType</c> 的最大值，不是 0）。</returns>
        /// <remarks>O(n) 线性扫描；大小写不敏感时每次比较都要重新折叠键，键很长时开销更明显。</remarks>
        [[nodiscard]] SizeType IndexOf(const String& name) const
        {
            if (caseSensitive)
            {
                const SizeType entriesCount = entries.Count();
                for (SizeType i = 0; i < entriesCount; ++i)
                {
                    if (entries[i].Key == name)
                    {
                        return i;
                    }
                }
                return InvalidIndex;
            }
            String folded = Implementation::FoldKey(name);
            const SizeType entriesCount = entries.Count();
            for (SizeType i = 0; i < entriesCount; ++i)
            {
                if (Implementation::FoldKey(entries[i].Key) == folded)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

    public:
        /// <summary>构造空集合，并指定键比较是否区分大小写。</summary>
        /// <param name="isCaseSensitive">
        /// true 表示 <c>"Host"</c> 与 <c>"host"</c> 是两个不同的键；默认 false（与 .NET 一致，适合 HTTP 头、查询串）。
        /// 大小写不敏感时只折叠 ASCII 字母，非 ASCII 字符仍按原样比较。
        /// </param>
        explicit NameValueCollection(bool isCaseSensitive = false)
            : caseSensitive(isCaseSensitive)
        {}

        /// <summary>键的数量（不是值的总数）。</summary>
        /// <returns>不同键的个数；同一个键追加多个值时该计数不变。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries.Count();
        }

        /// <summary>集合里是否至少有一个键。</summary>
        /// <returns>非空为 true，等价于 <c>Count() != 0</c>。</returns>
        /// <remarks>名字沿用 .NET（表示“有键”），与“是否有值”同义，因为条目总是至少带一个值。</remarks>
        [[nodiscard]] bool HasKeys() const noexcept
        {
            return !entries.IsEmpty();
        }

        /// <summary>追加一个值（同键多值不会被覆盖）</summary>
        /// <param name="name">键；不存在则新建条目，已存在则追加到该键的值列表末尾。</param>
        /// <param name="value">要追加的值，原样保存，可为空串。</param>
        /// <remarks>
        /// 与 <c>Set</c> 的区别在于保留已有值：<c>Add("a","1")</c> 后再 <c>Add("a","2")</c>，
        /// 读取 <c>Get("a")</c> 得到 <c>"1,2"</c>。
        /// </remarks>
        void Add(const String& name, const String& value)
        {
            SizeType index = IndexOf(name);
            if (index == InvalidIndex)
            {
                Entry entry;
                entry.Key = name;
                entry.Values.PushBack(value);
                entries.PushBack(std::move(entry));
                return;
            }
            entries[index].Values.PushBack(value);
        }

        /// <summary>覆盖：先清空该键的所有值</summary>
        /// <param name="name">键；不存在时等价于 <c>Add</c>，会新建条目。</param>
        /// <param name="value">覆盖后该键唯一的值，可为空串。</param>
        /// <remarks>只影响这一个键，其它键的条目与顺序不变；条目位置保持首次插入时的次序。</remarks>
        void Set(const String& name, const String& value)
        {
            SizeType index = IndexOf(name);
            if (index == InvalidIndex)
            {
                Entry entry;
                entry.Key = name;
                entry.Values.PushBack(value);
                entries.PushBack(std::move(entry));
                return;
            }
            entries[index].Values.Clear();
            entries[index].Values.PushBack(value);
        }

        /// <summary>原地替换第 index 个值</summary>
        /// <param name="name">键；必须已存在，否则抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <param name="position">该键内值的下标，从 0 开始；必须小于该键的值个数，否则抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <param name="value">替换后的值，可为空串。</param>
        /// <remarks>不会改变值的个数，也不改变键的顺序；与 .NET 的同名方法一样不提供插入语义。</remarks>
        void SetAt(const String& name, SizeType position, const String& value)
        {
            SizeType index = IndexOf(name);
            if (index == InvalidIndex || position >= entries[index].Values.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("position");
            }
            entries[index].Values[position] = value;
        }

        /// <summary>读取：多值用逗号连接（与 .NET 一致）</summary>
        /// <param name="name">键；比较方式由构造参数决定。</param>
        /// <returns>
        /// 该键所有值按加入顺序用 <c>','</c> 连接（不加空格）的结果；键不存在时返回空串。
        /// </returns>
        /// <remarks>
        /// “键不存在”和“值为空串”都得到空串，无法区分——需要区分时用 <c>HasKey</c> 或 <c>GetValues</c>。
        /// 合并过程会新建字符串，O(值总长度)；值本身含逗号时无法再可靠拆分。
        /// </remarks>
        [[nodiscard]] String Get(const String& name) const
        {
            SizeType index = IndexOf(name);
            if (index == InvalidIndex)
            {
                return String();
            }
            StringBuilder builder;
            const List<String>& values = entries[index].Values;
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                if (i > 0)
                {
                    builder.Append(',');
                }
                builder.Append(values[i].CStr(), values[i].Length());
            }
            return builder.ToStringMove();
        }

        /// <summary>按键取下标</summary>
        /// <param name="index">条目下标（按首次插入顺序），从 0 开始；越界不会抛异常，直接返回空串。</param>
        /// <returns>与直接按该位置的键调用 <c>Get</c> 相同（多值逗号合并）。</returns>
        /// <remarks>按位置读取的容错策略与 <c>GetKey</c> 一致；需要严格校验时先比较 <c>Count()</c>。</remarks>
        [[nodiscard]] String Get(SizeType index) const
        {
            if (index >= entries.Count())
            {
                return String();
            }
            return Get(entries[index].Key);
        }

        /// <summary>取出该键的全部值</summary>
        /// <param name="name">键；键不存在时按空列表处理，不抛异常。</param>
        /// <returns>值列表的副本，保持加入顺序；调用方可自由修改，不影响集合本身。</returns>
        /// <remarks>
        /// 与 <c>Get</c> 不同，这里能区分“没有值”和“有一个空串值”（后者得到含一个空串的列表）。
        /// 每次调用都会复制整个列表，热路径上建议改用 <c>Get</c> 或自行缓存。
        /// </remarks>
        [[nodiscard]] List<String> GetValues(const String& name) const
        {
            SizeType index = IndexOf(name);
            if (index == InvalidIndex)
            {
                return List<String>();
            }
            return entries[index].Values;
        }

        /// <summary>按位置取键名。</summary>
        /// <param name="index">条目下标（按首次插入顺序），从 0 开始；越界返回空串而不抛异常。</param>
        /// <returns>首次插入时记录的原始大小写键名；用于回显 HTTP 头等场景。</returns>
        [[nodiscard]] String GetKey(SizeType index) const
        {
            if (index >= entries.Count())
            {
                return String();
            }
            return entries[index].Key;
        }

        /// <summary>按插入顺序取出所有键。</summary>
        /// <returns>键名列表副本，保留首次插入时的大小写。</returns>
        /// <remarks>与 <c>AllValues</c> 不保证一一对应：一个键可能对应多个值，串行遍历两者会错位。</remarks>
        [[nodiscard]] List<String> AllKeys() const
        {
            List<String> keys;
            for (const Entry& entry : entries)
            {
                keys.PushBack(entry.Key);
            }
            return keys;
        }

        /// <summary>按条目顺序取出所有值（同一键的多个值连续排列）。</summary>
        /// <returns>值的扁平副本，个数等于值的总数，可能大于 <c>Count()</c>。</returns>
        /// <remarks>无法从结果反推每个值属于哪个键；需要保留结构时用 <c>AllKeys</c> + <c>GetValues</c>。</remarks>
        [[nodiscard]] List<String> AllValues() const
        {
            List<String> values;
            for (const Entry& entry : entries)
            {
                for (const String& value : entry.Values)
                {
                    values.PushBack(value);
                }
            }
            return values;
        }

        /// <summary>是否存在指定键（即使它的值是空串也算存在）。</summary>
        /// <param name="name">键；比较方式由构造参数决定。</param>
        /// <returns>键存在为 true。</returns>
        /// <remarks>判断“有没有值”请用本方法，而不是看 <c>Get</c> 是否返回空串。</remarks>
        [[nodiscard]] bool HasKey(const String& name) const
        {
            return IndexOf(name) != InvalidIndex;
        }

        /// <summary>删除整个键及其全部值。</summary>
        /// <param name="name">要删除的键；不存在时静默返回，不抛异常。</param>
        /// <remarks>O(n) 查找 + 列表搬移 O(n)；删除后其余键的相对顺序不变。</remarks>
        void Remove(const String& name)
        {
            SizeType index = IndexOf(name);
            if (index != InvalidIndex)
            {
                entries.Erase(entries.Begin() + index);
            }
        }

        /// <summary>清空所有键值对，但保留“是否区分大小写”的配置。</summary>
        void Clear()
        {
            entries.Clear();
        }

        /// <summary>把内容拷到目标集合（覆盖同名键）</summary>
        /// <param name="destination">目标集合；它自身的大小写敏感性决定“同名”如何判定，其已有其它键保持不变。</param>
        /// <remarks>
        /// 对每个源键先 <c>Remove</c> 再逐个 <c>Add</c>，因此目标中同名键的原有值会被整体替换，
        /// 且该键在目标里的位置取决于目标原有顺序（不存在则追加到末尾）。
        /// </remarks>
        void CopyTo(NameValueCollection& destination) const
        {
            for (const Entry& entry : entries)
            {
                destination.Remove(entry.Key);
                for (const String& value : entry.Values)
                {
                    destination.Add(entry.Key, value);
                }
            }
        }
    };

    // ========================================================================
    //  StringCollection
    // ========================================================================
    /// <summary>类型 <c>StringCollection</c>：职责与用法见下列公开成员。</summary>
    class StringCollection
    {
    private:
        /// <summary>底层存储；允许重复元素，顺序即插入顺序。</summary>
        List<String> items;

    public:
        /// <summary>构造空集合。</summary>
        /// <remarks>
        /// 这里用真实类型而不是 .NET 里的 <c>StringCollection</c> 接口式封装：直接对应 <c>List&lt;String&gt;</c> 的语义，
        /// 但没有 <c>IList</c> 那套按值/按引用的双套 API。
        /// </remarks>
        StringCollection() = default;

        /// <summary>在末尾追加一个字符串。</summary>
        /// <param name="value">要追加的值，可为空串；不做去重，重复值会各占一个位置。</param>
        void Add(const String& value)
        {
            items.PushBack(value);
        }

        /// <summary>批量追加另一组字符串（按给定顺序）。</summary>
        /// <param name="values">来源列表，可为本对象自身（此时相当于把当前内容复制一份接到末尾）。</param>
        void AddRange(const List<String>& values)
        {
            for (const String& value : values)
            {
                items.PushBack(value);
            }
        }

        /// <summary>查找值的首次出现位置。</summary>
        /// <param name="value">要查找的字符串，按逐字比较（区分大小写）。</param>
        /// <returns>首个匹配元素的下标；不存在时返回 <c>InvalidIndex</c>（<c>SizeType</c> 最大值，不是 0）。</returns>
        /// <remarks>O(n) 线性扫描；不能直接当布尔用，判断存在性请用 <c>Contains</c>。</remarks>
        [[nodiscard]] SizeType IndexOf(const String& value) const
        {
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                if (items[i] == value)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

        /// <summary>判断是否包含指定字符串。</summary>
        /// <param name="value">要查找的字符串，逐字比较（区分大小写）。</param>
        /// <returns>存在为 true；空串同样是合法查询目标。</returns>
        /// <remarks>等价于 <c>IndexOf(value) != InvalidIndex</c>，O(n)。</remarks>
        [[nodiscard]] bool Contains(const String& value) const
        {
            return IndexOf(value) != InvalidIndex;
        }

        /// <summary>在指定位置插入一个字符串，后续元素整体后移。</summary>
        /// <param name="index">插入位置，0 到 <c>Count()</c>（等于 Count 表示追加到末尾）；越界抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <param name="value">要插入的值，可为空串。</param>
        /// <remarks>中间插入需要搬移 O(n) 个元素；允许重复值。</remarks>
        void Insert(SizeType index, const String& value)
        {
            if (index > items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            items.Insert(items.Begin() + index, value);
        }

        /// <summary>删除首个与给定字符串相等的元素。</summary>
        /// <param name="value">要删除的值；不存在时静默返回，不抛异常。</param>
        /// <remarks>只删第一个匹配项，后续重复值保留；删除后其余元素前移，O(n)。</remarks>
        void Remove(const String& value)
        {
            SizeType index = IndexOf(value);
            if (index != InvalidIndex)
            {
                items.Erase(items.Begin() + index);
            }
        }

        /// <summary>删除指定位置的元素。</summary>
        /// <param name="index">元素下标，必须小于 <c>Count()</c>，否则抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <remarks>与 <c>operator[]</c> 不同，这里会做边界检查；删除后其余元素前移。</remarks>
        void RemoveAt(SizeType index)
        {
            if (index >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            items.Erase(items.Begin() + index);
        }

        /// <summary>按位置读取元素（只读）。</summary>
        /// <param name="index">元素下标，从 0 开始；不做边界检查，越界属未定义行为。</param>
        /// <returns>该位置字符串的常量引用；集合被修改或扩容后引用可能失效。</returns>
        [[nodiscard]] const String& operator[](SizeType index) const
        {
            return items[index];
        }

        /// <summary>元素个数（含重复项）。</summary>
        /// <returns>当前元素数量，空集合为 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return items.Count();
        }

        /// <summary>集合是否为空。</summary>
        /// <returns>没有元素为 true，等价于 <c>Count() == 0</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return items.IsEmpty();
        }

        /// <summary>清空全部元素，容量保留（便于复用）。</summary>
        void Clear()
        {
            items.Clear();
        }

        /// <summary>取得底层列表的只读视图，用于与接收 <c>List&lt;String&gt;</c> 的接口对接。</summary>
        /// <returns>内部列表的常量引用，不拷贝；生命周期同本对象。</returns>
        /// <remarks>返回的是真实存储，后续 <c>Add</c>/<c>Clear</c> 会改变它；不要长期缓存该引用。</remarks>
        [[nodiscard]] const List<String>& Items() const noexcept
        {
            return items;
        }
    };

    // ========================================================================
    //  StringDictionary —— 大小写不敏感
    // ========================================================================
    /// <summary>类型 <c>StringDictionary</c>：职责与用法见下列公开成员。</summary>
    class StringDictionary
    {
    private:
        /// <summary>折叠后（小写）的键到值的哈希表；所有查找都走这里，因此天然大小写不敏感。</summary>
        Dictionary<String, String> items;
        /// <summary>首次插入时的原始键，按插入顺序保存，仅用于回显大小写与顺序；覆盖已有键时不会更新。</summary>
        List<String> originalKeys;

    public:
        /// <summary>构造空字典，键始终按大小写不敏感比较。</summary>
        /// <remarks>
        /// 与 .NET 的 <c>StringDictionary</c> 一致：内部把键折叠成小写，键必须唯一。
        /// 折叠只处理 ASCII 大写字母，非 ASCII 字符仍按原样区分。
        /// </remarks>
        StringDictionary() = default;

        /// <summary>添加一个键值对，键已存在时报错。</summary>
        /// <param name="key">键，大小写不敏感（<c>"A"</c> 与 <c>"a"</c> 视为同一个）；可为空串。</param>
        /// <param name="value">对应的值，可为空串。</param>
        /// <remarks>重复键抛 <c>ArgumentException</c>（参数名为 <c>"key"</c>），不会静默覆盖——需要覆盖语义请用 <c>Set</c>。</remarks>
        void Add(const String& key, const String& value)
        {
            String folded = Implementation::FoldKey(key);
            if (items.Contains(folded))
            {
                Runtime::ThrowHelpers::ThrowArgument("Duplicate key", "key");
            }
            items.Insert(folded, value);
            originalKeys.PushBack(key);
        }

        /// <summary>插入或覆盖：键存在时只替换值，不存在时新增。</summary>
        /// <param name="key">键，大小写不敏感。</param>
        /// <param name="value">要写入的值，可为空串。</param>
        /// <remarks>
        /// 覆盖已有键时保留首次插入时的原始拼写（<c>Keys()</c> 仍返回最初那个），
        /// 因此后续用不同大小写 <c>Set</c> 不会改变键的显示形式。
        /// </remarks>
        void Set(const String& key, const String& value)
        {
            String folded = Implementation::FoldKey(key);
            if (!items.Contains(folded))
            {
                originalKeys.PushBack(key);
            }
            items.InsertOrAssign(folded, value);
        }

        /// <summary>按键取值。</summary>
        /// <param name="key">键，大小写不敏感。</param>
        /// <returns>对应的值；键不存在时返回空串（与“值本身是空串”无法区分）。</returns>
        /// <remarks>先折叠再哈希查找，平均 O(1)；需要区分缺失时先调 <c>ContainsKey</c>。</remarks>
        [[nodiscard]] String Get(const String& key) const
        {
            const String* found = items.TryGetValue(Implementation::FoldKey(key));
            return found == nullptr ? String() : *found;
        }

        /// <summary>是否存在指定键。</summary>
        /// <param name="key">键，大小写不敏感。</param>
        /// <returns>存在为 true；本方法能区分“键缺失”和“值为空串”。</returns>
        [[nodiscard]] bool ContainsKey(const String& key) const
        {
            return items.Contains(Implementation::FoldKey(key));
        }

        /// <summary>删除键值对。</summary>
        /// <param name="key">键，大小写不敏感；不存在时静默返回，不抛异常。</param>
        /// <remarks>同时从哈希表与原始键列表移除，平均 O(1) 加一次 O(n) 的键列表扫描。</remarks>
        void Remove(const String& key)
        {
            String folded = Implementation::FoldKey(key);
            items.Erase(folded);
            for (SizeType i = 0; i < originalKeys.Count(); ++i)
            {
                if (Implementation::FoldKey(originalKeys[i]) == folded)
                {
                    originalKeys.Erase(originalKeys.Begin() + i);
                    break;
                }
            }
        }

        /// <summary>键值对数量。</summary>
        /// <returns>当前键的个数；同一个键反复 <c>Set</c> 不会增加计数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return items.Count();
        }

        /// <summary>按插入顺序返回原始大小写的键</summary>
        /// <returns>键名列表副本，保留首次插入时的拼写；新增键排在末尾。</returns>
        /// <remarks>与 <c>Values()</c> 一一对应（同下标即同一键值对），但两者都只是快照。</remarks>
        [[nodiscard]] List<String> Keys() const
        {
            return originalKeys;
        }

        /// <summary>按插入顺序返回值。</summary>
        /// <returns>值列表副本，下标与 <c>Keys()</c> 一一对应；内部缺失的键会被跳过（正常流程不会发生）。</returns>
        /// <remarks>每个键都要做一次折叠 + 哈希查找，O(n)；比 <c>Keys()</c> 略贵。</remarks>
        [[nodiscard]] List<String> Values() const
        {
            List<String> values;
            for (const String& key : originalKeys)
            {
                const String* found = items.TryGetValue(Implementation::FoldKey(key));
                if (found != nullptr)
                {
                    values.PushBack(*found);
                }
            }
            return values;
        }

        /// <summary>清空全部键值对。</summary>
        void Clear()
        {
            items.Clear();
            originalKeys.Clear();
        }
    };

    // ========================================================================
    //  ListDictionary —— 线性查找
    // ========================================================================
    /// <summary>类型 <c>ListDictionary</c>：职责与用法见下列公开成员。</summary>
    class ListDictionary
    {
    private:
        /// <summary>键值对数组，按插入顺序排列；键比较区分大小写，查找靠线性扫描。</summary>
        List<std::pair<String, String>> items;

        /// <summary>定位键所在下标。</summary>
        /// <param name="key">要查找的键，逐字比较（区分大小写）。</param>
        /// <returns>首个匹配项的下标；不存在时返回 <c>InvalidIndex</c>。</returns>
        /// <remarks>O(n) 顺序扫描，不建哈希；元素很少（个位数）时比哈希表更快且更省内存。</remarks>
        [[nodiscard]] SizeType IndexOf(const String& key) const
        {
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                if (items[i].first == key)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

    public:
        /// <summary>构造空字典（无预分配，首个元素插入时才分配）。</summary>
        /// <remarks>适合元素少、访问频繁的场景；元素增长到十几个以上时应换 <c>Dictionary</c> 或 <c>HybridDictionary</c>。</remarks>
        ListDictionary() = default;

        /// <summary>添加键值对，键已存在时报错。</summary>
        /// <param name="key">键，区分大小写；可为空串。</param>
        /// <param name="value">对应的值，可为空串。</param>
        /// <remarks>重复键抛 <c>ArgumentException</c>（参数名 <c>"key"</c>）；重复检测本身就是一次 O(n) 扫描。</remarks>
        void Add(const String& key, const String& value)
        {
            if (IndexOf(key) != InvalidIndex)
            {
                Runtime::ThrowHelpers::ThrowArgument("Duplicate key", "key");
            }
            items.PushBack(std::make_pair(key, value));
        }

        /// <summary>插入或覆盖：键存在时只改值，不存在时追加到末尾。</summary>
        /// <param name="key">键，区分大小写。</param>
        /// <param name="value">要写入的值，可为空串。</param>
        /// <remarks>覆盖不改动键在数组中的位置，因此 <c>Keys()</c> 的顺序保持稳定。</remarks>
        void Set(const String& key, const String& value)
        {
            SizeType index = IndexOf(key);
            if (index == InvalidIndex)
            {
                items.PushBack(std::make_pair(key, value));
                return;
            }
            items[index].second = value;
        }

        /// <summary>按键取值。</summary>
        /// <param name="key">键，区分大小写。</param>
        /// <returns>对应的值；键不存在时返回空串，与“值本身为空串”无法区分。</returns>
        [[nodiscard]] String Get(const String& key) const
        {
            SizeType index = IndexOf(key);
            return index == InvalidIndex ? String() : items[index].second;
        }

        /// <summary>是否存在指定键。</summary>
        /// <param name="key">键，区分大小写。</param>
        /// <returns>存在为 true；用于区分“缺失”与“空串值”。</returns>
        [[nodiscard]] bool ContainsKey(const String& key) const
        {
            return IndexOf(key) != InvalidIndex;
        }

        /// <summary>删除键值对。</summary>
        /// <param name="key">键，区分大小写；不存在时静默返回。</param>
        /// <remarks>删除会让后续元素前移，O(n)；键在数组中的相对顺序不变。</remarks>
        void Remove(const String& key)
        {
            SizeType index = IndexOf(key);
            if (index != InvalidIndex)
            {
                items.Erase(items.Begin() + index);
            }
        }

        /// <summary>键值对数量。</summary>
        /// <returns>当前元素个数，空字典为 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return items.Count();
        }

        /// <summary>清空全部键值对，容量保留。</summary>
        void Clear()
        {
            items.Clear();
        }

        /// <summary>按键的插入顺序列出键。</summary>
        /// <returns>键名列表副本；覆盖已有键不会改变顺序。</returns>
        /// <remarks>本类没有 <c>Values()</c>；需要值时用 <c>Keys()</c> 逐个 <c>Get</c>。</remarks>
        [[nodiscard]] List<String> Keys() const
        {
            List<String> keys;
            for (const auto& pair : items)
            {
                keys.PushBack(pair.first);
            }
            return keys;
        }
    };

    // ========================================================================
    //  HybridDictionary —— 自动在链表与哈希之间切换
    // ========================================================================
    /// <summary>类型 <c>HybridDictionary</c>：职责与用法见下列公开成员。</summary>
    class HybridDictionary
    {
    private:
        /// <summary>小规模阶段的存储：线性查找，元素少时省内存。</summary>
        ListDictionary small;
        /// <summary>大规模阶段的存储：哈希表，仅在提升后使用；提升时会把 small 的内容搬空。</summary>
        Dictionary<String, String> large;
        /// <summary>当前是否已切换到哈希表；切换是单向的，只有 <c>Clear</c> 会复位。</summary>
        bool usingHash;
        /// <summary>触发提升的键数阈值：<c>small.Count()</c> 超过它就搬家，默认 16。</summary>
        SizeType threshold;

    public:
        /// <summary>构造字典，可指定“何时切换到哈希表”的键数阈值。</summary>
        /// <param name="switchThreshold">
        /// 键数超过该值就整体搬到哈希表，默认 16；传 0 表示第一次插入后立即提升。
        /// 阈值只在 <c>Add</c> 路径上检查，事后无法调整。
        /// </param>
        /// <remarks>
        /// 典型用法是“条目数不确定但大多数时候很少”的配置表：小于阈值时保留插入顺序与低内存，
        /// 超过后自动换取 O(1) 查找。
        /// </remarks>
        explicit HybridDictionary(SizeType switchThreshold = 16)
            : usingHash(false)
            , threshold(switchThreshold)
        {}

        /// <summary>添加键值对，必要时自动从线性表切换到哈希表。</summary>
        /// <param name="key">键，区分大小写（沿用 <c>ListDictionary</c>/<c>Dictionary</c> 的默认比较）。</param>
        /// <param name="value">对应的值，可为空串。</param>
        /// <remarks>
        /// 重复键抛 <c>ArgumentException</c>。插入后若 <c>small.Count()</c> 超过阈值，会立刻把全部条目搬进哈希表，
        /// 本次调用的代价因此是 O(n)；搬完后不再回退。
        /// </remarks>
        void Add(const String& key, const String& value)
        {
            if (usingHash)
            {
                if (large.Contains(key))
                {
                    Runtime::ThrowHelpers::ThrowArgument("Duplicate key", "key");
                }
                large.Insert(key, value);
                return;
            }
            small.Add(key, value);
            if (small.Count() > threshold)
            {
                Promote();
            }
        }

        /// <summary>插入或覆盖：键存在时只改值，不存在时新增。</summary>
        /// <param name="key">键，区分大小写。</param>
        /// <param name="value">要写入的值，可为空串。</param>
        /// <remarks>
        /// 与 <c>Add</c> 不同，本方法不检查阈值：在线性阶段反复用 <c>Set</c> 新增键，键数会超过阈值却不提升，
        /// 之后查找仍是 O(n)。需要自动扩容的场景请统一用 <c>Add</c>。
        /// </remarks>
        void Set(const String& key, const String& value)
        {
            if (usingHash)
            {
                large.InsertOrAssign(key, value);
                return;
            }
            small.Set(key, value);
        }

        /// <summary>按键取值。</summary>
        /// <param name="key">键，区分大小写。</param>
        /// <returns>对应的值；键不存在时返回空串。当前阶段决定是 O(n) 线性扫描还是 O(1) 哈希查找。</returns>
        [[nodiscard]] String Get(const String& key) const
        {
            if (usingHash)
            {
                const String* found = large.TryGetValue(key);
                return found == nullptr ? String() : *found;
            }
            return small.Get(key);
        }

        /// <summary>是否存在指定键。</summary>
        /// <param name="key">键，区分大小写。</param>
        /// <returns>存在为 true；复杂度随当前阶段为 O(n) 或 O(1)。</returns>
        [[nodiscard]] bool ContainsKey(const String& key) const
        {
            return usingHash ? large.Contains(key) : small.ContainsKey(key);
        }

        /// <summary>删除键值对。</summary>
        /// <param name="key">键，区分大小写；不存在时静默返回。</param>
        /// <remarks>删除不会触发“降级回线性表”：一旦提升就保持在哈希阶段。</remarks>
        void Remove(const String& key)
        {
            if (usingHash)
            {
                large.Erase(key);
                return;
            }
            small.Remove(key);
        }

        /// <summary>键值对数量。</summary>
        /// <returns>当前阶段的元素个数（两个容器不会同时持有数据）。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return usingHash ? large.Count() : small.Count();
        }

        /// <summary>当前是否已经切换到哈希表（便于测试与诊断）</summary>
        /// <returns>已提升为 true；<c>Clear</c> 之后回到 false。可在压测里确认扩容是否按预期发生。</returns>
        [[nodiscard]] bool IsUsingHash() const noexcept
        {
            return usingHash;
        }

        /// <summary>清空全部键值对并复位到线性阶段。</summary>
        /// <remarks>两个容器都会被清空，<c>usingHash</c> 回到 false；阈值配置保留，可继续复用本对象。</remarks>
        void Clear()
        {
            small.Clear();
            large.Clear();
            usingHash = false;
        }

    private:
        /// <summary>把线性表里的全部条目搬进哈希表，并把 <c>usingHash</c> 置 true。</summary>
        /// <remarks>
        /// 只在 <c>Add</c> 溢出阈值时调用，代价 O(n)（含 n 次哈希插入）；调用前后元素个数不变。
        /// 搬完清空 <c>small</c> 以便释放其存储，但两套容器的容量不会自动回收。
        /// </remarks>
        void Promote()
        {
            for (const String& key : small.Keys())
            {
                large.Insert(key, small.Get(key));
            }
            small.Clear();
            usingHash = true;
        }
    };

    // ========================================================================
    //  OrderedDictionary —— 插入顺序 + 键查找
    // ========================================================================
    /// <summary>类型 <c>OrderedDictionary</c>：职责与用法见下列公开成员。</summary>
    class OrderedDictionary
    {
    private:
        /// <summary>键值对数组，下标即插入顺序；按键查找是线性扫描，按下标访问是 O(1)。</summary>
        List<std::pair<String, String>> items;

        /// <summary>定位键所在下标。</summary>
        /// <param name="key">要查找的键，逐字比较（区分大小写）。</param>
        /// <returns>首个匹配项的下标；不存在时返回 <c>InvalidIndex</c>。</returns>
        /// <remarks>O(n) 线性扫描；按下标访问走 <c>Get(SizeType)</c>，不经过这里。</remarks>
        [[nodiscard]] SizeType IndexOf(const String& key) const
        {
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                if (items[i].first == key)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

    public:
        /// <summary>构造空的有序字典。</summary>
        /// <remarks>同时支持“按键查找”和“按下标访问”，代价是插入/删除为 O(n) 的数组搬移。</remarks>
        OrderedDictionary() = default;

        /// <summary>追加键值对到末尾，键已存在时报错。</summary>
        /// <param name="key">键，区分大小写；可为空串。</param>
        /// <param name="value">对应的值，可为空串。</param>
        /// <remarks>重复键抛 <c>ArgumentException</c>（参数名 <c>"key"</c>）；新键一定排在最后。</remarks>
        void Add(const String& key, const String& value)
        {
            if (IndexOf(key) != InvalidIndex)
            {
                Runtime::ThrowHelpers::ThrowArgument("Duplicate key", "key");
            }
            items.PushBack(std::make_pair(key, value));
        }

        /// <summary>在指定位置插入键值对，后续元素后移。</summary>
        /// <param name="index">插入位置，0 到 <c>Count()</c>（等于 Count 即追加）；越界抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <param name="key">键，区分大小写；已存在时抛 <c>ArgumentException</c>。</param>
        /// <param name="value">对应的值，可为空串。</param>
        /// <remarks>两个检查的顺序是“先下标、后重复键”，因此越界与重复同时出现时报告的是越界。</remarks>
        void Insert(SizeType index, const String& key, const String& value)
        {
            if (index > items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            if (IndexOf(key) != InvalidIndex)
            {
                Runtime::ThrowHelpers::ThrowArgument("Duplicate key", "key");
            }
            items.Insert(items.Begin() + index, std::make_pair(key, value));
        }

        /// <summary>按键取值。</summary>
        /// <param name="key">键，区分大小写。</param>
        /// <returns>对应的值；键不存在时返回空串（不抛异常），因此无法与“值本身为空串”区分。</returns>
        /// <remarks>O(n) 线性查找；按下标访问请用 <c>Get(SizeType)</c>，那是 O(1)。</remarks>
        [[nodiscard]] String Get(const String& key) const
        {
            SizeType index = IndexOf(key);
            return index == InvalidIndex ? String() : items[index].second;
        }

        /// <summary>按位置访问（插入顺序）</summary>
        /// <param name="index">条目下标，从 0 开始；必须小于 <c>Count()</c>，否则抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <returns>该位置的键所对应的值。</returns>
        /// <remarks>与 <c>NameValueCollection</c> 不同，这里越界会抛异常而不是返回空串；O(1) 直接下标访问。</remarks>
        [[nodiscard]] String Get(SizeType index) const
        {
            if (index >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            return items[index].second;
        }

        /// <summary>按位置取键名。</summary>
        /// <param name="index">条目下标，从 0 开始；必须小于 <c>Count()</c>，否则抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <returns>该位置保存的键（保持插入时的原始大小写）。</returns>
        [[nodiscard]] String GetKey(SizeType index) const
        {
            if (index >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            return items[index].first;
        }

        /// <summary>按键插入或覆盖：键存在时只改值，不存在时追加到末尾。</summary>
        /// <param name="key">键，区分大小写。</param>
        /// <param name="value">要写入的值，可为空串。</param>
        /// <remarks>与 <c>Add</c> 的区别是容错：不抛重复键异常。覆盖不改动该键的位置。</remarks>
        void Set(const String& key, const String& value)
        {
            SizeType index = IndexOf(key);
            if (index == InvalidIndex)
            {
                items.PushBack(std::make_pair(key, value));
                return;
            }
            items[index].second = value;
        }

        /// <summary>按位置替换值，键保持不变。</summary>
        /// <param name="index">条目下标，从 0 开始；必须小于 <c>Count()</c>，否则抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <param name="value">新的值，可为空串。</param>
        /// <remarks>与 <c>Set(key, value)</c> 互补：这里不查键、不改顺序，只改一个槽位的值。</remarks>
        void SetAt(SizeType index, const String& value)
        {
            if (index >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            items[index].second = value;
        }

        /// <summary>是否存在指定键。</summary>
        /// <param name="key">键，区分大小写。</param>
        /// <returns>存在为 true；O(n) 线性扫描。</returns>
        [[nodiscard]] bool ContainsKey(const String& key) const
        {
            return IndexOf(key) != InvalidIndex;
        }

        /// <summary>按键删除键值对。</summary>
        /// <param name="key">键，区分大小写；不存在时静默返回。</param>
        /// <remarks>删除后其余条目前移，后续条目的下标都会减一；O(n) 查找加 O(n) 搬移。</remarks>
        void Remove(const String& key)
        {
            SizeType index = IndexOf(key);
            if (index != InvalidIndex)
            {
                items.Erase(items.Begin() + index);
            }
        }

        /// <summary>按位置删除键值对。</summary>
        /// <param name="index">条目下标，从 0 开始；必须小于 <c>Count()</c>，否则抛 <c>ArgumentOutOfRangeException</c>。</param>
        /// <remarks>越界会抛异常而不是静默忽略；删除后其余条目前移。</remarks>
        void RemoveAt(SizeType index)
        {
            if (index >= items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            items.Erase(items.Begin() + index);
        }

        /// <summary>键值对数量。</summary>
        /// <returns>条目个数，空字典为 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return items.Count();
        }

        /// <summary>按插入顺序列出键。</summary>
        /// <returns>键名列表副本，与 <c>Values()</c> 同下标一一对应。</returns>
        [[nodiscard]] List<String> Keys() const
        {
            List<String> keys;
            for (const auto& pair : items)
            {
                keys.PushBack(pair.first);
            }
            return keys;
        }

        /// <summary>按插入顺序列出值。</summary>
        /// <returns>值列表副本，与 <c>Keys()</c> 同下标一一对应；覆盖操作不会改变顺序。</returns>
        [[nodiscard]] List<String> Values() const
        {
            List<String> values;
            for (const auto& pair : items)
            {
                values.PushBack(pair.second);
            }
            return values;
        }

        /// <summary>清空全部键值对，容量保留。</summary>
        void Clear()
        {
            items.Clear();
        }
    };
}  // namespace ASL::Collections::Specialized
